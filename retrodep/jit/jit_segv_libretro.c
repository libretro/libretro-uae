/* SIGSEGV handler of the JIT (x86-32 and x86-64).
 *
 * Generated code reads and writes the Amiga memory directly, at
 * natmem_offset + address (the sum is a 32 bit one when the code uses the
 * address size prefix). Addresses that have no memory behind them fault.
 * The fault is turned here into what a real Amiga does: the access goes
 * through the memory banks (a read of nothing, a write to nothing) and the
 * generated code goes on with the next instruction.
 *
 * The generated code swaps the bytes right after a load and right before a
 * store, so the value of the register is the swapped one.
 *
/* Included by compemu_support.c. */

#ifdef _WIN32
#include <windows.h>
typedef struct _CONTEXT JSEGV_CTX;
typedef uintptr_t jsegv_greg_t;
#ifdef __x86_64__
static jsegv_greg_t *jsegv_slot(JSEGV_CTX *c, int i)
{
	DWORD64 *r[16] = { &c->Rax, &c->Rcx, &c->Rdx, &c->Rbx, &c->Rsp, &c->Rbp, &c->Rsi, &c->Rdi,
		&c->R8, &c->R9, &c->R10, &c->R11, &c->R12, &c->R13, &c->R14, &c->R15 };
	return (jsegv_greg_t *)r[i];
}
#define JSEGV_IP_GET(c) ((uintptr_t)(c)->Rip)
#define JSEGV_IP_SET(c, v) ((c)->Rip = (DWORD64)(v))
#else
static jsegv_greg_t *jsegv_slot(JSEGV_CTX *c, int i)
{
	DWORD *r[8] = { &c->Eax, &c->Ecx, &c->Edx, &c->Ebx, &c->Esp, &c->Ebp, &c->Esi, &c->Edi };
	return (jsegv_greg_t *)r[i];
}
#define JSEGV_IP_GET(c) ((uintptr_t)(c)->Eip)
#define JSEGV_IP_SET(c, v) ((c)->Eip = (DWORD)(v))
#endif
#else
#include <signal.h>
#include <ucontext.h>
typedef ucontext_t JSEGV_CTX;
typedef greg_t jsegv_greg_t;
#ifdef __x86_64__
static const int jsegv_regs[16] = {
	REG_RAX, REG_RCX, REG_RDX, REG_RBX, REG_RSP, REG_RBP, REG_RSI, REG_RDI,
	REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15
};
#define JSEGV_IP REG_RIP
#else
static const int jsegv_regs[16] = {
	REG_EAX, REG_ECX, REG_EDX, REG_EBX, REG_ESP, REG_EBP, REG_ESI, REG_EDI,
	0, 0, 0, 0, 0, 0, 0, 0
};
#define JSEGV_IP REG_EIP
#endif
static jsegv_greg_t *jsegv_slot(JSEGV_CTX *c, int i) { return &c->uc_mcontext.gregs[jsegv_regs[i]]; }
#define JSEGV_IP_GET(c) ((uintptr_t)(c)->uc_mcontext.gregs[JSEGV_IP])
#define JSEGV_IP_SET(c, v) ((c)->uc_mcontext.gregs[JSEGV_IP] = (jsegv_greg_t)(v))
#endif

static void jsegv_fail(const uae_u8 *ip, const char *why, void *addr)
{
	int i;
	write_log("[JIT] SIGSEGV that can not be handled (%s): address %p, code at %p\n", why, addr, ip);
	for (i = 0; i < 16; i++)
		write_log("[JIT] byte %2d: %02x\n", i, ip[i]);
	abort();
}

