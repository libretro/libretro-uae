/*
 *  codegen_arm64.c - raw AArch64 instruction emitters for the JIT
 *
 *  Low-level layer of the AArch64 back end. It provides the same "raw_*"
 *  entry points the x86 back end provides, with the same meaning, so the
 *  generic JIT code in compemu_support.cpp can use either.
 *
 *  Register usage:
 *    x0-x15   allocatable native registers (all caller-saved)
 *    x16,x17  scratch registers owned by this layer (REG_WORK1/REG_WORK2)
 *    x30      return address: saved by the entry stub (pushall) and
 *             restored by every exit stub (popall_*)
 *
 *  Absolute addresses are always built as 64-bit constants, so (unlike on
 *  x86-64) no table or buffer has to live below 2GB.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 */

#include "flags_arm.h"

#define REG_RESULT 0
#define REG_PAR1 0
#define REG_PAR2 1
#define REG_PC_PRE 0
#define REG_PC_TMP 1
#define REG_WORK1 16
#define REG_WORK2 17
#define FLAG_NREG1 -1
#define FLAG_NREG2 -1
#define FLAG_NREG3 -1
#define SHIFTCOUNT_NREG -1
#define MUL_NREG1 -1
#define MUL_NREG2 -1

#define STACK_ALIGN		16
#define STACK_OFFSET	0
#define STACK_SHADOW_SPACE 0

#define JIT_A64_SP 31
#define JIT_A64_ZR 31

uae_s8 always_used[] = { -1 };
uae_s8 can_byte[] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,-1};
uae_s8 can_word[] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,-1};
/* all allocatable registers are caller-saved */
uae_u8 call_saved[N_REGS] = {0};
/* nothing of x0-x15 has to be preserved; x30 is handled explicitly */
static const uae_u8 need_to_preserve[N_REGS] = {0};

/* flag clobber rules: the logical operations below all set N and Z (and
 * clear C and V), like their x86 counterparts */
#define CLOBBER_ADD  clobber_flags()
#define CLOBBER_MOV
#define CLOBBER_LEA
#define CLOBBER_BSF clobber_flags()
#define CLOBBER_SBB clobber_flags()
#define CLOBBER_BT clobber_flags()
#define CLOBBER_SE32
#define CLOBBER_SE16
#define CLOBBER_SE8
#define CLOBBER_CMOV
#define CLOBBER_SUB clobber_flags()
#define CLOBBER_ROL clobber_flags()
#define CLOBBER_ADC clobber_flags()
#define CLOBBER_SHLL clobber_flags()
#define CLOBBER_SHRL clobber_flags()
#define CLOBBER_SHRA clobber_flags()
#define CLOBBER_CMP clobber_flags()
#define CLOBBER_SETCC
#define CLOBBER_ZE16
#define CLOBBER_ZE8
#define CLOBBER_SW32
#define CLOBBER_SW16
#define CLOBBER_AND  clobber_flags()
#define CLOBBER_OR   clobber_flags()
#define CLOBBER_XOR  clobber_flags()
#define CLOBBER_TEST clobber_flags()

/* x86 flag layout helpers are not used here */
#define FLAG_GLUE(x) x

#define compemu_raw_add_l_mi(a,b)		raw_add_l_mi(a,b)
#define compemu_raw_and_l_ri(a,b)		raw_and_l_ri(a,b)
#define compemu_raw_bswap_32(a)			raw_bswap_32(a)
#define compemu_raw_call(a)				raw_call(a)
#define compemu_raw_cmov_l_rm_indexed(a,b,c,d,e)	raw_cmov_l_rm_indexed(a,b,c,d,e)
#define compemu_raw_cmp_l_mi(a,b)		raw_cmp_l_mi(a,b)
#define compemu_raw_cmp_w_mi(a,b)		raw_cmp_w_mi(a,b)
#define compemu_raw_cmp_l_mi8(a,b)		raw_cmp_l_mi(a,b)
#define compemu_raw_jcc_l_oponly(a)		raw_jcc_l_oponly(a)
#define compemu_raw_jl(a)				raw_jl(a)
#define compemu_raw_jmp(a)				raw_jmp(a)
#define compemu_raw_jmp_m_indexed(a,b,c)	raw_jmp_m_indexed(a,b,c)
#define compemu_raw_jmp_r(a)			raw_jmp_r(a)
#define compemu_raw_jnz(a)				raw_jnz(a)
#define compemu_raw_mov_b_mr(a,b)		raw_mov_b_mr(a,b)
#define compemu_raw_mov_l_mi(a,b)		raw_mov_l_mi(a,b)
#define compemu_raw_mov_l_mr(a,b)		raw_mov_l_mr(a,b)
#define compemu_raw_mov_l_ri(a,b)		raw_mov_l_ri(a,b)
#define compemu_raw_mov_l_rm(a,b)		raw_mov_l_rm(a,b)
#define compemu_raw_mov_l_rr(a,b)		raw_mov_l_rr(a,b)
#define compemu_raw_mov_w_mr(a,b)		raw_mov_w_mr(a,b)
#define compemu_raw_sub_l_mi(a,b)		raw_sub_l_mi(a,b)
#define compemu_raw_test_l_rr(a,b) 		raw_test_l_rr(a,b)
#define compemu_raw_zero_extend_16_rr(a,b)	raw_zero_extend_16_rr(a,b)
#define compemu_raw_lea_l_brr(a,b,c)	raw_lea_l_brr(a,b,c)
#define compemu_raw_lea_l_rr_indexed(a,b,c,d)	raw_lea_l_rr_indexed(a,b,c,d)
#define compemu_raw_bt_l_ri(a,b)		raw_bt_l_ri(a,b)

#define LOWFUNC_A64 static inline void

/*************************************************************************
 * Instruction encoders                                                  *
 *************************************************************************/

static inline void a64_emit(uae_u32 insn)
{
	emit_long(insn);
}

/* mov wd/xd, #imm: movz + movk for the non-zero 16-bit chunks */
static inline void a64_mov32_imm(int d, uae_u32 v)
{
	uae_u32 lo = v & 0xffff, hi = v >> 16;
	a64_emit(0x52800000 | (lo << 5) | d);               /* movz wd, #lo */
	if (hi)
		a64_emit(0x72A00000 | (hi << 5) | d);       /* movk wd, #hi, lsl 16 */
}

static inline void a64_mov64_imm(int d, uae_u64 v)
{
	int first = 1;
	for (int hw = 0; hw < 4; hw++) {
		uae_u32 chunk = (v >> (16 * hw)) & 0xffff;
		if (chunk || (hw == 3 && first)) {
			if (first)
				a64_emit(0xD2800000 | (hw << 21) | (chunk << 5) | d); /* movz */
			else
				a64_emit(0xF2800000 | (hw << 21) | (chunk << 5) | d); /* movk */
			first = 0;
		}
	}
	if (first)
		a64_emit(0xD2800000 | d);                   /* movz xd, #0 */
}

/* always exactly four instructions (patchable) */
static inline void a64_mov64_imm_fixed(int d, uae_u64 v)
{
	a64_emit(0xD2800000 | (0 << 21) | (((v >>  0) & 0xffff) << 5) | d);
	a64_emit(0xF2800000 | (1 << 21) | (((v >> 16) & 0xffff) << 5) | d);
	a64_emit(0xF2800000 | (2 << 21) | (((v >> 32) & 0xffff) << 5) | d);
	a64_emit(0xF2800000 | (3 << 21) | (((v >> 48) & 0xffff) << 5) | d);
}

/* Address of a global in 'reg': adrp when the page is within +-4GB of the code being
 * generated (the same page offset is then folded into the ldr/str), otherwise the
 * four-instruction constant. Returns the page offset in access-size units. */
static inline uae_u32 a64_addr_base(int reg, uintptr mem, int shift)
{
	intptr pc = (intptr)get_target();
	intptr pg = ((intptr)(mem & ~(uintptr)0xfff) - (intptr)(pc & ~(uintptr)0xfff)) >> 12;
	uae_u32 lo = (uae_u32)(mem & 0xfff);
	if (pg >= -(1 << 20) && pg < (1 << 20) && (lo & ((1u << shift) - 1)) == 0) {
		a64_emit(0x90000000 | (((uae_u32)pg & 3) << 29) | ((((uae_u32)pg >> 2) & 0x7ffff) << 5) | reg);  /* adrp */
		return lo >> shift;
	}
	a64_mov64_imm(reg, mem);
	return 0;
}
static inline void a64_ldst_off(uae_u32 base_op, int rt, int rn, uae_u32 imm12)
{
	a64_emit(base_op | (imm12 << 10) | (rn << 5) | rt);
}

static inline void a64_ldst_imm0(uae_u32 base_op, int rt, int rn)
{
	a64_emit(base_op | (rn << 5) | rt);
}
#define A64_LDR_W 0xB9400000
#define A64_STR_W 0xB9000000
#define A64_LDR_X 0xF9400000
#define A64_STR_X 0xF9000000
#define A64_LDRH  0x79400000
#define A64_STRH  0x79000000
#define A64_LDRB  0x39400000
#define A64_STRB  0x39000000

static inline void a64_br(int r)    { a64_emit(0xD61F0000 | (r << 5)); }
static inline void a64_blr(int r)   { a64_emit(0xD63F0000 | (r << 5)); }
static inline void a64_ret(void)    { a64_emit(0xD65F03C0); }
static inline void a64_nop(void)    { a64_emit(0xD503201F); }

/* branch (unconditional, imm26) from the current position to 'target' */
static inline bool a64_in_branch_range(uintptr from, uintptr to)
{
	intptr d = (intptr)to - (intptr)from;
	return d >= -(intptr)0x8000000 && d < (intptr)0x8000000;
}

static inline uae_u32 a64_b_insn(uintptr from, uintptr to)
{
	intptr d = ((intptr)to - (intptr)from) >> 2;
	return 0x14000000 | ((uae_u32)d & 0x03ffffff);
}

/*************************************************************************
 * raw_* API (same names/meaning as the x86 back end)                    *
 *************************************************************************/

LOWFUNC_A64 raw_mov_l_ri(int d, uae_u32 s)       { a64_mov32_imm(d, s); }
/* byte/word immediate: only the low 8/16 bits of the register change (like x86 mov al/ax,imm) */
LOWFUNC_A64 raw_mov_w_ri(int d, uae_u16 s)
{
	a64_mov32_imm(REG_WORK1, s);
	a64_emit(0x33000000 | (15 << 10) | (REG_WORK1 << 5) | d);   /* bfxil wd,w16,#0,#16 */
}
LOWFUNC_A64 raw_mov_b_ri(int d, uae_u8 s)
{
	a64_mov32_imm(REG_WORK1, s);
	a64_emit(0x33000000 | (7 << 10) | (REG_WORK1 << 5) | d);    /* bfxil wd,w16,#0,#8 */
}
LOWFUNC_A64 raw_mov_q_ri(int d, uae_u64 s)       { a64_mov64_imm(d, s); }
LOWFUNC_A64 raw_mov_l_rr(int d, int s)           { a64_emit(0x2A0003E0 | (s << 16) | d); }
LOWFUNC_A64 raw_mov_q_r(int d, int s)            { a64_emit(0xAA0003E0 | (s << 16) | d); }

LOWFUNC_A64 raw_mov_l_rm(int d, uintptr mem)
{
	a64_ldst_off(A64_LDR_W, d, REG_WORK1, a64_addr_base(REG_WORK1, mem, 2));
}

LOWFUNC_A64 raw_mov_l_mr(uintptr mem, int s)
{
	a64_ldst_off(A64_STR_W, s, REG_WORK1, a64_addr_base(REG_WORK1, mem, 2));
}

LOWFUNC_A64 raw_mov_w_mr(uintptr mem, int s)
{
	a64_ldst_off(A64_STRH, s, REG_WORK1, a64_addr_base(REG_WORK1, mem, 1));
}

LOWFUNC_A64 raw_mov_b_mr(uintptr mem, int s)
{
	a64_ldst_off(A64_STRB, s, REG_WORK1, a64_addr_base(REG_WORK1, mem, 0));
}

LOWFUNC_A64 raw_mov_w_mi(uintptr mem, uae_u16 imm)
{
	a64_mov32_imm(REG_WORK1, imm);
	a64_emit(0x79000000 | (a64_addr_base(REG_WORK2, mem, 1) << 10) | (REG_WORK2 << 5) | REG_WORK1);     /* strh w16,[x17,#off] */
}
LOWFUNC_A64 raw_mov_b_mi(uintptr mem, uae_u8 imm)
{
	a64_mov32_imm(REG_WORK1, imm);
	a64_emit(0x39000000 | (a64_addr_base(REG_WORK2, mem, 0) << 10) | (REG_WORK2 << 5) | REG_WORK1);     /* strb w16,[x17,#off] */
}
LOWFUNC_A64 raw_mov_l_mi(uintptr mem, uae_u32 imm)
{
	uae_u32 off = a64_addr_base(REG_WORK1, mem, 2);
	a64_mov32_imm(REG_WORK2, imm);
	a64_ldst_off(A64_STR_W, REG_WORK2, REG_WORK1, off);
}

LOWFUNC_A64 raw_mov_q_mi(uintptr mem, uae_u64 imm)
{
	a64_mov64_imm(REG_WORK1, mem);
	a64_mov64_imm(REG_WORK2, imm);
	a64_ldst_imm0(A64_STR_X, REG_WORK2, REG_WORK1);
}

/* [mem] -= imm / += imm (32 bit); flags are those of the operation.
 * Small immediates are encoded directly; for big ones x15 is borrowed
 * (saved on the stack, which does not touch the flags). */
LOWFUNC_A64 raw_sub_l_mi(uintptr mem, uae_u32 imm)
{
	uae_u32 off = a64_addr_base(REG_WORK1, mem, 2);
	a64_ldst_off(A64_LDR_W, REG_WORK2, REG_WORK1, off);
	if (imm < 4096) {
		a64_emit(0x71000000 | (imm << 10) | (REG_WORK2 << 5) | REG_WORK2);   /* subs w17,w17,#imm */
	} else {
		a64_emit(0xF81F0FEF);                                                /* str x15,[sp,#-16]! */
		a64_mov32_imm(15, imm);
		a64_emit(0x6B000000 | (15 << 16) | (REG_WORK2 << 5) | REG_WORK2);    /* subs w17,w17,w15 */
		a64_emit(0xF84107EF);                                                /* ldr x15,[sp],#16 */
	}
	a64_ldst_off(A64_STR_W, REG_WORK2, REG_WORK1, off);
}

/* [mem] -= imm on the cycle counter (pissoff, a signed long): as wide as the counter, so that
 * the flags and the value seen by the C code agree where long is 64 bit. */
