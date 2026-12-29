/*
 *  compemu_native_arm64.c - which 68k instructions the AArch64 JIT
 *  translates, and the self-test of those translations
 *
 *  Copied from compiler/compemu_support.cpp of the master branch,
 *  #included by compemu_support.c (only with CPU_arm64).
 */

#include <stdlib.h>
#include <stdio.h>

#ifdef CPU_arm64

/* the 2021 engine has no skip_long(): leave 4 bytes to be patched later */
static inline void skip_long(void) { target += 4; }

/* sysconfig.h defines stderr as 0: write the selftest messages with write(2) */
#include <stdarg.h>
#include <unistd.h>
static void a64_msg(const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	if (write(2, buf, strlen(buf)) < 0) { }
}
#include "compemu_a64_oldset.c"   /* a64_old_enabled(): test aid PUAE_A64_OLDSET */
/*
 * Instructions translated natively by the AArch64 back end.
 * Groups are added here as their mid-level functions are implemented.
 * Group 1: long-size register/immediate forms of MOVE, OR, AND, EOR, NOT, TST.
 */
static bool a64_native_enabled(int opcode)
{
	if (getenv("PUAE_A64_NO_NATIVE"))
		return false;
	if (getenv("PUAE_A64_SKIP")) {   /* test aid: do not translate the opcodes in lo-hi (hex) */
		unsigned lo = 0, hi = 0;
		sscanf(getenv("PUAE_A64_SKIP"), "%x-%x", &lo, &hi);
		if ((unsigned)opcode >= lo && (unsigned)opcode <= hi)
			return false;
	}
	if (getenv("PUAE_A64_OLDSET"))   /* test aid: only what 9e15d4bf translated */
		return a64_old_enabled(opcode);
	if (getenv("PUAE_A64_ALL"))      /* test aid: translate everything the generic JIT can */
		return true;
	const struct instr *id = &table68k[opcode];
	{
		/* group 16: shifts and rotates of a data register, count immediate or in a register */
		bool shiftop = id->mnemo == i_ASL || id->mnemo == i_ASR || id->mnemo == i_LSL ||
		               id->mnemo == i_LSR || id->mnemo == i_ROL || id->mnemo == i_ROR;
		if (shiftop && id->dmode == Dreg && (id->smode == immi || id->smode == Dreg))
			return true;
		/* ROXL/ROXR of a data register (compemu_a64_extra.c) */
		if ((id->mnemo == i_ROXL || id->mnemo == i_ROXR) && id->dmode == Dreg && (id->smode == immi || id->smode == Dreg))
			return true;
		/* MOVE to CCR (compemu_a64_extra.c); MOVE to SR is a system instruction */
		if (id->mnemo == i_MV2SR && id->size == sz_byte &&
				(id->smode == Dreg || id->smode == imm || id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
				 id->smode == Ad16 || id->smode == Ad8r || id->smode == absw || id->smode == absl || id->smode == PC16 || id->smode == PC8r))
			return true;
		/* MULU.L / MULS.L (compemu_a64_extra.c) */
		if ((id->mnemo == i_MULL || id->mnemo == i_DIVL) && (id->dmode == Dreg || id->dmode == imm || id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi ||
				id->dmode == Ad16 || id->dmode == Ad8r || id->dmode == absw || id->dmode == absl || id->dmode == PC16 || id->dmode == PC8r))
			return true;
		/* the shifts of a word in memory (compemu_a64_extra.c) */
		if ((id->mnemo == i_ASRW || id->mnemo == i_ASLW || id->mnemo == i_LSRW || id->mnemo == i_LSLW ||
				id->mnemo == i_ROLW || id->mnemo == i_RORW || id->mnemo == i_ROXLW || id->mnemo == i_ROXRW) &&
				(id->smode == Aind || id->smode == Aipi || id->smode == Apdi || id->smode == Ad16 ||
				 id->smode == Ad8r || id->smode == absw || id->smode == absl))
			return true;
		/* TAS and CHK (compemu_a64_extra.c): CHK leaves the block through the interpreter when out of bounds */
		if (id->mnemo == i_TAS && (id->smode == Dreg || id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
				id->smode == Ad16 || id->smode == Ad8r || id->smode == absw || id->smode == absl))
			return true;
		if (id->mnemo == i_CHK && id->dmode == Dreg && (id->smode == Dreg || id->smode == imm || id->smode == Aind ||
				id->smode == Aipi || id->smode == Apdi || id->smode == Ad16 || id->smode == Ad8r || id->smode == absw ||
				id->smode == absl || id->smode == PC16 || id->smode == PC8r))
			return true;
		/* group 17: BCHG/BCLR/BSET on a data register or a simple memory operand */
		if ((id->mnemo == i_BCHG || id->mnemo == i_BCLR || id->mnemo == i_BSET) &&
				(id->smode == Dreg || id->smode == imm || id->smode == imm0 || id->smode == imm1 || id->smode == imm2) &&
				(id->dmode == Dreg || id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi ||
				 id->dmode == Ad16 || id->dmode == absw || id->dmode == absl))
			return true;
		bool anymem = id->smode == Aind || id->smode == Aipi || id->smode == Apdi || id->smode == Ad16 ||
		              id->smode == Ad8r || id->smode == absw || id->smode == absl || id->smode == PC16 || id->smode == PC8r;
		/* group 18: JMP like JSR, NEG/NOT, LINK/UNLK/PEA/NOP, MULU/MULS, MOVEM with every memory mode */
		if (id->mnemo == i_JMP && (id->smode == Aind || id->smode == absw || id->smode == absl || id->smode == Ad16 ||
				id->smode == Ad8r || id->smode == PC16 || id->smode == PC8r))
			return true;
		if ((id->mnemo == i_NEG || id->mnemo == i_NOT) &&
				(id->smode == Dreg || id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
				 id->smode == Ad16 || id->smode == absw || id->smode == absl || id->smode == Ad8r))
			return true;
		if (id->mnemo == i_LINK || id->mnemo == i_UNLK)
			return true;
		/* ABCD/SBCD Dn,Dn and -(An),-(An); NBCD */
		if ((id->mnemo == i_ABCD || id->mnemo == i_SBCD) && (id->smode == Dreg || id->smode == Apdi))
			return true;
		if (id->mnemo == i_NBCD && (id->smode == Dreg || id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
				id->smode == Ad16 || id->smode == Ad8r || id->smode == absw || id->smode == absl))
			return true;
		if (id->mnemo == i_CAS && (id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi || id->dmode == Ad16 ||
				id->dmode == Ad8r || id->dmode == absw || id->dmode == absl))
			return true;
		if (id->mnemo == i_CHK2 && (id->dmode == Aind || id->dmode == Ad16 || id->dmode == Ad8r || id->dmode == absw ||
				id->dmode == absl || id->dmode == PC16 || id->dmode == PC8r))
			return true;
		if (id->mnemo == i_BFTST || id->mnemo == i_BFEXTU || id->mnemo == i_BFCHG || id->mnemo == i_BFEXTS ||
				id->mnemo == i_BFCLR || id->mnemo == i_BFFFO || id->mnemo == i_BFSET || id->mnemo == i_BFINS) {
			/* a data register, or memory (an immediate offset and width: the others run in the interpreter) */
			if (id->dmode == Dreg)
				return true;
			if (id->dmode == Aind || id->dmode == Ad16 || id->dmode == Ad8r || id->dmode == absw || id->dmode == absl ||
					((id->mnemo == i_BFTST || id->mnemo == i_BFEXTU || id->mnemo == i_BFEXTS || id->mnemo == i_BFFFO) &&
					 (id->dmode == PC16 || id->dmode == PC8r)))
				return true;
		}
		if (id->mnemo == i_CAS2)
			return true;
		if (id->mnemo == i_PACK || id->mnemo == i_UNPK)
			return true;
		if (id->mnemo == i_MVPRM || id->mnemo == i_MVPMR)
			return true;
		if (id->mnemo == i_NOP || id->mnemo == i_TRAPcc || id->mnemo == i_TRAPV)
			return true;
		/* group 19: the rest of the integer instructions the generic JIT can translate */
		switch (id->mnemo) {
		case i_Scc: case i_NEGX: case i_SUBX: case i_ADDX: case i_CMPM: case i_EXG:
		case i_BTST: case i_BCHG: case i_BCLR: case i_BSET: case i_TST: case i_CMP:
		case i_MVMEL: case i_MVMLE: case i_RTD:
			return true;
		case i_MOVE:
			if (id->smode == Areg && id->dmode == Dreg)
				return true;
			break;
		default:
			break;
		}
		if (id->mnemo == i_PEA && anymem)
			return true;
		if ((id->mnemo == i_MULU || id->mnemo == i_MULS || id->mnemo == i_DIVU || id->mnemo == i_DIVS) && id->dmode == Dreg &&
				(id->smode == Dreg || id->smode == imm || anymem))
			return true;
		if ((id->mnemo == i_MVMEL || id->mnemo == i_MVMLE) &&
				(anymem || id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi || id->dmode == Ad16 ||
				 id->dmode == Ad8r || id->dmode == absw || id->dmode == absl))
			return true;
	}
	if (id->mnemo == i_MOVE && id->size == sz_long) {
		/* group 2: long moves between a data register and (An), (An)+, -(An) */
		bool smem = id->smode == Aind || id->smode == Aipi || id->smode == Apdi;
		bool dmem = id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi;
		if ((smem && id->dmode == Dreg) || (dmem && id->smode == Dreg))
			return true;
	}
	if (id->mnemo == i_MOVE && (id->size == sz_word || id->size == sz_byte)) {
		/* group 3: byte/word moves between Dn and (An), (An)+, -(An) */
		bool smem = id->smode == Aind || id->smode == Aipi || id->smode == Apdi;
		bool dmem = id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi;
		if ((smem && id->dmode == Dreg) || (dmem && id->smode == Dreg) || (id->smode == Dreg && id->dmode == Dreg))
			return true;
	}
	/* group 7: memory sources with all the simple addressing modes */
	{
		bool msrc = id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
		            id->smode == Ad16 || id->smode == absw || id->smode == absl;
		if (msrc && id->size != sz_byte + 99) {
			if (id->mnemo == i_CMP && id->dmode == Dreg)
				return true;
			if (id->mnemo == i_TST && id->dmode == am_unknown)
				return true;
			if (id->mnemo == i_LEA && id->dmode == Areg && (id->smode == Aind || id->smode == Ad16 || id->smode == absw || id->smode == absl))
				return true;
			if (id->mnemo == i_MOVE && id->dmode == Dreg)
				return true;
		}
		if (id->mnemo == i_TST && id->dmode == am_unknown && id->smode == Dreg)
			return true;
	}
	if (id->mnemo == i_BTST && (id->smode == Dreg || id->smode == imm || id->smode == imm0 || id->smode == imm1 || id->smode == imm2) &&
			(id->dmode == Dreg || id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi ||
			 id->dmode == Ad16 || id->dmode == absw || id->dmode == absl))
		return true;                      /* group 8: BTST */
	if (id->mnemo == i_DBcc)
		return true;                      /* group 9: DBcc (ends the block like Bcc) */
	if (id->mnemo == i_Bcc)
		return true;                      /* group 6: Bcc / BRA (condition mapping tested separately) */
	if (id->mnemo == i_CLR && id->smode == Dreg)
		return true;                      /* group 4: CLR Dn (all sizes) */
	if (id->mnemo == i_ADD && id->size == sz_long && id->dmode == Dreg &&
			(id->smode == Dreg || id->smode == Areg || id->smode == imm || id->smode == immi))
		return true;                      /* group 4: ADD.L / ADDQ.L to Dn */
	if ((id->mnemo == i_SUB || id->mnemo == i_CMP) && id->dmode == Dreg &&
			(id->smode == Dreg || id->smode == imm || id->smode == immi ||
			 (id->smode == Areg && id->size != sz_byte)))
		return true;                      /* group 5: SUB/SUBQ/CMP to Dn, all sizes */
	/* group 10: AND/OR/EOR/ADD with register or immediate source, all sizes */
	if (id->dmode == Dreg && (id->smode == Dreg || id->smode == imm || id->smode == immi)) {
		if (id->mnemo == i_AND || id->mnemo == i_OR || id->mnemo == i_EOR)
			return id->smode == Dreg || id->smode == imm;
		if (id->mnemo == i_ADD)
			return true;
	}
	if (id->mnemo == i_ADD && id->dmode == Dreg && id->smode == Areg && id->size == sz_word)
		return true;
	/* group 12: LSL/LSR/ASR with an immediate count on a data register */
	if ((id->mnemo == i_LSL || id->mnemo == i_LSR || id->mnemo == i_ASR) && id->smode == immi && id->dmode == Dreg)
		return true;
	if (id->mnemo == i_RTS || id->mnemo == i_BSR)
		return true;                      /* control flow: end the block like Bcc */
	if (id->mnemo == i_JSR && (id->smode == Aind || id->smode == absw || id->smode == absl || id->smode == Ad16 ||
			id->smode == Ad8r || id->smode == PC16 || id->smode == PC8r))
		return true;
	if (id->mnemo == i_MOVE && id->dmode == Dreg && id->smode == imm)
		return true;                      /* MOVE #imm,Dn, all sizes */
	if (id->mnemo == i_SWAP && id->smode == Dreg)
		return true;                      /* group 13: SWAP */
	{
		/* group 14: any simple memory addressing mode (including (d8,An,Xn)) */
		bool msrcx = id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
		             id->smode == Ad16 || id->smode == absw || id->smode == absl || id->smode == Ad8r ||
		             id->smode == PC16 || id->smode == PC8r;
		bool mdstx = id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi ||
		             id->dmode == Ad16 || id->dmode == absw || id->dmode == absl || id->dmode == Ad8r;
		if (msrcx && id->dmode == Dreg &&
				(id->mnemo == i_MOVE || id->mnemo == i_CMP || id->mnemo == i_ADD || id->mnemo == i_SUB ||
				 id->mnemo == i_AND || id->mnemo == i_OR))
			return true;
		if (msrcx && id->dmode == Areg && (id->mnemo == i_ADDA || id->mnemo == i_SUBA || id->mnemo == i_MOVEA || id->mnemo == i_CMPA))
			return true;
		if (msrcx && id->mnemo == i_TST && id->dmode == am_unknown)
			return true;
		if ((id->smode == Ad8r || id->smode == PC16 || id->smode == PC8r) && id->mnemo == i_LEA && id->dmode == Areg)
			return true;
		if (id->mnemo == i_MOVE && mdstx && (id->smode == Dreg || id->smode == imm || msrcx ||
				(id->smode == Areg && id->size != sz_byte)))
			return true;
	}
	{
		/* group 15: EXT, Scc, CLR on memory, ALU with immediate/register source on memory, MOVEM */
		bool mdsty = id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi ||
		             id->dmode == Ad16 || id->dmode == absw || id->dmode == absl || id->dmode == Ad8r;
		if (id->mnemo == i_EXT && id->smode == Dreg)
			return true;
		if (id->mnemo == i_Scc && id->smode == Dreg)
			return true;
		if (id->mnemo == i_CLR && (id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
				id->smode == Ad16 || id->smode == absw || id->smode == absl || id->smode == Ad8r))
			return true;
		if ((id->mnemo == i_ADD || id->mnemo == i_SUB || id->mnemo == i_AND || id->mnemo == i_OR ||
				id->mnemo == i_EOR || id->mnemo == i_CMP) && mdsty &&
				(id->smode == Dreg || id->smode == imm || id->smode == immi))
			return true;
		if ((id->mnemo == i_MVMLE || id->mnemo == i_MVMEL) && (id->dmode == Aind || id->dmode == Aipi || id->dmode == Apdi))
			return true;
		if (id->mnemo == i_ADDX && id->smode == Dreg && id->dmode == Dreg)
			return true;
	}
	/* group 11: ADDA/SUBA/MOVEA/CMPA (no flags except CMPA) */
	if ((id->mnemo == i_ADDA || id->mnemo == i_SUBA || id->mnemo == i_MOVEA || id->mnemo == i_CMPA) && id->dmode == Areg &&
			(id->smode == Dreg || id->smode == Areg || id->smode == imm || id->smode == immi ||
			 id->smode == Aind || id->smode == Aipi || id->smode == Apdi ||
			 id->smode == Ad16 || id->smode == absw || id->smode == absl))
		return true;
	if (id->size != sz_long)
		return false;
	switch (id->mnemo) {
	case i_MOVE:
		return id->dmode == Dreg && (id->smode == Dreg || id->smode == Areg || id->smode == imm || id->smode == immi);
	case i_OR:
	case i_AND:
	case i_EOR:
		return id->smode == Dreg && id->dmode == Dreg;
	case i_NOT:
	case i_TST:
		return id->smode == Dreg;
	default:
		return false;
	}
}
#endif


