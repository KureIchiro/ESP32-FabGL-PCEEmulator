// gfx.c - VDC/VCE Emulation
//
/* 2026-11-12 (GPLv3 section 5a) PCEngine for TTGO VGA32: speed
 *  - This file is compiled with O3 (the Arduino core for the ESP32 uses -Os).
 *  - The four bit planes of a pixel row are merged with a 256-entry table (plane_lut, 1KB of internal RAM)
 *    instead of 16 mask-and-shift steps per byte. The result (L) has the same layout as before.
 *  - The sprites that can be on the screen are decoded once after each SATB transfer (spr_list), so the
 *    64 entries are not decoded again at every call of draw_sprites.
 *  - PCE_BAND_RENDER: the lines waiting to be drawn are flushed every 16 lines (on a tile row boundary)
 *    instead of all at once at line 256. The frame buffer is in PSRAM behind a 32KB cache: a whole
 *    frame does not fit, so each pass (clear, sprites, tiles, sprites) loaded and wrote back every line
 *    again. With a band of 16 lines all passes stay in the cache. Nothing is drawn differently as long as
 *    the game does not change VRAM or the palette in the middle of the frame (then the band shows the
 *    state at its own time, as the real machine does, instead of the state at line 256). */
#pragma GCC optimize("O3")
#pragma GCC optimize("no-branch-count-reg")

#include <stdlib.h>
#include <string.h>
#include "pce.h"
#include "gfx.h"
#include "pce_glue.h"

#define V_FLIP  0x8000
#define H_FLIP  0x0800

static int last_line_counter = 0;
static int line_counter = 0;

static struct {
	int scroll_x;
	int scroll_y;
	int control;
	int latched;
} gfx_context;

#ifndef PCE_BAND_RENDER
#define PCE_BAND_RENDER 1
#endif

static uint32_t plane_lut[256];

typedef struct {
	int16_t y, x;
	uint16_t no;
	uint16_t attr;
} spr_ent_t;
static spr_ent_t spr_list[64];
static uint8_t spr_count[2];
static uint8_t spr_dirty = 1;

/* 2026-11-12 (GPLv3 section 5a) PCEngine for TTGO VGA32: the drawing functions run from internal RAM (IRAM) */
#ifdef ARDUINO
#include <esp_attr.h>
#define PCE_GFX_FAST IRAM_ATTR
#else
#define PCE_GFX_FAST
#endif

/* 2026-11-13 (GPLv3 section 5a) PCEngine for TTGO VGA32: the lines can be drawn on the other CPU core.
 * render_lines() (the emulation, core 0) does not draw by itself any more: it fills rjob with what the drawing
 * reads besides VRAM and the sprite list (the lines, the scroll / control registers latched as before, the
 * screen width, MWR, the palette), then either draws it at once (pce_render_async = 0: the same as before) or
 * leaves it to gfx_render_service() on the other core (pce_render_async = 1).
 * One job at a time: a new job waits until the other core has finished the previous one, and the sketch calls
 * gfx_render_wait() before a frame starts (the frame buffer is copied to the VGA lines during the next frame).
 * The sprite list is built from SPRAM when the job is made, so the SATB DMA may change SPRAM while the other
 * core draws. VRAM is read when the job is drawn: a VRAM write made during the next lines can show in the lines
 * drawn just before (upstream draws the waiting lines only when the registers change, so it already reads VRAM
 * later than the lines it draws).
 */
typedef struct {
	int min_line, max_line;
	int scroll_x, scroll_y, control;
	int screen_width;
	int mwr;
	int fb_height;
	const uint8_t *pal;
	uint8_t pal_copy[512];
} render_job_t;
static render_job_t rjob;

int pce_render_async = 0;
volatile int pce_render_pending = 0;

