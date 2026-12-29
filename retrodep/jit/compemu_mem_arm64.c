/*
 *  compemu_mem_arm64.c - memory access of compiled code on AArch64
 *
 *  Copied from compiler/compemu_support.cpp of the master branch (from
 *  writemem_real() to get_n_addr_jmp()), #included by compemu_support.c.
 *  Copyright 2000-2002 Bernd Meyer, Gwenole Beauchesne and others.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 */

#ifndef UAE
#define UAE 1
#define A64_MEM_SET_UAE
#endif
/* generated code keeps the base of the Amiga memory in x28; this value is
 * only used for address arithmetic done by the JIT itself */
#define MEMBaseDiff ((uintptr)natmem_offset)
#define FIXED_ADDRESSING 1
#ifndef NATMEM_OFFSET
#define NATMEM_OFFSET natmem_offset
#define A64_MEM_SET_NATMEM
#endif

STATIC_INLINE int distrust_check(int value)
{
	switch (value) {
	case 0: return 0;
	case 1: return 1;
	case 2: return ((start_pc&0xF80000)==0xF80000);
	case 3: return !have_done_picasso;
	default: abort();
	}
}
#define distrust_byte() distrust_check(currprefs.comptrustbyte)
#define distrust_word() distrust_check(currprefs.comptrustword)
#define distrust_long() distrust_check(currprefs.comptrustlong)
#define distrust_addr() distrust_check(currprefs.comptrustnaddr)

/* This version assumes that it is writing *real* memory, and *will* fail
 * if that assumption is wrong! No branches, no second chances, just
 * straight go-for-it attitude */

static void writemem_real(int address, int source, int size, int tmp, int clobber)
{
	int f=tmp;

#ifdef NATMEM_OFFSET
	if (canbang) {  /* Woohoo! go directly at the memory! */
		if (clobber)
			f=source;

		switch(size) {
			case 1: mov_b_bRr(address,source,MEMBaseDiff); break;
			case 2: mov_w_rr(f,source); mid_bswap_16(f); mov_w_bRr(address,f,MEMBaseDiff); break;
			case 4: mov_l_rr(f,source); mid_bswap_32(f); mov_l_bRr(address,f,MEMBaseDiff); break;
		}
		forget_about(tmp);
		forget_about(f);
		return;
	}
#endif

#ifdef UAE
	mov_l_rr(f,address);
	shrl_l_ri(f,16);  /* The index into the baseaddr table */
	mov_l_rm_indexed(f,JITMEM(baseaddr),f,SIZEOF_VOID_P); /* FIXME: is SIZEOF_VOID_P correct? */

	if (address==source) { /* IBrowse does this! */
		if (size > 1) {
			add_l(f,address); /* f now holds the final address */
			switch (size) {
			case 2: mid_bswap_16(source); mov_w_Rr(f,source,0);
				mid_bswap_16(source); return;
			case 4: mid_bswap_32(source); mov_l_Rr(f,source,0);
				mid_bswap_32(source); return;
			}
		}
	}
	switch (size) { /* f now holds the offset */
	case 1: mov_b_mrr_indexed(address,f,1,source); break;
	case 2: mid_bswap_16(source); mov_w_mrr_indexed(address,f,1,source);
		mid_bswap_16(source); break;	   /* base, index, source */
	case 4: mid_bswap_32(source); mov_l_mrr_indexed(address,f,1,source);
		mid_bswap_32(source); break;
	}
#endif
}

#if defined(CPU_x86_64) || defined(CPU_arm64)
/* The bank and function pointers are 64-bit host pointers: they must not live
 * in a (32-bit) virtual register, where they would be truncated when spilled.
 * Look them up in the call register right before the call instead. */
static void call_bank_function(int offset)
{
#ifdef CPU_arm64
	/* the address stays in x0 (first argument), so the lookup uses x16/x17 */
	a64_emit(0x53000000 | (16 << 16) | (31 << 10) | (REG_PAR1 << 5) | REG_WORK1);   /* lsr w16,w0,#16 */
	a64_mov64_imm(REG_WORK2, JITMEM(mem_banks));
	a64_emit(0xF8605800 | (REG_WORK1 << 16) | (REG_WORK2 << 5) | REG_WORK1);        /* ldr x16,[x17,w16,uxtw #3] */
	raw_mov_q_rR(REG_WORK1, REG_WORK1, offset);
	raw_call_r(REG_WORK1);
	return;
#endif
	raw_mov_l_rr(REG_RESULT,REG_PAR1);
	raw_shrl_l_ri(REG_RESULT,16);   /* The index into the mem bank table */
	raw_mov_q_rm_indexed(REG_RESULT,JITMEM(mem_banks),REG_RESULT,SIZEOF_VOID_P);
	raw_mov_q_rR(REG_RESULT,REG_RESULT,offset);
	raw_dec_sp(STACK_SHADOW_SPACE);
	raw_call_r(REG_RESULT);
	raw_inc_sp(STACK_SHADOW_SPACE);
}
#endif