#ifdef CPU_arm64
#include <sys/mman.h>
/*
 * Self-test of the natively translated instructions (PUAE_A64_SELFTEST=1).
 * For every opcode the back end translates, a one-instruction block is
 * generated and run on random register/flag values; the result is compared
 * with what the interpreter produces for the same instruction.
 */
static uae_u32 a64_rnd_state = 0x12345678;
static uae_u32 a64_rnd(void)
{
	a64_rnd_state ^= a64_rnd_state << 13;
	a64_rnd_state ^= a64_rnd_state >> 17;
	a64_rnd_state ^= a64_rnd_state << 5;
	return a64_rnd_state;
}

static uae_u32 a64_rnd_value(void)
{
	static const uae_u32 special[] = { 0, 1, 0x7fffffff, 0x80000000, 0xffffffff, 0x80, 0xff, 0xffffff80, 0x8000, 0xffff, 0xffff8000 };
	uae_u32 r = a64_rnd();
	if ((r & 7) == 0)
		return special[(r >> 3) % (sizeof(special) / sizeof(special[0]))];
	return a64_rnd();
}


/* Memory access self-test: reads and writes of 1/2/4 bytes through the
 * direct-access path, with plain, lazy-offset and constant addresses. */
static int a64_selftest_mem(uae_u8 *code, int slow)
{
	int cases = 0, fails = 0, shown = 0;
	uae_u8 *base = (uae_u8 *)NATMEM_OFFSET;
	a64_msg("A64 SELFTEST mem%s: canbang=%d base=%p\n", slow ? " (slow path)" : "", (int)canbang, (void *)base);
	a64_msg("A64 SELFTEST mem: bank at 10000 = %s baseaddr=%p base+10000=%p\n", get_mem_bank(0x10000).name, (void *)get_mem_bank(0x10000).baseaddr, (void *)(base + 0x10000));
	for (int size = 1; size <= 4; size <<= 1) {
		for (int write = 0; write < 2; write++) {
			for (int variant = 0; variant < 3; variant++) { /* 0 plain, 1 lazy offset, 2 constant address */
				for (int c = 0; c < 200; c++) {
					uae_u32 addr = 0x10000 + (a64_rnd() & 0xfff0) + (a64_rnd() & 3);
					static const uae_u32 ks[] = { 0, 1, 2, 4, 100, 5000 };
					uae_u32 k = variant == 1 ? ks[a64_rnd() % 6] : 0;
					uae_u8 pat[8], before[8];
					for (int i = 0; i < 8; i++) pat[i] = a64_rnd();
					memcpy(base + addr, pat, 8);
					memcpy(before, pat, 8);
					uae_u32 d1 = a64_rnd_value(), d2 = a64_rnd_value();
					for (int i = 0; i < 16; i++) regs.regs[i] = a64_rnd_value();
					regs.regs[8] = addr - k;
					regs.regs[1] = d1;
					regs.regs[2] = d2;
					uae_u32 a0_in = regs.regs[8];

					set_target(code);
					raw_push_regs_to_preserve();  /* like the real entry stub: loads x28 */
					special_mem = slow ? (S_READ | S_WRITE) : 0;
					needed_flags = 0x1f;
					init_comp();
					if (variant == 2)
						mov_l_ri(8, addr);
					else if (k)
						add_l_ri(8, k);
					uae_u8 scratchie = S1;
					if (!write) {
						int src = scratchie++;
						if (size == 4) { readlong(8, src, scratchie); mov_l_rr(1, src); }
						else if (size == 2) { readword(8, src, scratchie); mov_w_rr(1, src); }
						else { readbyte(8, src, scratchie); mov_b_rr(1, src); }
					} else {
						if (size == 4) writelong(8, 2, scratchie);
						else if (size == 2) writeword(8, 2, scratchie);
						else writebyte(8, 2, scratchie);
					}
					freescratch();
					flush(1);
					raw_pop_preserved_regs();
					a64_ret();
					flush_cpu_icache(code, get_target_noopt());
					((void (*)(void))code)();

					cases++;
					bool bad = false;
					uae_u32 exp_d1 = d1;
					uae_u8 exp_mem[8]; memcpy(exp_mem, before, 8);
					if (!write) {
						uae_u32 v = size == 4 ? (before[0] << 24 | before[1] << 16 | before[2] << 8 | before[3])
							: size == 2 ? (before[0] << 8 | before[1]) : before[0];
						exp_d1 = size == 4 ? v : size == 2 ? ((d1 & 0xffff0000) | v) : ((d1 & 0xffffff00) | v);
					} else {
						for (int i = 0; i < size; i++)
							exp_mem[i] = (d2 >> (8 * (size - 1 - i))) & 255;
					}
					uae_u32 exp_a0 = variant == 2 ? addr : addr; /* pending offset must be resolved at flush */
					if (regs.regs[1] != exp_d1 || memcmp(base + addr, exp_mem, 8) != 0 || regs.regs[2] != d2)
						bad = true;
					if (variant != 2 && regs.regs[8] != exp_a0)
						bad = true;
					if (bad) {
						fails++;
						if (shown < 12) {
							shown++;
							a64_msg("A64 SELFTEST MEM FAIL size=%d %s variant=%d addr=%08x k=%u: D1 %08x (exp %08x) A0 %08x (exp %08x) mem %02x%02x%02x%02x (exp %02x%02x%02x%02x)\n",
								size, write ? "write" : "read", variant, addr, k, regs.regs[1], exp_d1, regs.regs[8], exp_a0,
								base[addr], base[addr+1], base[addr+2], base[addr+3], exp_mem[0], exp_mem[1], exp_mem[2], exp_mem[3]);
						}
					}
					(void)a0_in;
				}
			}
		}
	}
	a64_msg("A64 SELFTEST mem%s: %d cases, %d failures\n", slow ? " (slow path)" : "", cases, fails);
	return fails;
}