/* 2026-12-22 (GPLv3 section 5a) PCEngine for TTGO VGA32: the band buffer and the drawing of the background are new, about
 *  four times as fast (the same picture; the exceptions are named below).
 *  - A line of the band buffer has room on both sides for what sticks out of the screen, and the tiles always start at the
 *    same place in it: the fine scroll (0 to 7 dots) is where the screen starts in the line (pce_band_done copies from an
 *    address that may be odd). So a tile is drawn as whole words, two dots with one look-up (bg_pair), its transparent dots
 *    as well: colour 0 of the background palettes is the colour 0 of the first one (pce_writeIO).
 *  - Only where a sprite of priority 0 lies behind the tiles in this band, the background colour, the sprite and the tiles
 *    are drawn one over the other as before (draw_tile_over).
 *  - Different from before: on a screen of 352 dots, a sprite of 32 dots that sticks out of the right or left edge does not
 *    show in the line below or above any more, and of a screen wider than 352 dots the first 352 are drawn (the lines ran
 *    into each other). */
#define BAND_LINES  24
#define BAND_LEFT   32
static uint8_t band_buf[BAND_LINES * PCE_BAND_STRIDE] __attribute__((aligned(4)));

static uint16_t *bg_pair;
static uint32_t bg_pair_of[16][4];

static void PCE_GFX_FAST __attribute__((noinline))
bg_pair_make(int n, const uint8_t *pal)
{
	uint32_t *t = (uint32_t *)(void *)(bg_pair + n * 256);
	uint32_t two[8];
	for (int i = 0; i < 8; i++)
		two[i] = pal[i * 2] | (pal[i * 2 + 1] << 16);
	for (int right = 0; right < 16; right++) {
		const uint32_t r = pal[right] * 0x01000100u;
		for (int i = 0; i < 8; i++)
			*t++ = two[i] | r;
	}
}

static inline __attribute__((always_inline)) void
draw_tile(uint8_t *p, const uint8_t *c, const uint16_t *pair, uint32_t back, int h)
{
	const uint32_t *const lut = plane_lut;
#if defined(__XTENSA__)
	uint32_t a, b, d, e;
	asm volatile(
		"loop %[h], 2f\n\t"
		"l16ui %[a], %[c], 0\n\t"
		"l16ui %[d], %[c], 16\n\t"
		"addi  %[c], %[c], 2\n\t"
		"or    %[b], %[a], %[d]\n\t"
		"beqz  %[b], 1f\n\t"
		"extui %[b], %[a], 8, 8\n\t"
		"extui %[a], %[a], 0, 8\n\t"
		"extui %[e], %[d], 8, 8\n\t"
		"extui %[d], %[d], 0, 8\n\t"
		"addx4 %[a], %[a], %[lut]\n\t"
		"addx4 %[b], %[b], %[lut]\n\t"
		"addx4 %[d], %[d], %[lut]\n\t"
		"addx4 %[e], %[e], %[lut]\n\t"
		"l32i  %[b], %[b], 0\n\t"
		"l32i  %[a], %[a], 0\n\t"
		"l32i  %[e], %[e], 0\n\t"
		"l32i  %[d], %[d], 0\n\t"
		"addx2 %[a], %[b], %[a]\n\t"
		"addx2 %[d], %[e], %[d]\n\t"
		"addx4 %[a], %[d], %[a]\n\t"
		"extui %[b], %[a], 8, 8\n\t"
		"extui %[d], %[a], 16, 8\n\t"
		"extui %[e], %[a], 24, 8\n\t"
		"extui %[a], %[a], 0, 8\n\t"
		"addx2 %[b], %[b], %[pair]\n\t"
		"addx2 %[a], %[a], %[pair]\n\t"
		"addx2 %[e], %[e], %[pair]\n\t"
		"addx2 %[d], %[d], %[pair]\n\t"
		"l16ui %[b], %[b], 0\n\t"
		"l16ui %[a], %[a], 0\n\t"
		"l16ui %[e], %[e], 0\n\t"
		"slli  %[b], %[b], 16\n\t"
		"l16ui %[d], %[d], 0\n\t"
		"or    %[a], %[a], %[b]\n\t"
		"slli  %[e], %[e], 16\n\t"
		"s32i  %[a], %[p], 0\n\t"
		"or    %[d], %[d], %[e]\n\t"
		"s32i  %[d], %[p], 4\n"
		"3:\t"
		"add   %[p], %[p], %[stride]\n"
		"2:\t"
		"j     4f\n"
		"1:\t"
		"s32i  %[back], %[p], 0\n\t"
		"s32i  %[back], %[p], 4\n\t"
		"j     3b\n"
		"4:"
		: [p] "+&a"(p), [c] "+&a"(c), [a] "=&a"(a), [b] "=&a"(b), [d] "=&a"(d), [e] "=&a"(e)
		: [h] "a"(h), [lut] "a"(lut), [pair] "a"(pair), [back] "a"(back), [stride] "a"(PCE_BAND_STRIDE)
		: "memory");
#else
	for (; h > 0; h--, c += 2, p += PCE_BAND_STRIDE) {
		uint32_t *const o = (uint32_t *)(void *)p;
		if (c[0] | c[1] | c[16] | c[17]) {
			const uint32_t L = lut[c[0]] + 2 * lut[c[1]] + 4 * lut[c[16]] + 8 * lut[c[17]];
			o[0] = pair[L & 0xFF] | (pair[(L >> 8) & 0xFF] << 16);
			o[1] = pair[(L >> 16) & 0xFF] | (pair[L >> 24] << 16);
		} else
			o[0] = o[1] = back;
	}
#endif
}

