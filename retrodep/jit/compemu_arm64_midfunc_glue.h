/*
 *  compemu_arm64_midfunc_glue.h
 *
 *  AArch64 back end: the AArch64 midfuncs, and the helpers they need.
 *  Included by compemu_support.c only with CPU_arm64.
 */
/* debug helpers of the master engine used by the midfuncs */
#define jit_log2(...) ((void)0)
#define log_vwrite(r) ((void)0)
#include "compemu_midfunc_arm64.c"
/* FPU constants: no AArch64 FPU code (compfpu is not enabled) */
void fmovl_ri(FW r, IMMS i) { jit_abort(_T("fmovl_ri: no FPU on AArch64")); }
void fmovs_ri(FW r, IMM i) { jit_abort(_T("fmovs_ri: no FPU on AArch64")); }
void fmov_ri(FW r, IMM i1, IMM i2) { jit_abort(_T("fmov_ri: no FPU on AArch64")); }
void fmov_ext_ri(FW r, IMM i1, IMM i2, IMM i3) { jit_abort(_T("fmov_ext_ri: no FPU on AArch64")); }
/* compemu.c still has the x86 names: real variants come with translation */
void gen_bswap_32(uae_u32 r) { mid_bswap_32(r); }
void gen_bswap_16(uae_u32 r) { mid_bswap_16(r); }
/* the 2021 compemu.c calls setzflg_l(r); the AArch64 one needs a scratch register */
void setzflg_l(RW4 r) { simulate_bsf(S11, r); }