/* Fault handler self-test: access a page that is made inaccessible, in an
 * area served by a bank that does not use the emulated memory. The signal
 * handler must complete the access through the bank functions and resume
 * after the faulting instruction. */
static int a64_selftest_fault(void)
{
	int cases = 0, fails = 0;
	uae_u8 *base = (uae_u8 *)NATMEM_OFFSET;
	uae_u32 page = 0;
	for (uae_u32 a = 0x00C80000; a < 0x01000000; a += 4096) {
		addrbank *ab = &get_mem_bank(a);
		if (ab->baseaddr == NULL && (a < 0xD00000 || a >= 0xDF0000 + 0x10000 ) && a != 0xBFE000 && !(a >= 0xBF0000 && a < 0xC00000) && !(a >= 0xDC0000 && a < 0xE00000)) { page = a; break; }
	}
	if (!page) {
		a64_msg("A64 SELFTEST fault: no suitable bank found, skipped\n");
		return 0;
	}
	a64_msg("A64 SELFTEST fault: page %08x bank %s\n", page, get_mem_bank(page).name);
	uae_u8 *code = compiled_code;
	uae_u8 *saved_ccp = current_compile_p;
	for (int size = 1; size <= 4; size <<= 1) {
		for (int write = 0; write < 2; write++) {
			uae_u32 addr = page + 0x100 + (size == 4 ? 0 : 0) ;
			uae_u32 d1 = 0xA5A5A5A5, d2 = 0x11223344, d3 = 0;
			for (int i = 0; i < 16; i++) regs.regs[i] = 0x5a5a0000 + i;
			regs.regs[8] = addr; regs.regs[1] = d1; regs.regs[2] = d2; regs.regs[3] = 0;
			set_target(code);
			raw_push_regs_to_preserve();
			special_mem = 0;
			needed_flags = 0x1f;
			init_comp();
			uae_u8 scratchie = S1;
			if (!write) {
				int src = scratchie++;
				if (size == 4) { readlong(8, src, scratchie); mov_l_rr(1, src); }
				else if (size == 2) { readword(8, src, scratchie); mov_w_rr(1, src); }
				else { readbyte(8, src, scratchie); mov_b_rr(1, src); }
			} else {
				if (size == 4) writelong(8, 2, scratchie);
				else if (size == 2) writeword(8, 2, scratchie);
				else writebyte(8, 2, scratchie);
			}
			mov_l_ri(3, 0x600DF00D);   /* must be executed after the faulting access */
			freescratch();
			flush(1);
			raw_pop_preserved_regs();
			a64_ret();
			flush_cpu_icache(code, get_target_noopt());
			current_compile_p = get_target_noopt();

			uae_u32 exp = 0;
			if (!write) {
				uae_u32 v = size == 4 ? get_long(addr) : size == 2 ? get_word(addr) : get_byte(addr);
				exp = size == 4 ? v : size == 2 ? ((d1 & 0xffff0000) | (v & 0xffff)) : ((d1 & 0xffffff00) | (v & 0xff));
			} else exp = d1;
			mprotect(base + page, 4096, PROT_NONE);
			((void (*)(void))code)();
			mprotect(base + page, 4096, PROT_READ | PROT_WRITE);
			cases++;
			/* the 2021 dummy bank returns a floating-bus value that changes with every
			 * access: for reads only check that the fault was survived */
			if ((write && regs.regs[1] != exp) || regs.regs[3] != 0x600DF00D || regs.regs[8] != addr) {
				fails++;
				a64_msg("A64 SELFTEST FAULT FAIL size=%d %s: D1 %08x (exp %08x) D3 %08x A0 %08x\n",
					size, write ? "write" : "read", regs.regs[1], exp, regs.regs[3], regs.regs[8]);
			}
			(void)d3;
		}
	}
	current_compile_p = saved_ccp;
	a64_msg("A64 SELFTEST fault: %d cases, %d failures\n", cases, fails);
	return fails;
}

