/* h6280_fast.h - the opcodes of the run loop (included in h6280_loop() in h6280.c).
   2026-12-22 (GPLv3 section 5a) PCEngine for TTGO VGA32: new file, Copyright (c) 2026 Kure Ichiro, GPLv3 as pce-go.
   ip = the byte after the opcode. NEXT(n, k): the instruction took n cycles and has k more bytes; NEXT_NZ also sets N and Z
   from a value of 8 bits. T and D are clear here. The order of the reads and writes, the cycles that the I/O sees and the
   flags are those of h6280_instr.h. */

#define PC_OF(p) ((unsigned)((p) - s->code_b) & 0xFFFF)

#define MODES_A(M, imm, zp, zpx, ind, indx, indy, abs, abx, aby) \
	OP(imm)  M(IMM, 2, 1) \
	OP(zp)   M(ZP(IMM), 4, 1) \
	OP(zpx)  M(ZP(ZPX), 4, 1) \
	OP(ind)  M(RD8(IND(IMM)), 7, 1) \
	OP(indx) M(RD8(IND(ZPX)), 7, 1) \
	OP(indy) M(RD8((IND(IMM) + Y) & 0xFFFF), 7, 1) \
	OP(abs)  M(RD8(ABS), 5, 2) \
	OP(abx)  M(RD8(ABSX), 5, 2) \
	OP(aby)  M(RD8(ABSY), 5, 2)

#define DO_LDA(value, n, k) { A = (value); NEXT_NZ(n, k, A); }
#define DO_ORA(value, n, k) { A |= (value); NEXT_NZ(n, k, A); }
#define DO_AND(value, n, k) { A &= (value); NEXT_NZ(n, k, A); }
#define DO_EOR(value, n, k) { A ^= (value); NEXT_NZ(n, k, A); }
#define DO_ADC(value, n, k) { const unsigned v_ = (value), t_ = A + v_ + C; s->v = (uint8_t)((A ^ t_) & (v_ ^ t_)); C = t_ >> 8; A = t_ & 0xFF; NEXT_NZ(n, k, A); }
#define DO_SBC(value, n, k) DO_ADC(255 - (value), n, k)
#define COMPARE(r, value, n, k) { const unsigned v_ = (value), t_ = (r) + 256 - v_, u_ = t_ & 0xFF; C = t_ >> 8; NEXT_NZ(n, k, u_); }
#define DO_CMP(value, n, k) COMPARE(A, value, n, k)
MODES_A(DO_ORA, 0x09, 0x05, 0x15, 0x12, 0x01, 0x11, 0x0D, 0x1D, 0x19)
MODES_A(DO_AND, 0x29, 0x25, 0x35, 0x32, 0x21, 0x31, 0x2D, 0x3D, 0x39)
MODES_A(DO_EOR, 0x49, 0x45, 0x55, 0x52, 0x41, 0x51, 0x4D, 0x5D, 0x59)
MODES_A(DO_ADC, 0x69, 0x65, 0x75, 0x72, 0x61, 0x71, 0x6D, 0x7D, 0x79)
MODES_A(DO_LDA, 0xA9, 0xA5, 0xB5, 0xB2, 0xA1, 0xB1, 0xAD, 0xBD, 0xB9)
MODES_A(DO_CMP, 0xC9, 0xC5, 0xD5, 0xD2, 0xC1, 0xD1, 0xCD, 0xDD, 0xD9)
MODES_A(DO_SBC, 0xE9, 0xE5, 0xF5, 0xF2, 0xE1, 0xF1, 0xED, 0xFD, 0xF9)

#define LOAD(r, value, n, k) { const unsigned v_ = (value); r = (uint8_t)v_; NEXT_NZ(n, k, v_); }
OP(0xA2) LOAD(X, IMM, 2, 1)
OP(0xA6) LOAD(X, ZP(IMM), 4, 1)
OP(0xB6) LOAD(X, ZP(ZPY), 4, 1)
OP(0xAE) LOAD(X, RD8(ABS), 5, 2)
OP(0xBE) LOAD(X, RD8(ABSY), 5, 2)
OP(0xA0) LOAD(Y, IMM, 2, 1)
OP(0xA4) LOAD(Y, ZP(IMM), 4, 1)
OP(0xB4) LOAD(Y, ZP(ZPX), 4, 1)
OP(0xAC) LOAD(Y, RD8(ABS), 5, 2)
OP(0xBC) LOAD(Y, RD8(ABSX), 5, 2)
OP(0xE0) COMPARE(X, IMM, 2, 1)
OP(0xE4) COMPARE(X, ZP(IMM), 4, 1)
OP(0xEC) COMPARE(X, RD8(ABS), 5, 2)
OP(0xC0) COMPARE(Y, IMM, 2, 1)
OP(0xC4) COMPARE(Y, ZP(IMM), 4, 1)
OP(0xCC) COMPARE(Y, RD8(ABS), 5, 2)

