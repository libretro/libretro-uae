/*
 *  compemu_midfunc_arm64.c - mid-level JIT functions for AArch64 (skeleton)
 *
 *  Every function of the mid-level API (same list as the x86 back end) is
 *  declared here. For now they are placeholders: the AArch64 JIT starts with
 *  all 68k instructions handled by the interpreter; native translation is
 *  added group by group by replacing these stubs.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 */

#define A64_NOT_IMPL(name) do { a64_abort("midfunc %s not implemented", #name); } while (0)

/* these are plain state management and never emit code on their own */

MIDFUNC(2,bt_l_ri,(RR4 r, IMM i))
{
	CLOBBER_BT;
	r=readreg(r,4);
	raw_bt_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,bt_l_rr,(RR4 r, RR4 b)) /* This is defined as only affecting C */
{
	CLOBBER_BT;
	r=readreg(r,4);
	b=readreg(b,4);
	raw_bt_l_rr(r,b);
	unlock2(r);
	unlock2(b);
}

MIDFUNC(2,btc_l_ri,(RW4 r, IMM i))
{
	CLOBBER_BT;
	r=rmw(r,4,4);
	raw_btc_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,btc_l_rr,(RW4 r, RR4 b))
{
	CLOBBER_BT;
	b=readreg(b,4);
	r=rmw(r,4,4);
	raw_btc_l_rr(r,b);
	unlock2(r);
	unlock2(b);
}

MIDFUNC(2,bts_l_ri,(RW4 r, IMM i))
{
	CLOBBER_BT;
	r=rmw(r,4,4);
	raw_bts_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,bts_l_rr,(RW4 r, RR4 b))
{
	CLOBBER_BT;
	b=readreg(b,4);
	r=rmw(r,4,4);
	raw_bts_l_rr(r,b);
	unlock2(r);
	unlock2(b);
}

MIDFUNC(2,btr_l_ri,(RW4 r, IMM i))
{
	CLOBBER_BT;
	r=rmw(r,4,4);
	raw_btr_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,btr_l_rr,(RW4 r, RR4 b))
{
	CLOBBER_BT;
	b=readreg(b,4);
	r=rmw(r,4,4);
	raw_btr_l_rr(r,b);
	unlock2(r);
	unlock2(b);
}

MIDFUNC(2,mov_l_rm,(W4 d, MEMADDR s))
{
	CLOBBER_MOV;
	d=writereg(d,4);
	raw_mov_l_rm(d,s);
	unlock2(d);
}

MIDFUNC(0,call_r,(RR4 r))
{
	A64_NOT_IMPL(call_r);
}

MIDFUNC(0,sub_l_mi,(MEMADDR d, IMM s))
{
	A64_NOT_IMPL(sub_l_mi);
}

MIDFUNC(2,mov_l_mi,(MEMADDR d, IMM s))
{
	CLOBBER_MOV;
	raw_mov_l_mi(d,s) ;
}

MIDFUNC(2,mov_w_mi,(MEMADDR d, IMM s))
{
	CLOBBER_MOV;
	raw_mov_w_mi(d,s) ;
}

MIDFUNC(2,mov_b_mi,(MEMADDR d, IMM s))
{
	CLOBBER_MOV;
	raw_mov_b_mi(d,s) ;
}