#define A64_TM_BASE 0x4000
#define A64_TM_SIZE 0x14000
static uae_u8 a64_tm_ref[A64_TM_SIZE], a64_tm_out[2][A64_TM_SIZE];

/* Condition mapping self-test: for every x86 condition number used by the
 * generated code and every N/Z/C/V combination (x86 meaning of C), check
 * setcc, cmov and the patchable conditional jump against the truth table. */
static int a64_selftest_cc(uae_u8 *code)
{
	int cases = 0, fails = 0;
	static const int ccs[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15 };
	for (int f = 0; f < 16; f++) {
		bool V = f & 1, C = f & 2, Z = f & 4, N = f & 8;
		uae_u32 cznv = (V ? 1 : 0) | (C ? 0x100 : 0) | (Z ? 0x4000 : 0) | (N ? 0x8000 : 0);
		for (unsigned ci = 0; ci < sizeof ccs / sizeof ccs[0]; ci++) {
			int cc = ccs[ci];
			bool e = false;
			switch (cc) {
			case 0: e = V; break;           case 1: e = !V; break;
			case 2: e = C; break;           case 3: e = !C; break;
			case 4: e = Z; break;           case 5: e = !Z; break;
			case 6: e = C || Z; break;      case 7: e = !C && !Z; break;
			case 8: e = N; break;           case 9: e = !N; break;
			case 12: e = N != V; break;     case 13: e = N == V; break;
			case 14: e = Z || (N != V); break;
			case 15: e = !Z && (N == V); break;
			}
			set_target(code);
			raw_push_regs_to_preserve();
			raw_mov_l_ri(0, cznv);
			raw_mov_l_ri(1, 0x11223344);
			raw_mov_l_ri(2, 0xAAAA0001);
			raw_mov_l_ri(3, 0xBBBB0002);
			raw_reg_to_flags(0);
			raw_setcc(1, cc);                 /* x1 low byte = cc ? 1 : 0 */
			raw_cmov_l_rr(2, 3, cc);          /* x2 = cc ? x3 : x2 */
			raw_jcc_l_oponly(a64_cc_x86(cc));
			uae_u8 *slot = get_target();
			skip_long();
			a64_emit(0x52800004);             /* mov w4,#0 */
			uae_u8 *b_end = get_target();
			skip_long();
			uae_u8 *l_true = get_target();
			a64_emit(0x52800024);             /* mov w4,#1 */
			uae_u8 *end = get_target();
			*(uae_u32 *)slot = a64_b_insn((uintptr)slot, (uintptr)l_true);
			*(uae_u32 *)b_end = a64_b_insn((uintptr)b_end, (uintptr)end);
			/* store results where we can see them */
			raw_mov_l_mr((uintptr)&regs.regs[1], 1);
			raw_mov_l_mr((uintptr)&regs.regs[2], 2);
			raw_mov_l_mr((uintptr)&regs.regs[4], 4);
			raw_pop_preserved_regs();
			a64_ret();
			flush_cpu_icache(code, get_target_noopt());
			((void (*)(void))code)();
			cases++;
			bool ok = (regs.regs[1] == 0x11223300u + (e ? 1 : 0)) &&
			          (regs.regs[2] == (e ? 0xBBBB0002u : 0xAAAA0001u)) &&
			          (regs.regs[4] == (e ? 1u : 0u));
			if (!ok) {
				fails++;
				a64_msg("A64 SELFTEST CC FAIL cc=%d NZCV=%d%d%d%d exp=%d set=%08x cmov=%08x jcc=%u\n",
					cc, N, Z, C, V, e, regs.regs[1], regs.regs[2], regs.regs[4]);
			}
		}
	}
	a64_msg("A64 SELFTEST cc: %d cases, %d failures\n", cases, fails);
	return fails;
}

/*
 * Tries to translate every accepted opcode once. The 2021 compemu.c needs
 * some midfuncs the master's one does not: whatever hits a piece that is not
 * ported is dropped and keeps running in the interpreter.
 */