static void PCE_GFX_FAST __attribute__((noinline))
draw_tile_over(uint8_t *p, const uint8_t *c, const uint8_t *pal, int h)
{
	const uint32_t *const lut = plane_lut;
	for (; h > 0; h--, c += 2, p += PCE_BAND_STRIDE) {
		uint32_t L = lut[c[0]] + 2 * lut[c[1]] + 4 * lut[c[16]] + 8 * lut[c[17]];
		for (uint8_t *o = p; L; L >>= 4, o++)
			if (L & 15)
				*o = pal[L & 15];
	}
}

static void PCE_GFX_FAST
draw_sprite(uint8_t *P, const uint16_t *C, int height, uint32_t attr)
{
	const uint8_t *PAL = &rjob.pal[256 + ((attr & 0xF) << 4)];
	const uint32_t *const lut = plane_lut;
	int inc = 1;

	if (attr & V_FLIP) {
		inc = -1;
		C = C + height - 1;
	}

	for (int i = 0; i < height; i++, C += inc, P += PCE_BAND_STRIDE) {
		const uint32_t M0 = C[0], M1 = C[16], M2 = C[32], M3 = C[48];
		const uint32_t J = M0 | M1 | M2 | M3;
		uint32_t L;

		if (!J)
			continue;

#define EIGHT(b) lut[(M0 >> (b)) & 0xFF] + 2 * lut[(M1 >> (b)) & 0xFF] + 4 * lut[(M2 >> (b)) & 0xFF] + 8 * lut[(M3 >> (b)) & 0xFF]
#define DOTS8(b, x0, dir) \
		if (((J >> (b)) & 0xFF) == 0xFF) { \
			L = EIGHT(b); \
			const uint8_t c0 = PAL[L & 15], c1 = PAL[(L >> 4) & 15], c2 = PAL[(L >> 8) & 15], c3 = PAL[(L >> 12) & 15]; \
			P[(x0)] = c0; P[(x0) + (dir)] = c1; P[(x0) + (dir) * 2] = c2; P[(x0) + (dir) * 3] = c3; \
			const uint8_t c4 = PAL[(L >> 16) & 15], c5 = PAL[(L >> 20) & 15], c6 = PAL[(L >> 24) & 15], c7 = PAL[L >> 28]; \
			P[(x0) + (dir) * 4] = c4; P[(x0) + (dir) * 5] = c5; P[(x0) + (dir) * 6] = c6; P[(x0) + (dir) * 7] = c7; \
		} else if ((J >> (b)) & 0xFF) { \
			L = EIGHT(b); \
			if (L & 0x0000000F) P[(x0)]             = PAL[L & 15]; \
			if (L & 0x000000F0) P[(x0) + (dir)]     = PAL[(L >> 4) & 15]; \
			if (L & 0x00000F00) P[(x0) + (dir) * 2] = PAL[(L >> 8) & 15]; \
			if (L & 0x0000F000) P[(x0) + (dir) * 3] = PAL[(L >> 12) & 15]; \
			if (L & 0x000F0000) P[(x0) + (dir) * 4] = PAL[(L >> 16) & 15]; \
			if (L & 0x00F00000) P[(x0) + (dir) * 5] = PAL[(L >> 20) & 15]; \
			if (L & 0x0F000000) P[(x0) + (dir) * 6] = PAL[(L >> 24) & 15]; \
			if (L & 0xF0000000) P[(x0) + (dir) * 7] = PAL[L >> 28]; \
		}

		if (attr & H_FLIP) {
			DOTS8(8, 15, -1)
			DOTS8(0, 7, -1)
		} else {
			DOTS8(8, 0, 1)
			DOTS8(0, 8, 1)
		}
	}
}


