/*************************************************************************
* AArch64: handling of direct memory accesses that hit special memory   *
*                                                                       *
* Compiled code reads/writes the emulated memory with                   *
*     ldr/ldrh/ldrb  rt, [x28, wm, uxtw]      str/strh/strb rt, [...]   *
* If the address is in a zone that is not plain RAM/ROM (chipset, I/O,  *
* unmapped), the access faults. Here we find the faulting instruction,  *
* do the access through the normal memory banks, skip the instruction   *
* and throw the block away so it is recompiled with the slow path.      *
*************************************************************************/

#ifdef NATMEM_OFFSET
#include <signal.h>
#include <ucontext.h>

static struct sigaction a64_old_segv;
static int a64_handler_installed = 0;

#define A64_CTX(context)    (((ucontext_t *)(context))->uc_mcontext)
#define A64_CTX_PC(context) (A64_CTX(context).pc)
#define A64_CTX_X(context, n) (A64_CTX(context).regs[n])

static int a64_delete_trigger(blockinfo *bi, void *pc)
{
	while (bi) {
		if (bi->handler && (uae_u8 *)bi->direct_handler <= (uae_u8 *)pc &&
				(uae_u8 *)bi->nexthandler > (uae_u8 *)pc) {
			invalidate_block(bi);
			raise_in_cl_list(bi);
			set_special(0);
			return 1;
		}
		bi = bi->next;
	}
	return 0;
}

/* Recognise only what we emit: ldr/ldrh/ldrb and str/strh/strb with the
 * register offset form [x28, wM, uxtw] (no shift). Returns 1 if recognised. */
static int a64_decode_access(uae_u32 insn, int *rt, int *size, int *is_load)
{
	/* mask: size/opc bits cleared except load/store, keep bit21=1, option=010, S=0, 10 */
	uae_u32 m = insn & 0x3FE0FC00;
	if (m != 0x38604800 && m != 0x38204800)
		return 0;
	if (((insn >> 5) & 31) != JIT_A64_MEMBASE)
		return 0;
	*is_load = (m == 0x38604800);
	*size = 1 << (insn >> 30);
	*rt = insn & 31;
	return *size <= 4;
}

static int a64_handle_access(uintptr_t fault_addr, void *context)
{
	uae_u8 *fault_pc = (uae_u8 *)A64_CTX_PC(context);

	if (!canbang || !currprefs.cachesize)
		return 0;
	if (fault_pc < compiled_code || fault_pc > current_compile_p)
		return 0;
	/* the guest address must be inside the 4 GB window of the emulated memory */
	if ((uint64_t)(fault_addr - (uintptr_t)NATMEM_OFFSET) > (uint64_t)0xffffffffu)
		return 0;

	uae_u32 insn = *(uae_u32 *)fault_pc;
	int rt, size, is_load;
	if (!a64_decode_access(insn, &rt, &size, &is_load) || rt == 31) {
		write_log(_T("JIT: Can't handle access PC=%p insn=%08x!\n"), fault_pc, insn);
		return 0;
	}

	uae_u32 addr = (uae_u32)(fault_addr - (uintptr_t)NATMEM_OFFSET);
	uint64_t *pr = (uint64_t *)&A64_CTX_X(context, rt);

	if (is_load) {
		switch (size) {
		case 1: *pr = get_byte(addr); break;
		case 2: *pr = do_byteswap_16(get_word(addr)); break;
		default: *pr = do_byteswap_32(get_long(addr)); break;
		}
	} else {
		switch (size) {
		case 1: put_byte(addr, (uae_u8)*pr); break;
		case 2: put_word(addr, do_byteswap_16((uae_u16)*pr)); break;
		default: put_long(addr, do_byteswap_32((uae_u32)*pr)); break;
		}
	}
	A64_CTX_PC(context) += 4;

	if (a64_delete_trigger(active, fault_pc))
		return 1;
	if (a64_delete_trigger(dormant, fault_pc))
		return 1;
	set_special(0);
	return 1;
}

static void a64_sigsegv_handler(int signum, siginfo_t *info, void *context)
{
	if (a64_handle_access((uintptr_t)info->si_addr, context))
		return;

	/* not ours: pass it on to whoever was installed before us (e.g. the
	 * Android runtime), or crash normally */
	if (a64_old_segv.sa_flags & SA_SIGINFO) {
		if (a64_old_segv.sa_sigaction) {
			a64_old_segv.sa_sigaction(signum, info, context);
			return;
		}
	} else if (a64_old_segv.sa_handler != SIG_DFL && a64_old_segv.sa_handler != SIG_IGN) {
		a64_old_segv.sa_handler(signum);
		return;
	}
	signal(SIGSEGV, SIG_DFL);
}

static void install_exception_handler(void)
{
	if (a64_handler_installed)
		return;
	struct sigaction act;
	memset(&act, 0, sizeof act);
	act.sa_sigaction = a64_sigsegv_handler;
	sigemptyset(&act.sa_mask);
	act.sa_flags = SA_SIGINFO;
	write_log(_T("JIT: Installing segfault handler\n"));
	if (sigaction(SIGSEGV, &act, &a64_old_segv) == 0)
		a64_handler_installed = 1;
}

#else
static inline void install_exception_handler(void) { }
#endif