static void a64_probe(void)
{
	uae_u8 *code = (uae_u8 *)mmap(NULL, 65536, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (code == (uae_u8 *)MAP_FAILED)
		return;
	static uae_u8 pbuf[16] __attribute__((aligned(16)));
	struct regstruct saved_regs = regs;
	uae_u8 *saved_target = get_target_noopt();
	int ok = 0, dropped = 0;
	for (uae_u32 real = 0; real < 65536; real++) {
		uae_u32 op = real;
		if (!compfunctbl[op] && !nfcompfunctbl[op])
			continue;
		bool bad = false;
		for (int variant = 0; variant < 2 && !bad; variant++) {
			compop_func *cf = variant == 0 ? compfunctbl[op] : nfcompfunctbl[op];
			if (!cf)
				continue;
			pbuf[0] = real >> 8; pbuf[1] = real & 255;
			pbuf[2] = 0; pbuf[3] = 8; pbuf[4] = 0; pbuf[5] = 0;
			a64_probing = 1;
			if (setjmp(a64_probe_jb) == 0) {
				set_target(code);
				raw_push_regs_to_preserve();
				comp_pc_p = pbuf;
				start_pc = 0x10000;
				start_pc_p = pbuf;
				m68k_pc_offset = 0;
				needed_flags = variant == 0 ? 0x1f : 0;
				special_mem = 0;
				needflags = 0;   /* a drop in the middle of start/end_needflags leaves it set */
				init_comp();
				cf(real);
				next_pc_p = 0;
				m68k_pc_offset = 0;
			} else {
				bad = true;
				if (getenv("PUAE_A64_PROBE"))
					a64_msg("A64 PROBE drop %04x (%s): %s\n", real, variant == 0 ? "flags" : "noflags", a64_probe_msg);
			}
			a64_probing = 0;
		}
		if (bad) {
			compfunctbl[op] = nfcompfunctbl[op] = NULL;
			dropped++;
		} else
			ok++;
	}
	regs = saved_regs;
	needflags = 0;
	set_target(saved_target);
	munmap(code, 65536);
	if (getenv("PUAE_A64_PROBE"))
		a64_msg("A64 PROBE: %d opcodes translate, %d dropped\n", ok, dropped);
	if (getenv("PUAE_A64_MISSING")) {
		for (uae_u32 op = 0; op < 65536; op++) {
			if (compfunctbl[op] || table68k[op].mnemo == i_ILLG)
				continue;
			const char *nm = "?";
			for (int f = 0; lookuptab[f].name[0]; f++)
				if (lookuptab[f].mnemo == table68k[op].mnemo) { nm = lookuptab[f].name; break; }
			a64_msg("A64 MISSING %04x %s\n", op, nm);
		}
	}
	if (getenv("PUAE_A64_LIST")) {
		for (uae_u32 op = 0; op < 65536; op++) {
			if (!compfunctbl[op])
				continue;
			const char *nm = "?";
			for (int f = 0; lookuptab[f].name[0]; f++)
				if (lookuptab[f].mnemo == table68k[op].mnemo) { nm = lookuptab[f].name; break; }
			a64_msg("A64 OP %04x %s %d %d %d\n", op, nm, (int)table68k[op].size, (int)table68k[op].smode, (int)table68k[op].dmode);
		}
	}
}

/*
 * Bit fields in memory with an immediate offset and width (the interpreter does the other ones):
 * the same reads, masks and writes as get_bitfield()/put_bitfield() in newcpu.c, with the
 * constants worked out here, when the block is compiled.
 * kind: 0 TST, 1 EXTU, 2 EXTS, 3 FFO, 4 CHG, 5 CLR, 6 SET, 7 INS; dsta = register with the address,
 * sc = first free scratch register.
 */
static void a64_bf_mem(int kind, uae_u32 extra, int dsta, int sc)
{
	int offset = (extra >> 6) & 0x1f;
	int width = (((int)(extra & 0xffff) - 1) & 0x1f) + 1;
	int dd = (extra >> 12) & 7;
	uae_u32 mask = 0xffffffffu << (32 - width);
	int o = offset & 7;
	int n = (o + width + 7) >> 3;
	int a = sc++, t0 = sc++, t1 = sc++, res = sc++, bd0 = sc++, bd1 = sc++, f = sc++, tmp = sc++;

	lea_l_brr(a, dsta, offset >> 3);
	switch (n) {
	case 1:
		readbyte(a, t0, tmp); zero_extend_8_rr(t0, t0);
		mov_l_rr(res, t0); shll_l_ri(res, 24 + o);
		mov_l_rr(bd0, t0); and_l_ri(bd0, ~(mask >> (24 + o)));
		break;
	case 2:
		readword(a, t0, tmp); zero_extend_16_rr(t0, t0);
		mov_l_rr(res, t0); shll_l_ri(res, 16 + o);
		mov_l_rr(bd0, t0); and_l_ri(bd0, ~(mask >> (16 + o)));
		break;
	case 3:
		readword(a, t0, tmp); zero_extend_16_rr(t0, t0);
		mov_l_rr(res, t0); shll_l_ri(res, 16 + o);
		mov_l_rr(bd0, t0); and_l_ri(bd0, ~(mask >> (16 + o)));
		lea_l_brr(tmp, a, 2);
		readbyte(tmp, t1, f); zero_extend_8_rr(t1, t1);
		mov_l_rr(f, t1); shll_l_ri(f, 8 + o); or_l(res, f);
		mov_l_rr(bd1, t1); and_l_ri(bd1, ~(mask >> (8 + o)));
		break;
	case 4:
		readlong(a, t0, tmp);
		mov_l_rr(res, t0); if (o) shll_l_ri(res, o);
		mov_l_rr(bd0, t0); and_l_ri(bd0, ~(mask >> o));
		break;
	default:
		readlong(a, t0, tmp);
		mov_l_rr(res, t0); if (o) shll_l_ri(res, o);
		mov_l_rr(bd0, t0); and_l_ri(bd0, ~(mask >> o));
		lea_l_brr(tmp, a, 4);
		readbyte(tmp, t1, f); zero_extend_8_rr(t1, t1);
		mov_l_rr(f, t1); shrl_l_ri(f, 8 - o); or_l(res, f);
		mov_l_rr(bd1, t1); and_l_ri(bd1, ~(mask << (8 - o)));
		break;
	}
	/* the field, right aligned */
	if (kind == 2) {
		mov_l_rr(f, res);
		if (32 - width) shra_l_ri(f, 32 - width);
	} else {
		mov_l_rr(f, res);
		if (32 - width) shrl_l_ri(f, 32 - width);
	}
	if (kind != 7) {
		/* the flags are computed from the unsigned field, as the interpreter does */
		if (kind == 2) {
			mov_l_rr(t0, res);
			if (32 - width) shrl_l_ri(t0, 32 - width);
			bf_flags(res, t0);
		} else
			bf_flags(res, f);
		live_flags();
	}
	switch (kind) {
	case 1: case 2:
		mov_l_rr(dd, f);
		return;
	case 3:
		bf_ffo(dd, f, width, offset);
		return;
	case 0:
		return;
	}
	/* CHG / CLR / SET / INS: the new field value goes back */
	{
		uae_u32 m = 0xffffffffu >> (32 - width);
		int nf = t0, v = res, a2 = t1, offset2 = o + width;
		if (kind == 4) {
			mov_l_rr(nf, f); mov_l_ri(tmp, m); xor_l(nf, tmp);
		} else if (kind == 5) {
			mov_l_ri(nf, 0);
		} else if (kind == 6) {
			mov_l_ri(nf, m);
		} else {
			mov_l_rr(nf, dd); and_l_ri(nf, m);
			mov_l_rr(tmp, nf);
			if (32 - width) shll_l_ri(tmp, 32 - width);
			start_needflags(); test_l_rr(tmp, tmp); live_flags(); end_needflags();
		}
		switch ((offset2 + 7) >> 3) {
		case 1:
			mov_l_rr(v, nf); shll_l_ri(v, 8 - offset2); or_l(v, bd0);
			writebyte(a, v, tmp);
			break;
		case 2:
			mov_l_rr(v, nf); shll_l_ri(v, 16 - offset2); or_l(v, bd0);
			writeword(a, v, tmp);
			break;
		case 3:
			mov_l_rr(v, nf); shrl_l_ri(v, offset2 - 16); or_l(v, bd0);
			writeword(a, v, tmp);
			mov_l_rr(v, nf); shll_l_ri(v, 24 - offset2); or_l(v, bd1);
			lea_l_brr(a2, a, 2);
			writebyte(a2, v, tmp);
			break;
		case 4:
			mov_l_rr(v, nf); shll_l_ri(v, 32 - offset2); or_l(v, bd0);
			writelong(a, v, tmp);
			break;
		default:
			mov_l_rr(v, nf); shrl_l_ri(v, offset2 - 32); or_l(v, bd0);
			writelong(a, v, tmp);
			mov_l_rr(v, nf); shll_l_ri(v, 40 - offset2); or_l(v, bd1);
			lea_l_brr(a2, a, 4);
			writebyte(a2, v, tmp);
			break;
		}
	}
}

/*
 * DIVU.W / DIVS.W with a zero divisor: the translation leaves the block through
 * the interpreter, which takes exception 5.  Compare registers, PC and the
 * exception frame in memory with what the interpreter alone does.
 */
static int a64_selftest_div0(uae_u8 *code)
{
	static uae_u8 buf[16] __attribute__((aligned(16)));
	uae_u8 *save_pdn = popall_do_nothing;
	int cases = 0, fails = 0;

	/* the place a block is left through: restore the registers and return */
	set_target(code + 16384);
	uae_u8 *leave = get_target_noopt();
	raw_pop_preserved_regs();
	a64_ret();
	flush_cpu_icache(leave, get_target_noopt());
	popall_do_nothing = leave;
	uae_u32 save_vec = get_long(0x14);
	uae_u32 save_vec7 = get_long(0x1c);
	put_long(0x14, 0x10200);                  /* exception 5 vector: somewhere in chip RAM */
	put_long(0x1c, 0x10200);                  /* exception 7 (TRAPcc, TRAPV) */

	if (!x_put_long) {
		a64_msg("A64 SELFTEST div0: interpreter not set up\n");
		return 1;
	}
	for (int k = 0; k < 17; k++) {
		/* DIVU/DIVS D1,D0 and DIVU/DIVS (A1),D0; DIVL.L D1,D0 and (A1),D0; CHK.W and CHK.L D1,D0;
		 * TRAPcc (always, never, with the condition true and false; with an operand) and TRAPV, V set and clear */
		static const uae_u16 ops[17] = { 0x80c1, 0x81c1, 0x80d1, 0x81d1, 0x4c41, 0x4c51, 0x4181, 0x4101,
		                                 0x50fc, 0x51fc, 0x56fc, 0x57fc, 0x50fa, 0x50fb, 0x4e76, 0x4e76, 0x02d1 };
		static const uae_u32 flg[17] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 };
		uae_u32 real = ops[k];
		for (int c = 0; c < 8; c++) {
			uae_u32 in_regs[16];
			uae_u32 out_regs[2][16], out_pc[2];
			buf[0] = real >> 8; buf[1] = real & 255;
			buf[2] = 0x08; buf[3] = 0x00;         /* DIVL: signed, Dq = Dr = D0 */
			for (int j = 0; j < 16; j++) in_regs[j] = a64_rnd_value();
			for (int j = 8; j < 16; j++) in_regs[j] = 0x10100 + (a64_rnd() & 0x3ff0);
			in_regs[1] &= 0xffff0000;              /* D1.w = 0 */
			if (real == 0x4c41) in_regs[1] = 0;
			if (real == 0x4181) { in_regs[1] = 0x7fff; in_regs[0] = 0x8000; }          /* D0.w < 0 */
			if (real == 0x4101) { in_regs[1] = 0x7fffffff; in_regs[0] = 0x80000000; }  /* D0 < 0 */
			in_regs[9] = 0x10100 + (a64_rnd() & 0x3ff0);
			for (int j = 0; j < A64_TM_SIZE; j++) a64_tm_ref[j] = (j >= 0x10140 - A64_TM_BASE && j < 0x10150 - A64_TM_BASE) ? 0 : a64_rnd();
			/* (A1) must read a zero word too */
			in_regs[9] = 0x10100 + 0x40;
			for (int pass = 0; pass < 2; pass++) {
				if (getenv("PUAE_A64_SELFTRACE")) a64_msg("A64 div0 op=%04x c=%d pass=%d\n", real, c, pass);
				memcpy((uae_u8 *)NATMEM_OFFSET + A64_TM_BASE, a64_tm_ref, A64_TM_SIZE);
				for (int j = 0; j < 16; j++) regs.regs[j] = in_regs[j];
				regflags.cznv = flg[k];
				regflags.x = 0;
				regs.pc_p = regs.pc_oldp = buf;
				regs.pc = 0x10000;
				if (pass == 0) {
										cpufunctbl[real](real);
				} else {
					set_target(code);
					raw_push_regs_to_preserve();
					comp_pc_p = buf;
					start_pc = 0x10000;
					start_pc_p = buf;
					m68k_pc_offset = 0;
					needed_flags = 0x1f;
					special_mem = 0;
					init_comp();
					failure = 0;
					compfunctbl[real](real);
					freescratch();
					flush(1);
					raw_pop_preserved_regs();
					a64_ret();
					flush_cpu_icache(code, get_target_noopt());
					((void (*)(void))code)();
				}
				memcpy(a64_tm_out[pass], (uae_u8 *)NATMEM_OFFSET + A64_TM_BASE, A64_TM_SIZE);
				for (int j = 0; j < 16; j++) out_regs[pass][j] = regs.regs[j];
				out_pc[pass] = m68k_getpc();
			}
			cases++;
			bool notrap = (k == 9 || k == 11 || k == 15);   /* the translation leaves the PC to the end of the block */
			bool bad = (!notrap && out_pc[0] != out_pc[1]) || memcmp(a64_tm_out[0], a64_tm_out[1], A64_TM_SIZE) != 0;
			for (int j = 0; j < 16; j++)
				if (out_regs[0][j] != out_regs[1][j]) bad = true;
			if (bad) {
				fails++;
				a64_msg("A64 SELFTEST div0 FAIL op=%04x pc interp=%08x native=%08x A1=%08x word=%04x\n", real, out_pc[0], out_pc[1], in_regs[9], (unsigned)get_word(in_regs[9]));
				for (int j = 0; j < 16; j++)
					if (out_regs[0][j] != out_regs[1][j])
						a64_msg("   %c%d in=%08x interp=%08x native=%08x\n", j < 8 ? 'D' : 'A', j & 7, in_regs[j], out_regs[0][j], out_regs[1][j]);
				for (int j = 0; j < A64_TM_SIZE; j++)
					if (a64_tm_out[0][j] != a64_tm_out[1][j]) {
						a64_msg("   memory differs at +%x: interp=%02x native=%02x\n", j, a64_tm_out[0][j], a64_tm_out[1][j]);
						break;
					}
			}
		}
	}
	popall_do_nothing = save_pdn;
	put_long(0x14, save_vec);
	put_long(0x1c, save_vec7);
	a64_msg("A64 SELFTEST div0: %d cases, %d failures\n", cases, fails);
	return fails;
}