static void
build_sprite_list(void)
{
	int n0 = 0, n1 = 0;

	for (int n = 63; n >= 0; n--) {
		const sprite_t *spr = &PCE.SPRAM[n];
		uint32_t attr = spr->attr;
		int y = (spr->y & 0x3FF) - 64;
		int x = (spr->x & 0x3FF) - 32;
		int cgx = (attr >> 8) & 1;
		int cgy = (attr >> 12) & 3;
		int no = (spr->no & 0x7FF);

		cgy |= cgy >> 1;

		no = (no >> 1) & ~(cgy * 2 + cgx);
		no &= 0x1FF; // PCE has max of 512 sprites

		if (y >= 256 || y + (cgy + 1) * 16 < 0 || x + (cgx + 1) * 16 < 0) {
			continue;
		}

		spr_ent_t *e = ((attr >> 7) & 1) ? &spr_list[63 - n1++] : &spr_list[n0++];
		e->y = y;
		e->x = x;
		e->no = no;
		e->attr = attr;
	}
	spr_count[0] = n0;
	spr_count[1] = n1;
	spr_dirty = 0;
}


static void PCE_GFX_FAST // Do not inline
draw_sprites(uint8_t *scr, int Y1, int Y2, int priority, int screen_width)
{
	// NOTE: At this time we do not respect bg sprites priority over top sprites.
	// Example: Assume that sprite #2 is priority=0 and sprite #5 is priority=1. If they
	// overlap then sprite #5 shouldn't be drawn because #2 > #5. But currently it will.

	// We iterate sprites in reverse order because earlier sprites have
	// higher priority and therefore must overwrite later sprites.

	const uint16_t *const vram = PCE.VRAM;
	const spr_ent_t *e = priority ? &spr_list[63] : &spr_list[0];
	const int step = priority ? -1 : 1;

	for (int count = spr_count[priority]; count > 0; count--, e += step) {
		uint32_t attr = e->attr;
		int y = e->y;
		int x = e->x;
		int cgx = (attr >> 8) & 1;
		int cgy = (attr >> 12) & 3;

		cgy |= cgy >> 1;
		cgy *= 16;

		// Sprite is completely outside our window, skip it
		if (y >= Y2 || y + cgy + 16 <= Y1 || x >= screen_width || x + (cgx + 1) * 16 <= 0) {
			continue;
		}

		uint8_t *P = scr + (y * PCE_BAND_STRIDE) + x;
		const uint16_t *C = vram + (e->no * 64);

		for (int yy = 0; yy <= cgy; yy += 16, P += 16 * PCE_BAND_STRIDE) {
			int top = y + yy;
			int t = Y1 - top;
			if (t < 0) {
				t = 0;
			}
			int height = MIN(16, Y2 - top) - t;

			if (height > 0) {
				const uint16_t *cell;
				if (attr & V_FLIP) {
					cell = C + (cgy - yy) * 8 + (16 - t - height);
				} else {
					cell = C + yy * 8 + t;
				}
				uint8_t *row = P + t * PCE_BAND_STRIDE;
				for (int j = 0; j <= cgx; j++) {
					draw_sprite(row + (attr & H_FLIP ? cgx - j : j) * 16, cell + j * 64, height, attr);
				}
			}
		}
	}
}