static void jsegv_handle(JSEGV_CTX *ctx, void *fault)
{
	const uae_u8 *ip = (const uae_u8 *)JSEGV_IP_GET(ctx);
	const uae_u8 *p = ip;
	int opsize16 = 0, rex = 0;
	int op, modrm, mod, rm, reg, size, store = 0, immstore = 0, ext = 0, sx = 0;
	uae_u32 addr, val;

	if (ip < compiled_code || ip > current_compile_p)
		jsegv_fail(ip, "not in generated code", fault);

	/* prefixes */
	for (;;) {
		if (*p == 0x66) { opsize16 = 1; p++; }
		else if (*p == 0x67) { p++; }
		else if (*p >= 0x40 && *p <= 0x4f) { rex = *p++; break; }
		else break;
	}
	op = *p++;
	if (op == 0x0f) {
		/* movzx / movsx from byte or word memory */
		op = *p++;
		if (op != 0xb6 && op != 0xb7 && op != 0xbe && op != 0xbf)
			jsegv_fail(ip, "unknown 0f opcode", fault);
		size = (op & 1) ? 2 : 1;
		sx = (op >= 0xbe);
		ext = 1;
	} else if (op == 0x8a) { size = 1; }
	else if (op == 0x8b) { size = opsize16 ? 2 : 4; }
	else if (op == 0x88) { size = 1; store = 1; }
	else if (op == 0x89) { size = opsize16 ? 2 : 4; store = 1; }
	else if (op == 0xc6) { size = 1; store = 1; immstore = 1; }
	else if (op == 0xc7) { size = opsize16 ? 2 : 4; store = 1; immstore = 1; }
	else jsegv_fail(ip, "unknown opcode", fault);
	if ((rex & 8) && !ext)
		jsegv_fail(ip, "64 bit access", fault);

	modrm = *p++;
	mod = modrm >> 6;
	rm = modrm & 7;
	reg = ((modrm >> 3) & 7) | ((rex & 4) ? 8 : 0);
	if (mod == 3)
		jsegv_fail(ip, "register operand", fault);
	if (rm == 4) {
		int sib = *p++;
		if (mod == 0 && (sib & 7) == 5)
			p += 4;
	} else if (mod == 0 && rm == 5) {
		p += 4;
	}
	if (mod == 1) p += 1;
	else if (mod == 2) p += 4;

	addr = (uae_u32)((uintptr_t)fault - (uintptr_t)natmem_offset);

	if (store) {
		if (immstore) {
			if (size == 1) val = *p++;
			else if (size == 2) { val = p[0] | (p[1] << 8); p += 2; }
			else { val = p[0] | (p[1] << 8) | (p[2] << 16) | ((uae_u32)p[3] << 24); p += 4; }
		} else if (size == 1 && !rex && reg >= 4 && reg < 8) {
			val = ((*jsegv_slot(ctx, reg - 4)) >> 8) & 0xff;
		} else {
			val = (uae_u32)(*jsegv_slot(ctx, reg));
		}
		switch (size) {
		case 1: put_byte(addr, val & 0xff); break;
		case 2: put_word(addr, (uae_u16)((val >> 8) | (val << 8))); break;
		default: put_long(addr, (val >> 24) | ((val >> 8) & 0xff00) | ((val << 8) & 0xff0000) | (val << 24)); break;
		}
	} else {
		if (size == 1) {
			val = get_byte(addr);
		} else if (size == 2) {
			uae_u16 w = get_word(addr);
			val = (uae_u16)((w >> 8) | (w << 8));
		} else {
			uae_u32 l = get_long(addr);
			val = (l >> 24) | ((l >> 8) & 0xff00) | ((l << 8) & 0xff0000) | (l << 24);
		}
		if (ext) {
			if (sx) val = (size == 1) ? (uae_u32)(uae_s32)(uae_s8)val : (uae_u32)(uae_s32)(uae_s16)val;
			(*jsegv_slot(ctx, reg)) = (jsegv_greg_t)(opsize16 ? val & 0xffff : val);
		} else if (size == 1) {
			if (!rex && reg >= 4 && reg < 8) {
				jsegv_greg_t *g = jsegv_slot(ctx, reg - 4);
				*g = (*g & ~(jsegv_greg_t)0xff00) | ((jsegv_greg_t)(val & 0xff) << 8);
			} else {
				jsegv_greg_t *g = jsegv_slot(ctx, reg);
				*g = (*g & ~(jsegv_greg_t)0xff) | (val & 0xff);
			}
		} else if (size == 2) {
			jsegv_greg_t *g = jsegv_slot(ctx, reg);
			*g = (*g & ~(jsegv_greg_t)0xffff) | (val & 0xffff);
		} else {
			(*jsegv_slot(ctx, reg)) = (jsegv_greg_t)(uae_u32)val;
		}
	}
	JSEGV_IP_SET(ctx, p);
}

#ifdef _WIN32
static LONG CALLBACK jitwin_vec(EXCEPTION_POINTERS *ep)
{
	const uae_u8 *ip;
	if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
		return EXCEPTION_CONTINUE_SEARCH;
	ip = (const uae_u8 *)JSEGV_IP_GET(ep->ContextRecord);
	if (ip < compiled_code || ip > current_compile_p)
		return EXCEPTION_CONTINUE_SEARCH;
	jsegv_handle(ep->ContextRecord, (void *)ep->ExceptionRecord->ExceptionInformation[1]);
	return EXCEPTION_CONTINUE_EXECUTION;
}
static void jitwin_install_vec(void)
{
	static int done;
	if (!done) {
		AddVectoredExceptionHandler(1, jitwin_vec);
		done = 1;
	}
}
#else
static void vec(int sig, siginfo_t *info, void *_ct)
{
	jsegv_handle((ucontext_t *)_ct, info->si_addr);
}
#endif