/*
 * The interpreter can only take an exception once the CPU has been set up, which
 * is after build_comp(): so this part of the selftest runs from the first
 * compile_block().  It borrows the machine for a moment and gives everything back.
 */
static void a64_selftest_late(void)
{
	static int done;
	if (done || !getenv("PUAE_A64_SELFTEST"))
		return;
	done = 1;
	uae_u8 *code = (uae_u8 *)mmap(NULL, 65536, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (code == (uae_u8 *)MAP_FAILED)
		return;
	struct regstruct saved_regs = regs;
	uae_u32 saved_cznv = regflags.cznv, saved_x = regflags.x;
	uae_u8 *saved_target = get_target_noopt();
	uae_u8 *saved_pc_p = comp_pc_p;
	static uae_u8 mem_save[A64_TM_SIZE];
	memcpy(mem_save, (uae_u8 *)NATMEM_OFFSET + A64_TM_BASE, A64_TM_SIZE);
	a64_selftest_div0(code);
	memcpy((uae_u8 *)NATMEM_OFFSET + A64_TM_BASE, mem_save, A64_TM_SIZE);
	regs = saved_regs;
	regflags.cznv = saved_cznv;
	regflags.x = saved_x;
	comp_pc_p = saved_pc_p;
	set_target(saved_target);
	munmap(code, 65536);
}

static void a64_selftest(void)
{
	if (!getenv("PUAE_A64_SELFTEST"))
		return;
	uae_u8 *code = (uae_u8 *)mmap(NULL, 65536, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (code == (uae_u8 *)MAP_FAILED) {
		a64_msg("A64 SELFTEST: cannot allocate code buffer\n");
		return;
	}
	static uae_u8 buf[16] __attribute__((aligned(16)));
	struct regstruct saved_regs = regs;
	uae_u32 saved_cznv = regflags.cznv, saved_x = regflags.x;
	uae_u8 *saved_target = get_target_noopt();
	int ops = 0, cases = 0, fails = 0, shown = 0;
	int CASES_PER_OP = 8;
	if (getenv("PUAE_A64_SELFTEST_CASES"))
		CASES_PER_OP = atoi(getenv("PUAE_A64_SELFTEST_CASES"));

	int branch_compiled = 0;
	uae_u32 st_lo = 0, st_hi = 65535;
	if (getenv("PUAE_A64_SELFTEST_RANGE"))
		sscanf(getenv("PUAE_A64_SELFTEST_RANGE"), "%x-%x", &st_lo, &st_hi);
	bool st_trace = getenv("PUAE_A64_SELFTRACE") != NULL;
	for (uae_u32 real = st_lo; real <= st_hi; real++) {
		if (st_trace && compfunctbl[real])
			a64_msg("A64 SELFTEST op %04x\n", real);
		buf[0] = real >> 8; buf[1] = real & 255;
		uae_u32 op = real;
		if (table68k[op].mnemo == i_ILLG || cpufunctbl[real] == cpufunctbl[0xffff]) {
			if (compfunctbl[op] && getenv("PUAE_A64_PROBE"))
				a64_msg("A64 SELFTEST: %04x is illegal for the interpreter but has a translation\n", real);
			continue;
		}
		if (table68k[op].mnemo == i_TRAPcc || table68k[op].mnemo == i_TRAPV)
			continue;   /* they take an exception: tested by a64_selftest_div0() */
		if (table68k[op].mnemo == i_Bcc || table68k[op].mnemo == i_DBcc || table68k[op].mnemo == i_RTS ||
				table68k[op].mnemo == i_BSR || table68k[op].mnemo == i_JSR || table68k[op].mnemo == i_JMP || table68k[op].mnemo == i_RTD) {
			/* these end the block, so they cannot be compared one by one; at least
			 * compile each once, to find translation functions that are missing */
			if (compfunctbl[op]) {
				static uae_u8 bbuf[16] __attribute__((aligned(16)));
				bbuf[0] = real >> 8; bbuf[1] = real & 255;
				bbuf[2] = 0; bbuf[3] = 8; bbuf[4] = 0; bbuf[5] = 0;
				set_target(code);
				comp_pc_p = bbuf;
				needed_flags = 0x1f;
				init_comp();
				compfunctbl[op](real);
				next_pc_p = 0;
				m68k_pc_offset = 0;
				branch_compiled++;
			}
			continue;
		}   /* branches end the block: covered by the condition test and the real runs */
		for (int variant = 0; variant < 2; variant++) {
			bool ff = (variant == 0);
			compop_func *cf = ff ? compfunctbl[op] : nfcompfunctbl[op];
			if (!cf)
				continue;
			if (variant == 0)
				ops++;
			for (int c = 0; c < CASES_PER_OP; c++) {
				uae_u32 in_regs[16], in_cznv, in_x;
				for (int k = 0; k < 16; k++) in_regs[k] = a64_rnd_value();
				const struct instr *tid = &table68k[op];
				bool memop = tid->mnemo == i_LINK || tid->mnemo == i_UNLK || (tid->smode >= Aind && tid->smode <= Apdi) || (tid->dmode >= Aind && tid->dmode <= Apdi) ||
					             tid->smode == Ad16 || tid->smode == absw || tid->smode == absl ||
					             tid->dmode == Ad16 || tid->dmode == absw || tid->dmode == absl ||
					             tid->smode == Ad8r || tid->dmode == Ad8r || tid->smode == PC16 || tid->smode == PC8r || tid->dmode == PC16 || tid->dmode == PC8r;
				if (memop) {
					/* address registers point into chip RAM (aligned, with room around) */
					for (int k = 8; k < 16; k++)
						in_regs[k] = 0x10100 + (a64_rnd() & 0x3ff0);
					for (int k = 0; k < A64_TM_SIZE; k++) a64_tm_ref[k] = a64_rnd();
				}
				if (tid->mnemo == i_DIVU || tid->mnemo == i_DIVS || tid->mnemo == i_DIVL) {
					/* a zero divisor is exception 5, out of the translated code: keep it out */
					for (int k = 0; k < 8; k++) in_regs[k] |= 1;
					if (memop) for (int k = 0; k < A64_TM_SIZE; k++) a64_tm_ref[k] |= 1;
				}
				if (tid->mnemo == i_CHK) {
					/* out of bounds is exception 6, out of the translated code: keep it in bounds */
					if (tid->smode == Dreg) in_regs[real & 7] = 0x00007fff;
					if (memop) for (int k = 0; k < A64_TM_SIZE; k++) a64_tm_ref[k] = 0x7f;
				}
				if (tid->mnemo == i_CAS && (a64_rnd() & 1)) {
					/* compare equal: Dc = D0, Du = D1, the memory is all zero */
					in_regs[0] = 0;
					if (memop) for (int k = 0; k < A64_TM_SIZE; k++) a64_tm_ref[k] = 0;
				}
				in_cznv = a64_rnd() & 0xC101;
				if (tid->smode == Dreg && (tid->mnemo == i_ASL || tid->mnemo == i_ASR || tid->mnemo == i_LSL ||
						tid->mnemo == i_LSR || tid->mnemo == i_ROL || tid->mnemo == i_ROR)) {
					/* every eighth case: a shift count of 0 (C cleared, X unchanged) */
					int cr = (real >> 9) & 7;
					if ((a64_rnd() & 7) == 0)
						in_regs[cr] &= ~63;
				}
				in_x = a64_rnd() & 1;
				uae_u32 rimm = a64_rnd_value();
				buf[2] = rimm >> 24; buf[3] = rimm >> 16; buf[4] = rimm >> 8; buf[5] = rimm;
				if (tid->mnemo == i_CAS) { buf[2] = 0; buf[3] = 0x40; }
				if (tid->mnemo == i_CAS2) {
					/* (A0),(A1): Dc1=D2 Dc2=D3 Du1=D4 Du2=D5; the memory equals Dc1 and/or Dc2 in some cases */
					uae_u32 ext = (8u << 28) | (2 << 16) | (4 << 22) | (9 << 12) | (5 << 6) | 3;
					buf[2] = ext >> 24; buf[3] = ext >> 16; buf[4] = ext >> 8; buf[5] = ext;
					in_regs[8] = 0x10100 + 0x40;
					in_regs[9] = 0x10100 + 0x80;
					int eq = a64_rnd() & 3;
					for (int k = 0; k < A64_TM_SIZE; k++) a64_tm_ref[k] = a64_rnd();
					int o1 = in_regs[8] - A64_TM_BASE, o2 = in_regs[9] - A64_TM_BASE;
					uae_u32 v1 = in_regs[2], v2 = in_regs[3];
					if (tid->size == sz_word) { v1 <<= 16; v2 <<= 16; }
					if (eq & 1) for (int k = 0; k < (tid->size == sz_word ? 2 : 4); k++) a64_tm_ref[o1 + k] = v1 >> (24 - 8 * k);
					if (eq & 2) for (int k = 0; k < (tid->size == sz_word ? 2 : 4); k++) a64_tm_ref[o2 + k] = v2 >> (24 - 8 * k);
				}

				if (tid->mnemo == i_CHK2) buf[2] &= ~0x08;   /* CMP2: no exception */
				if (tid->mnemo >= i_BFTST && tid->mnemo <= i_BFINS && tid->dmode != Dreg && (c & 1)) {
					buf[2] &= ~0x08; buf[3] &= ~0x20;   /* immediate offset and width: the translated form */
				}
				if (tid->mnemo >= i_BFTST && tid->mnemo <= i_BFINS && tid->dmode != Dreg) {
					/* a register offset stays near the test memory (the interpreter would read anywhere) */
					int orf = (((buf[2] << 8) | buf[3]) >> 6) & 7;
					in_regs[orf] = (in_regs[orf] & 0x3f) - 0x10;
				}   /* Dc = D0, Du = D1 */
				if (tid->mnemo == i_DIVU || tid->mnemo == i_DIVS) buf[3] |= 1;
				if (tid->mnemo == i_CHK && tid->smode == imm) { buf[2] = 0x7f; buf[3] = 0xff; if (tid->size == sz_long) { buf[4] = 0xff; buf[5] = 0xff; } }
				/* extension words that hold an address / displacement must point into the test memory */
				int didx = -1;
				if (tid->dmode == Ad16 || tid->dmode == absw || tid->dmode == absl || tid->dmode == Ad8r || tid->dmode == PC16 || tid->dmode == PC8r) {
					int off = 2;
					if (tid->mnemo == i_MULL || tid->mnemo == i_DIVL) off += 2;   /* the extension word of MULL comes first */
					else if (tid->smode == imm) off += (tid->size == sz_long) ? 4 : 2;
					else if (tid->smode == imm0 || tid->smode == imm1 || tid->smode == Ad16 || tid->smode == absw || tid->smode == Ad8r || tid->smode == PC16 || tid->smode == PC8r) off += 2;
					else if (tid->smode == imm2 || tid->smode == absl) off += 4;
					if (tid->dmode == Ad8r || tid->dmode == PC8r) {
						/* brief extension word: index register other than the base registers, small value */
						int baseA = (tid->mnemo == i_MOVE) ? ((real >> 9) & 7) : (real & 7);
						int srcA = real & 7;
						int idx;
						do { idx = a64_rnd() & 15; } while (idx == 8 + baseA || (tid->smode >= Aind && tid->smode <= Ad8r && idx == 8 + srcA));
						didx = idx;
						bool lng = a64_rnd() & 1;
						in_regs[idx] = lng ? (uae_u32)((int)(a64_rnd() % 64) - 32) : ((a64_rnd() & 0xffff0000) | (((int)(a64_rnd() % 64) - 32) & 0xffff));
						uae_u32 ext = (idx << 12) | (lng ? 0x800 : 0) | ((a64_rnd() & 3) << 9) | (a64_rnd() & 0xff);
						buf[off] = ext >> 8; buf[off + 1] = ext;
					} else
					if (tid->dmode == Ad16 || tid->dmode == PC16) {
						uae_u32 d = ((a64_rnd() % 0x200) - 0x100) & ~1u;
						buf[off] = d >> 8; buf[off + 1] = d;
					} else if (tid->dmode == absw) {
						uae_u32 a = 0x4100 + (a64_rnd() & 0x3ef0);
						buf[off] = a >> 8; buf[off + 1] = a;
					} else {
						uae_u32 a = 0x10100 + (a64_rnd() & 0x3ff0);
						buf[off] = a >> 24; buf[off + 1] = a >> 16; buf[off + 2] = a >> 8; buf[off + 3] = a;
					}
				}
				if (tid->smode == Ad8r || tid->smode == PC8r) {
					int srcA = real & 7;
					int idx;
					do { idx = a64_rnd() & 15; } while (idx == didx || idx == 8 + srcA || (idx == 15 && tid->mnemo == i_PEA) || (tid->dmode >= Aind && tid->dmode <= Ad8r && idx == 8 + ((tid->mnemo == i_MOVE) ? ((real >> 9) & 7) : (real & 7))));
					bool lng = a64_rnd() & 1;
					in_regs[idx] = lng ? (uae_u32)((int)(a64_rnd() % 64) - 32) : ((a64_rnd() & 0xffff0000) | (((int)(a64_rnd() % 64) - 32) & 0xffff));
					uae_u32 ext = (idx << 12) | (lng ? 0x800 : 0) | ((a64_rnd() & 3) << 9) | (a64_rnd() & 0xff);
					buf[2] = ext >> 8; buf[3] = ext;
				} else if (tid->smode == Ad16 || tid->smode == PC16) {
					uae_u32 d = ((a64_rnd() % 0x200) - 0x100) & ~1u;
					buf[2] = d >> 8; buf[3] = d;
				} else if (tid->smode == absw) {
					uae_u32 a = 0x4100 + (a64_rnd() & 0x3ef0);
					buf[2] = a >> 8; buf[3] = a;
				} else if (tid->smode == absl) {
					uae_u32 a = 0x10100 + (a64_rnd() & 0x3ff0);
					buf[2] = a >> 24; buf[3] = a >> 16; buf[4] = a >> 8; buf[5] = a;
				}
				if (tid->mnemo == i_CHK) in_regs[(real >> 9) & 7] = a64_rnd() & 0xff;   /* after the index registers were chosen */
				uae_u32 out_regs[2][16], out_cznv[2], out_x[2];
				bool compfail = false;

				if (st_trace)
					a64_msg("A64 case op=%04x v=%d c=%d ext=%02x%02x%02x%02x A0=%08x A6=%08x D0=%08x\n", real, variant, c, buf[2], buf[3], buf[4], buf[5], in_regs[8], in_regs[14], in_regs[0]);
				for (int pass = 0; pass < 2; pass++) {
					if (memop) memcpy((uae_u8 *)NATMEM_OFFSET + A64_TM_BASE, a64_tm_ref, A64_TM_SIZE);
					for (int k = 0; k < 16; k++) regs.regs[k] = in_regs[k];
					regflags.cznv = in_cznv;
					regflags.x = in_x << FLAGBIT_X;
					if (pass == 0) {
						/* reference: the interpreter */
						regs.pc_p = regs.pc_oldp = buf;
						regs.pc = 0x10000;
						cpuop_func *f = cpufunctbl[real] /* flags are only compared for the "ff" variant */;
						f(real);
					} else {
						/* natively translated one-instruction block */
						set_target(code);
						raw_push_regs_to_preserve();  /* like the real entry stub: loads x28 */
						comp_pc_p = buf;
						start_pc = 0x10000;
						start_pc_p = buf;
						m68k_pc_offset = 0;
						needed_flags = ff ? 0x1f : 0;
						special_mem = (memop && (c & 1)) ? (S_READ | S_WRITE) : 0;  /* odd cases: slow path */
						init_comp();
						failure = 0;
						cf(op);
						if (failure)
							compfail = true;   /* the real JIT runs the interpreter for this one */
						freescratch();
						if (!ff)
							dont_care_flags();
						flush(1);
						raw_pop_preserved_regs();
						a64_ret();
						flush_cpu_icache(code, get_target_noopt());
						if (getenv("PUAE_A64_TRACE"))
							a64_msg("A64 RUN %04x %s c=%d\n", real, ff ? "ff" : "nf", c);
						((void (*)(void))code)();
					}
					if (memop) memcpy(a64_tm_out[pass], (uae_u8 *)NATMEM_OFFSET + A64_TM_BASE, A64_TM_SIZE);
					for (int k = 0; k < 16; k++) out_regs[pass][k] = regs.regs[k];
					out_cznv[pass] = regflags.cznv & 0xC101;
					out_x[pass] = (regflags.x >> FLAGBIT_X) & 1;
				}

				if (compfail)
					continue;
				cases++;
				bool bad = false;
				for (int k = 0; k < 16; k++)
					if (out_regs[0][k] != out_regs[1][k]) bad = true;
				if (memop && memcmp(a64_tm_out[0], a64_tm_out[1], A64_TM_SIZE) != 0) { bad = true; a64_msg("   memory differs\n"); }
				if (ff && (out_cznv[0] != out_cznv[1] || out_x[0] != out_x[1])) bad = true;
				if (bad) {
					fails++;
					if (shown < (getenv("PUAE_A64_SELFSHOW") ? 100000 : 20)) {
						shown++;
						a64_msg("A64 SELFTEST FAIL op=%04x (%s) imm=%08x in_cznv=%04x\n", real, ff ? "flags" : "noflags", rimm, in_cznv);
						if (getenv("PUAE_A64_SELFSHOW"))
							a64_msg("   in D0=%08x D1=%08x D2=%08x D3=%08x D4=%08x D5=%08x D6=%08x D7=%08x x=%d\n", in_regs[0], in_regs[1], in_regs[2], in_regs[3], in_regs[4], in_regs[5], in_regs[6], in_regs[7], (int)in_x);
						for (int k = 0; k < 16; k++)
							if (out_regs[0][k] != out_regs[1][k])
								a64_msg("   %c%d in=%08x interp=%08x native=%08x\n", k < 8 ? 'D' : 'A', k & 7, in_regs[k], out_regs[0][k], out_regs[1][k]);
						if (ff)
							a64_msg("   cznv interp=%04x native=%04x  x interp=%d native=%d\n", out_cznv[0], out_cznv[1], out_x[0], out_x[1]);
					}
				}
			}
		}
	}
	a64_msg("A64 SELFTEST: %d opcodes, %d cases, %d failures (+%d branch opcodes compiled)\n", ops, cases, fails, branch_compiled);
	fails += a64_selftest_mem(code, 0);
	fails += a64_selftest_mem(code, 1);
	fails += a64_selftest_fault();
	fails += a64_selftest_cc(code);
	jit_log("<JIT compiler> : A64 selftest: %d opcodes, %d cases, %d failures", ops, cases, fails);
	regs = saved_regs;
	regflags.cznv = saved_cznv;
	regflags.x = saved_x;
	set_target(saved_target);
	munmap(code, 65536);
}
#endif