LOWFUNC_A64 raw_sub_cycles_mi(uintptr mem, uae_u32 imm)
{
	uae_u32 off;
	if (sizeof(pissoff) != 8) {
		raw_sub_l_mi(mem, imm);
		return;
	}
	off = a64_addr_base(REG_WORK1, mem, 3);
	a64_ldst_off(A64_LDR_X, REG_WORK2, REG_WORK1, off);
	if (imm < 4096) {
		a64_emit(0xF1000000 | (imm << 10) | (REG_WORK2 << 5) | REG_WORK2);   /* subs x17,x17,#imm */
	} else {
		a64_emit(0xF81F0FEF);                                                /* str x15,[sp,#-16]! */
		a64_mov32_imm(15, imm);
		a64_emit(0xEB000000 | (15 << 16) | (REG_WORK2 << 5) | REG_WORK2);    /* subs x17,x17,x15 */
		a64_emit(0xF84107EF);                                                /* ldr x15,[sp],#16 */
	}
	a64_ldst_off(A64_STR_X, REG_WORK2, REG_WORK1, off);
}

LOWFUNC_A64 raw_add_l_mi(uintptr mem, uae_u32 imm)
{
	uae_u32 off = a64_addr_base(REG_WORK1, mem, 2);
	a64_ldst_off(A64_LDR_W, REG_WORK2, REG_WORK1, off);
	if (imm < 4096) {
		a64_emit(0x31000000 | (imm << 10) | (REG_WORK2 << 5) | REG_WORK2);   /* adds w17,w17,#imm */
	} else {
		a64_emit(0xF81F0FEF);
		a64_mov32_imm(15, imm);
		a64_emit(0x2B000000 | (15 << 16) | (REG_WORK2 << 5) | REG_WORK2);    /* adds w17,w17,w15 */
		a64_emit(0xF84107EF);
	}
	a64_ldst_off(A64_STR_W, REG_WORK2, REG_WORK1, off);
}

LOWFUNC_A64 raw_cmp_l_mi(uintptr mem, uae_u32 imm)
{
	a64_ldst_off(A64_LDR_W, REG_WORK2, REG_WORK1, a64_addr_base(REG_WORK1, mem, 2));
	a64_mov32_imm(REG_WORK1, imm);
	a64_emit(0x6B00001F | (REG_WORK1 << 16) | (REG_WORK2 << 5));    /* cmp w17, w16 */
}

LOWFUNC_A64 raw_cmp_w_mi(uintptr mem, uae_u16 imm)
{
	a64_ldst_off(A64_LDRH, REG_WORK2, REG_WORK1, a64_addr_base(REG_WORK1, mem, 1));
	a64_mov32_imm(REG_WORK1, imm);
	a64_emit(0x6B00001F | (REG_WORK1 << 16) | (REG_WORK2 << 5));
}

LOWFUNC_A64 raw_test_l_rr(int a, int b)          { a64_emit(0x6A00001F | (b << 16) | (a << 5)); }
/* byte/word test: AND, move the interesting bits to the top, then TST so N and Z come out right */
LOWFUNC_A64 raw_test_w_rr(int a, int b)
{
	a64_emit(0x0A000000 | (b << 16) | (a << 5) | REG_WORK1);              /* and w16,wa,wb */
	a64_emit(0x53000000 | (16 << 16) | (15 << 10) | (REG_WORK1 << 5) | REG_WORK1);  /* lsl w16,w16,#16 */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));           /* tst w16,w16 */
}
LOWFUNC_A64 raw_test_b_rr(int a, int b)
{
	a64_emit(0x0A000000 | (b << 16) | (a << 5) | REG_WORK1);
	a64_emit(0x53000000 | (8 << 16) | (7 << 10) | (REG_WORK1 << 5) | REG_WORK1);  /* lsl w16,w16,#24 */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));
}

/* d += i; flags as for an addition (C = carry out, same meaning as on x86) */
LOWFUNC_A64 raw_add_l_ri(int d, uae_u32 i)
{
	if (i < 4096) {
		a64_emit(0x31000000 | (i << 10) | (d << 5) | d);          /* adds wd,wd,#i */
	} else {
		a64_mov32_imm(REG_WORK1, i);
		a64_emit(0x2B000000 | (REG_WORK1 << 16) | (d << 5) | d);  /* adds wd,wd,w16 */
	}
}

/* d op= s; N and Z reflect the result, C and V are cleared (as on x86).
 * AArch64 has no flag-setting ORR/EOR, hence the extra TST. */
LOWFUNC_A64 raw_or_l(int d, int s)
{
	a64_emit(0x2A000000 | (s << 16) | (d << 5) | d);    /* orr wd,wd,ws */
	raw_test_l_rr(d, d);
}
LOWFUNC_A64 raw_xor_l(int d, int s)
{
	a64_emit(0x4A000000 | (s << 16) | (d << 5) | d);    /* eor wd,wd,ws */
	raw_test_l_rr(d, d);
}
/* byte/word OR: only the low 8/16 bits of d change; N and Z come from that part */
LOWFUNC_A64 raw_or_w(int d, int s)
{
	a64_emit(0x2A000000 | (s << 16) | (d << 5) | REG_WORK1);                    /* orr w16,wd,ws */
	a64_emit(0x33000000 | (15 << 10) | (REG_WORK1 << 5) | d);                   /* bfxil wd,w16,#0,#16 */
	a64_emit(0x53000000 | (16 << 16) | (15 << 10) | (REG_WORK1 << 5) | REG_WORK1);  /* lsl w16,w16,#16 */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));                 /* tst w16,w16 */
}
LOWFUNC_A64 raw_or_b(int d, int s)
{
	a64_emit(0x2A000000 | (s << 16) | (d << 5) | REG_WORK1);
	a64_emit(0x33000000 | (7 << 10) | (REG_WORK1 << 5) | d);
	a64_emit(0x53000000 | (8 << 16) | (7 << 10) | (REG_WORK1 << 5) | REG_WORK1);
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));
}
static inline int a64_cc_x86(int cc);

/* add with flags (C = carry out, same meaning as on x86) */
LOWFUNC_A64 raw_add_l(int d, int s)
{
	a64_emit(0x2B000000 | (s << 16) | (d << 5) | d);    /* adds wd,wd,ws */
}
/* *(uint8 *)mem = condition ? 1 : 0   (cc is an ARM condition code) */
LOWFUNC_A64 raw_setcc_m(uintptr mem, int cc)
{
	a64_emit(0x1A9F07E0 | ((a64_cc_x86(cc) ^ 1) << 12) | REG_WORK1);          /* cset w16, cc */
	a64_emit(0x39000000 | (a64_addr_base(REG_WORK2, mem, 0) << 10) | (REG_WORK2 << 5) | REG_WORK1);          /* strb w16,[x17,#off] */
}
LOWFUNC_A64 raw_sign_extend_32_rr(int d, int s)  { a64_emit(0x93407C00 | (s << 5) | d); }   /* sxtw */
LOWFUNC_A64 raw_sign_extend_8_rr(int d, int s)   { a64_emit(0x13001C00 | (s << 5) | d); }   /* sxtb */
LOWFUNC_A64 raw_sign_extend_16_rr(int d, int s)  { a64_emit(0x13003C00 | (s << 5) | d); }   /* sxth */

static inline void a64_bfi_x(int d, int n, int lsb, int width);
/* ---- bit test support (BTST) ---- */
/* bt: carry := bit (b mod 32) of r */
LOWFUNC_A64 raw_bt_l_rr(int r, int b)
{
	a64_emit(0x1AC02400 | (b << 16) | (r << 5) | REG_WORK1);                         /* lsr w16,wr,wb */
	a64_emit(0x53000000 | (1 << 16) | (0 << 10) | (REG_WORK1 << 5) | REG_WORK1);      /* lsl w16,w16,#31 */
	a64_emit(0x2B000000 | (REG_WORK1 << 16) | (REG_WORK1 << 5) | JIT_A64_ZR);         /* adds wzr,w16,w16 */
}
static inline void a64_flip_carry(void);
/* d = d - s - carry (carry has the x86 meaning here).
 * With d == s this is the "sbb r,r" idiom (0 or -1 from the carry) and the flags are not needed.
 * Otherwise (SUBX, NEGX) the flags are produced like the x86 sbb does: C = borrow, V, N, Z. */
LOWFUNC_A64 raw_sbb_l(int d, int s)
{
	if (d == s) {
		a64_emit(0x1A9F07E0 | (NATIVE_CC_CC << 12) | REG_WORK1);                      /* cset w16, cs */
		a64_emit(0x4B000000 | (s << 16) | (d << 5) | d);                              /* sub wd,wd,ws */
		a64_emit(0x4B000000 | (REG_WORK1 << 16) | (d << 5) | d);                      /* sub wd,wd,w16 */
		return;
	}
	a64_emit(0xD53B4200 | REG_WORK1);                                                 /* mrs x16,nzcv */
	a64_emit(0x52000000 | (3 << 16) | (REG_WORK1 << 5) | REG_WORK1);                  /* eor w16,w16,#0x20000000: x86 carry -> arm carry (not borrow) */
	a64_emit(0xD51B4200 | REG_WORK1);                                                 /* msr nzcv,x16 */
	a64_emit(0x7A000000 | (s << 16) | (d << 5) | d);                                  /* sbcs wd,wd,ws */
	a64_flip_carry();
}
/* 8/16 bit: like a64_adcn, with the subtraction */
static inline void a64_sbbn(int d, int s, int bits)
{
	int sh = 32 - bits;
	a64_emit(0xF81F0FEF);                                                     /* str x15,[sp,#-16]! */
	a64_emit(0x1A9F07E0 | (NATIVE_CC_CC << 12) | 15);                         /* cset w15,cs   (borrow in) */
	a64_emit(0x53000000 | ((bits - 1) << 10) | (d << 5) | REG_WORK1);         /* ubfx w16,wd,#0,#bits */
	a64_emit(0x53000000 | ((bits - 1) << 10) | (s << 5) | REG_WORK2);         /* ubfx w17,ws,#0,#bits */
	a64_emit(0x4B000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);  /* sub w16,w16,w17 */
	a64_emit(0x4B000000 | (15 << 16) | (REG_WORK1 << 5) | REG_WORK1);         /* sub w16,w16,w15  -> r */
	a64_emit(0x4A000000 | (s << 16) | (d << 5) | REG_WORK2);                  /* eor w17,wd,ws */
	a64_emit(0x4A000000 | (REG_WORK1 << 16) | (d << 5) | 15);                 /* eor w15,wd,w16 */
	a64_emit(0x0A000000 | (15 << 16) | (REG_WORK2 << 5) | REG_WORK2);         /* and w17,w17,w15 */
	a64_emit(0x53000000 | (bits - 1) << 16 | (31 << 10) | (REG_WORK2 << 5) | REG_WORK2);   /* lsr w17,w17,#(bits-1) -> V in bit 0 */
	a64_emit(0x53000000 | (bits << 16) | (bits << 10) | (REG_WORK1 << 5) | 15);            /* ubfx w15,w16,#bits,#1 -> C (borrow) */
	a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);         /* bfxil wd,w16,#0,#bits */
	a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* lsl w16,w16,#sh */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));              /* tst w16,w16 */
	a64_emit(0xD53B4200 | REG_WORK1);                                         /* mrs x16,nzcv */
	a64_bfi_x(REG_WORK1, 15, 29, 1);                                          /* C */
	a64_bfi_x(REG_WORK1, REG_WORK2, 28, 1);                                   /* V */
	a64_emit(0xD51B4200 | REG_WORK1);                                         /* msr nzcv,x16 */
	a64_emit(0xF84107EF);                                                     /* ldr x15,[sp],#16 */
	(void)sh;
}
LOWFUNC_A64 raw_sbb_w(int d, int s) { a64_sbbn(d, s, 16); }
LOWFUNC_A64 raw_sbb_b(int d, int s) { a64_sbbn(d, s, 8); }
/* Z := (s == 0), the other flags are kept */
LOWFUNC_A64 raw_flags_set_zero(int s, int tmp)
{
	(void)tmp;
	a64_emit(0x5AC01000 | (s << 5) | REG_WORK2);                                      /* clz w17,ws */
	a64_emit(0x53000000 | (5 << 16) | (31 << 10) | (REG_WORK2 << 5) | REG_WORK2);     /* lsr w17,w17,#5 */
	a64_emit(0xD53B4200 | REG_WORK1);                                                 /* mrs x16,nzcv */
	a64_bfi_x(REG_WORK1, REG_WORK2, 30, 1);
	a64_emit(0xD51B4200 | REG_WORK1);                                                 /* msr nzcv,x16 */
}

/* ---- subtraction / comparison ----
 * On AArch64 the carry after a subtraction is "no borrow", the opposite of
 * the 68k (and x86) carry. The carry is flipped right after the operation so
 * that everything downstream (flag conversion, X copy, branches) sees the
 * same meaning as on x86. */
static inline void a64_flip_carry(void)
{
	a64_emit(0xD53B4200 | REG_WORK2);           /* mrs x17, nzcv  (x16 may hold a result) */
	a64_emit(0x52000000 | (3 << 16) | (REG_WORK2 << 5) | REG_WORK2);   /* eor w17,w17,#0x20000000 */
	a64_emit(0xD51B4200 | REG_WORK2);           /* msr nzcv, x17 */
}

/* d = d - (s or imm) for 8/16/32 bits; with store==0 only the flags are produced */
static inline void a64_subcmp(int d, int s, int isimm, uae_u32 imm, int bits, int store)
{
	int rd = store ? d : 31;
	if (bits == 32) {
		if (isimm && imm < 4096) {
			a64_emit(0x71000000 | (imm << 10) | (d << 5) | rd);             /* subs wd,wd,#imm */
		} else {
			if (isimm) { a64_mov32_imm(REG_WORK2, imm); s = REG_WORK2; }
			a64_emit(0x6B000000 | (s << 16) | (d << 5) | rd);                /* subs wd,wd,ws */
		}
		a64_flip_carry();
		return;
	}
	int sh = 32 - bits;
	/* work on the top bits so that N/Z/C/V are those of the narrow operation */
	a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (d << 5) | REG_WORK1);   /* lsl w16,wd,#sh (immr = 32-sh = bits) */
	if (isimm) {
		a64_mov32_imm(REG_WORK2, (imm << sh));
	} else {
		a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (s << 5) | REG_WORK2);  /* lsl w17,ws,#sh */
	}
	a64_emit(0x6B000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);          /* subs w16,w16,w17 */
	a64_flip_carry();
	if (store) {
		a64_emit(0x53000000 | (sh << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK1); /* lsr w16,w16,#sh */
		a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);              /* bfxil wd,w16,#0,#bits */
	}
}
LOWFUNC_A64 raw_sub_l(int d, int s)             { a64_subcmp(d, s, 0, 0, 32, 1); }
LOWFUNC_A64 raw_sub_w(int d, int s)             { a64_subcmp(d, s, 0, 0, 16, 1); }
LOWFUNC_A64 raw_sub_b(int d, int s)             { a64_subcmp(d, s, 0, 0, 8, 1); }
LOWFUNC_A64 raw_sub_l_ri(int d, uae_u32 i)      { a64_subcmp(d, 0, 1, i, 32, 1); }
LOWFUNC_A64 raw_sub_w_ri(int d, uae_u32 i)      { a64_subcmp(d, 0, 1, i & 0xffff, 16, 1); }
LOWFUNC_A64 raw_sub_b_ri(int d, uae_u32 i)      { a64_subcmp(d, 0, 1, i & 0xff, 8, 1); }
LOWFUNC_A64 raw_cmp_l(int d, int s)             { a64_subcmp(d, s, 0, 0, 32, 0); }
LOWFUNC_A64 raw_cmp_w(int d, int s)             { a64_subcmp(d, s, 0, 0, 16, 0); }
LOWFUNC_A64 raw_cmp_b(int d, int s)             { a64_subcmp(d, s, 0, 0, 8, 0); }
LOWFUNC_A64 raw_cmp_l_ri(int d, uae_u32 i)      { a64_subcmp(d, 0, 1, i, 32, 0); }
LOWFUNC_A64 raw_cmp_w_ri(int d, uae_u32 i)      { a64_subcmp(d, 0, 1, i & 0xffff, 16, 0); }
LOWFUNC_A64 raw_cmp_b_ri(int d, uae_u32 i)      { a64_subcmp(d, 0, 1, i & 0xff, 8, 0); }