MIDFUNC(2,rol_b_ri,(RW1 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_ROL;
	r=rmw(r,1,1);
	raw_rol_b_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,rol_w_ri,(RW2 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_ROL;
	r=rmw(r,2,2);
	raw_rol_w_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,rol_l_ri,(RW4 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_ROL;
	r=rmw(r,4,4);
	raw_rol_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,rol_l_rr,(RW4 d, RR1 r))
{
	CLOBBER_ROL;
	r=readreg(r,1);
	d=rmw(d,4,4);
	raw_rol_l_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,rol_w_rr,(RW2 d, RR1 r))
{
	CLOBBER_ROL;
	r=readreg(r,1);
	d=rmw(d,2,2);
	raw_rol_w_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,rol_b_rr,(RW1 d, RR1 r))
{
	CLOBBER_ROL;
	r=readreg(r,1);
	d=rmw(d,1,1);
	raw_rol_b_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shll_l_rr,(RW4 d, RR1 r))
{
	CLOBBER_SHLL;
	r=readreg(r,1);
	d=rmw(d,4,4);
	raw_shll_l_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shll_w_rr,(RW2 d, RR1 r))
{
	CLOBBER_SHLL;
	r=readreg(r,1);
	d=rmw(d,2,2);
	raw_shll_w_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shll_b_rr,(RW1 d, RR1 r))
{
	CLOBBER_SHLL;
	r=readreg(r,1);
	d=rmw(d,1,1);
	raw_shll_b_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,ror_b_ri,(RR1 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_ROL;
	r=rmw(r,1,1);
	raw_ror_b_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,ror_w_ri,(RR2 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_ROL;
	r=rmw(r,2,2);
	raw_ror_w_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,ror_l_ri,(RR4 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_ROL;
	r=rmw(r,4,4);
	raw_ror_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,ror_l_rr,(RR4 d, RR1 r))
{
	CLOBBER_ROL;
	r=readreg(r,1);
	d=rmw(d,4,4);
	raw_ror_l_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,ror_w_rr,(RR2 d, RR1 r))
{
	CLOBBER_ROL;
	r=readreg(r,1);
	d=rmw(d,2,2);
	raw_ror_w_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,ror_b_rr,(RR1 d, RR1 r))
{
	CLOBBER_ROL;
	r=readreg(r,1);
	d=rmw(d,1,1);
	raw_ror_b_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shrl_l_rr,(RW4 d, RR1 r))
{
	CLOBBER_SHRL;
	r=readreg(r,1);
	d=rmw(d,4,4);
	raw_shrl_l_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shrl_w_rr,(RW2 d, RR1 r))
{
	CLOBBER_SHRL;
	r=readreg(r,1);
	d=rmw(d,2,2);
	raw_shrl_w_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shrl_b_rr,(RW1 d, RR1 r))
{
	CLOBBER_SHRL;
	r=readreg(r,1);
	d=rmw(d,1,1);
	raw_shrl_b_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shra_l_rr,(RW4 d, RR1 r))
{
	CLOBBER_SHRA;
	r=readreg(r,1);
	d=rmw(d,4,4);
	raw_shra_l_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shra_w_rr,(RW2 d, RR1 r))
{
	CLOBBER_SHRA;
	r=readreg(r,1);
	d=rmw(d,2,2);
	raw_shra_w_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shra_b_rr,(RW1 d, RR1 r))
{
	CLOBBER_SHRA;
	r=readreg(r,1);
	d=rmw(d,1,1);
	raw_shra_b_rr(d,r);
	unlock2(r);
	unlock2(d);
}

MIDFUNC(2,shll_l_ri,(RW4 r, IMM i))
{
	if (!i && !needflags)
		return;
	if (isconst(r) && !needflags) {
		live.state[r].val<<=i;
		return;
	}
	CLOBBER_SHLL;
	r=rmw(r,4,4);
	raw_shll_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shll_w_ri,(RW2 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHLL;
	r=rmw(r,2,2);
	raw_shll_w_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shll_b_ri,(RW1 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHLL;
	r=rmw(r,1,1);
	raw_shll_b_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shrl_l_ri,(RW4 r, IMM i))
{
	if (!i && !needflags)
		return;
	if (isconst(r) && !needflags) {
		live.state[r].val>>=i;
		return;
	}
	CLOBBER_SHRL;
	r=rmw(r,4,4);
	raw_shrl_l_ri_f(r,i);
	unlock2(r);
}

MIDFUNC(2,shrl_w_ri,(RW2 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHRL;
	r=rmw(r,2,2);
	raw_shrl_w_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shrl_b_ri,(RW1 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHRL;
	r=rmw(r,1,1);
	raw_shrl_b_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shra_l_ri,(RW4 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHRA;
	r=rmw(r,4,4);
	raw_shra_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shra_w_ri,(RW2 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHRA;
	r=rmw(r,2,2);
	raw_shra_w_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,shra_b_ri,(RW1 r, IMM i))
{
	if (!i && !needflags)
		return;
	CLOBBER_SHRA;
	r=rmw(r,1,1);
	raw_shra_b_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,setcc,(W1 d, IMM cc))
{
	CLOBBER_SETCC;
	d=writereg(d,1);
	raw_setcc(d,cc);
	unlock2(d);
}

MIDFUNC(2,setcc_m,(MEMADDR d, IMM cc))
{
	CLOBBER_SETCC;
	raw_setcc_m(d,cc);
}

MIDFUNC(3,cmov_l_rr,(RW4 d, RR4 s, IMM cc))
{
	if (d==s)
		return;
	CLOBBER_CMOV;
	s=readreg(s,4);
	d=rmw(d,4,4);
	raw_cmov_l_rr(d,s,cc);
	unlock2(s);
	unlock2(d);
}

MIDFUNC(0,cmov_l_rm,(RW4 d, MEMADDR s, IMM cc))
{
	A64_NOT_IMPL(cmov_l_rm);
}

MIDFUNC(0,bsf_l_rr,(W4 d, RR4 s))
{
	A64_NOT_IMPL(bsf_l_rr);
}

MIDFUNC(0,pop_m,(MEMADDR d))
{
	A64_NOT_IMPL(pop_m);
}

MIDFUNC(0,push_m,(MEMADDR d))
{
	A64_NOT_IMPL(push_m);
}

MIDFUNC(0,pop_l,(W4 d))
{
	A64_NOT_IMPL(pop_l);
}

MIDFUNC(0,push_l_i,(IMM i))
{
	A64_NOT_IMPL(push_l_i);
}

MIDFUNC(0,push_l,(RR4 s))
{
	A64_NOT_IMPL(push_l);
}

MIDFUNC(0,clear_16,(RW4 r))
{
	A64_NOT_IMPL(clear_16);
}

MIDFUNC(0,clear_8,(RW4 r))
{
	A64_NOT_IMPL(clear_8);
}

MIDFUNC(2,sign_extend_32_rr,(W4 d, RR2 s))
{
	int isrmw;

	if (isconst(s)) {
	set_const(d,(uae_s32)live.state[s].val);
	return;
	}

	CLOBBER_SE32;
	isrmw=(s==d);
	if (!isrmw) {
		s=readreg(s,4);
		d=writereg(d,4);
	}
		else {	/* If we try to lock this twice, with different sizes, we
			   are int trouble! */
		s=d=rmw(s,4,4);
	}
	raw_sign_extend_32_rr(d,s);
	if (!isrmw) {
		unlock2(d);
		unlock2(s);
	}
	else {
		unlock2(s);
	}
}

MIDFUNC(2,sign_extend_16_rr,(W4 d, RR2 s))
{
	int isrmw;

	if (isconst(s)) {
		set_const(d,(uae_s32)(uae_s16)live.state[s].val);
		return;
	}

	CLOBBER_SE16;
	isrmw=(s==d);
	if (!isrmw) {
		s=readreg(s,2);
		d=writereg(d,4);
	}
	else {  /* If we try to lock this twice, with different sizes, we
		       are int trouble! */
		s=d=rmw(s,4,2);
	}
	raw_sign_extend_16_rr(d,s);
	if (!isrmw) {
		unlock2(d);
		unlock2(s);
	}
	else {
		unlock2(s);
	}
}

MIDFUNC(2,sign_extend_8_rr,(W4 d, RR1 s))
{
	int isrmw;

	if (isconst(s)) {
		set_const(d,(uae_s32)(uae_s8)live.state[s].val);
		return;
	}

	isrmw=(s==d);
	CLOBBER_SE8;
	if (!isrmw) {
		s=readreg(s,1);
		d=writereg(d,4);
	}
	else {  /* If we try to lock this twice, with different sizes, we
		       are int trouble! */
		s=d=rmw(s,4,1);
	}

	raw_sign_extend_8_rr(d,s);

	if (!isrmw) {
		unlock2(d);
		unlock2(s);
	}
	else {
		unlock2(s);
	}
}

MIDFUNC(2,zero_extend_16_rr,(W4 d, RR2 s))
{
	int isrmw;

	if (isconst(s)) {
		set_const(d,(uae_u32)(uae_u16)live.state[s].val);
		return;
	}

	isrmw=(s==d);
	CLOBBER_ZE16;
	if (!isrmw) {
		s=readreg(s,2);
		d=writereg(d,4);
	}
	else {  /* If we try to lock this twice, with different sizes, we
		       are int trouble! */
		s=d=rmw(s,4,2);
	}
	raw_zero_extend_16_rr(d,s);
	if (!isrmw) {
		unlock2(d);
		unlock2(s);
	}
	else {
		unlock2(s);
	}
}

MIDFUNC(2,zero_extend_8_rr,(W4 d, RR1 s))
{
	int isrmw;
	if (isconst(s)) {
		set_const(d,(uae_u32)(uae_u8)live.state[s].val);
		return;
	}

	isrmw=(s==d);
	CLOBBER_ZE8;
	if (!isrmw) {
		s=readreg(s,1);
		d=writereg(d,4);
	}
	else {  /* If we try to lock this twice, with different sizes, we
		       are int trouble! */
		s=d=rmw(s,4,1);
	}

	raw_zero_extend_8_rr(d,s);

	if (!isrmw) {
		unlock2(d);
		unlock2(s);
	}
	else {
		unlock2(s);
	}
}

MIDFUNC(0,imul_64_32,(RW4 d, RW4 s))
{
	A64_NOT_IMPL(imul_64_32);
}

MIDFUNC(0,mul_64_32,(RW4 d, RW4 s))
{
	A64_NOT_IMPL(mul_64_32);
}

MIDFUNC(2,simulate_bsf,(W4 tmp, RW4 s))
{
	CLOBBER_BSF;
	s=rmw(s,4,4);
	tmp=writereg(tmp,4);
	raw_flags_set_zero(s, tmp);
	unlock2(tmp);
	unlock2(s);
}

MIDFUNC(2,imul_32_32,(RW4 d, RR4 s))
{
	d=rmw(d,4,4);
	s=readreg(s,4);
	raw_imul_32_32(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,shift1_w,(RW4 d, IMM kind))
{
	CLOBBER_SHLL;
	d=rmw(d,4,4);
	a64_shift1_w(d,kind);
	unlock2(d);
}

/* dr = register of the remainder (and of the high half of the dividend), or -1: the same as dq */
MIDFUNC(6,divl_rr,(RW4 dq, int dr, R4 s, W4 t1, W4 t2, IMM mode))
{
	CLOBBER_TEST;
	s=readreg(s,4);
	dq=rmw(dq,4,4);
	if (dr >= 0)
		dr=rmw(dr,4,4);
	else
		dr=dq;
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	a64_divl(dq,dr,s,t1,t2,mode);
	unlock2(t1);
	unlock2(t2);
	if (dr != dq)
		unlock2(dr);
	unlock2(dq);
	unlock2(s);
}

/* ABCD/SBCD/NBCD (mode 0/1/2); reads X from FLAGX, needs the flags live */
MIDFUNC(7,bcd_rr,(RW1 d, R1 s, W4 t1, W4 t2, W4 t3, W4 t4, IMM mode))
{
	CLOBBER_TEST;
	int x=readreg(FLAGX,4);
	s=readreg(s,1);
	d=rmw(d,1,1);
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	t3=writereg(t3,4);
	t4=writereg(t4,4);
	a64_bcd(d,s,x,t1,t2,t3,t4,mode);
	unlock2(t1);
	unlock2(t2);
	unlock2(t3);
	unlock2(t4);
	unlock2(d);
	unlock2(s);
	unlock2(x);
}

/* CHK2/CMP2 flags; t2 = 1 when within the bounds */
MIDFUNC(6,chk2_rr,(R4 r, R4 lo, R4 hi, W4 t1, W4 t2, IMM mode))
{
	CLOBBER_TEST;
	r=readreg(r,4);
	lo=readreg(lo,4);
	hi=readreg(hi,4);
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	a64_chk2(r,lo,hi,t1,t2,mode);
	unlock2(t1);
	unlock2(t2);
	unlock2(hi);
	unlock2(lo);
	unlock2(r);
}

/* bit field in a data register (see a64_bf_reg); dd = -1 when the kind does not use it */
MIDFUNC(9,bf_reg,(IMM kind, RW4 d, R4 o, R4 w, int dd, W4 t1, W4 t2, W4 t3, W4 t4))
{
	CLOBBER_TEST;
	if (kind >= 4)
		d=rmw(d,4,4);
	else
		d=readreg(d,4);
	o=readreg(o,4);
	w=readreg(w,4);
	if (kind == 7)
		dd=readreg(dd,4);
	else if (kind >= 1 && kind <= 3)
		dd=rmw(dd,4,4);
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	t3=writereg(t3,4);
	t4=writereg(t4,4);
	a64_bf_reg(kind,d,o,w,dd,t1,t2,t3,t4);
	unlock2(t4);
	unlock2(t3);
	unlock2(t2);
	unlock2(t1);
	if (kind >= 1 && kind <= 3 || kind == 7)
		unlock2(dd);
	unlock2(w);
	unlock2(o);
	unlock2(d);
}

MIDFUNC(2,bf_flags,(R4 res, R4 f))
{
	CLOBBER_TEST;
	res=readreg(res,4);
	f=readreg(f,4);
	a64_bf_flags(res,f);
	unlock2(f);
	unlock2(res);
}

MIDFUNC(4,bf_ffo,(RW4 dd, R4 f, IMM width, IMM offset))
{
	CLOBBER_TEST;
	f=readreg(f,4);
	dd=rmw(dd,4,4);
	a64_bf_ffo(dd,f,width,offset);
	unlock2(dd);
	unlock2(f);
}

/* dh = register of the high half (a 64 bit result) or -1; mode: bit 0 = signed, bit 1 = 64 bit result */
MIDFUNC(4,mull_rr,(RW4 dl, R4 s, int dh, IMM mode))
{
	CLOBBER_TEST;
	s=readreg(s,4);
	dl=rmw(dl,4,4);
	if (dh >= 0)
		dh=writereg(dh,4);
	a64_mull(dl,s,dh,mode & 1,(mode >> 1) & 1);
	if (dh >= 0)
		unlock2(dh);
	unlock2(dl);
	unlock2(s);
}

/* the flags and X are all replaced: nothing of the old ones has to be kept */
MIDFUNC(1,move_to_ccr,(R4 s))
{
	s=readreg(s,4);
	int x=writereg(FLAGX,4);
	a64_move_to_ccr(s,x);
	unlock2(s);
	unlock2(x);
}

MIDFUNC(5,asl_rr,(RW4 d, R4 c, W4 t1, W4 t2, IMM bits))
{
	CLOBBER_SHLL;
	c=readreg(c,4);
	d=rmw(d,4,4);
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	a64_asl(d,c,t1,t2,bits,0);
	unlock2(d);
	unlock2(c);
	unlock2(t1);
	unlock2(t2);
}

MIDFUNC(5,asl_ri,(RW4 d, IMM n, W4 t1, W4 t2, IMM bits))
{
	CLOBBER_SHLL;
	d=rmw(d,4,4);
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	a64_asl(d,-1,t1,t2,bits,n);
	unlock2(d);
	unlock2(t1);
	unlock2(t2);
}

/* ROXL/ROXR: mode = bits | left<<8 */
MIDFUNC(5,rox_rr,(RW4 d, R4 c, W4 t1, W4 t2, IMM mode))
{
	CLOBBER_ADC;
	c=readreg(c,4);
	d=rmw(d,4,4);
	t1=writereg(t1,4);
	t2=writereg(t2,4);
	a64_rox(d,c,t1,t2,mode & 255,mode >> 8,0);
	unlock2(d);
	unlock2(c);
	unlock2(t1);
	unlock2(t2);
}

MIDFUNC(3,rox_ri,(RW4 d, IMM n, IMM mode))
{
	CLOBBER_ADC;
	d=rmw(d,4,4);
	a64_rox(d,-1,0,0,mode & 255,mode >> 8,n);
	unlock2(d);
}

MIDFUNC(3,divu_w_rrr,(RW4 d, R4 s, W4 t))
{
	CLOBBER_TEST;
	d=rmw(d,4,4);
	s=readreg(s,4);
	t=writereg(t,4);
	a64_div_w(d,s,t,0);
	unlock2(d);
	unlock2(s);
	unlock2(t);
}

MIDFUNC(3,divs_w_rrr,(RW4 d, R4 s, W4 t))
{
	CLOBBER_TEST;
	d=rmw(d,4,4);
	s=readreg(s,4);
	t=writereg(t,4);
	a64_div_w(d,s,t,1);
	unlock2(d);
	unlock2(s);
	unlock2(t);
}

/*
 * Divisions: the divisor is checked before the division.  When it is zero
 * the 68k takes exception 5, which the interpreter does: out of line (inline
 * in the code but jumped over) the registers are written back, the
 * interpreter runs the instruction and the block is left.  The register
 * allocator state is restored afterwards, the fast path goes on with the
 * registers it had.
 */
/*
 * Leave the block through the interpreter: write back the registers, let the interpreter
 * run the instruction (it takes the exception), and go on with the next block.  The
 * code is emitted inline; the caller jumps over it.  The register allocator state
 * is the one it was before, since this code never comes back to the translated code.
 */
static void a64_interp_stub(uae_u32 opcode, uae_u32 pc_off)
{
	bigstate save=live;
	uae_u8 *save_comp_pc=(uae_u8*)comp_pc_p;
	uae_s32 save_off=m68k_pc_offset;

	flush(1);
	raw_mov_l_ri(REG_PAR1,PTR_TO_UINT32(opcode));
	raw_mov_q_ri(REG_PAR2,JITPTR &regs);
	raw_mov_l_mi(VALUE_TO_PTR(&regs.pc_p),PTR_TO_UINT32(save_comp_pc+pc_off));
	raw_call(VALUE_TO_PTR(cpufunctbl[opcode]));
	raw_jmp(VALUE_TO_PTR(popall_do_nothing));
	live=save;
	comp_pc_p=save_comp_pc;
	m68k_pc_offset=save_off;
}

void a64_div_zero_exit(uae_u32 opcode, int src, uae_u32 pc_off, int bits)
{
	uae_u32 *br;
	int s;

	if (isconst(src) && (bits == 32 ? live.state[src].val : (live.state[src].val & 0xffff)))
		return;
	s=readreg(src,4);
	if (bits == 32)
		a64_emit(0x2A0003E0 | (s << 16) | REG_WORK2);   /* mov w17,ws */
	else if (bits == 8)
		a64_emit(0x53001C00 | (s << 5) | REG_WORK2);    /* uxtb w17,ws */
	else
		a64_emit(0x53003C00 | (s << 5) | REG_WORK2);    /* uxth w17,ws */
	unlock2(s);
	br=(uae_u32*)get_target();
	a64_emit(0x35000000 | REG_WORK2);                   /* cbnz w17,<fast path> */
	a64_interp_stub(opcode,pc_off);
	*br |= ((((uae_u32*)get_target() - br) & 0x7FFFF) << 5);
}

/*
 * CHK: when dst < 0 or dst > src (signed, bits = 16 or 32) the interpreter takes
 * exception 6; the flags are not touched otherwise.
 */
void a64_chk_exit(uae_u32 opcode, int dst, int src, uae_u32 pc_off, int bits)
{
	uae_u32 *br;
	int d=readreg(dst,4);
	int s=readreg(src,4);

	if (bits == 32) {
		a64_emit(0x93407C00 | (d << 5) | REG_WORK1);    /* sxtw x16,wd */
		a64_emit(0x93407C00 | (s << 5) | REG_WORK2);    /* sxtw x17,ws */
	} else {
		a64_emit(0x93403C00 | (d << 5) | REG_WORK1);    /* sxth x16,wd */
		a64_emit(0x93403C00 | (s << 5) | REG_WORK2);    /* sxth x17,ws */
	}
	unlock2(d);
	unlock2(s);
	a64_emit(0xCB000000 | (REG_WORK1 << 16) | (REG_WORK2 << 5) | REG_WORK2);   /* sub x17,x17,x16 : src - dst */
	a64_emit(0xAA000000 | (REG_WORK1 << 16) | (REG_WORK2 << 5) | REG_WORK2);   /* orr x17,x17,x16 : bit 63 = dst < 0 or src < dst */
	br=(uae_u32*)get_target();
	a64_emit(0xB6F80000 | REG_WORK2);                   /* tbz x17,#63,<fast path> */
	a64_interp_stub(opcode,pc_off);
	*br |= ((((uae_u32*)get_target() - br) & 0x3FFF) << 5);
}

MIDFUNC(2,mul_32_32,(RW4 d, RR4 s))
{
	d=rmw(d,4,4);
	s=readreg(s,4);
	raw_mul_32_32(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,mov_b_rr,(W1 d, RR1 s))
{
	if (d==s)
		return;
	if (isconst(s)) {
		COMPCALL(mov_b_ri)(d,(uae_u8)live.state[s].val);
		return;
	}

	CLOBBER_MOV;
	s=readreg(s,1);
	d=writereg(d,1);
	raw_mov_b_rr(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,mov_w_rr,(W2 d, RR2 s))
{
	if (d==s)
		return;
	if (isconst(s)) {
		COMPCALL(mov_w_ri)(d,(uae_u16)live.state[s].val);
		return;
	}

	CLOBBER_MOV;
	s=readreg(s,2);
	d=writereg(d,2);
	raw_mov_w_rr(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(0,mov_l_rrm_indexed,(W4 d,RR4 baser, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_l_rrm_indexed);
}

MIDFUNC(0,mov_w_rrm_indexed,(W2 d, RR4 baser, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_w_rrm_indexed);
}

MIDFUNC(0,mov_b_rrm_indexed,(W1 d, RR4 baser, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_b_rrm_indexed);
}

MIDFUNC(0,mov_l_mrr_indexed,(RR4 baser, RR4 index, IMM factor, RR4 s))
{
	A64_NOT_IMPL(mov_l_mrr_indexed);
}

MIDFUNC(0,mov_w_mrr_indexed,(RR4 baser, RR4 index, IMM factor, RR2 s))
{
	A64_NOT_IMPL(mov_w_mrr_indexed);
}

MIDFUNC(0,mov_b_mrr_indexed,(RR4 baser, RR4 index, IMM factor, RR1 s))
{
	A64_NOT_IMPL(mov_b_mrr_indexed);
}

MIDFUNC(0,mov_l_bmrr_indexed,(IMM base, RR4 baser, RR4 index, IMM factor, RR4 s))
{
	A64_NOT_IMPL(mov_l_bmrr_indexed);
}

MIDFUNC(0,mov_w_bmrr_indexed,(IMM base, RR4 baser, RR4 index, IMM factor, RR2 s))
{
	A64_NOT_IMPL(mov_w_bmrr_indexed);
}

MIDFUNC(0,mov_b_bmrr_indexed,(IMM base, RR4 baser, RR4 index, IMM factor, RR1 s))
{
	A64_NOT_IMPL(mov_b_bmrr_indexed);
}

MIDFUNC(0,mov_l_brrm_indexed,(W4 d, IMM base, RR4 baser, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_l_brrm_indexed);
}

MIDFUNC(0,mov_w_brrm_indexed,(W2 d, IMM base, RR4 baser, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_w_brrm_indexed);
}

MIDFUNC(0,mov_b_brrm_indexed,(W1 d, IMM base, RR4 baser, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_b_brrm_indexed);
}

MIDFUNC(4,mov_l_rm_indexed,(W4 d, MEMADDR base, RR4 index, IMM factor))
{
	int indexreg=index;

	if (isconst(index)) {
		COMPCALL(mov_l_rm)(d,base+factor*live.state[index].val);
		return;
	}

	CLOBBER_MOV;
	index=readreg_offset(index,4);
	base+=get_offset(indexreg)*factor;
	d=writereg(d,4);

	raw_mov_l_rm_indexed(d,base,index,factor);
	unlock2(index);
	unlock2(d);
}

MIDFUNC(3,mov_l_rR,(W4 d, RR4 s, IMM offset))
{
	if (isconst(s)) {
		COMPCALL(mov_l_rm)(d,(uintptr)(NATMEM_OFFSET) + (uae_u32)(live.state[s].val - (uae_u32)(uintptr)NATMEM_OFFSET + (uae_u32)(int32_t)(int8_t)offset));
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,4);
	d=writereg(d,4);
	raw_mov_l_rR(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(0,mov_q_rm_indexed,(W4 d, IMM base, RR4 index, IMM factor))
{
	A64_NOT_IMPL(mov_q_rm_indexed);
}

MIDFUNC(0,mov_q_rR,(W4 d, RR4 s, IMM offset))
{
	A64_NOT_IMPL(mov_q_rR);
}

MIDFUNC(3,mov_w_rR,(W2 d, RR4 s, IMM offset))
{
	if (isconst(s)) {
		COMPCALL(mov_w_rm)(d,(uintptr)(NATMEM_OFFSET) + (uae_u32)(live.state[s].val - (uae_u32)(uintptr)NATMEM_OFFSET + (uae_u32)(int32_t)(int8_t)offset));
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,4);
	d=writereg(d,2);
	raw_mov_w_rR(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_b_rR,(W1 d, RR4 s, IMM offset))
{
	if (isconst(s)) {
		COMPCALL(mov_b_rm)(d,(uintptr)(NATMEM_OFFSET) + (uae_u32)(live.state[s].val - (uae_u32)(uintptr)NATMEM_OFFSET + (uae_u32)(int32_t)(int8_t)offset));
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,4);
	d=writereg(d,1);
	raw_mov_b_rR(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_l_brR,(W4 d, RR4 s, IMM offset))
{
	int sreg=s;
	if (isconst(s)) {
		COMPCALL(mov_l_rm)(d,(uintptr)(NATMEM_OFFSET)+live.state[s].val);
		return;
	}
	CLOBBER_MOV;
	s=readreg_offset(s,4);
	offset=get_offset(sreg);
	d=writereg(d,4);

	raw_mov_l_brR(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_w_brR,(W2 d, RR4 s, IMM offset))
{
	int sreg=s;
	if (isconst(s)) {
		COMPCALL(mov_w_rm)(d,(uintptr)(NATMEM_OFFSET)+live.state[s].val);
		return;
	}
	CLOBBER_MOV;
	remove_offset(d,-1);
	s=readreg_offset(s,4);
	offset=get_offset(sreg);
	d=writereg(d,2);

	raw_mov_w_brR(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_b_brR,(W1 d, RR4 s, IMM offset))
{
	int sreg=s;
	if (isconst(s)) {
		COMPCALL(mov_b_rm)(d,(uintptr)(NATMEM_OFFSET)+live.state[s].val);
		return;
	}
	CLOBBER_MOV;
	remove_offset(d,-1);
	s=readreg_offset(s,4);
	offset=get_offset(sreg);
	d=writereg(d,1);

	raw_mov_b_brR(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(0,mov_l_Ri,(RR4 d, IMM i, IMM offset))
{
	A64_NOT_IMPL(mov_l_Ri);
}

MIDFUNC(0,mov_w_Ri,(RR4 d, IMM i, IMM offset))
{
	A64_NOT_IMPL(mov_w_Ri);
}

MIDFUNC(0,mov_b_Ri,(RR4 d, IMM i, IMM offset))
{
	A64_NOT_IMPL(mov_b_Ri);
}

MIDFUNC(3,mov_l_Rr,(RR4 d, RR4 s, IMM offset))
{
	if (isconst(d)) {
		COMPCALL(mov_l_mr)((uintptr)(NATMEM_OFFSET) + (uae_u32)(live.state[d].val - (uae_u32)(uintptr)NATMEM_OFFSET + (uae_u32)(int32_t)(int8_t)offset), s);
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,4);
	d=readreg(d,4);
	raw_mov_l_Rr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_w_Rr,(RR4 d, RR2 s, IMM offset))
{
	if (isconst(d)) {
		COMPCALL(mov_w_mr)((uintptr)(NATMEM_OFFSET) + (uae_u32)(live.state[d].val - (uae_u32)(uintptr)NATMEM_OFFSET + (uae_u32)(int32_t)(int8_t)offset), s);
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,2);
	d=readreg(d,4);
	raw_mov_w_Rr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_b_Rr,(RR4 d, RR1 s, IMM offset))
{
	if (isconst(d)) {
		COMPCALL(mov_b_mr)((uintptr)(NATMEM_OFFSET) + (uae_u32)(live.state[d].val - (uae_u32)(uintptr)NATMEM_OFFSET + (uae_u32)(int32_t)(int8_t)offset), s);
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,1);
	d=readreg(d,4);
	raw_mov_b_Rr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,lea_l_brr,(W4 d, RR4 s, IMM offset))
{
	if (isconst(s)) {
		COMPCALL(mov_l_ri)(d,live.state[s].val+offset);
		return;
	}
#if USE_OFFSET
	if (d==s) {
		add_offset(d,offset);
		return;
	}
#endif
	CLOBBER_LEA;
	s=readreg(s,4);
	d=writereg(d,4);
	raw_lea_l_brr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(4,lea_l_rr_indexed,(W4 d, RR4 s, RR4 index, IMM factor));

MIDFUNC(5,lea_l_brr_indexed,(W4 d, RR4 s, RR4 index, IMM factor, IMM offset))
{
	if (!offset) {
		COMPCALL(lea_l_rr_indexed)(d,s,index,factor);
		return;
	}
	CLOBBER_LEA;
	s=readreg(s,4);
	index=readreg(index,4);
	d=writereg(d,4);

	raw_lea_l_brr_indexed(d,s,index,factor,offset);
	unlock2(d);
	unlock2(index);
	unlock2(s);
}

MIDFUNC(4,lea_l_rr_indexed,(W4 d, RR4 s, RR4 index, IMM factor))
{
	CLOBBER_LEA;
	s=readreg(s,4);
	index=readreg(index,4);
	d=writereg(d,4);

	raw_lea_l_rr_indexed(d,s,index,factor);
	unlock2(d);
	unlock2(index);
	unlock2(s);
}

MIDFUNC(3,mov_l_bRr,(RR4 d, RR4 s, IMM offset))
{
	int dreg=d;
	if (isconst(d)) {
		COMPCALL(mov_l_mr)((uintptr)(NATMEM_OFFSET)+live.state[d].val,s);
		return;
	}

	CLOBBER_MOV;
	s=readreg(s,4);
	d=readreg_offset(d,4);
	offset=get_offset(dreg);

	raw_mov_l_bRr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_w_bRr,(RR4 d, RR2 s, IMM offset))
{
	int dreg=d;

	if (isconst(d)) {
		COMPCALL(mov_w_mr)((uintptr)(NATMEM_OFFSET)+live.state[d].val,s);
		return;
	}

	CLOBBER_MOV;
	s=readreg(s,2);
	d=readreg_offset(d,4);
	offset=get_offset(dreg);
	raw_mov_w_bRr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(3,mov_b_bRr,(RR4 d, RR1 s, IMM offset))
{
	int dreg=d;
	if (isconst(d)) {
		COMPCALL(mov_b_mr)((uintptr)(NATMEM_OFFSET)+live.state[d].val,s);
		return;
	}

	CLOBBER_MOV;
	s=readreg(s,1);
	d=readreg_offset(d,4);
	offset=get_offset(dreg);
	raw_mov_b_bRr(d,s,offset);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(1,mid_bswap_32,(RW4 r))
{

	if (isconst(r)) {
		uae_u32 oldv=live.state[r].val;
		live.state[r].val=reverse32(oldv);
		return;
	}

	CLOBBER_SW32;
	r=rmw(r,4,4);
	raw_bswap_32(r);
	unlock2(r);
}

MIDFUNC(1,mid_bswap_16,(RW2 r))
{
	if (isconst(r)) {
		uae_u32 oldv=live.state[r].val;
		live.state[r].val=((oldv>>8)&0xff) | ((oldv<<8)&0xff00) | (oldv&0xffff0000);
		return;
	}

	CLOBBER_SW16;
	r=rmw(r,2,2);

	raw_bswap_16(r);
	unlock2(r);
}

MIDFUNC(2,mov_l_rr,(W4 d, RR4 s))
{
	int olds;

	if (d==s) { /* How pointless! */
		return;
	}
	if (isconst(s)) {
		COMPCALL(mov_l_ri)(d,live.state[s].val);
		return;
	}
	olds=s;
	disassociate(d);
	s=readreg_offset(s,4);
	live.state[d].realreg=s;
	live.state[d].realind=live.nat[s].nholds;
	live.state[d].val=live.state[olds].val;
	live.state[d].validsize=4;
	live.state[d].dirtysize=4;
	set_status(d,DIRTY);

	live.nat[s].holds[live.nat[s].nholds]=d;
	live.nat[s].nholds++;
	log_clobberreg(d);
	jit_log2("Added %d to nreg %d(%d), now holds %d regs", d,s,live.state[d].realind,live.nat[s].nholds);
	unlock2(s);
}

MIDFUNC(2,mov_l_mr,(MEMADDR d, RR4 s))
{
	if (isconst(s)) {
		COMPCALL(mov_l_mi)(d,live.state[s].val);
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,4);

	raw_mov_l_mr(d,s);
	unlock2(s);
}

MIDFUNC(2,mov_w_mr,(MEMADDR d, RR2 s))
{
	if (isconst(s)) {
		COMPCALL(mov_w_mi)(d,(uae_u16)live.state[s].val);
		return;
	}
	CLOBBER_MOV;
	s=readreg(s,2);

	raw_mov_w_mr(d,s);
	unlock2(s);
}

MIDFUNC(2,mov_w_rm,(W2 d, MEMADDR s))
{
	CLOBBER_MOV;
	d=writereg(d,2);

	raw_mov_w_rm(d,s);
	unlock2(d);
}

MIDFUNC(2,mov_b_mr,(MEMADDR d, RR1 s))
{
	if (isconst(s)) {
		COMPCALL(mov_b_mi)(d,(uae_u8)live.state[s].val);
		return;
	}

	CLOBBER_MOV;
	s=readreg(s,1);

	raw_mov_b_mr(d,s);
	unlock2(s);
}

MIDFUNC(2,mov_b_rm,(W1 d, MEMADDR s))
{
	CLOBBER_MOV;
	d=writereg(d,1);

	raw_mov_b_rm(d,s);
	unlock2(d);
}

MIDFUNC(2,mov_l_ri,(W4 d, IMM s))
{
	set_const(d,s);
	return;
}

MIDFUNC(2,mov_w_ri,(W2 d, IMM s))
{
	CLOBBER_MOV;
	d=writereg(d,2);

	raw_mov_w_ri(d,s);
	unlock2(d);
}

MIDFUNC(2,mov_b_ri,(W1 d, IMM s))
{
	CLOBBER_MOV;
	d=writereg(d,1);

	raw_mov_b_ri(d,s);
	unlock2(d);
}

MIDFUNC(0,add_l_mi,(MEMADDR d, IMM s))
{
	A64_NOT_IMPL(add_l_mi);
}

MIDFUNC(0,add_w_mi,(MEMADDR d, IMM s))
{
	A64_NOT_IMPL(add_w_mi);
}

MIDFUNC(0,add_b_mi,(MEMADDR d, IMM s))
{
	A64_NOT_IMPL(add_b_mi);
}

MIDFUNC(2,test_l_ri,(RR4 d, IMM i))
{
	CLOBBER_TEST;
	d=readreg(d,4);
	raw_test_l_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,test_l_rr,(RR4 d, RR4 s))
{
	CLOBBER_TEST;
	d=readreg(d,4);
	s=readreg(s,4);

	raw_test_l_rr(d,s);;
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,test_w_rr,(RR2 d, RR2 s))
{
	CLOBBER_TEST;
	d=readreg(d,2);
	s=readreg(s,2);

	raw_test_w_rr(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,test_b_rr,(RR1 d, RR1 s))
{
	CLOBBER_TEST;
	d=readreg(d,1);
	s=readreg(s,1);

	raw_test_b_rr(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(0,test_b_mi,(MEMADDR d, IMM s))
{
	A64_NOT_IMPL(test_b_mi);
}

MIDFUNC(2,and_l_ri,(RW4 d, IMM i))
{
	if (isconst(d) && !needflags) {
		live.state[d].val &= i;
		return;
	}

	CLOBBER_AND;
	d=rmw(d,4,4);

	raw_and_l_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,and_l,(RW4 d, RR4 s))
{
	CLOBBER_AND;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_and_l(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,and_w,(RW2 d, RR2 s))
{
	CLOBBER_AND;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_and_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,and_b,(RW1 d, RR1 s))
{
	CLOBBER_AND;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_and_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(0,or_l_rm,(RW4 d, MEMADDR s))
{
	A64_NOT_IMPL(or_l_rm);
}

MIDFUNC(2,or_l_ri,(RW4 d, IMM i))
{
	if (isconst(d) && !needflags) {
		live.state[d].val|=i;
		return;
	}
	CLOBBER_OR;
	d=rmw(d,4,4);

	raw_or_l_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,or_l,(RW4 d, RR4 s))
{
	if (isconst(d) && isconst(s) && !needflags) {
		live.state[d].val|=live.state[s].val;
		return;
	}
	CLOBBER_OR;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_or_l(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,or_w,(RW2 d, RR2 s))
{
	CLOBBER_OR;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_or_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,or_b,(RW1 d, RR1 s))
{
	CLOBBER_OR;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_or_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,adc_l,(RW4 d, RR4 s))
{
	CLOBBER_ADC;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_adc_l(d,s);

	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,adc_w,(RW2 d, RR2 s))
{
	CLOBBER_ADC;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_adc_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,adc_b,(RW1 d, RR1 s))
{
	CLOBBER_ADC;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_adc_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,add_l,(RW4 d, RR4 s))
{
	if (isconst(s)) {
		COMPCALL(add_l_ri)(d,live.state[s].val);
		return;
	}

	CLOBBER_ADD;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_add_l(d,s);

	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,add_w,(RW2 d, RR2 s))
{
	if (isconst(s)) {
		COMPCALL(add_w_ri)(d,(uae_u16)live.state[s].val);
		return;
	}

	CLOBBER_ADD;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_add_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,add_b,(RW1 d, RR1 s))
{
	if (isconst(s)) {
		COMPCALL(add_b_ri)(d,(uae_u8)live.state[s].val);
		return;
	}

	CLOBBER_ADD;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_add_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,sub_l_ri,(RW4 d, IMM i))
{
	if (!i && !needflags)
		return;
	if (isconst(d) && !needflags) {
		live.state[d].val-=i;
		return;
	}
#if USE_OFFSET
	if (!needflags) {
		add_offset(d,-i);
		return;
	}
#endif

	CLOBBER_SUB;
	d=rmw(d,4,4);

	raw_sub_l_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,sub_w_ri,(RW2 d, IMM i))
{
	if (!i && !needflags)
		return;

	CLOBBER_SUB;
	d=rmw(d,2,2);

	raw_sub_w_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,sub_b_ri,(RW1 d, IMM i))
{
	if (!i && !needflags)
		return;

	CLOBBER_SUB;
	d=rmw(d,1,1);

	raw_sub_b_ri(d,i);

	unlock2(d);
}

MIDFUNC(2,add_l_ri,(RW4 d, IMM i))
{
	if (!i && !needflags)
		return;
	if (isconst(d) && !needflags) {
		live.state[d].val+=i;
		return;
	}
#if USE_OFFSET
	if (!needflags) {
		add_offset(d,i);
		return;
	}
#endif
	CLOBBER_ADD;
	d=rmw(d,4,4);
	raw_add_l_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,add_w_ri,(RW2 d, IMM i))
{
	if (!i && !needflags)
		return;

	CLOBBER_ADD;
	d=rmw(d,2,2);

	raw_add_w_ri(d,i);
	unlock2(d);
}

MIDFUNC(2,add_b_ri,(RW1 d, IMM i))
{
	if (!i && !needflags)
		return;

	CLOBBER_ADD;
	d=rmw(d,1,1);

	raw_add_b_ri(d,i);

	unlock2(d);
}

MIDFUNC(2,sbb_l,(RW4 d, RR4 s))
{
	CLOBBER_SBB;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_sbb_l(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,sbb_w,(RW2 d, RR2 s))
{
	CLOBBER_SBB;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_sbb_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,sbb_b,(RW1 d, RR1 s))
{
	CLOBBER_SBB;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_sbb_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,sub_l,(RW4 d, RR4 s))
{
	if (isconst(s)) {
		COMPCALL(sub_l_ri)(d,live.state[s].val);
		return;
	}

	CLOBBER_SUB;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_sub_l(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,sub_w,(RW2 d, RR2 s))
{
	if (isconst(s)) {
		COMPCALL(sub_w_ri)(d,(uae_u16)live.state[s].val);
		return;
	}

	CLOBBER_SUB;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_sub_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,sub_b,(RW1 d, RR1 s))
{
	if (isconst(s)) {
		COMPCALL(sub_b_ri)(d,(uae_u8)live.state[s].val);
		return;
	}

	CLOBBER_SUB;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_sub_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,cmp_l,(RR4 d, RR4 s))
{
	CLOBBER_CMP;
	s=readreg(s,4);
	d=readreg(d,4);

	raw_cmp_l(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,cmp_l_ri,(RR4 r, IMM i))
{
	CLOBBER_CMP;
	r=readreg(r,4);

	raw_cmp_l_ri(r,i);
	unlock2(r);
}

MIDFUNC(2,cmp_w,(RR2 d, RR2 s))
{
	CLOBBER_CMP;
	s=readreg(s,2);
	d=readreg(d,2);

	raw_cmp_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,cmp_b,(RR1 d, RR1 s))
{
	CLOBBER_CMP;
	s=readreg(s,1);
	d=readreg(d,1);

	raw_cmp_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2, cmp_b_ri, (RR1 r, IMM i))
{
	CLOBBER_CMP;
	r = readreg(r, 1);

	raw_cmp_b_ri(r, i);
	unlock2(r);
}

MIDFUNC(2,xor_l,(RW4 d, RR4 s))
{
	CLOBBER_XOR;
	s=readreg(s,4);
	d=rmw(d,4,4);

	raw_xor_l(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,xor_w,(RW2 d, RR2 s))
{
	CLOBBER_XOR;
	s=readreg(s,2);
	d=rmw(d,2,2);

	raw_xor_w(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(2,xor_b,(RW1 d, RR1 s))
{
	CLOBBER_XOR;
	s=readreg(s,1);
	d=rmw(d,1,1);

	raw_xor_b(d,s);
	unlock2(d);
	unlock2(s);
}

MIDFUNC(0,live_flags,(void))
{
	live.flags_on_stack=TRASH;
	live.flags_in_flags=VALID;
	live.flags_are_important=1;
}

MIDFUNC(0,dont_care_flags,(void))
{
	live.flags_are_important=0;
}

MIDFUNC(0,duplicate_carry,(void))
{
	evict(FLAGX);
	make_flags_live_internal();
	COMPCALL(setcc_m)(JITPTR live.state[FLAGX].mem + (FLAGBIT_X >> 3), NATIVE_CC_CS); /* X lives at bit FLAGBIT_X of regflags.x */
	log_vwrite(FLAGX);
}

/* a shift count (mod 64) of 0 clears C (the flags have to be live) */
MIDFUNC(1,clear_carry_cnt0,(RR4 cnt))
{
	uae_u32 *br;
	cnt=readreg(cnt,4);
	a64_emit(0x12000000 | (0 << 16) | (5 << 10) | (cnt << 5) | REG_WORK2);   /* and w17,wcnt,#63 */
	unlock2(cnt);
	br=(uae_u32*)get_target();
	a64_emit(0x35000000 | REG_WORK2);                                         /* cbnz w17,<skip> */
	a64_emit(0xD53B4200 | REG_WORK1);                                         /* mrs x16,nzcv */
	a64_emit(0xB3400000 | (35 << 16) | (31 << 5) | REG_WORK1);                /* bfi x16,xzr,#29,#1 : C = 0 */
	a64_emit(0xD51B4200 | REG_WORK1);                                         /* msr nzcv,x16 */
	*br |= ((((uae_u32*)get_target() - br) & 0x7FFFF) << 5);
}

/* X := C, unless the shift count (mod 64) is 0: then X stays */
MIDFUNC(1,duplicate_carry_cnt,(RR4 cnt))
{
	uae_u32 *br;
	evict(FLAGX);
	make_flags_live_internal();
	cnt=readreg(cnt,4);
	a64_emit(0x12000000 | (0 << 16) | (5 << 10) | (cnt << 5) | REG_WORK2);   /* and w17,wcnt,#63 */
	unlock2(cnt);
	br=(uae_u32*)get_target();
	a64_emit(0x34000000 | REG_WORK2);                                         /* cbz w17,<skip> */
	COMPCALL(setcc_m)(JITPTR live.state[FLAGX].mem + (FLAGBIT_X >> 3), NATIVE_CC_CS);
	*br |= ((((uae_u32*)get_target() - br) & 0x7FFFF) << 5);
	log_vwrite(FLAGX);
}

MIDFUNC(0,setcc_for_cntzero,(RR4 d, RR4 data, RR4 odata, int obit, int size, int ov))
{
	A64_NOT_IMPL(setcc_for_cntzero);
}

MIDFUNC(0,clear_overflow,(void))
{
	make_flags_live_internal();
	raw_clear_overflow();
}

MIDFUNC(0,restore_carry,(void))
{
	CLOBBER_BT;
	int r=readreg(FLAGX,4);
	raw_set_carry_from_bit(r,FLAGBIT_X);
	unlock2(r);
}

MIDFUNC(0,start_needflags,(void))
{
	needflags=1;
}

MIDFUNC(0,end_needflags,(void))
{
	needflags=0;
}

MIDFUNC(0,make_flags_live,(void))
{
	make_flags_live_internal();
}

MIDFUNC(0,call_r_11,(RR4 r, W4 out1, RR4 in1, IMM osize, IMM isize))
{
	A64_NOT_IMPL(call_r_11);
}

MIDFUNC(0,call_r_02,(RR4 r, RR4 in1, RR4 in2, IMM isize1, IMM isize2))
{
	A64_NOT_IMPL(call_r_02);
}

MIDFUNC(1,forget_about,(W4 r))
{
	if (isinreg(r))
		disassociate(r);
	live.state[r].val=0;
	set_status(r,UNDEF);
}

MIDFUNC(0,nop,(void))
{
	A64_NOT_IMPL(nop);
}

MIDFUNC(1,f_forget_about,(FW r))
{
	if (f_isinreg(r))
		f_disassociate(r);
	live.fate[r].status=UNDEF;
}

MIDFUNC(0,fmov_pi,(FW r))
{
	A64_NOT_IMPL(fmov_pi);
}

MIDFUNC(0,fmov_log10_2,(FW r))
{
	A64_NOT_IMPL(fmov_log10_2);
}

MIDFUNC(0,fmov_log2_e,(FW r))
{
	A64_NOT_IMPL(fmov_log2_e);
}

MIDFUNC(0,fmov_loge_2,(FW r))
{
	A64_NOT_IMPL(fmov_loge_2);
}

MIDFUNC(0,fmov_1,(FW r))
{
	A64_NOT_IMPL(fmov_1);
}

MIDFUNC(0,fmov_0,(FW r))
{
	A64_NOT_IMPL(fmov_0);
}

MIDFUNC(0,fmov_rm,(FW r, MEMPTRR m))
{
	A64_NOT_IMPL(fmov_rm);
}

MIDFUNC(0,fmov_mr,(MEMPTRW m, FR r))
{
	A64_NOT_IMPL(fmov_mr);
}

MIDFUNC(0,fmovi_rm,(FW r, MEMPTRR m))
{
	A64_NOT_IMPL(fmovi_rm);
}

MIDFUNC(0,fmovi_mr,(MEMPTRW m, FR r))
{
	A64_NOT_IMPL(fmovi_mr);
}

MIDFUNC(0,fmovi_mrb,(MEMPTRW m, FR r, double *bounds))
{
	A64_NOT_IMPL(fmovi_mrb);
}

MIDFUNC(0,fmovs_rm,(FW r, MEMPTRR m))
{
	A64_NOT_IMPL(fmovs_rm);
}

MIDFUNC(0,fmovs_mr,(MEMPTRW m, FR r))
{
	A64_NOT_IMPL(fmovs_mr);
}

MIDFUNC(0,fcuts_r,(FRW r))
{
	A64_NOT_IMPL(fcuts_r);
}

MIDFUNC(0,fcut_r,(FRW r))
{
	A64_NOT_IMPL(fcut_r);
}

MIDFUNC(0,fmov_ext_mr,(MEMPTRW m, FR r))
{
	A64_NOT_IMPL(fmov_ext_mr);
}

MIDFUNC(0,fmov_ext_rm,(FW r, MEMPTRR m))
{
	A64_NOT_IMPL(fmov_ext_rm);
}

MIDFUNC(0,fmov_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fmov_rr);
}

MIDFUNC(0,fldcw_m_indexed,(RR4 index, IMM base))
{
	A64_NOT_IMPL(fldcw_m_indexed);
}

MIDFUNC(0,ftst_r,(FR r))
{
	A64_NOT_IMPL(ftst_r);
}

MIDFUNC(0,dont_care_fflags,(void))
{
	f_disassociate(FP_RESULT);
}

MIDFUNC(0,fsqrt_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fsqrt_rr);
}

MIDFUNC(0,fabs_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fabs_rr);
}

MIDFUNC(0,frndint_rr,(FW d, FR s))
{
	A64_NOT_IMPL(frndint_rr);
}

MIDFUNC(0,fgetexp_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fgetexp_rr);
}

MIDFUNC(0,fgetman_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fgetman_rr);
}

MIDFUNC(0,fsin_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fsin_rr);
}

MIDFUNC(0,fcos_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fcos_rr);
}

MIDFUNC(0,ftan_rr,(FW d, FR s))
{
	A64_NOT_IMPL(ftan_rr);
}

MIDFUNC(0,fsincos_rr,(FW d, FW c, FR s))
{
	A64_NOT_IMPL(fsincos_rr);
}

MIDFUNC(0,fscale_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(fscale_rr);
}

MIDFUNC(0,ftwotox_rr,(FW d, FR s))
{
	A64_NOT_IMPL(ftwotox_rr);
}

MIDFUNC(0,fetox_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fetox_rr);
}

MIDFUNC(0,fetoxM1_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fetoxM1_rr);
}

MIDFUNC(0,ftentox_rr,(FW d, FR s))
{
	A64_NOT_IMPL(ftentox_rr);
}

MIDFUNC(0,flog2_rr,(FW d, FR s))
{
	A64_NOT_IMPL(flog2_rr);
}

MIDFUNC(0,flogN_rr,(FW d, FR s))
{
	A64_NOT_IMPL(flogN_rr);
}

MIDFUNC(0,flogNP1_rr,(FW d, FR s))
{
	A64_NOT_IMPL(flogNP1_rr);
}

MIDFUNC(0,flog10_rr,(FW d, FR s))
{
	A64_NOT_IMPL(flog10_rr);
}

MIDFUNC(0,fasin_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fasin_rr);
}

MIDFUNC(0,facos_rr,(FW d, FR s))
{
	A64_NOT_IMPL(facos_rr);
}

MIDFUNC(0,fatan_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fatan_rr);
}

MIDFUNC(0,fatanh_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fatanh_rr);
}

MIDFUNC(0,fsinh_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fsinh_rr);
}

MIDFUNC(0,fcosh_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fcosh_rr);
}

MIDFUNC(0,ftanh_rr,(FW d, FR s))
{
	A64_NOT_IMPL(ftanh_rr);
}

MIDFUNC(0,fneg_rr,(FW d, FR s))
{
	A64_NOT_IMPL(fneg_rr);
}

MIDFUNC(0,fadd_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(fadd_rr);
}

MIDFUNC(0,fsub_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(fsub_rr);
}

MIDFUNC(0,fmul_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(fmul_rr);
}

MIDFUNC(0,frem_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(frem_rr);
}

MIDFUNC(0,frem1_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(frem1_rr);
}

MIDFUNC(0,fdiv_rr,(FRW d, FR s))
{
	A64_NOT_IMPL(fdiv_rr);
}

MIDFUNC(0,fcmp_rr,(FR d, FR s))
{
	A64_NOT_IMPL(fcmp_rr);
}

MIDFUNC(1,fflags_into_flags,(W2 tmp))
{
	A64_NOT_IMPL(fflags_into_flags);
}