#define STORE_ZP(z, value) { const unsigned z_ = (z); ZP(z_) = (uint8_t)(value); WROTE(); NEXT(4, 1); }
#define STORE(m, value, n, k) { WR8(m, value, cyc); NEXT(n, k); }
OP(0x85) STORE_ZP(IMM, A)
OP(0x95) STORE_ZP(ZPX, A)
OP(0x92) STORE(IND(IMM), A, 7, 1)
OP(0x81) STORE(IND(ZPX), A, 7, 1)
OP(0x91) STORE((IND(IMM) + Y) & 0xFFFF, A, 7, 1)
OP(0x8D) STORE(ABS, A, 5, 2)
OP(0x9D) STORE(ABSX, A, 5, 2)
OP(0x99) STORE(ABSY, A, 5, 2)
OP(0x86) STORE_ZP(IMM, X)
OP(0x96) STORE_ZP(ZPY, X)
OP(0x8E) STORE(ABS, X, 5, 2)
OP(0x84) STORE_ZP(IMM, Y)
OP(0x94) STORE_ZP(ZPX, Y)
OP(0x8C) STORE(ABS, Y, 5, 2)
OP(0x64) STORE_ZP(IMM, 0)
OP(0x74) STORE_ZP(ZPX, 0)
OP(0x9C) STORE(ABS, 0, 5, 2)
OP(0x9E) STORE(ABSX, 0, 5, 2)

#define MODES_M(M, late, zp, zpx, abs, abx) \
	OP(zp)  { const unsigned z_ = IMM; unsigned v_ = ZP(z_); M(v_); ZP(z_) = (uint8_t)v_; WROTE(); NEXT_NZ(6, 1, v_); } \
	OP(zpx) { const unsigned z_ = ZPX; unsigned v_ = ZP(z_); M(v_); ZP(z_) = (uint8_t)v_; WROTE(); NEXT_NZ(6, 1, v_); } \
	OP(abs) { const unsigned m_ = ABS; unsigned v_ = RD8(m_); M(v_); s->nz = v_; WR8(m_, v_, cyc - (late)); NEXT(7, 2); } \
	OP(abx) { const unsigned m_ = ABSX; unsigned v_ = RD8(m_); M(v_); s->nz = v_; WR8(m_, v_, cyc - (late)); NEXT(7, 2); }
#define INC_(v) v = (v + 1) & 0xFF
#define DEC_(v) v = (v - 1) & 0xFF
#define ASL_(v) { C = v >> 7; v = (v << 1) & 0xFF; }
#define LSR_(v) { C = v & 1; v >>= 1; }
#define ROL_(v) { v = (v << 1) | C; C = v >> 8; v &= 0xFF; }
#define ROR_(v) { const unsigned c_ = v & 1; v = (v | (C << 8)) >> 1; C = c_; }
MODES_M(INC_, 0, 0xE6, 0xF6, 0xEE, 0xFE)
MODES_M(DEC_, 0, 0xC6, 0xD6, 0xCE, 0xDE)
MODES_M(ASL_, 0, 0x06, 0x16, 0x0E, 0x1E)
MODES_M(LSR_, 0, 0x46, 0x56, 0x4E, 0x5E)
MODES_M(ROL_, 7, 0x26, 0x36, 0x2E, 0x3E)
MODES_M(ROR_, 7, 0x66, 0x76, 0x6E, 0x7E)
OP(0x1A) { INC_(A); NEXT_NZ(2, 0, A); }
OP(0x3A) { DEC_(A); NEXT_NZ(2, 0, A); }
OP(0x0A) { ASL_(A); NEXT_NZ(2, 0, A); }
OP(0x4A) { LSR_(A); NEXT_NZ(2, 0, A); }
OP(0x2A) { ROL_(A); NEXT_NZ(2, 0, A); }
OP(0x6A) { ROR_(A); NEXT_NZ(2, 0, A); }
OP(0xE8) LOAD(X, (X + 1) & 0xFF, 2, 0)
OP(0xC8) LOAD(Y, (Y + 1) & 0xFF, 2, 0)
OP(0xCA) LOAD(X, (X - 1) & 0xFF, 2, 0)
OP(0x88) LOAD(Y, (Y - 1) & 0xFF, 2, 0)