/* ---- 8/16 bit logic and addition: only the low bits of d change, N/Z (and C/V for add) are those of the narrow operation ---- */
static inline void a64_narrow_logic(int d, int s, int bits, uae_u32 opc)
{
	int sh = 32 - bits;
	a64_emit(opc | (s << 16) | (d << 5) | REG_WORK1);                           /* op w16,wd,ws */
	a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);           /* bfxil wd,w16,#0,#bits */
	a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* lsl w16,w16,#sh */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));                /* tst w16,w16 */
	(void)sh;
}
LOWFUNC_A64 raw_and_w(int d, int s)  { a64_narrow_logic(d, s, 16, 0x0A000000); }
LOWFUNC_A64 raw_and_b(int d, int s)  { a64_narrow_logic(d, s, 8,  0x0A000000); }
LOWFUNC_A64 raw_xor_w(int d, int s)  { a64_narrow_logic(d, s, 16, 0x4A000000); }
LOWFUNC_A64 raw_xor_b(int d, int s)  { a64_narrow_logic(d, s, 8,  0x4A000000); }
LOWFUNC_A64 raw_or_l_ri(int d, uae_u32 i)
{
	a64_mov32_imm(REG_WORK1, i);
	raw_or_l(d, REG_WORK1);
}
/* d += s or imm on the low 8/16 bits; C is the carry out of the narrow addition (x86 meaning) */
static inline void a64_addn(int d, int s, int isimm, uae_u32 imm, int bits)
{
	int sh = 32 - bits;
	a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (d << 5) | REG_WORK1);   /* lsl w16,wd,#sh */
	if (isimm)
		a64_mov32_imm(REG_WORK2, (imm << sh));
	else
		a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (s << 5) | REG_WORK2);  /* lsl w17,ws,#sh */
	a64_emit(0x2B000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);          /* adds w16,w16,w17 */
	a64_emit(0x53000000 | (sh << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK1);    /* lsr w16,w16,#sh */
	a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);                 /* bfxil wd,w16,#0,#bits */
}
LOWFUNC_A64 raw_add_w(int d, int s)             { a64_addn(d, s, 0, 0, 16); }
LOWFUNC_A64 raw_add_b(int d, int s)             { a64_addn(d, s, 0, 0, 8); }
LOWFUNC_A64 raw_add_w_ri(int d, uae_u32 i)      { a64_addn(d, 0, 1, i & 0xffff, 16); }
LOWFUNC_A64 raw_add_b_ri(int d, uae_u32 i)      { a64_addn(d, 0, 1, i & 0xff, 8); }

/* ---- immediate shifts with 68k flags: C = last bit shifted out, N/Z from the result, V = 0.
 * AArch64 has no flag-setting immediate shifts, so the carry is extracted separately and
 * merged into NZCV after a TST (which also clears V). kind: 0 = lsl, 1 = lsr, 2 = asr ---- */
static inline void a64_shift_ri(int r, uae_u32 n, int kind, int bits)
{
	int sh = 32 - bits;
	if (n == 0 || n > 31)
		return;
	if (kind == 0) {
		int src = r;
		if (bits < 32) {
			a64_emit(0x53000000 | ((32 - sh) << 16) | ((31 - sh) << 10) | (r << 5) | REG_WORK1);  /* lsl w16,wr,#sh */
			src = REG_WORK1;
		}
		a64_emit(0x53000000 | ((32 - n) << 16) | (31 << 10) | (src << 5) | REG_WORK2);  /* lsr w17,src,#(32-n) */
		a64_emit(0x53000000 | (((32 - n) & 31) << 16) | ((31 - n) << 10) | (src << 5) | src);        /* lsl src,src,#n */
		a64_emit(0x6A00001F | (src << 16) | (src << 5));                                             /* tst src,src */
		if (bits < 32) {
			a64_emit(0x53000000 | (sh << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK1);          /* lsr w16,w16,#sh */
			a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | r);                       /* bfxil wr,w16,#0,#bits */
		}
	} else {
		uae_u32 base = kind == 1 ? 0x53000000 : 0x13000000;   /* ubfm / sbfm */
		int src = r;
		if (bits < 32) {
			if (kind == 1)
				a64_emit(0x53000000 | ((bits - 1) << 10) | (r << 5) | REG_WORK1);                   /* zero extend */
			else
				a64_emit((bits == 8 ? 0x13001C00 : 0x13003C00) | (r << 5) | REG_WORK1);             /* sxtb / sxth */
			src = REG_WORK1;
		}
		a64_emit(base | ((n - 1) << 16) | (31 << 10) | (src << 5) | REG_WORK2);                      /* sh w17,src,#(n-1) */
		a64_emit(base | (n << 16) | (31 << 10) | (src << 5) | src);                                  /* sh src,src,#n */
		a64_emit(0x6A00001F | (src << 16) | (src << 5));                                             /* tst src,src */
		if (bits < 32)
			a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | r);                       /* bfxil wr,w16,#0,#bits */
	}
	a64_emit(0xD53B4200 | REG_WORK1);                                                                /* mrs x16,nzcv */
	a64_bfi_x(REG_WORK1, REG_WORK2, 29, 1);                                                          /* C := bit 0 of x17 */
	a64_emit(0xD51B4200 | REG_WORK1);                                                                /* msr nzcv,x16 */
}
LOWFUNC_A64 raw_shll_b_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 0, 8); }
LOWFUNC_A64 raw_shll_w_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 0, 16); }
LOWFUNC_A64 raw_shll_l_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 0, 32); }
LOWFUNC_A64 raw_shrl_b_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 1, 8); }
LOWFUNC_A64 raw_shrl_w_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 1, 16); }
LOWFUNC_A64 raw_shrl_l_ri_f(int r, uae_u32 i) { a64_shift_ri(r, i, 1, 32); }
LOWFUNC_A64 raw_shra_b_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 2, 8); }
LOWFUNC_A64 raw_shra_w_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 2, 16); }
LOWFUNC_A64 raw_shra_l_ri(int r, uae_u32 i)   { a64_shift_ri(r, i, 2, 32); }
LOWFUNC_A64 raw_clear_overflow(void)
{
	a64_emit(0xD53B4200 | REG_WORK1);
	a64_bfi_x(REG_WORK1, 31, 28, 1);                                                                 /* V := 0 */
	a64_emit(0xD51B4200 | REG_WORK1);
}

LOWFUNC_A64 raw_lea_l_brr(int d, int s, uae_u32 offset);
/* d = s + (index << log2(factor)) + offset */
static inline int a64_log2_factor(uae_u32 factor) { return factor == 8 ? 3 : factor == 4 ? 2 : factor == 2 ? 1 : 0; }
LOWFUNC_A64 raw_lea_l_rr_indexed(int d, int s, int index, uae_u32 factor)
{
	a64_emit(0x0B000000 | (index << 16) | (a64_log2_factor(factor) << 10) | (s << 5) | d);   /* add wd,ws,wi,lsl #sh */
}
LOWFUNC_A64 raw_lea_l_brr_indexed(int d, int s, int index, uae_u32 factor, uae_u32 offset)
{
	raw_lea_l_rr_indexed(d, s, index, factor);
	raw_lea_l_brr(d, d, offset);
}
/* rotate left (SWAP uses 16); flags are not produced, SWAP sets them with a TST afterwards */
LOWFUNC_A64 raw_rol_l_ri(int r, uae_u32 i)
{
	i &= 31;
	if (i)
		a64_emit(0x13800000 | (r << 16) | ((32 - i) << 10) | (r << 5) | r);   /* ror wr,wr,#(32-i) */
}

LOWFUNC_A64 raw_and_l(int d, int s)
{
	a64_emit(0x6A000000 | (s << 16) | (d << 5) | d);    /* ands wd,wd,ws */
}
LOWFUNC_A64 raw_and_l_ri(int r, uae_u32 imm)
{
	a64_mov32_imm(REG_WORK1, imm);
	a64_emit(0x6A000000 | (REG_WORK1 << 16) | (r << 5) | r);   /* ands: sets N,Z like x86 */
}
LOWFUNC_A64 raw_zero_extend_16_rr(int d, int s)  { a64_emit(0x53003C00 | (s << 5) | d); }
LOWFUNC_A64 raw_zero_extend_8_rr(int d, int s)   { a64_emit(0x53001C00 | (s << 5) | d); }
LOWFUNC_A64 raw_bswap_32(int r)                  { a64_emit(0x5AC00800 | (r << 5) | r); }

/*
 * ROXL / ROXR of a data register.  The X flag, which the caller has copied into
 * the carry flag, is the (bits+1)th bit of the value that is rotated, so the
 * operation is a rotation of a (bits+1) bit number:
 *   t = X<<bits | value;  t = rotate(t, count mod (bits+1));
 *   value = t, X = C = bit 'bits' of t; N and Z from the value, V = 0
 * (a count that is 0 mod bits+1 leaves everything as it is and gives C = X,
 * as the 68k does).
 * c = register with the count (modulo 64 first), or -1: the constant imm (1..8).
 * t1, t2 = scratch registers, only used with a count in a register.
 */
static inline void a64_rox(int d, int c, int t1, int t2, int bits, int left, uae_u32 imm)
{
	int n1 = bits + 1;
	a64_emit(0x1A9F37E0 | REG_WORK1);                                                  /* cset w16,cs : X */
	a64_emit(0xD3400000 | ((bits - 1) << 10) | (d << 5) | REG_WORK2);                  /* ubfx x17,xd,#0,#bits */
	a64_emit(0xAA000000 | (REG_WORK1 << 16) | (bits << 10) | (REG_WORK2 << 5) | REG_WORK2); /* orr x17,x17,x16,lsl #bits */
	if (c >= 0) {
		a64_emit(0x12001400 | (c << 5) | t1);                                          /* and wt1,wc,#63 */
		a64_emit(0x52800000 | (n1 << 5) | REG_WORK1);                                  /* mov w16,#bits+1 */
		a64_emit(0x1AC00800 | (REG_WORK1 << 16) | (t1 << 5) | t2);                     /* udiv wt2,wt1,w16 */
		a64_emit(0x1B008000 | (REG_WORK1 << 16) | (t1 << 10) | (t2 << 5) | t1);        /* msub wt1,wt2,w16,wt1 : count mod bits+1 */
		if (!left) {
			a64_emit(0x52800000 | (n1 << 5) | t2);                                     /* mov wt2,#bits+1 */
			a64_emit(0x4B000000 | (t1 << 16) | (t2 << 5) | t1);                        /* sub wt1,wt2,wt1 : rotate left by bits+1-count */
		}
		a64_emit(0x9AC02000 | (t1 << 16) | (REG_WORK2 << 5) | REG_WORK1);              /* lsl x16,x17,xt1 */
		a64_emit(0x52800000 | (n1 << 5) | t2);                                         /* mov wt2,#bits+1 */
		a64_emit(0x4B000000 | (t1 << 16) | (t2 << 5) | t2);                            /* sub wt2,wt2,wt1 */
		a64_emit(0x9AC02400 | (t2 << 16) | (REG_WORK2 << 5) | REG_WORK2);              /* lsr x17,x17,xt2 */
	} else {
		int L = left ? imm : n1 - imm;                                                 /* rotate left by L, 1..bits */
		a64_emit(0xD3400000 | (((64 - L) & 63) << 16) | ((63 - L) << 10) | (REG_WORK2 << 5) | REG_WORK1);  /* lsl x16,x17,#L */
		a64_emit(0xD340FC00 | ((n1 - L) << 16) | (REG_WORK2 << 5) | REG_WORK2);        /* lsr x17,x17,#bits+1-L */
	}
	a64_emit(0xAA000000 | (REG_WORK1 << 16) | (REG_WORK2 << 5) | REG_WORK2);           /* orr x17,x17,x16 */
	a64_emit(0xD3400000 | (bits << 10) | (REG_WORK2 << 5) | REG_WORK2);                /* ubfx x17,x17,#0,#bits+1 */
	a64_emit(0xD3400000 | (bits << 16) | (bits << 10) | (REG_WORK2 << 5) | REG_WORK1); /* ubfx x16,x17,#bits,#1 : new X/C */
	if (bits == 32) {
		a64_emit(0x2A0003E0 | (REG_WORK2 << 16) | d);                                  /* mov wd,w17 */
		a64_emit(0x6A00001F | (d << 16) | (d << 5));                                   /* tst wd,wd */
	} else {
		a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK2 << 5) | d);              /* bfxil wd,w17,#0,#bits */
		a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (REG_WORK2 << 5) | REG_WORK2); /* lsl w17,w17,#32-bits */
		a64_emit(0x6A00001F | (REG_WORK2 << 16) | (REG_WORK2 << 5));                   /* tst w17,w17 */
	}
	a64_emit(0xD53B4200 | REG_WORK2);                                                  /* mrs x17,nzcv */
	a64_emit(0xB3400000 | (35 << 16) | (REG_WORK1 << 5) | REG_WORK2);                  /* bfi x17,x16,#29,#1 */
	a64_emit(0xD51B4200 | REG_WORK2);                                                  /* msr nzcv,x17 */
}

/*
 * ASL of a data register, with all the flags (V included).
 * The value is placed at the top of a 64 bit register: then the shift is a plain
 * 64 bit shift, and V (the sign changed at some point) is "shifting back does
 * not give the original value".
 *   c = register with the count (modulo 64), or -1: the constant imm (1..8)
 * t1, t2 = scratch.  A count of 0 gives C = 0 (X as the other shifts of this back end).
 */