uint8_t gfx_back;

static void PCE_GFX_FAST
draw_band(const render_job_t *j, int Y1, int Y2)
{
	const int width = MIN(j->screen_width, XBUF_WIDTH - 16);
	const bool tiles = (j->control & 0x80) != 0, sprites = (j->control & 0x40) != 0;
	const uint32_t back = (gfx_back = j->pal[0]) * 0x01010101u;
	uint8_t *const buf = band_buf + BAND_LEFT - Y1 * PCE_BAND_STRIDE;
	uint8_t *const scr = buf + (tiles ? j->scroll_x & 7 : 0);

	if (!tiles) {
		for (int y = Y1; y < Y2; y++)
			memset(buf + y * PCE_BAND_STRIDE, back, width);
		if (sprites)
			draw_sprites(scr, Y1, Y2, 0, width);
	} else {
		static const uint8_t bg_w[4] = { 32, 64, 128, 128 };
		const uint16_t *const vram = PCE.VRAM;
		const unsigned map_w = bg_w[(j->mwr >> 4) & 3];		// Bits 5-4 select the width
		const unsigned map_h = (j->mwr & 0x40) ? 64 : 32;	// Bit 6 selects the height
		const int num_tiles = width / 8 + 1;
		uint8_t behind[(XBUF_WIDTH - 16) / 8 + 1 + 8];
		bool any = false;

		for (int n = 0; n < 16; n++) {
			const uint32_t *const p = (const uint32_t *)(const void *)(j->pal + n * 16);
			uint32_t *const o = bg_pair_of[n];
			if (p[0] != o[0] || p[1] != o[1] || p[2] != o[2] || p[3] != o[3]) {
				o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; o[3] = p[3];
				bg_pair_make(n, j->pal + n * 16);
			}
		}

		if (sprites && spr_count[0]) {
			const spr_ent_t *e = &spr_list[0];
			memset(behind, 0, sizeof(behind));
			for (int count = spr_count[0]; count > 0; count--, e++) {
				const int cells = (e->attr >> 12) & 3;
				const int x = e->x + (int)(scr - buf), last = x + ((e->attr & 0x100) ? 31 : 15);
				if (e->y < Y2 && e->y + ((cells | (cells >> 1)) + 1) * 16 > Y1 && e->x < width && last >= 0) {
					any = true;
					for (int c = x < 0 ? 0 : x >> 3; c <= last >> 3; c++)
						behind[c] = 1;
				}
			}
			if (any) {
				for (int c = 0; c < num_tiles; c++) {
					if (behind[c]) {
						uint32_t *o = (uint32_t *)(void *)(buf + Y1 * PCE_BAND_STRIDE + c * 8);
						for (int y = Y1; y < Y2; y++, o += PCE_BAND_STRIDE / 4)
							o[0] = o[1] = back;
					}
				}
				draw_sprites(scr, Y1, Y2, 0, width);
			}
		}

		for (int line = Y1, y = Y1 + j->scroll_y; line < Y2;) {
			const int offset = y & 7, h = MIN(8 - offset, Y2 - line);
			const uint16_t *const map = vram + ((y >> 3) & (map_h - 1)) * map_w;
			uint8_t *p = buf + line * PCE_BAND_STRIDE;
			unsigned x = j->scroll_x / 8;
			for (int n = 0; n < num_tiles; n++, x++, p += 8) {
				const unsigned no = map[x & (map_w - 1)];
				const uint8_t *const c = (const uint8_t *)(vram + (no & 0x7FF) * 16 + offset);
				if (any && behind[n])
					draw_tile_over(p, c, &j->pal[(no >> 8) & 0xF0], h);
				else
					draw_tile(p, c, bg_pair + (no >> 12) * 256, back, h);
			}
			line += h;
			y += h;
		}
	}

	// Draw regular sprites
	if (sprites)
		draw_sprites(scr, Y1, Y2, 1, width);

	pce_band_done(scr, Y1, Y2, j->screen_width, j->fb_height);
}