#ifdef UAE
static inline void writemem(int address, int source, int offset, int size, int tmp)
{
#if defined(CPU_x86_64) || defined(CPU_arm64)
	clobber_flags();
	remove_all_offsets();
	address=readreg_specific(address,4,REG_PAR1);
	source=readreg_specific(source,size,REG_PAR2);
	prepare_for_call_1();
	unlock2(address);
	unlock2(source);
	prepare_for_call_2();
	call_bank_function(offset);
	forget_about(tmp);
#else
	int f=tmp;

	mov_l_rr(f,address);
	shrl_l_ri(f,16);   /* The index into the mem bank table */
	mov_l_rm_indexed(f,uae_p32(mem_banks),f,SIZEOF_VOID_P); /* FIXME: is SIZEOF_VOID_P correct? */
	/* Now f holds a pointer to the actual membank */
	mov_l_rR(f,f,offset);
	/* Now f holds the address of the b/w/lput function */
	call_r_02(f,address,source,4,size);
	forget_about(tmp);
#endif
}
#endif

void writebyte(int address, int source, int tmp)
{
#ifdef UAE
	if ((special_mem & S_WRITE) || distrust_byte())
		writemem_special(address, source, 5 * SIZEOF_VOID_P, 1, tmp);
	else
#endif
		writemem_real(address,source,1,tmp,0);
}

static inline void writeword_general(int address, int source, int tmp,
	int clobber)
{
#ifdef UAE
	if ((special_mem & S_WRITE) || distrust_word())
		writemem_special(address, source, 4 * SIZEOF_VOID_P, 2, tmp);
	else
#endif
		writemem_real(address,source,2,tmp,clobber);
}

void writeword_clobber(int address, int source, int tmp)
{
	writeword_general(address,source,tmp,1);
}

void writeword(int address, int source, int tmp)
{
	writeword_general(address,source,tmp,0);
}

static inline void writelong_general(int address, int source, int tmp,
	int clobber)
{
#ifdef UAE
	if ((special_mem & S_WRITE) || distrust_long())
		writemem_special(address, source, 3 * SIZEOF_VOID_P, 4, tmp);
	else
#endif
		writemem_real(address,source,4,tmp,clobber);
}

void writelong_clobber(int address, int source, int tmp)
{
	writelong_general(address,source,tmp,1);
}

void writelong(int address, int source, int tmp)
{
	writelong_general(address,source,tmp,0);
}



/* This version assumes that it is reading *real* memory, and *will* fail
 * if that assumption is wrong! No branches, no second chances, just
 * straight go-for-it attitude */

static void readmem_real(int address, int dest, int size, int tmp)
{
	int f=tmp;

	if (size==4 && address!=dest)
		f=dest;

#ifdef NATMEM_OFFSET
	if (canbang) {  /* Woohoo! go directly at the memory! */
		switch(size) {
			case 1: mov_b_brR(dest,address,MEMBaseDiff); break;
			case 2: mov_w_brR(dest,address,MEMBaseDiff); mid_bswap_16(dest); break;
			case 4: mov_l_brR(dest,address,MEMBaseDiff); mid_bswap_32(dest); break;
		}
		forget_about(tmp);
		(void) f;
		return;
	}
#endif

#ifdef UAE
	mov_l_rr(f,address);
	shrl_l_ri(f,16);   /* The index into the baseaddr table */
	mov_l_rm_indexed(f,JITMEM(baseaddr),f,SIZEOF_VOID_P); /* FIXME: is SIZEOF_VOID_P correct? */
	/* f now holds the offset */

	switch(size) {
	case 1: mov_b_rrm_indexed(dest,address,f,1); break;
	case 2: mov_w_rrm_indexed(dest,address,f,1); mid_bswap_16(dest); break;
	case 4: mov_l_rrm_indexed(dest,address,f,1); mid_bswap_32(dest); break;
	}
	forget_about(tmp);
#endif
}