static inline void a64_asl(int d, int c, int t1, int t2, int bits, uae_u32 imm)
{
	a64_emit(0xD3400000 | (((bits) & 63) << 16) | ((63 - (64 - bits)) << 10) | (d << 5) | REG_WORK1);   /* lsl x16,xd,#64-bits */
	if (c >= 0) {
		a64_emit(0x12001400 | (c << 5) | t1);                                          /* and wt1,wc,#63 */
		a64_emit(0x9AC02000 | (t1 << 16) | (REG_WORK1 << 5) | REG_WORK2);              /* lsl x17,x16,xt1 */
		a64_emit(0x9AC02800 | (t1 << 16) | (REG_WORK2 << 5) | t2);                     /* asr xt2,x17,xt1 */
	} else {
		a64_emit(0xD3400000 | (((64 - imm) & 63) << 16) | ((63 - imm) << 10) | (REG_WORK1 << 5) | REG_WORK2); /* lsl x17,x16,#imm */
		a64_emit(0x9340FC00 | (imm << 16) | (REG_WORK2 << 5) | t2);                    /* asr xt2,x17,#imm */
	}
	a64_emit(0xEB00001F | (REG_WORK1 << 16) | (t2 << 5));                              /* cmp xt2,x16 */
	a64_emit(0x1A9F07E0 | t2);                                                         /* cset wt2,ne : V */
	if (c >= 0) {
		a64_emit(0x7100001F | (t1 << 5));                                              /* cmp wt1,#0 */
		a64_emit(0x51000400 | (t1 << 5) | t1);                                         /* sub wt1,wt1,#1 */
		a64_emit(0x9AC02000 | (t1 << 16) | (REG_WORK1 << 5) | t1);                     /* lsl xt1,x16,xt1 */
		a64_emit(0xD340FC00 | (63 << 16) | (t1 << 5) | t1);                            /* lsr xt1,xt1,#63 : the bit shifted out last */
		a64_emit(0x1A800000 | (t1 << 16) | (0 << 12) | (31 << 5) | t1);                /* csel wt1,wzr,wt1,eq : 0 for a count of 0 */
	} else {
		a64_emit(0x53000000 | ((bits - imm) << 16) | ((bits - imm) << 10) | (d << 5) | t1); /* ubfx wt1,wd,#bits-imm,#1 : C */
	}
	a64_emit(0xD340FC00 | ((64 - bits) << 16) | (REG_WORK2 << 5) | REG_WORK2);          /* lsr x17,x17,#64-bits : the result */
	if (bits == 32) {
		a64_emit(0x2A0003E0 | (REG_WORK2 << 16) | d);                                  /* mov wd,w17 */
		a64_emit(0x6A00001F | (d << 16) | (d << 5));                                   /* tst wd,wd */
	} else {
		a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK2 << 5) | d);              /* bfxil wd,w17,#0,#bits */
		a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (REG_WORK2 << 5) | REG_WORK2); /* lsl w17,w17,#32-bits */
		a64_emit(0x6A00001F | (REG_WORK2 << 16) | (REG_WORK2 << 5));                   /* tst w17,w17 */
	}
	a64_emit(0xD53B4200 | REG_WORK2);                                                  /* mrs x17,nzcv */
	a64_emit(0xB3400000 | (35 << 16) | (t1 << 5) | REG_WORK2);                         /* bfi x17,xt1,#29,#1 : C */
	a64_emit(0xB3400000 | (36 << 16) | (t2 << 5) | REG_WORK2);                         /* bfi x17,xt2,#28,#1 : V */
	a64_emit(0xD51B4200 | REG_WORK2);                                                  /* msr nzcv,x17 */
}

/*
 * MOVE to CCR: s = the source (bits 0-4: C V Z N X), x = the host register of
 * the X flag (bit FLAGBIT_X of regflags.x)
 */
static inline void a64_move_to_ccr(int s, int x)
{
	a64_emit(0x53000000 | (4 << 16) | (3 << 10) | (s << 5) | REG_WORK2);                  /* lsl w17,ws,#28 : bit 3 -> N, bit 2 -> Z */
	a64_emit(0x12000000 | (2 << 16) | (1 << 10) | (REG_WORK2 << 5) | REG_WORK2);          /* and w17,w17,#0xc0000000 */
	a64_emit(0x33000000 | (3 << 16) | (s << 5) | REG_WORK2);                              /* bfi w17,ws,#29,#1 : C */
	a64_emit(0x53000000 | (1 << 16) | (1 << 10) | (s << 5) | REG_WORK1);                  /* ubfx w16,ws,#1,#1 */
	a64_emit(0x33000000 | (4 << 16) | (REG_WORK1 << 5) | REG_WORK2);                      /* bfi w17,w16,#28,#1 : V */
	a64_emit(0xD51B4200 | REG_WORK2);                                                     /* msr nzcv,x17 */
	a64_emit(0x53000000 | (4 << 16) | (4 << 10) | (s << 5) | x);                          /* ubfx wx,ws,#4,#1 */
	a64_emit(0x53000000 | (((32 - FLAGBIT_X) & 31) << 16) | ((31 - FLAGBIT_X) << 10) | (x << 5) | x); /* lsl wx,wx,#FLAGBIT_X */
}

/*
 * MULU.L / MULS.L (68020): dl = Dl (multiplicand and low half of the result),
 * s = the source, dh = register for the high half of a 64 bit result, or -1 (none: 32 bit
 * result, or the same register as Dl).  is64 = the 64 bit form.
 * Flags as the interpreter has them: N and Z from the whole 64 bit product,
 * V = the product does not fit in 32 bits (not with a 64 bit result), C = 0.
 */
static inline void a64_mull(int dl, int s, int dh, int is_signed, int is64)
{
	a64_emit((is_signed ? 0x9B207C00 : 0x9BA07C00) | (s << 16) | (dl << 5) | REG_WORK1);  /* smull/umull x16,wdl,ws */
	if (is64) {
		a64_emit(0x2A1F03E0 | REG_WORK2);                                                /* mov w17,wzr : V = 0 */
	} else if (is_signed) {
		a64_emit(0x93407C00 | (REG_WORK1 << 5) | REG_WORK2);                             /* sxtw x17,w16 */
		a64_emit(0xEB00001F | (REG_WORK1 << 16) | (REG_WORK2 << 5));                     /* cmp x17,x16 */
		a64_emit(0x1A9F07E0 | REG_WORK2);                                                /* cset w17,ne */
	} else {
		a64_emit(0xD340FC00 | (32 << 16) | (REG_WORK1 << 5) | REG_WORK2);                /* lsr x17,x16,#32 */
		a64_emit(0xF100001F | (REG_WORK2 << 5));                                         /* cmp x17,#0 */
		a64_emit(0x1A9F07E0 | REG_WORK2);                                                /* cset w17,ne */
	}
	if (dh >= 0)
		a64_emit(0xD340FC00 | (32 << 16) | (REG_WORK1 << 5) | dh);                       /* lsr xdh,x16,#32 */
	a64_emit(0x2A0003E0 | (REG_WORK1 << 16) | dl);                                       /* mov wdl,w16 */
	a64_emit(0xEA00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));                         /* tst x16,x16 : N, Z */
	a64_emit(0xD53B4200 | REG_WORK1);                                                    /* mrs x16,nzcv */
	a64_emit(0xB3400000 | (36 << 16) | (REG_WORK2 << 5) | REG_WORK1);                    /* bfi x16,x17,#28,#1 : V */
	a64_emit(0xD51B4200 | REG_WORK1);                                                    /* msr nzcv,x16 */
}

/*
 * DIVU.L / DIVS.L (68020): dq = Dq, dr = Dr (the same host register as dq when they are the
 * same register), s = divisor (not zero), t1/t2 scratch.
 * mode: bit 0 = signed, bit 1 = 64 bit dividend Dr:Dq.  As the interpreter: on overflow
 * nothing is written, N = V = 1, C = 0 and Z is left as it was; otherwise Dr = remainder,
 * Dq = quotient, N/Z from the quotient, V = C = 0.
 */
static inline void a64_divl(int dq, int dr, int s, int t1, int t2, int mode)
{
	int is_signed = mode & 1;
	a64_emit(is_signed ? (0x93407C00 | (dq << 5) | REG_WORK1) : (0x2A0003E0 | (dq << 16) | REG_WORK1));  /* x16 = Dq (sxtw / mov) */
	if (mode & 2)
		a64_emit(0xB3400000 | (32 << 16) | (31 << 10) | (dr << 5) | REG_WORK1);       /* bfi x16,xdr,#32,#32 : Dr:Dq */
	a64_emit(is_signed ? (0x93407C00 | (s << 5) | REG_WORK2) : (0x2A0003E0 | (s << 16) | REG_WORK2));   /* x17 = divisor */
	a64_emit((is_signed ? 0x9AC00C00 : 0x9AC00800) | (REG_WORK2 << 16) | (REG_WORK1 << 5) | t1);        /* sdiv/udiv xt1,x16,x17 */
	a64_emit(0x9B008000 | (REG_WORK2 << 16) | (REG_WORK1 << 10) | (t1 << 5) | t2);   /* msub xt2,xt1,x17,x16 : remainder */
	a64_emit(0xD53B4200 | REG_WORK1);                                                /* mrs x16,nzcv : the old flags */
	if (is_signed) {
		a64_emit(0x93407C00 | (t1 << 5) | REG_WORK2);                                /* sxtw x17,wt1 */
		a64_emit(0xEB00001F | (t1 << 16) | (REG_WORK2 << 5));                        /* cmp x17,xt1 : NE = overflow */
	} else {
		a64_emit(0xD340FC00 | (32 << 16) | (t1 << 5) | REG_WORK2);                   /* lsr x17,xt1,#32 */
		a64_emit(0xF100001F | (REG_WORK2 << 5));                                     /* cmp x17,#0 : NE = overflow */
	}
	a64_emit(0x1A9F07E0 | REG_WORK2);                                                /* cset w17,ne */
	a64_emit(0x1A800000 | (t1 << 16) | (1 << 12) | (dq << 5) | dq);                  /* csel wdq,wdq,wt1,ne : Dq = quotient */
	if (dr != dq)
		a64_emit(0x1A800000 | (t2 << 16) | (1 << 12) | (dr << 5) | dr);              /* csel wdr,wdr,wt2,ne : Dr = remainder */
	a64_emit(0x6A00001F | (t1 << 16) | (t1 << 5));                                   /* tst wt1,wt1 : N, Z */
	a64_emit(0xD53B4200 | t2);                                                       /* mrs xt2,nzcv */
	a64_emit(0x12000000 | (2 << 16) | (REG_WORK1 << 5) | REG_WORK1);                 /* and w16,w16,#0x40000000 : old Z */
	a64_emit(0x52A00000 | (0x9000 << 5) | t1);                                       /* mov wt1,#0x90000000 */
	a64_emit(0x2A000000 | (t1 << 16) | (REG_WORK1 << 5) | REG_WORK1);                /* orr w16,w16,wt1 : flags of an overflow */
	a64_emit(0x7100001F | (REG_WORK2 << 5));                                         /* cmp w17,#0 */
	a64_emit(0x1A800000 | (t2 << 16) | (1 << 12) | (REG_WORK1 << 5) | REG_WORK1);    /* csel w16,w16,wt2,ne */
	a64_emit(0xD51B4200 | REG_WORK1);                                                /* msr nzcv,x16 */
}

/*
 * ABCD / SBCD / NBCD on the low byte of d (mode 0, 1, 2; NBCD: s is not used).
 * x = register that holds the X flag at bit 8, t1..t4 = scratch.
 * The NZCV flags have to be live: Z is only cleared, as the 68k does. The
 * arithmetic is the one of the interpreter (bug for bug).
 */