/*
	Hit Check Sprite#0 and others
*/
static inline bool
sprite_hit_check(void)
{
	const sprite_t *spr = &PCE.SPRAM[0];
	int x0 = spr->x;
	int y0 = spr->y;
	int w0 = (((spr->attr >> 8) & 1) + 1) * 16;
	int h0 = (((spr->attr >> 12) & 3) + 1) * 16;

	spr++;

	for (int i = 1; i < 64; i++, spr++) {
		int x = spr->x;
		int y = spr->y;
		int w = (((spr->attr >> 8) & 1) + 1) * 16;
		int h = (((spr->attr >> 12) & 3) + 1) * 16;
		if ((x < x0 + w0) && (x + w > x0) && (y < y0 + h0) && (y + h > y0))
			return 1;
	}
	return 0;
}


void
gfx_latch_context(int force)
{
	if (!gfx_context.latched || force) { // Context is already saved + we haven't render the line using it
		gfx_context.scroll_x = IO_VDC_REG[BXR].W;
		gfx_context.scroll_y = IO_VDC_REG[BYR].W - PCE.ScrollYDiff;
		gfx_context.control = IO_VDC_REG[CR].W;
		gfx_context.latched = 1;
	}
}


/*
	Render lines into the buffer from min_line to max_line (inclusive)
*/
/* 2026-11-12 (GPLv3 section 5a) PCEngine for TTGO VGA32: pce_render_skip = 1 skips drawing for a
   frame that started late (PCEngine.ino); the VDC state is updated the same way */
int pce_render_skip = 0;

static void PCE_GFX_FAST
render_job_exec(const render_job_t *j)
{
	for (int a = j->min_line; a < j->max_line; a += BAND_LINES)
		draw_band(j, a, MIN(a + BAND_LINES, j->max_line));
}

void
gfx_render_wait(void)
{
#ifdef PCE_RENDER_SIM
	gfx_render_service();
#endif
	while (pce_render_pending) {
	}
}

void PCE_GFX_FAST
gfx_render_service(void)
{
	if (pce_render_pending) {
		render_job_exec(&rjob);
		pce_render_pending = 0;
	}
}

static inline void
render_lines(int min_line, int max_line)
{
	gfx_context.latched = 0;
	if (pce_render_skip)
		return;

	render_job_t *j = &rjob;
	gfx_render_wait();
	if (spr_dirty && (gfx_context.control & 0x40)) {
		build_sprite_list();
	}
	j->min_line = min_line;
	j->max_line = max_line;
	j->scroll_x = gfx_context.scroll_x;
	j->scroll_y = gfx_context.scroll_y;
	j->control = gfx_context.control;
	j->screen_width = IO_VDC_SCREEN_WIDTH;
	j->mwr = IO_VDC_REG[MWR].W;
	j->fb_height = PCE.VDC.screen_height;
	if (pce_render_async) {
		memcpy(j->pal_copy, PCE.Palette, sizeof(j->pal_copy));
		j->pal = j->pal_copy;
		pce_render_pending = 1;
	} else {
		j->pal = PCE.Palette;
		render_job_exec(j);
	}
}


int
gfx_init(void)
{
	for (int b = 0; b < 256; b++) {
		uint32_t v = 0;
		for (int i = 0; i < 8; i++)
			v |= (uint32_t)((b >> (7 - i)) & 1) << (i * 4);
		plane_lut[b] = v;
	}
	if (!bg_pair && !(bg_pair = pce_alloc(16 * 256 * sizeof(uint16_t), 1)))
		return -1;
	memset(bg_pair_of, 0, sizeof(bg_pair_of));
	gfx_reset(true);
	return 0;
}


void
gfx_reset(bool hard)
{
	gfx_render_wait();
	last_line_counter = 0;
	line_counter = 0;
	spr_dirty = 1;
}


void
gfx_term(void)
{
	//
}