#define TEST_BITS(m, value, n, k) { const unsigned m_ = (m), v_ = (value); s->v = (uint8_t)(v_ << 1); { const unsigned z_ = (m_ & v_) | ((v_ & 0x80) << 1); NEXT_NZ(n, k, z_); } }
OP(0x89) TEST_BITS(A, IMM, 2, 1)
OP(0x24) TEST_BITS(A, ZP(IMM), 4, 1)
OP(0x34) TEST_BITS(A, ZP(ZPX), 4, 1)
OP(0x2C) TEST_BITS(A, RD8(ABS), 5, 2)
OP(0x3C) TEST_BITS(A, RD8(ABSX), 5, 2)
OP(0x83) TEST_BITS(IMM, ZP(ip[1]), 7, 2)
OP(0xA3) TEST_BITS(IMM, ZP((ip[1] + X) & 0xFF), 7, 2)
OP(0x93) TEST_BITS(IMM, RD8(U16(ip + 1)), 8, 3)
OP(0xB3) TEST_BITS(IMM, RD8((U16(ip + 1) + X) & 0xFFFF), 8, 3)
#define BITS_NVZ(old, now) { s->v = (uint8_t)((now) << 1); s->nz = (((old) & A) ? 1 : 0) | (((now) & 0x80) << 1); }
OP(0x04) { const unsigned z_ = IMM, v_ = ZP(z_), w_ = v_ | A;  BITS_NVZ(v_, w_); ZP(z_) = (uint8_t)w_; WROTE(); NEXT(6, 1); }
OP(0x14) { const unsigned z_ = IMM, v_ = ZP(z_), w_ = v_ & ~A; BITS_NVZ(v_, w_); ZP(z_) = (uint8_t)w_; WROTE(); NEXT(6, 1); }
OP(0x0C) { const unsigned m_ = ABS, v_ = RD8(m_), w_ = v_ | A;  BITS_NVZ(v_, w_); WR8(m_, w_, cyc); NEXT(7, 2); }
OP(0x1C) { const unsigned m_ = ABS, v_ = RD8(m_), w_ = v_ & ~A; BITS_NVZ(v_, w_); WR8(m_, w_, cyc); NEXT(7, 2); }
#define RMB(b) { uint8_t *const z_ = &ZP(IMM); *z_ = (uint8_t)(*z_ & ~(1 << (b))); WROTE(); NEXT(7, 1); }
#define SMB(b) { uint8_t *const z_ = &ZP(IMM); *z_ = (uint8_t)(*z_ | (1 << (b))); WROTE(); NEXT(7, 1); }
OP(0x07) RMB(0)
OP(0x17) RMB(1)
OP(0x27) RMB(2)
OP(0x37) RMB(3)
OP(0x47) RMB(4)
OP(0x57) RMB(5)
OP(0x67) RMB(6)
OP(0x77) RMB(7)
OP(0x87) SMB(0)
OP(0x97) SMB(1)
OP(0xA7) SMB(2)
OP(0xB7) SMB(3)
OP(0xC7) SMB(4)
OP(0xD7) SMB(5)
OP(0xE7) SMB(6)
OP(0xF7) SMB(7)

#define TAKE(n, k) { const int d_ = (int8_t)ip[(k) - 1]; ip += d_ + (k); if (d_ < 0) { cyc -= (n); goto loop_back; } NEXT(n, 0); }
#define BRANCH(cond) { if (cond) TAKE(4, 1); NEXT(2, 1); }
OP(0x10) BRANCH(!(s->nz & 0x180))
OP(0x30) BRANCH(s->nz & 0x180)
OP(0x50) BRANCH(!(s->v & 0x80))
OP(0x70) BRANCH(s->v & 0x80)
OP(0x90) BRANCH(!C)
OP(0xB0) BRANCH(C)
OP(0xD0) BRANCH((uint8_t)s->nz)
OP(0xF0) BRANCH(!(uint8_t)s->nz)
OP(0x80) TAKE(4, 1)
#define BBR(b) { if (!(ZP(IMM) & (1 << (b)))) goto branch_bit; NEXT(6, 2); }
#define BBS(b) { if (ZP(IMM) & (1 << (b))) goto branch_bit; NEXT(6, 2); }
OP(0x0F) BBR(0)
OP(0x1F) BBR(1)
OP(0x2F) BBR(2)
OP(0x3F) BBR(3)
OP(0x4F) BBR(4)
OP(0x5F) BBR(5)
OP(0x6F) BBR(6)
OP(0x7F) BBR(7)
OP(0x8F) BBS(0)
OP(0x9F) BBS(1)
OP(0xAF) BBS(2)
OP(0xBF) BBS(3)
OP(0xCF) BBS(4)
OP(0xDF) BBS(5)
OP(0xEF) BBS(6)
OP(0xFF) BBS(7)
branch_bit: TAKE(8, 2)