static inline void a64_bcd(int d, int s, int x, int t1, int t2, int t3, int t4, int mode)
{
	a64_emit(0xD53B4200 | t3);                                                   /* mrs xt3,nzcv : the old Z */
	a64_emit(0x53000000 | (8 << 16) | (8 << 10) | (x << 5) | t1);                /* ubfx wt1,wx,#8,#1 : X */
	if (mode == 0) {                                                             /* ABCD */
		a64_emit(0x12000000 | (0 << 16) | (3 << 10) | (s << 5) | REG_WORK1);     /* and w16,ws,#0xf */
		a64_emit(0x12000000 | (0 << 16) | (3 << 10) | (d << 5) | REG_WORK2);     /* and w17,wd,#0xf */
		a64_emit(0x0B000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1); /* add w16,w16,w17 */
		a64_emit(0x0B000000 | (t1 << 16) | (REG_WORK1 << 5) | REG_WORK1);        /* add w16,w16,wt1 : lo */
		a64_emit(0x12000000 | (28 << 16) | (3 << 10) | (s << 5) | t2);           /* and wt2,ws,#0xf0 */
		a64_emit(0x12000000 | (28 << 16) | (3 << 10) | (d << 5) | REG_WORK2);    /* and w17,wd,#0xf0 */
		a64_emit(0x0B000000 | (REG_WORK2 << 16) | (t2 << 5) | t2);               /* add wt2,wt2,w17 */
		a64_emit(0x0B000000 | (REG_WORK1 << 16) | (t2 << 5) | t2);               /* add wt2,wt2,w16 : tmp */
		a64_emit(0x7100001F | (9 << 10) | (REG_WORK1 << 5));                     /* cmp w16,#9 */
		a64_emit(0x11000000 | (6 << 10) | (t2 << 5) | REG_WORK2);                /* add w17,wt2,#6 */
		a64_emit(0x1A800000 | (t2 << 16) | (8 << 12) | (REG_WORK2 << 5) | t4);   /* csel wt4,w17,wt2,hi : newv */
		a64_emit(0x12000000 | (28 << 16) | (5 << 10) | (t4 << 5) | REG_WORK1);   /* and w16,wt4,#0x3f0 */
		a64_emit(0x7100001F | (0x90 << 10) | (REG_WORK1 << 5));                  /* cmp w16,#0x90 */
		a64_emit(0x1A9F07E0 | (9 << 12) | t1);                                   /* cset wt1,hi : C */
		a64_emit(0x11000000 | (0x60 << 10) | (t4 << 5) | REG_WORK2);             /* add w17,wt4,#0x60 */
		a64_emit(0x1A800000 | (t4 << 16) | (8 << 12) | (REG_WORK2 << 5) | t4);   /* csel wt4,w17,wt4,hi */
	} else if (mode == 1) {                                                      /* SBCD */
		a64_emit(0x12000000 | (0 << 16) | (3 << 10) | (d << 5) | REG_WORK1);     /* and w16,wd,#0xf */
		a64_emit(0x12000000 | (0 << 16) | (3 << 10) | (s << 5) | REG_WORK2);     /* and w17,ws,#0xf */
		a64_emit(0x4B000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1); /* sub w16,w16,w17 */
		a64_emit(0x4B000000 | (t1 << 16) | (REG_WORK1 << 5) | REG_WORK1);        /* sub w16,w16,wt1 : lo */
		a64_emit(0x12000000 | (28 << 16) | (3 << 10) | (d << 5) | t2);           /* and wt2,wd,#0xf0 */
		a64_emit(0x12000000 | (28 << 16) | (3 << 10) | (s << 5) | REG_WORK2);    /* and w17,ws,#0xf0 */
		a64_emit(0x4B000000 | (REG_WORK2 << 16) | (t2 << 5) | t2);               /* sub wt2,wt2,w17 */
		a64_emit(0x0B000000 | (REG_WORK1 << 16) | (t2 << 5) | t2);               /* add wt2,wt2,w16 : tmp */
		a64_emit(0x7100001F | (REG_WORK1 << 5));                                 /* cmp w16,#0 */
		a64_emit(0x51000000 | (6 << 10) | (t2 << 5) | REG_WORK2);                /* sub w17,wt2,#6 */
		a64_emit(0x1A800000 | (t2 << 16) | (11 << 12) | (REG_WORK2 << 5) | t4);  /* csel wt4,w17,wt2,lt */
		a64_emit(0x52800000 | (6 << 5) | REG_WORK1);                             /* mov w16,#6 */
		a64_emit(0x1A800000 | (31 << 16) | (11 << 12) | (REG_WORK1 << 5) | REG_WORK1);   /* csel w16,w16,wzr,lt : bcd */
		a64_emit(0x12000000 | (0 << 16) | (7 << 10) | (d << 5) | REG_WORK2);     /* and w17,wd,#0xff */
		a64_emit(0x4B000000 | (t1 << 16) | (REG_WORK2 << 5) | REG_WORK2);        /* sub w17,w17,wt1 */
		a64_emit(0x12000000 | (0 << 16) | (7 << 10) | (s << 5) | t1);            /* and wt1,ws,#0xff */
		a64_emit(0x4B000000 | (t1 << 16) | (REG_WORK2 << 5) | REG_WORK2);        /* sub w17,w17,wt1 : v1 */
		a64_emit(0x7100001F | (REG_WORK2 << 5));                                 /* cmp w17,#0 */
		a64_emit(0x51000000 | (0x60 << 10) | (t4 << 5) | t1);                    /* sub wt1,wt4,#0x60 */
		a64_emit(0x1A800000 | (t4 << 16) | (11 << 12) | (t1 << 5) | t4);         /* csel wt4,wt1,wt4,lt : newv */
		a64_emit(0x4B000000 | (REG_WORK1 << 16) | (REG_WORK2 << 5) | REG_WORK2); /* sub w17,w17,w16 : v2 */
		a64_emit(0x7100001F | (REG_WORK2 << 5));                                 /* cmp w17,#0 */
		a64_emit(0x1A9F07E0 | (10 << 12) | t1);                                  /* cset wt1,lt : C */
	} else {                                                                     /* NBCD */
		a64_emit(0x12000000 | (0 << 16) | (3 << 10) | (d << 5) | REG_WORK1);     /* and w16,wd,#0xf */
		a64_emit(0x4B0003E0 | (REG_WORK1 << 16) | REG_WORK1);                    /* neg w16,w16 */
		a64_emit(0x4B000000 | (t1 << 16) | (REG_WORK1 << 5) | REG_WORK1);        /* sub w16,w16,wt1 : lo */
		a64_emit(0x12000000 | (28 << 16) | (3 << 10) | (d << 5) | t2);           /* and wt2,wd,#0xf0 */
		a64_emit(0x4B0003E0 | (t2 << 16) | t2);                                  /* neg wt2,wt2 */
		a64_emit(0x7100001F | (REG_WORK1 << 5));                                 /* cmp w16,#0 */
		a64_emit(0x51000000 | (6 << 10) | (REG_WORK1 << 5) | REG_WORK2);         /* sub w17,w16,#6 */
		a64_emit(0x1A800000 | (REG_WORK1 << 16) | (11 << 12) | (REG_WORK2 << 5) | REG_WORK1);  /* csel w16,w17,w16,lt */
		a64_emit(0x0B000000 | (REG_WORK1 << 16) | (t2 << 5) | t2);               /* add wt2,wt2,w16 : tmp */
		a64_emit(0x2A0003E0 | (t2 << 16) | t4);                                  /* mov wt4,wt2 */
		a64_emit(0x12000000 | (28 << 16) | (4 << 10) | (t4 << 5) | REG_WORK1);   /* and w16,wt4,#0x1f0 */
		a64_emit(0x7100001F | (0x90 << 10) | (REG_WORK1 << 5));                  /* cmp w16,#0x90 */
		a64_emit(0x1A9F07E0 | (9 << 12) | t1);                                   /* cset wt1,hi : C */
		a64_emit(0x51000000 | (0x60 << 10) | (t4 << 5) | REG_WORK2);             /* sub w17,wt4,#0x60 */
		a64_emit(0x1A800000 | (t4 << 16) | (8 << 12) | (REG_WORK2 << 5) | t4);   /* csel wt4,w17,wt4,hi */
	}
	a64_emit(0x53000000 | (8 << 16) | (7 << 10) | (t4 << 5) | REG_WORK1);        /* lsl w16,wt4,#24 */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));                 /* tst w16,w16 : N, Z */
	a64_emit(0xD53B4200 | REG_WORK1);                                            /* mrs x16,nzcv */
	a64_emit(0x2A2003E0 | (t3 << 16) | REG_WORK2);                               /* mvn w17,wt3 */
	a64_emit(0x12000000 | (2 << 16) | (REG_WORK2 << 5) | REG_WORK2);             /* and w17,w17,#0x40000000 : old Z clear */
	a64_emit(0x0A200000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);     /* bic w16,w16,w17 : Z stays clear */
	a64_bfi_x(REG_WORK1, t1, 29, 1);                                             /* C */
	if (mode == 0) {
		a64_emit(0x0A200000 | (t2 << 16) | (t4 << 5) | REG_WORK2);               /* bic w17,wt4,wt2 */
	} else {
		a64_emit(0x0A200000 | (t4 << 16) | (t2 << 5) | REG_WORK2);               /* bic w17,wt2,wt4 */
	}
	a64_emit(0x53000000 | (7 << 16) | (7 << 10) | (REG_WORK2 << 5) | REG_WORK2); /* ubfx w17,w17,#7,#1 : V */
	a64_bfi_x(REG_WORK1, REG_WORK2, 28, 1);
	a64_emit(0x33000000 | (7 << 10) | (t4 << 5) | d);                            /* bfxil wd,wt4,#0,#8 : the result */
	a64_emit(0xD51B4200 | REG_WORK1);                                            /* msr nzcv,x16 */
}

/*
 * CHK2/CMP2: r compared with the bounds lo, hi (already sign extended, 32 bit signed).
 * mode: 1 = r is the low 8 bits, 2 = the low 16 bits (sign extended first), 0 = the whole register.
 * Z = (r == lo || r == hi), C = (r < lo || r > hi); N and V are kept.
 * On return t2 = 1 when r is within the bounds (C clear).
 */
static inline void a64_chk2(int r, int lo, int hi, int t1, int t2, int mode)
{
	if (mode == 1)
		a64_emit(0x13001C00 | (r << 5) | REG_WORK1);                          /* sxtb w16,wr */
	else if (mode == 2)
		a64_emit(0x13003C00 | (r << 5) | REG_WORK1);                          /* sxth w16,wr */
	else
		a64_emit(0x2A0003E0 | (r << 16) | REG_WORK1);                         /* mov w16,wr */
	a64_emit(0xD53B4200 | REG_WORK2);                                         /* mrs x17,nzcv : the old flags */
	a64_emit(0x6B00001F | (lo << 16) | (REG_WORK1 << 5));                     /* cmp w16,wlo */
	a64_emit(0x1A9F07E0 | (1 << 12) | t1);                                    /* cset wt1,eq */
	a64_emit(0x1A9F07E0 | (10 << 12) | t2);                                   /* cset wt2,lt */
	a64_emit(0x6B00001F | (hi << 16) | (REG_WORK1 << 5));                     /* cmp w16,whi */
	a64_emit(0x1A9F07E0 | (1 << 12) | REG_WORK1);                             /* cset w16,eq */
	a64_emit(0x2A000000 | (REG_WORK1 << 16) | (t1 << 5) | t1);                /* orr wt1,wt1,w16 : Z */
	a64_emit(0x1A9F07E0 | (13 << 12) | REG_WORK1);                            /* cset w16,gt */
	a64_emit(0x2A000000 | (REG_WORK1 << 16) | (t2 << 5) | t2);                /* orr wt2,wt2,w16 : C */
	a64_bfi_x(REG_WORK2, t1, 30, 1);                                          /* Z */
	a64_bfi_x(REG_WORK2, t2, 29, 1);                                          /* C */
	a64_emit(0xD51B4200 | REG_WORK2);                                         /* msr nzcv,x17 */
	a64_emit(0x52000000 | (t2 << 5) | t2);                                    /* eor wt2,wt2,#1 : 1 = in bounds */
}

/*
 * Bit fields in a data register (BFTST BFEXTU BFEXTS BFFFO BFCHG BFCLR BFSET BFINS), as the interpreter does.
 * kind: 0 TST, 1 EXTU, 2 EXTS, 3 FFO, 4 CHG, 5 CLR, 6 SET, 7 INS.  d = the register with the field (rewritten
 * by CHG/CLR/SET/INS), o = register with the offset, w = register with the width, dd = the register that gets the
 * result (EXT*, FFO) or provides the value (INS), t1..t4 = scratch.  Only N and Z are produced from the field,
 * C and V are cleared; the instruction never touches X.
 */
static inline void a64_bf_reg(int kind, int d, int o, int w, int dd, int t1, int t2, int t3, int t4)
{
	int A = t1, B = t2, C = t3, E = t4;
	a64_emit(0x12000000 | (0 << 16) | (4 << 10) | (o << 5) | A);                       /* and wA,wo,#31 : offset */
	a64_emit(0x51000000 | (1 << 10) | (w << 5) | B);                                   /* sub wB,ww,#1 */
	a64_emit(0x12000000 | (0 << 16) | (4 << 10) | (B << 5) | B);                       /* and wB,wB,#31 */
	a64_emit(0x11000000 | (1 << 10) | (B << 5) | B);                                   /* add wB,wB,#1 : width 1..32 */
	a64_emit(0x52800000 | (32 << 5) | REG_WORK2);                                      /* mov w17,#32 */
	a64_emit(0x4B000000 | (B << 16) | (REG_WORK2 << 5) | B);                           /* sub wB,w17,wB : S = 32 - width */
	a64_emit(0x4B0003E0 | (A << 16) | REG_WORK1);                                      /* neg w16,wA */
	a64_emit(0x1AC02C00 | (REG_WORK1 << 16) | (d << 5) | C);                           /* ror wC,wd,w16 : rotated left by the offset */
	a64_emit((kind == 2 ? 0x1AC02800 : 0x1AC02400) | (B << 16) | (C << 5) | E);       /* lsr/asr wE,wC,wB : the field */
	a64_emit(0x6A00001F | (E << 16) | (E << 5));                                       /* tst wE,wE : Z, C = V = 0 */
	a64_emit(0xD53B4200 | REG_WORK1);                                                  /* mrs x16,nzcv */
	a64_emit(0x53000000 | (31 << 16) | (31 << 10) | (C << 5) | REG_WORK2);             /* lsr w17,wC,#31 : N of the rotated value */
	a64_bfi_x(REG_WORK1, REG_WORK2, 31, 1);
	a64_emit(0xD51B4200 | REG_WORK1);                                                  /* msr nzcv,x16 */
	switch (kind) {
	case 1: case 2:
		a64_emit(0x2A0003E0 | (E << 16) | dd);                                         /* mov wdd,wE */
		break;
	case 3:
		a64_emit(0x2A0003E0 | (E << 16) | REG_WORK1);                                  /* mov w16,wE (zero extended) */
		a64_emit(0x11000000 | (32 << 10) | (B << 5) | REG_WORK2);                      /* add w17,wB,#32 */
		a64_emit(0x9AC02000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);       /* lsl x16,x16,x17 : the field at the top */
		a64_emit(0x11000000 | (31 << 10) | (B << 5) | C);                              /* add wC,wB,#31 */
		a64_emit(0xD2800000 | (1 << 5) | REG_WORK2);                                   /* mov x17,#1 */
		a64_emit(0x9AC02000 | (C << 16) | (REG_WORK2 << 5) | REG_WORK2);               /* lsl x17,x17,xC : a marker below the field */
		a64_emit(0xAA000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);       /* orr x16,x16,x17 */
		a64_emit(0xDAC01000 | (REG_WORK1 << 5) | REG_WORK1);                           /* clz x16,x16 */
		a64_emit(0x0B000000 | (REG_WORK1 << 16) | (A << 5) | dd);                      /* add wdd,wA,w16 */
		break;
	case 4: case 5: case 6: case 7:
		a64_emit(0x2A2003E0 | (31 << 16) | REG_WORK1);                                 /* mvn w16,wzr */
		a64_emit(0x1AC02400 | (B << 16) | (REG_WORK1 << 5) | REG_WORK1);               /* lsr w16,w16,wB : mask of the field */
		a64_emit(0x1AC02000 | (B << 16) | (REG_WORK1 << 5) | REG_WORK2);               /* lsl w17,w16,wB : the field in place */
		a64_emit(0x0A200000 | (REG_WORK2 << 16) | (C << 5) | C);                       /* bic wC,wC,w17 : the other bits */
		if (kind == 4)
			a64_emit(0x4A000000 | (REG_WORK1 << 16) | (E << 5) | E);                   /* eor wE,wE,w16 */
		else if (kind == 6)
			a64_emit(0x2A0003E0 | (REG_WORK1 << 16) | E);                              /* mov wE,w16 */
		else if (kind == 5)
			a64_emit(0x2A0003E0 | (31 << 16) | E);                                     /* mov wE,wzr */
		else
			a64_emit(0x0A000000 | (REG_WORK1 << 16) | (dd << 5) | E);                  /* and wE,wdd,w16 : the new field */
		a64_emit(0x1AC02000 | (B << 16) | (E << 5) | E);                               /* lsl wE,wE,wB */
		if (kind == 7)
			a64_emit(0x6A00001F | (E << 16) | (E << 5));                               /* tst wE,wE : N, Z of the inserted value */
		a64_emit(0x2A000000 | (E << 16) | (C << 5) | C);                               /* orr wC,wC,wE */
		a64_emit(0x1AC02C00 | (A << 16) | (C << 5) | d);                               /* ror wd,wC,wA : back */
		break;
	default:
		break;
	}
}