#ifdef UAE
static inline void readmem(int address, int dest, int offset, int size, int tmp)
{
#if defined(CPU_x86_64) || defined(CPU_arm64)
	clobber_flags();
	remove_all_offsets();
	if (size==4) {
		if (dest!=address)
			forget_about(dest);
	}
	else {
		tomem_c(dest);
	}
	address=readreg_specific(address,4,REG_PAR1);
	prepare_for_call_1();
	unlock2(address);
	prepare_for_call_2();
	call_bank_function(offset);

	live.nat[REG_RESULT].holds[0]=dest;
	live.nat[REG_RESULT].nholds=1;
	live.nat[REG_RESULT].touched=touchcnt++;

	live.state[dest].realreg=REG_RESULT;
	live.state[dest].realind=0;
	live.state[dest].val=0;
	live.state[dest].validsize=size;
	live.state[dest].dirtysize=size;
	set_status(dest,DIRTY);
	forget_about(tmp);
#else
	int f=tmp;

	mov_l_rr(f,address);
	shrl_l_ri(f,16);   /* The index into the mem bank table */
	mov_l_rm_indexed(f,uae_p32(mem_banks),f,SIZEOF_VOID_P); /* FIXME: is SIZEOF_VOID_P correct? */
	/* Now f holds a pointer to the actual membank */
	mov_l_rR(f,f,offset);
	/* Now f holds the address of the b/w/lget function */
	call_r_11(dest,f,address,size,4);
	forget_about(tmp);
#endif
}
#endif

void readbyte(int address, int dest, int tmp)
{
#ifdef UAE
	if ((special_mem & S_READ) || distrust_byte())
		readmem_special(address, dest, 2 * SIZEOF_VOID_P, 1, tmp);
	else
#endif
		readmem_real(address,dest,1,tmp);
}

void readword(int address, int dest, int tmp)
{
#ifdef UAE
	if ((special_mem & S_READ) || distrust_word())
		readmem_special(address, dest, 1 * SIZEOF_VOID_P, 2, tmp);
	else
#endif
		readmem_real(address,dest,2,tmp);
}

void readlong(int address, int dest, int tmp)
{
#ifdef UAE
	if ((special_mem & S_READ) || distrust_long())
		readmem_special(address, dest, 0 * SIZEOF_VOID_P, 4, tmp);
	else
#endif
		readmem_real(address,dest,4,tmp);
}

void get_n_addr(int address, int dest, int tmp)
{
#ifdef UAE
	if (special_mem || distrust_addr()) {
		/* This one might appear a bit odd... */
		readmem(address, dest, 6 * SIZEOF_VOID_P, 4, tmp);
		return;
	}
#endif

	// a is the register containing the virtual address
	// after the offset had been fetched
	int a=tmp;

	// f is the register that will contain the offset
	int f=tmp;

	// a == f == tmp if (address == dest)
	if (address!=dest) {
		a=address;
		f=dest;
	}

#ifdef NATMEM_OFFSET
	if (canbang) {
#if FIXED_ADDRESSING
		lea_l_brr(dest,address,MEMBaseDiff);
#else
# error "Only fixed addressing mode supported"
#endif
		forget_about(tmp);
		(void) f;
		(void) a;
		return;
	}
#endif

#ifdef UAE
	mov_l_rr(f,address);
	mov_l_rr(dest,address); // gb-- nop if dest==address
	shrl_l_ri(f,16);
	mov_l_rm_indexed(f,JITMEM(baseaddr),f,SIZEOF_VOID_P); /* FIXME: is SIZEOF_VOID_P correct? */
	add_l(dest,f);
	forget_about(tmp);
#endif
}

void get_n_addr_jmp(int address, int dest, int tmp)
{
#ifdef WINUAE_ARANYM
	/* For this, we need to get the same address as the rest of UAE
	 would --- otherwise we end up translating everything twice */
	get_n_addr(address,dest,tmp);
#else
	int f=tmp;
	if (address!=dest)
		f=dest;
	mov_l_rr(f,address);
	shrl_l_ri(f,16);   /* The index into the baseaddr bank table */
	mov_l_rm_indexed(dest,JITMEM(baseaddr),f,SIZEOF_VOID_P); /* FIXME: is SIZEOF_VOID_P correct? */
	add_l(dest,address);
	and_l_ri (dest, ~1);
	forget_about(tmp);
#endif
}


#ifdef A64_MEM_SET_UAE
#undef UAE
#undef A64_MEM_SET_UAE
#endif
#ifdef A64_MEM_SET_NATMEM
#undef NATMEM_OFFSET
#undef A64_MEM_SET_NATMEM
#endif