OP(0x4C) { const uint8_t *const o_ = ip; ip = s->code_b + ABS; cyc -= 4; if (ip < o_) goto loop_back; DISPATCH(); }
OP(0x6C) { const unsigned m_ = ABS; ip = s->code_b + U16(PageR[m_ >> 13] + m_); cyc -= 7; goto jumped; }
OP(0x7C) { const unsigned m_ = ABSX; ip = s->code_b + U16(PageR[m_ >> 13] + m_); cyc -= 7; goto jumped; }
OP(0x20) { const unsigned r_ = PC_OF(ip + 1); PUSH(r_ >> 8); PUSH(r_); ip = s->code_b + ABS; cyc -= 7; goto jumped; }
OP(0x44) { const unsigned r_ = PC_OF(ip); PUSH(r_ >> 8); PUSH(r_); ip += (int8_t)IMM + 1; cyc -= 8; goto jumped; }
OP(0x60) { unsigned l_, h_; PULL(l_); PULL(h_); ip = s->code_b + (((l_ | (h_ << 8)) + 1) & 0xFFFF); cyc -= 7; goto jumped; }
OP(0x40) { unsigned p_, l_, h_; PULL(p_); PULL(l_); PULL(h_); fast_set_p(s, p_ & ~FL_B); ip = s->code_b + (l_ | (h_ << 8)); cyc -= 7; goto flags; }
OP(0x48) { PUSH(A); NEXT(3, 0); }
OP(0xDA) { PUSH(X); NEXT(3, 0); }
OP(0x5A) { PUSH(Y); NEXT(3, 0); }
OP(0x08) { PUSH(fast_get_p(s)); NEXT(3, 0); }
OP(0x68) { PULL(A); NEXT_NZ(4, 0, A); }
OP(0xFA) { unsigned v_; PULL(v_); X = (uint8_t)v_; NEXT_NZ(4, 0, v_); }
OP(0x7A) { unsigned v_; PULL(v_); Y = (uint8_t)v_; NEXT_NZ(4, 0, v_); }
OP(0x28) { unsigned p_; PULL(p_); fast_set_p(s, p_); cyc -= 4; goto flags; }

OP(0xAA) { X = (uint8_t)A; NEXT_NZ(2, 0, A); }
OP(0xA8) { Y = (uint8_t)A; NEXT_NZ(2, 0, A); }
OP(0x8A) { A = X; NEXT_NZ(2, 0, A); }
OP(0x98) { A = Y; NEXT_NZ(2, 0, A); }
OP(0xBA) LOAD(X, s->sp, 2, 0)
OP(0x9A) { s->sp = X; NEXT(2, 0); }
OP(0x02) { const unsigned t_ = X, u_ = Y; X = (uint8_t)u_; Y = (uint8_t)t_; NEXT(3, 0); }
OP(0x22) { const unsigned t_ = X; X = (uint8_t)A; A = t_; NEXT(3, 0); }
OP(0x42) { const unsigned t_ = Y; Y = (uint8_t)A; A = t_; NEXT(3, 0); }
OP(0x62) { A = 0; NEXT(2, 0); }
OP(0x82) { X = 0; NEXT(2, 0); }
OP(0xC2) { Y = 0; NEXT(2, 0); }
OP(0x18) { C = 0; NEXT(2, 0); }
OP(0x38) { C = 1; NEXT(2, 0); }
OP(0xB8) { s->v = 0; NEXT(2, 0); }
OP(0x58) { s->p &= (uint8_t)~FL_I; NEXT(2, 0); }
OP(0x78) { s->p |= FL_I; NEXT(2, 0); }
OP(0xF8) { s->p |= FL_D; cyc -= 2; goto flags; }

OP(0x03) { io_write(s, 0, IMM, cyc); NEXT(4, 1); }
OP(0x13) { io_write(s, 2, IMM, cyc); NEXT(4, 1); }
OP(0x23) { io_write(s, 3, IMM, cyc); NEXT(4, 1); }
OP(0x43) { A = op_tma(IMM); NEXT(4, 1); }
OP(0x53) { WROTE(); op_tam(s, IMM, A); ip++; cyc -= 5; goto look_up; }
OP(0x73) { mode = XFER_TII; goto xfer; }
OP(0xC3) { mode = XFER_TDD; goto xfer; }
OP(0xD3) { mode = XFER_TIN; goto xfer; }
OP(0xE3) { mode = XFER_TIA; goto xfer; }
OP(0xF3) { mode = XFER_TAI; goto xfer; }

OP(0xEA) OP(0xD8)
OP(0x0B) OP(0x1B) OP(0x2B) OP(0x33) OP(0x3B) OP(0x4B) OP(0x5B) OP(0x5C) OP(0x63) OP(0x6B) OP(0x7B) OP(0x8B) OP(0x9B) OP(0xAB)
OP(0xBB) OP(0xCB) OP(0xDB) OP(0xDC) OP(0xE2) OP(0xEB) OP(0xFB) OP(0xFC) { NEXT(2, 0); }
OP(0x00) OP(0x54) OP(0xD4) OP(0xF4) { ip--; goto step; }
