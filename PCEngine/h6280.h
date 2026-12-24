#pragma once

#include <stdint.h>

void h6280_reset(void);
void h6280_run(int cycles);
void h6280_irq(int);
void h6280_dump_state(void);
void h6280_disassemble(void);

typedef struct
{
	/* Registers */
	uint16_t PC;
	uint8_t A;
	uint8_t X;
	uint8_t Y;
	uint8_t P;
	uint8_t S;

	/* Interrupts */
	uint8_t irq_mask;
	uint8_t irq_mask_delay;
	uint8_t irq_lines;

	/* Misc */
	uint32_t cycles;
	uint32_t halted;
} h6280_t;

/* 2026-12-22 (GPLv3 section 5a) PCEngine for TTGO VGA32: what the run loop (h6280_run in h6280.c) keeps between two
   opcodes. It lies right before PCE.RAM (pce_init), so that one register reaches it, the zero page and the stack.
   PC, A, X, Y, P and S of h6280_t are only right after h6280_regs_out(). */
typedef struct
{
	const uint8_t *rd[8];
	uint8_t *wr[8];
	uint32_t nz;
	uint32_t changed;
	const uint8_t *code_b;
	const uint8_t *code_s;
	const uint8_t *code_e;
	int32_t limit;
	uint8_t x, y, sp, c;
	uint8_t p;
	uint8_t v;
	uint8_t a;
	uint8_t io_seen;
	const uint8_t *lp_ip;
	uint32_t lp_nz, lp_xysc, lp_a, lp_stamp;
	uint32_t total;
	uint16_t pc;
} h6280_fast_t;

#define H6280_FAST ((h6280_fast_t *)(void *)PCE.RAM - 1)

void h6280_regs_out(void);
void h6280_regs_in(void);

// CPU Flags:
#define FL_N       0x80
#define FL_V       0x40
#define FL_T       0x20
#define FL_B       0x10
#define FL_D       0x08
#define FL_I       0x04
#define FL_Z       0x02
#define FL_C       0x01

// Interrupts
#define INT_IRQ2   0x01
#define INT_IRQ1   0x02
#define INT_TIMER  0x04
#define INT_MASK   0x07

// Vectors
#define VEC_RESET  0xFFFE
#define VEC_NMI    0xFFFC
#define VEC_TIMER  0xFFFA
#define VEC_IRQ1   0xFFF8
#define VEC_IRQ2   0xFFF6
#define VEC_BRK    0xFFF6