/* N and Z of a memory bit field: res = the field left aligned, f = the field right aligned */
static inline void a64_bf_flags(int res, int f)
{
	a64_emit(0x6A00001F | (f << 16) | (f << 5));                                       /* tst wf,wf */
	a64_emit(0xD53B4200 | REG_WORK1);                                                  /* mrs x16,nzcv */
	a64_emit(0x53000000 | (31 << 16) | (31 << 10) | (res << 5) | REG_WORK2);           /* lsr w17,wres,#31 */
	a64_bfi_x(REG_WORK1, REG_WORK2, 31, 1);
	a64_emit(0xD51B4200 | REG_WORK1);                                                  /* msr nzcv,x16 */
}

/* BFFFO with a constant width and offset: dd = offset + the number of leading zeros of the field f */
static inline void a64_bf_ffo(int dd, int f, int width, int offset)
{
	a64_emit(0x2A0003E0 | (f << 16) | REG_WORK1);                                      /* mov w16,wf */
	a64_emit(0xD3400000 | (((64 - (64 - width)) & 63) << 16) | ((63 - (64 - width)) << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* lsl x16,x16,#(64-width) */
	a64_emit(0xD2800000 | (1 << 5) | REG_WORK2);                                       /* mov x17,#1 */
	a64_emit(0xD3400000 | (((64 - (63 - width)) & 63) << 16) | ((63 - (63 - width)) << 10) | (REG_WORK2 << 5) | REG_WORK2);  /* lsl x17,x17,#(63-width) */
	a64_emit(0xAA000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);           /* orr x16,x16,x17 */
	a64_emit(0xDAC01000 | (REG_WORK1 << 5) | REG_WORK1);                               /* clz x16,x16 */
	a64_emit(0x11000000 | (offset << 10) | (REG_WORK1 << 5) | dd);                     /* add wdd,w16,#offset */
}

/*
 * LSL/LSR/ASR/ROL/ROR by 1 of the low 16 bits of d (the shifts of a word in memory).
 * kind: 0 LSL, 1 LSR, 2 ASR, 3 ROL, 4 ROR.  N, Z from the result, C = the bit shifted out, V = 0.
 */
static inline void a64_shift1_w(int d, int kind)
{
	int left = (kind == 0 || kind == 3);
	if (kind == 2)
		a64_emit(0x13003C00 | (d << 5) | REG_WORK1);                                  /* sxth w16,wd */
	else
		a64_emit(0x53003C00 | (d << 5) | REG_WORK1);                                  /* uxth w16,wd */
	if (left)
		a64_emit(0x53000000 | (15 << 16) | (15 << 10) | (REG_WORK1 << 5) | REG_WORK2);  /* ubfx w17,w16,#15,#1 : C */
	else
		a64_emit(0x53000000 | (0 << 16) | (0 << 10) | (REG_WORK1 << 5) | REG_WORK2);    /* ubfx w17,w16,#0,#1 : C */
	switch (kind) {
	case 0: a64_emit(0x53000000 | (31 << 16) | (30 << 10) | (REG_WORK1 << 5) | REG_WORK1); break;   /* lsl w16,w16,#1 */
	case 1: a64_emit(0x53000000 | (1 << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK1); break;    /* lsr w16,w16,#1 */
	case 2: a64_emit(0x13000000 | (1 << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK1); break;    /* asr w16,w16,#1 */
	case 3:
		a64_emit(0x2A000000 | (REG_WORK1 << 16) | (1 << 10) | (REG_WORK2 << 5) | REG_WORK1);       /* orr w16,w17,w16,lsl #1 */
		break;
	default:
		a64_emit(0x53000000 | (1 << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK1);              /* lsr w16,w16,#1 */
		a64_emit(0x2A000000 | (REG_WORK2 << 16) | (15 << 10) | (REG_WORK1 << 5) | REG_WORK1);      /* orr w16,w16,w17,lsl #15 */
		break;
	}
	a64_emit(0x33000000 | (15 << 10) | (REG_WORK1 << 5) | d);                         /* bfxil wd,w16,#0,#16 : the result */
	a64_emit(0x53000000 | (16 << 16) | (15 << 10) | (REG_WORK1 << 5) | REG_WORK1);    /* lsl w16,w16,#16 */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));                      /* tst w16,w16 : N, Z */
	a64_emit(0xD53B4200 | REG_WORK1);                                                 /* mrs x16,nzcv */
	a64_emit(0xB3400000 | (35 << 16) | (REG_WORK2 << 5) | REG_WORK1);                 /* bfi x16,x17,#29,#1 : C */
	a64_emit(0xD51B4200 | REG_WORK1);                                                 /* msr nzcv,x16 */
}

/*
 * DIVU.W / DIVS.W: d = 32 bit dividend, s = divisor (low 16 bits, never zero,
 * the zero case has already left the block), t = scratch.
 * Result and flags as the interpreter does: on overflow d is unchanged,
 * N=V=1, Z=C=0; otherwise d = rem<<16 | quot, N/Z from the 16 bit quotient,
 * V=C=0.
 */
static inline void a64_div_w(int d, int s, int t, int is_signed)
{
	if (is_signed) {
		a64_emit(0x13003C00 | (s << 5) | REG_WORK2);                              /* sxth w17,ws */
		a64_emit(0x1AC00C00 | (REG_WORK2 << 16) | (d << 5) | REG_WORK1);          /* sdiv w16,wd,w17 */
		a64_emit(0x1B008000 | (REG_WORK2 << 16) | (d << 10) | (REG_WORK1 << 5) | t); /* msub wt,w16,w17,wd */
		a64_emit(0x6B20A000 | (REG_WORK1 << 16) | (REG_WORK1 << 5) | 31);         /* cmp w16,w16,sxth: NE = overflow */
	} else {
		a64_emit(0x53003C00 | (s << 5) | REG_WORK2);                              /* uxth w17,ws */
		a64_emit(0x1AC00800 | (REG_WORK2 << 16) | (d << 5) | REG_WORK1);          /* udiv w16,wd,w17 */
		a64_emit(0x1B008000 | (REG_WORK2 << 16) | (d << 10) | (REG_WORK1 << 5) | t); /* msub wt,w16,w17,wd */
		a64_emit(0x53000000 | (16 << 16) | (31 << 10) | (REG_WORK1 << 5) | REG_WORK2); /* lsr w17,w16,#16 */
		a64_emit(0x7100001F | (REG_WORK2 << 5));                                  /* cmp w17,#0: NE = overflow */
	}
	a64_emit(0x1A9F07E0 | REG_WORK2);                                             /* cset w17,ne */
	a64_emit(0x53003C00 | (REG_WORK1 << 5) | REG_WORK1);                          /* uxth w16,w16 (quotient) */
	a64_emit(0x2A000000 | (t << 16) | (16 << 10) | (REG_WORK1 << 5) | t);         /* orr wt,w16,wt,lsl #16 */
	a64_emit(0x1A800000 | (t << 16) | (1 << 12) | (d << 5) | d);                  /* csel wd,wd,wt,ne (keep d on overflow) */
	a64_emit(0x53000000 | (16 << 16) | (15 << 10) | (REG_WORK1 << 5) | REG_WORK1); /* lsl w16,w16,#16 */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));                  /* tst w16,w16: N,Z of the quotient */
	a64_emit(0xD53B4200 | REG_WORK1);                                             /* mrs x16,nzcv */
	a64_emit(0x7100001F | (REG_WORK2 << 5));                                      /* cmp w17,#0 */
	a64_emit(0x52A00000 | (0x9000 << 5) | REG_WORK2);                             /* mov w17,#0x90000000 (N,V) */
	a64_emit(0x1A800000 | (REG_WORK1 << 16) | (1 << 12) | (REG_WORK2 << 5) | REG_WORK1); /* csel w16,w17,w16,ne */
	a64_emit(0xD51B4200 | REG_WORK1);                                             /* msr nzcv,x16 */
}

/* d = s + offset (32 bit) */
LOWFUNC_A64 raw_lea_l_brr(int d, int s, uae_u32 offset)
{
	if (offset < 4096)
		a64_emit(0x11000000 | (offset << 10) | (s << 5) | d);              /* add wd, ws, #off */
	else if ((uae_u32)(-(int32_t)offset) < 4096)
		a64_emit(0x51000000 | (((uae_u32)(-(int32_t)offset)) << 10) | (s << 5) | d); /* sub */
	else {
		a64_mov32_imm(REG_WORK1, offset);
		a64_emit(0x0B000000 | (REG_WORK1 << 16) | (s << 5) | d);
	}
}

LOWFUNC_A64 raw_push_l_r(int r)  { a64_emit(0xF81F0FE0 | r); }  /* str xr,[sp,#-16]! */
LOWFUNC_A64 raw_pop_l_r(int r)   { a64_emit(0xF84107E0 | r); }  /* ldr xr,[sp],#16 */

LOWFUNC_A64 raw_dec_sp(int off)  { if (off) a64_emit(0xD10003FF | (off << 10)); }
LOWFUNC_A64 raw_inc_sp(int off)  { if (off) a64_emit(0x910003FF | (off << 10)); }

/* the return address (x30) is the only register that must survive blocks */
/* x30 (return address) and x28 (base of the emulated memory, see below) are
 * kept on the stack across the whole chain of compiled blocks */
#define JIT_A64_MEMBASE 28
LOWFUNC_A64 raw_push_regs_to_preserve(void)
{
	a64_emit(0xA9BF7BFC);                                    /* stp x28,x30,[sp,#-16]! */
	a64_mov64_imm(JIT_A64_MEMBASE, (uae_u64)(uintptr)NATMEM_OFFSET);
}
LOWFUNC_A64 raw_pop_preserved_regs(void)    { a64_emit(0xA8C17BFC); }   /* ldp x28,x30,[sp],#16 */

LOWFUNC_A64 raw_emit_nop_filler(int nbytes)
{
	for (int i = 0; i + 3 < nbytes; i += 4)
		a64_nop();
}

/* ---- direct access to the emulated memory ----
 * Guest address (32 bit, in a w register) + x28 = host address. The 32-bit
 * register is zero-extended by 'uxtw', so no stale upper bits can leak in.
 * 'pend' is an offset the register allocator still has to add to the register
 * (lazy offsets); the memory base itself is never part of it. */
static inline int a64_guest_addr(int s, uae_u32 pend)
{
	if (!pend)
		return s;
	if (pend < 4096) {
		a64_emit(0x11000000 | (pend << 10) | (s << 5) | REG_WORK1);   /* add w16,ws,#pend */
	} else {
		a64_mov32_imm(REG_WORK2, pend);
		a64_emit(0x0B000000 | (REG_WORK2 << 16) | (s << 5) | REG_WORK1); /* add w16,ws,w17 */
	}
	return REG_WORK1;
}
#define A64_MEM_LDR_W  0xB8604800
#define A64_MEM_LDR_H  0x78604800
#define A64_MEM_LDR_B  0x38604800
#define A64_MEM_STR_W  0xB8204800
#define A64_MEM_STR_H  0x78204800
#define A64_MEM_STR_B  0x38204800
static inline void a64_mem_op(uae_u32 op, int rt, int ra)
{
	a64_emit(op | (ra << 16) | (JIT_A64_MEMBASE << 5) | rt);
}
/* bfxil wd, wn, #0, #width: replace the low bits of d, keep the rest */
static inline void a64_bfxil_low(int d, int n, int width)
{
	a64_emit(0x33000000 | ((width - 1) << 10) | (n << 5) | d);
}

LOWFUNC_A64 raw_mov_l_brR(int d, int s, uae_u32 pend)
{
	a64_mem_op(A64_MEM_LDR_W, d, a64_guest_addr(s, pend));
}
LOWFUNC_A64 raw_mov_w_brR(int d, int s, uae_u32 pend)
{
	a64_mem_op(A64_MEM_LDR_H, REG_WORK2, a64_guest_addr(s, pend));
	a64_bfxil_low(d, REG_WORK2, 16);
}
LOWFUNC_A64 raw_mov_b_brR(int d, int s, uae_u32 pend)
{
	a64_mem_op(A64_MEM_LDR_B, REG_WORK2, a64_guest_addr(s, pend));
	a64_bfxil_low(d, REG_WORK2, 8);
}
LOWFUNC_A64 raw_mov_l_bRr(int d, int s, uae_u32 pend)
{
	a64_mem_op(A64_MEM_STR_W, s, a64_guest_addr(d, pend));
}
LOWFUNC_A64 raw_mov_w_bRr(int d, int s, uae_u32 pend)
{
	a64_mem_op(A64_MEM_STR_H, s, a64_guest_addr(d, pend));
}
LOWFUNC_A64 raw_mov_b_bRr(int d, int s, uae_u32 pend)
{
	a64_mem_op(A64_MEM_STR_B, s, a64_guest_addr(d, pend));
}

/* ---- accesses through a "native address" register (guest address + low 32 bits of NATMEM_OFFSET, as
 * produced by get_n_addr): the guest address is recovered and used with the x28 base register ---- */
static inline int a64_native_addr(int d, int offset)
{
	uae_u32 c = (uae_u32)((uintptr)NATMEM_OFFSET) - (uae_u32)(int32_t)(int8_t)offset;
	a64_mov32_imm(REG_WORK2, c);
	a64_emit(0x4B000000 | (REG_WORK2 << 16) | (d << 5) | REG_WORK1);       /* sub w16,wd,w17 */
	return REG_WORK1;
}
LOWFUNC_A64 raw_mov_l_Rr(int d, int s, uae_u32 offset)  { a64_mem_op(A64_MEM_STR_W, s, a64_native_addr(d, offset)); }
LOWFUNC_A64 raw_mov_w_Rr(int d, int s, uae_u32 offset)  { a64_mem_op(A64_MEM_STR_H, s, a64_native_addr(d, offset)); }
LOWFUNC_A64 raw_mov_b_Rr(int d, int s, uae_u32 offset)  { a64_mem_op(A64_MEM_STR_B, s, a64_native_addr(d, offset)); }
LOWFUNC_A64 raw_mov_l_rR(int d, int s, uae_u32 offset)  { a64_mem_op(A64_MEM_LDR_W, d, a64_native_addr(s, offset)); }
LOWFUNC_A64 raw_mov_w_rR(int d, int s, uae_u32 offset)
{
	a64_mem_op(A64_MEM_LDR_H, REG_WORK2, a64_native_addr(s, offset));
	a64_bfxil_low(d, REG_WORK2, 16);
}
LOWFUNC_A64 raw_mov_b_rR(int d, int s, uae_u32 offset)
{
	a64_mem_op(A64_MEM_LDR_B, REG_WORK2, a64_native_addr(s, offset));
	a64_bfxil_low(d, REG_WORK2, 8);
}

/* ---- add with carry (ADDX): C has the x86 meaning (carry out of the addition) ---- */
LOWFUNC_A64 raw_adc_l(int d, int s)             { a64_emit(0x3A000000 | (s << 16) | (d << 5) | d); }   /* adcs wd,wd,ws */
static inline void a64_adcn(int d, int s, int bits)
{
	int sh = 32 - bits;
	a64_emit(0xF81F0FEF);                                                     /* str x15,[sp,#-16]! */
	a64_emit(0x1A9F07E0 | (NATIVE_CC_CC << 12) | 15);                         /* cset w15,cs   (carry in) */
	a64_emit(0x53000000 | ((bits - 1) << 10) | (d << 5) | REG_WORK1);         /* ubfx w16,wd,#0,#bits */
	a64_emit(0x53000000 | ((bits - 1) << 10) | (s << 5) | REG_WORK2);         /* ubfx w17,ws,#0,#bits */
	a64_emit(0x0B000000 | (REG_WORK2 << 16) | (REG_WORK1 << 5) | REG_WORK1);  /* add w16,w16,w17 */
	a64_emit(0x0B000000 | (15 << 16) | (REG_WORK1 << 5) | REG_WORK1);         /* add w16,w16,w15  -> r */
	a64_emit(0x4A000000 | (REG_WORK1 << 16) | (d << 5) | REG_WORK2);          /* eor w17,wd,w16 */
	a64_emit(0x4A000000 | (REG_WORK1 << 16) | (s << 5) | 15);                 /* eor w15,ws,w16 */
	a64_emit(0x0A000000 | (15 << 16) | (REG_WORK2 << 5) | REG_WORK2);         /* and w17,w17,w15 */
	a64_emit(0x53000000 | (bits - 1) << 16 | (31 << 10) | (REG_WORK2 << 5) | REG_WORK2);   /* lsr w17,w17,#(bits-1) -> V in bit 0 */
	a64_emit(0x53000000 | (bits << 16) | (bits << 10) | (REG_WORK1 << 5) | 15);            /* ubfx w15,w16,#bits,#1 -> C */
	a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);         /* bfxil wd,w16,#0,#bits */
	a64_emit(0x53000000 | (bits << 16) | ((bits - 1) << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* lsl w16,w16,#sh */
	a64_emit(0x6A00001F | (REG_WORK1 << 16) | (REG_WORK1 << 5));              /* tst w16,w16 */
	a64_emit(0xD53B4200 | REG_WORK1);                                         /* mrs x16,nzcv */
	a64_bfi_x(REG_WORK1, 15, 29, 1);                                          /* C */
	a64_bfi_x(REG_WORK1, REG_WORK2, 28, 1);                                   /* V */
	a64_emit(0xD51B4200 | REG_WORK1);                                         /* msr nzcv,x16 */
	a64_emit(0xF84107EF);                                                     /* ldr x15,[sp],#16 */
	(void)sh;
}
LOWFUNC_A64 raw_adc_w(int d, int s)             { a64_adcn(d, s, 16); }
LOWFUNC_A64 raw_adc_b(int d, int s)             { a64_adcn(d, s, 8); }
/* C := bit 'bit' of r (N, Z and V are cleared) */
LOWFUNC_A64 raw_set_carry_from_bit(int r, int bit)
{
	a64_emit(0x53000000 | (bit << 16) | (bit << 10) | (r << 5) | REG_WORK1);          /* ubfx w16,wr,#bit,#1 */
	a64_emit(0x53000000 | (3 << 16) | (2 << 10) | (REG_WORK1 << 5) | REG_WORK1);      /* lsl w16,w16,#29 */
	a64_emit(0xD51B4200 | REG_WORK1);                                                 /* msr nzcv,x16 */
}

/* d = *(uae_u32 *)(base + index * factor), base being a host address (table lookup) */
LOWFUNC_A64 raw_mov_l_rm_indexed(int d, uintptr base, int index, uae_u32 factor)
{
	a64_mov64_imm(REG_WORK1, (uae_u64)base);
	a64_emit(0x8B204000 | (index << 16) | (a64_log2_factor(factor) << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* add x16,x16,wi,uxtw #sh */
	a64_emit(0xB9400000 | (REG_WORK1 << 5) | d);                                                            /* ldr wd,[x16] */
}
/* partial register moves: only the low 16/8 bits of d change (as on x86) */
LOWFUNC_A64 raw_mov_w_rr(int d, int s)   { a64_bfxil_low(d, s, 16); }
LOWFUNC_A64 raw_mov_b_rr(int d, int s)   { a64_bfxil_low(d, s, 8); }
LOWFUNC_A64 raw_mov_w_rm(int d, uintptr mem)
{
	a64_mov64_imm(REG_WORK1, mem);
	a64_ldst_imm0(A64_LDRH, REG_WORK2, REG_WORK1);
	a64_bfxil_low(d, REG_WORK2, 16);
}
LOWFUNC_A64 raw_mov_b_rm(int d, uintptr mem)
{
	a64_mov64_imm(REG_WORK1, mem);
	a64_ldst_imm0(A64_LDRB, REG_WORK2, REG_WORK1);
	a64_bfxil_low(d, REG_WORK2, 8);
}
/* swap the bytes of the low 16 bits, keep the upper half */
LOWFUNC_A64 raw_bswap_16(int r)
{
	a64_emit(0x5AC00400 | (r << 5) | REG_WORK1);       /* rev16 w16, wr */
	a64_bfxil_low(r, REG_WORK1, 16);
}


/* ---- helpers for calling the memory bank functions ---- */
LOWFUNC_A64 raw_shrl_l_ri(int r, uae_u32 i)       /* lsr wr, wr, #i */
{
	a64_emit(0x53000000 | (i << 16) | (31 << 10) | (r << 5) | r);
}
/* d = *(uint64 *)(base + index * 8); index is a w register (zero-extended) */
LOWFUNC_A64 raw_mov_q_rm_indexed(int d, uintptr base, int index, int factor)
{
	a64_mov64_imm(REG_WORK1, base);
	a64_emit(0xF8605800 | (index << 16) | (REG_WORK1 << 5) | d);   /* ldr xd,[x16,wi,uxtw #3] */
}
/* d = *(uint64 *)(s + offset), offset multiple of 8 */
LOWFUNC_A64 raw_mov_q_rR(int d, int s, uae_u32 offset)
{
	a64_emit(0xF9400000 | ((offset / 8) << 10) | (s << 5) | d);
}

/* ---- calls and jumps ---- */

LOWFUNC_A64 raw_call(uintptr t)
{
	a64_mov64_imm(REG_WORK1, t);
	a64_blr(REG_WORK1);
}

LOWFUNC_A64 raw_call_r(int r)     { a64_blr(r); }

/* Test hook: -DA64_FORCE_FAR makes every jump to the shared stubs use the long form,
 * as on Android where the stubs are far from the code cache. */
#ifdef A64_FORCE_FAR
#define A64_JMP_NEAR(here, t) 0
#else
#define A64_JMP_NEAR(here, t) a64_in_branch_range(here, t)
#endif

LOWFUNC_A64 raw_jmp(uintptr t)
{
	uintptr here = (uintptr)get_target();
	if (A64_JMP_NEAR(here, t)) {
		a64_emit(a64_b_insn(here, t));
	} else {
		a64_mov64_imm(REG_WORK1, t);
		a64_br(REG_WORK1);
	}
}

LOWFUNC_A64 raw_jmp_r(int r)      { a64_br(r); }

/* jmp [base + r*scale] (64-bit table entries) */
LOWFUNC_A64 raw_jmp_m_indexed(uintptr base, int r, int scale)
{
	(void)scale; /* always sizeof(void *) */
	a64_mov64_imm(REG_WORK1, base);
	a64_emit(0xF8607800 | (r << 16) | (REG_WORK1 << 5) | REG_WORK1);    /* ldr x16,[x16,xr,lsl 3] */
	a64_br(REG_WORK1);
}

/* d = cc ? [base + r*scale] : d   (64-bit entries) */
LOWFUNC_A64 raw_cmov_l_rm_indexed(int d, uintptr base, int r, int scale, int cc)
{
	(void)scale;
	a64_mov64_imm(REG_WORK1, base);
	a64_emit(0xF8607800 | (r << 16) | (REG_WORK1 << 5) | REG_WORK2);    /* ldr x17,[x16,xr,lsl 3] */
	a64_emit(0x9A800000 | (d << 16) | (cc << 12) | (REG_WORK2 << 5) | d); /* csel xd,x17,xd,cc */
}

/*
 * Conditional jump to a patchable target. The x86 version emits the opcode
 * and lets the caller emit a 32-bit displacement afterwards; here the opcode
 * part is "skip the next instruction if the condition is NOT met" and the
 * caller reserves 4 bytes (one instruction) that later hold a 'b target'.
 */
/*
 * The generated code (compemu.c) uses x86 condition numbers (O NO B AE E NE
 * BE A S NS P NP L GE LE G). Our flags keep the x86 meaning of C (set after a
 * subtraction when there is a borrow, see a64_flip_carry), so most conditions
 * map to one ARM condition. A (C=0 and Z=0) and BE (C=1 or Z=1) have no
 * single ARM condition: they are done with two conditional branches, which
 * leave the flags untouched. Pseudo codes for those two:
 */
#define A64CC_X86_A   16
#define A64CC_X86_BE  17
static inline int a64_cc_x86(int cc)
{
	static const signed char t[16] = { 6, 7, 2, 3, 0, 1, A64CC_X86_BE, A64CC_X86_A,
	                                   4, 5, -1, -1, 11, 10, 13, 12 };
	if (cc < 0 || cc > 15 || t[cc] < 0)
		jit_abort("JIT AArch64: unsupported condition %d", cc);
	return t[cc];
}

LOWFUNC_A64 raw_jcc_l_oponly(int cc)
{
	if (cc == A64CC_X86_A) {
		a64_emit(0x54000000 | (3 << 5) | NATIVE_CC_CS);     /* b.cs +12 (skip) */
		a64_emit(0x54000000 | (2 << 5) | NATIVE_CC_EQ);     /* b.eq +8  (skip) */
	} else if (cc == A64CC_X86_BE) {
		a64_emit(0x54000000 | (2 << 5) | NATIVE_CC_CS);     /* b.cs +8  (to the slot) */
		a64_emit(0x54000000 | (2 << 5) | NATIVE_CC_NE);     /* b.ne +8  (skip) */
	} else
		a64_emit(0x54000000 | (2 << 5) | (cc ^ 1));         /* b.!cc +8 */
}

/* d = (cc ? 1 : 0) in the low byte; cc is an x86 condition number */
LOWFUNC_A64 raw_setcc(int d, int cc)
{
	int c = a64_cc_x86(cc);
	if (c == A64CC_X86_A) {
		a64_emit(0x1A9F07E0 | (NATIVE_CC_EQ << 12) | REG_WORK1);                 /* cset w16, ne */
		a64_emit(0x1A800000 | (REG_WORK1 << 16) | (NATIVE_CC_CS << 12) | (31 << 5) | REG_WORK1); /* csel w16,wzr,w16,cs */
	} else if (c == A64CC_X86_BE) {
		a64_emit(0x1A9F07E0 | (NATIVE_CC_NE << 12) | REG_WORK1);                 /* cset w16, eq */
		a64_mov32_imm(REG_WORK2, 1);
		a64_emit(0x1A800000 | (REG_WORK1 << 16) | (NATIVE_CC_CS << 12) | (REG_WORK2 << 5) | REG_WORK1); /* csel w16,w17,w16,cs */
	} else
		a64_emit(0x1A9F07E0 | ((c ^ 1) << 12) | REG_WORK1);                      /* cset w16, cc */
	a64_emit(0x33000000 | (7 << 10) | (REG_WORK1 << 5) | d);                      /* bfxil wd,w16,#0,#8 */
}

/* if (cc) d = s; cc is an x86 condition number */
LOWFUNC_A64 raw_cmov_l_rr(int d, int s, int cc)
{
	int c = a64_cc_x86(cc);
	if (c == A64CC_X86_A) {
		a64_emit(0x1A800000 | (s << 16) | (NATIVE_CC_CS << 12) | (d << 5) | REG_WORK2); /* csel w17,wd,ws,cs */
		a64_emit(0x1A800000 | (REG_WORK2 << 16) | (NATIVE_CC_EQ << 12) | (d << 5) | d);  /* csel wd,wd,w17,eq */
	} else if (c == A64CC_X86_BE) {
		a64_emit(0x1A800000 | (d << 16) | (NATIVE_CC_CS << 12) | (s << 5) | d);         /* csel wd,ws,wd,cs */
		a64_emit(0x1A800000 | (d << 16) | (NATIVE_CC_EQ << 12) | (s << 5) | d);         /* csel wd,ws,wd,eq */
	} else
		a64_emit(0x1A800000 | (d << 16) | (c << 12) | (s << 5) | d);                    /* csel wd,ws,wd,cc */
}

/* Conditional jump to an absolute target. The condition has to skip the WHOLE jump:
 * one instruction when the target is in range of 'b', otherwise the 5-instruction
 * far form (mov x16,#imm64 ; br x16). */
LOWFUNC_A64 a64_jcc_abs(int cc, uintptr t)
{
	uintptr here = (uintptr)get_target() + 4;
	if (A64_JMP_NEAR(here, t)) {
		raw_jcc_l_oponly(cc);
		a64_emit(a64_b_insn(here, t));
	} else {
		a64_emit(0x54000000 | (6 << 5) | (cc ^ 1));         /* b.!cc over the 5 instructions */
		a64_mov64_imm_fixed(REG_WORK1, t);
		a64_br(REG_WORK1);
	}
}

LOWFUNC_A64 raw_jl(uintptr t)  { a64_jcc_abs(NATIVE_CC_LT, t); }
LOWFUNC_A64 raw_jnz(uintptr t) { a64_jcc_abs(NATIVE_CC_NE, t); }

/* forward conditional branch with a short displacement, patched later */
static inline uae_u32 *a64_jcc_fwd(int cc)
{
	uae_u32 *p = (uae_u32 *)get_target();
	a64_emit(0x54000000 | cc);                          /* b.cc +0 */
	return p;
}

static inline void a64_patch_jcc_fwd(uae_u32 *p, uae_u8 *to)
{
	intptr d = ((intptr)to - (intptr)p) >> 2;
	*p = (*p & ~(0x7ffffu << 5)) | (((uae_u32)d & 0x7ffff) << 5);
}

/* Compact "has this code changed?" check for the entry of a block.
 * One base register for a whole run of words (ldur reaches +-255 bytes), every word
 * is compared with an immediate and the results are chained with ccmp, so the whole
 * check ends in a single b.ne. x15 is free: no 68k register is live at a block entry.
 * *chain is 0 for the first compare of the check. */
static inline void a64_smc_run(const uae_u8 *start, const uae_u8 *end, int *chain)
{
	const uae_u8 *c = start, *base = NULL;
	while (c < end) {
		int sz = (end - c >= 4) ? 4 : 2, off;
		if (!base || c - base > 252) {
			a64_mov64_imm(REG_WORK1, (uintptr)c);
			base = c;
		}
		off = (int)(c - base);
		if (sz == 4) {
			uae_u32 v;
			memcpy(&v, c, 4);
			a64_emit(0xB8400000 | ((uae_u32)(off & 0x1ff) << 12) | (REG_WORK1 << 5) | REG_WORK2); /* ldur w17,[x16,#off] */
			a64_mov32_imm(15, v);
		} else {
			uae_u16 v;
			memcpy(&v, c, 2);
			a64_emit(0x78400000 | ((uae_u32)(off & 0x1ff) << 12) | (REG_WORK1 << 5) | REG_WORK2); /* ldurh w17,[x16,#off] */
			a64_mov32_imm(15, v);
		}
		if (*chain)
			a64_emit(0x7A400000 | (15 << 16) | (REG_WORK2 << 5));   /* ccmp w17,w15,#0,eq */
		else
			a64_emit(0x6B00001F | (15 << 16) | (REG_WORK2 << 5));   /* cmp w17,w15 */
		*chain = 1;
		c += sz;
	}
}

/* b.ne fail (the code that reports a changed block, placed before the check) */
static inline void a64_smc_branch_fail(const uae_u8 *fail)
{
	intptr d = ((intptr)fail - (intptr)get_target()) >> 2;
	if (d < -(1 << 18) || d >= (1 << 18))
		jit_abort("JIT AArch64: SMC fail stub out of range");
	a64_emit(0x54000000 | (((uae_u32)d & 0x7ffff) << 5) | 1);
}

/* the 4-byte slot reserved after raw_jcc_l_oponly(); also used for the
 * direct block-to-block jumps that are patched afterwards */
static inline void emit_jmp_target(uintptr a)
{
	uintptr here = (uintptr)get_target();
	if (!a64_in_branch_range(here, a))
		jit_abort("JIT AArch64: block jump out of range");
	a64_emit(a64_b_insn(here, a));
}

/*************************************************************************
 * Flags: AArch64 has N,Z,C,V in bits 31..28 of NZCV                     *
 *************************************************************************/

/*
 * regflags.cznv keeps the layout the interpreter uses (N=15 Z=14 C=8 V=0),
 * so native NZCV is converted when it is moved to/from a register.
 */
static inline void a64_ubfx_w(int d, int n, int lsb, int width)
{
	a64_emit(0x53000000 | (lsb << 16) | ((lsb + width - 1) << 10) | (n << 5) | d);
}
static inline void a64_bfi_w(int d, int n, int lsb, int width)
{
	a64_emit(0x33000000 | (((32 - lsb) & 31) << 16) | ((width - 1) << 10) | (n << 5) | d);
}
static inline void a64_bfi_x(int d, int n, int lsb, int width)
{
	a64_emit(0xB3400000 | (((64 - lsb) & 63) << 16) | ((width - 1) << 10) | (n << 5) | d);
}

LOWFUNC_A64 raw_flags_to_reg(int r)
{
	a64_emit(0xD53B4200 | REG_WORK1);                 /* mrs x16, nzcv */
	a64_emit(0x52800000 | r);                         /* mov wr, #0 */
	a64_ubfx_w(REG_WORK2, REG_WORK1, 30, 2);          /* Z (bit0), N (bit1) */
	a64_bfi_w(r, REG_WORK2, 14, 2);
	a64_ubfx_w(REG_WORK2, REG_WORK1, 29, 1);          /* C */
	a64_bfi_w(r, REG_WORK2, 8, 1);
	a64_ubfx_w(REG_WORK2, REG_WORK1, 28, 1);          /* V */
	a64_bfi_w(r, REG_WORK2, 0, 1);
}

LOWFUNC_A64 raw_reg_to_flags(int r)
{
	a64_emit(0xD2800000 | REG_WORK1);                 /* mov x16, #0 */
	a64_ubfx_w(REG_WORK2, r, 14, 2);
	a64_bfi_x(REG_WORK1, REG_WORK2, 30, 2);
	a64_ubfx_w(REG_WORK2, r, 8, 1);
	a64_bfi_x(REG_WORK1, REG_WORK2, 29, 1);
	a64_ubfx_w(REG_WORK2, r, 0, 1);
	a64_bfi_x(REG_WORK1, REG_WORK2, 28, 1);
	a64_emit(0xD51B4200 | REG_WORK1);                 /* msr nzcv, x16 */
}

/* bt: carry := bit 'b' of r; N, Z and V are kept (the rotates test the result first) */
LOWFUNC_A64 raw_bt_l_ri(int r, int b)
{
	a64_ubfx_w(REG_WORK2, r, b & 31, 1);
	a64_emit(0xD53B4200 | REG_WORK1);                                                 /* mrs x16,nzcv */
	a64_bfi_x(REG_WORK1, REG_WORK2, 29, 1);                                           /* C := bit */
	a64_emit(0xD51B4200 | REG_WORK1);                                                 /* msr nzcv,x16 */
}

/* bts/btr/btc: carry := old bit, then set / clear / flip it. The bit index is taken mod 32. */
static inline void a64_bit_modify(int r, int bitreg, int kind)
{
	a64_emit(0x52800020 | REG_WORK2);                                                 /* mov w17,#1 */
	a64_emit(0x1AC02000 | (bitreg << 16) | (REG_WORK2 << 5) | REG_WORK2);             /* lsl w17,w17,wb */
	if (kind == 0)
		a64_emit(0x2A000000 | (REG_WORK2 << 16) | (r << 5) | r);                      /* orr wr,wr,w17 */
	else if (kind == 1)
		a64_emit(0x0A200000 | (REG_WORK2 << 16) | (r << 5) | r);                      /* bic wr,wr,w17 */
	else
		a64_emit(0x4A000000 | (REG_WORK2 << 16) | (r << 5) | r);                      /* eor wr,wr,w17 */
}
LOWFUNC_A64 raw_bts_l_rr(int r, int b) { raw_bt_l_rr(r, b); a64_bit_modify(r, b, 0); }
LOWFUNC_A64 raw_btr_l_rr(int r, int b) { raw_bt_l_rr(r, b); a64_bit_modify(r, b, 1); }
LOWFUNC_A64 raw_btc_l_rr(int r, int b) { raw_bt_l_rr(r, b); a64_bit_modify(r, b, 2); }
static inline void a64_bit_modify_ri(int r, int b, int kind)
{
	raw_bt_l_ri(r, b);
	a64_mov32_imm(REG_WORK2, 1u << (b & 31));
	a64_emit((kind == 0 ? 0x2A000000 : kind == 1 ? 0x0A200000 : 0x4A000000) | (REG_WORK2 << 16) | (r << 5) | r);
}
LOWFUNC_A64 raw_bts_l_ri(int r, int b) { a64_bit_modify_ri(r, b, 0); }
LOWFUNC_A64 raw_btr_l_ri(int r, int b) { a64_bit_modify_ri(r, b, 1); }
LOWFUNC_A64 raw_btc_l_ri(int r, int b) { a64_bit_modify_ri(r, b, 2); }

/* ---- shifts and rotates with the count in a register (x86 semantics: the count is
 * taken mod 32, so a narrow operand shifted by 8..31 gives 0 or the sign). The flags are
 * not produced: the generated code computes them itself afterwards. ---- */
static inline void a64_shift_rr(int d, int c, int kind, int bits)
{
	static const uae_u32 var[3] = { 0x1AC02000, 0x1AC02400, 0x1AC02800 };   /* lslv, lsrv, asrv */
	if (bits == 32) {
		a64_emit(var[kind] | (c << 16) | (d << 5) | d);
		return;
	}
	int src = d;
	if (kind == 1) {
		a64_emit(0x53000000 | ((bits - 1) << 10) | (d << 5) | REG_WORK1);          /* zero extend */
		src = REG_WORK1;
	} else if (kind == 2) {
		a64_emit((bits == 8 ? 0x13001C00 : 0x13003C00) | (d << 5) | REG_WORK1);    /* sxtb / sxth */
		src = REG_WORK1;
	}
	a64_emit(var[kind] | (c << 16) | (src << 5) | REG_WORK1);
	a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);              /* bfxil wd,w16,#0,#bits */
}
LOWFUNC_A64 raw_shll_l_rr(int d, int c) { a64_shift_rr(d, c, 0, 32); }
LOWFUNC_A64 raw_shll_w_rr(int d, int c) { a64_shift_rr(d, c, 0, 16); }
LOWFUNC_A64 raw_shll_b_rr(int d, int c) { a64_shift_rr(d, c, 0, 8); }
LOWFUNC_A64 raw_shrl_l_rr(int d, int c) { a64_shift_rr(d, c, 1, 32); }
LOWFUNC_A64 raw_shrl_w_rr(int d, int c) { a64_shift_rr(d, c, 1, 16); }
LOWFUNC_A64 raw_shrl_b_rr(int d, int c) { a64_shift_rr(d, c, 1, 8); }
LOWFUNC_A64 raw_shra_l_rr(int d, int c) { a64_shift_rr(d, c, 2, 32); }
LOWFUNC_A64 raw_shra_w_rr(int d, int c) { a64_shift_rr(d, c, 2, 16); }
LOWFUNC_A64 raw_shra_b_rr(int d, int c) { a64_shift_rr(d, c, 2, 8); }

/* rotate right by the low bits of register c (mod the operand width); narrow operands are
 * replicated over the 32 bits first, so that a 32 bit rotate gives the narrow result */
static inline void a64_ror_core(int d, int c, int bits)
{
	if (bits == 32) {
		a64_emit(0x1AC02C00 | (c << 16) | (d << 5) | d);                           /* ror wd,wd,wc */
		return;
	}
	a64_emit(0x53000000 | ((bits - 1) << 10) | (d << 5) | REG_WORK1);              /* zero extend */
	a64_emit(0x2A000000 | (REG_WORK1 << 16) | (bits << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* orr w16,w16,w16,lsl #bits */
	if (bits == 8)
		a64_emit(0x2A000000 | (REG_WORK1 << 16) | (16 << 10) | (REG_WORK1 << 5) | REG_WORK1);   /* ... lsl #16 */
	a64_emit(0x1AC02C00 | (c << 16) | (REG_WORK1 << 5) | REG_WORK1);               /* ror w16,w16,wc */
	a64_emit(0x33000000 | ((bits - 1) << 10) | (REG_WORK1 << 5) | d);              /* bfxil wd,w16,#0,#bits */
}
static inline void a64_rol_core(int d, int c, int bits)
{
	a64_emit(0x4B0003E0 | (c << 16) | REG_WORK2);                                  /* neg w17,wc */
	a64_ror_core(d, REG_WORK2, bits);
}
LOWFUNC_A64 raw_ror_l_rr(int d, int c) { a64_ror_core(d, c, 32); }
LOWFUNC_A64 raw_ror_w_rr(int d, int c) { a64_ror_core(d, c, 16); }
LOWFUNC_A64 raw_ror_b_rr(int d, int c) { a64_ror_core(d, c, 8); }
LOWFUNC_A64 raw_rol_l_rr(int d, int c) { a64_rol_core(d, c, 32); }
LOWFUNC_A64 raw_rol_w_rr(int d, int c) { a64_rol_core(d, c, 16); }
LOWFUNC_A64 raw_rol_b_rr(int d, int c) { a64_rol_core(d, c, 8); }
static inline void a64_rot_ri(int d, uae_u32 i, int left, int bits)
{
	if (!(i & (bits - 1)))
		return;
	a64_mov32_imm(REG_WORK2, left ? (0u - i) & 31 : i & 31);
	a64_ror_core(d, REG_WORK2, bits);
}
LOWFUNC_A64 raw_rol_b_ri(int d, uae_u32 i) { a64_rot_ri(d, i, 1, 8); }
LOWFUNC_A64 raw_rol_w_ri(int d, uae_u32 i) { a64_rot_ri(d, i, 1, 16); }
LOWFUNC_A64 raw_ror_b_ri(int d, uae_u32 i) { a64_rot_ri(d, i, 0, 8); }
LOWFUNC_A64 raw_ror_w_ri(int d, uae_u32 i) { a64_rot_ri(d, i, 0, 16); }
LOWFUNC_A64 raw_ror_l_ri(int d, uae_u32 i) { a64_rot_ri(d, i, 0, 32); }

LOWFUNC_A64 raw_test_l_ri(int d, uae_u32 i)
{
	a64_mov32_imm(REG_WORK2, i);
	a64_emit(0x6A00001F | (REG_WORK2 << 16) | (d << 5));                         /* tst wd,w17 */
}

/* 32 x 32 -> low 32 bits (MULU.W / MULS.W: the operands are extended before); no flags */
LOWFUNC_A64 raw_imul_32_32(int d, int s) { a64_emit(0x1B007C00 | (s << 16) | (d << 5) | d); }   /* mul wd,wd,ws */
LOWFUNC_A64 raw_mul_32_32(int d, int s)  { a64_emit(0x1B007C00 | (s << 16) | (d << 5) | d); }

static inline void raw_load_flagreg(uae_u32 target)
{
	raw_mov_l_rm(target, JITPTR live.state[FLAGTMP].mem);
}

static inline void raw_load_flagx(uae_u32 target)
{
	raw_mov_l_rm(target, JITPTR live.state[FLAGX].mem);
}

/*************************************************************************
 * Cache maintenance                                                     *
 *************************************************************************/

static inline void flush_cpu_icache(void *start, void *stop)
{
	__builtin___clear_cache((char *)start, (char *)stop);
}

static inline void write_jmp_target(uae_u32 *jmpaddr, cpuop_func *a)
{
	uintptr here = (uintptr)jmpaddr;
	if (!a64_in_branch_range(here, (uintptr)a))
		jit_abort("JIT AArch64: block jump out of range");
	*jmpaddr = a64_b_insn(here, (uintptr)a);
	flush_cpu_icache((void *)jmpaddr, (void *)(jmpaddr + 1));
}

/*************************************************************************
 * FPU: the AArch64 back end leaves all FPU instructions to the          *
 * interpreter for now                                                   *
 *************************************************************************/

static inline void raw_fp_init(void) { }
static inline void raw_fp_cleanup_drop(void) { }
#define A64_NO_FPU() jit_abort("JIT AArch64: native FPU code is not available")
#define raw_fflags_into_flags(...) A64_NO_FPU()
#define raw_fmov_rr(...)          A64_NO_FPU()
#define raw_fmov_rm(...)          A64_NO_FPU()
#define raw_fmov_mr(...)          A64_NO_FPU()
#define raw_fmov_ext_rm(...)      A64_NO_FPU()
#define raw_fmov_ext_mr(...)      A64_NO_FPU()
#define raw_fmov_mr_drop(...)     A64_NO_FPU()
#define raw_fmov_ext_mr_drop(...) A64_NO_FPU()

/* SIGSEGV handler for direct memory access */
#include "exception_handler_arm64.c"

/*************************************************************************
 * CPU setup                                                             *
 *************************************************************************/

static void raw_init_cpu(void)
{
	align_loops = 16;
	align_jumps = 16;
	have_cmov = true;
}

static bool target_check_bsf(void)
{
	return false;
}