/*
	Raises a VDC IRQ and/or process pending VDC IRQs.
	More than one interrupt can happen in a single line on real hardware and the cpu
	would usually receive them one by one. We use an uint32 as a 8 slot buffer.
*/
/* 2026-11-17 (GPLv3 section 5a) PCEngine for TTGO VGA32: gfx_irq and gfx_run (once per line) run from IRAM */
void PCE_GFX_FAST
gfx_irq(int type)
{
	/* If IRQ, push it on the stack */
	if (type >= 0) {
		PCE.VDC.pending_irqs <<= 4;
		PCE.VDC.pending_irqs |= type & 0xF;
	}

	/* Pop the first pending vdc interrupt only if CPU.irq_lines is clear */
	int pos = 28;
	while (!(CPU.irq_lines & INT_IRQ1) && PCE.VDC.pending_irqs) {
		if (PCE.VDC.pending_irqs >> pos) {
			PCE.VDC.status |= 1 << (PCE.VDC.pending_irqs >> pos);
			PCE.VDC.pending_irqs &= ~(0xF << pos);
			CPU.irq_lines |= INT_IRQ1; // Notify the CPU
		}
		pos -= 4;
	}
}


/*
	Process one scanline
*/
void PCE_GFX_FAST
gfx_run(void)
{
	int scanline = PCE.Scanline;

	/* DMA Transfer in "progress" */
	if (PCE.VDC.satb > DMA_TRANSFER_COUNTER) {
		if (--PCE.VDC.satb == DMA_TRANSFER_COUNTER) {
			if (SATBIntON) {
				gfx_irq(VDC_STAT_DS);
			}
		}
	}

	/* Test raster hit */
	if (RasHitON) {
		if (IO_VDC_REG[RCR].W >= 0x40 && (IO_VDC_REG[RCR].W <= 0x146)) {
			uint16_t temp_rcr = (uint16_t)(IO_VDC_REG[RCR].W - 0x40);
			if (scanline == (temp_rcr + IO_VDC_MINLINE) % 263) {
				TRACE_GFX("\n-----------------RASTER HIT (%d)------------------\n", scanline);
				gfx_irq(VDC_STAT_RR);
			}
		}
	}

	/* Visible area */
	if (scanline >= 14 && scanline <= 255) {
		if (scanline == IO_VDC_MINLINE) {
			gfx_latch_context(1);
		}

		if (scanline >= IO_VDC_MINLINE && scanline <= IO_VDC_MAXLINE) {
			if (gfx_context.latched) {
				render_lines(last_line_counter, line_counter);
				last_line_counter = line_counter;
			}
#if PCE_BAND_RENDER
			else {
				int waiting = line_counter - last_line_counter;
				if (waiting >= 8 && (waiting >= 24
						|| ((line_counter + IO_VDC_REG[BYR].W - PCE.ScrollYDiff) & 15) == 0)) {
					gfx_latch_context(0);
					render_lines(last_line_counter, line_counter);
					last_line_counter = line_counter;
				}
			}
#endif
			line_counter++;
		}
	}
	/* V Blank trigger line */
	else if (scanline == 256) {

		// Draw any lines left in the context
		gfx_latch_context(0);
		render_lines(last_line_counter, line_counter);

		// Trigger interrupts
		if (SpHitON && sprite_hit_check()) {
			gfx_irq(VDC_STAT_CR);
		}
		if (VBlankON) {
			gfx_irq(VDC_STAT_VD);
		}

		/* VRAM to SATB DMA */
		if (PCE.VDC.satb == DMA_TRANSFER_PENDING || AutoSATBON) {
				memcpy(PCE.SPRAM, PCE.VRAM + IO_VDC_REG[SATB].W, 512);
			spr_dirty = 1;
			PCE.VDC.satb = DMA_TRANSFER_COUNTER + 4;
		}
	}
	/* V Blank area */
	else {
		gfx_context.latched = 0;
		last_line_counter = 0;
		line_counter = 0;
		PCE.ScrollYDiff = 0;
	}

	/* Always call at least once (to handle pending IRQs) */
	gfx_irq(-1);
}
