/*
 *  compemu_translate_arm64.c
 *
 *  AArch64 back end: the entry stub and the exit points of the translated code (create_popalls).
 *  Included by compemu_support.c only with CPU_arm64.
 */
STATIC_INLINE void create_popalls(void)
{
	current_compile_p=popallspace;
	set_target(current_compile_p);

	/* single entry: save x28/x30, x28 = base of the Amiga memory */
	pushall_call_handler = get_target();
	raw_push_regs_to_preserve();
	raw_mov_l_rm(REG_PC_TMP,(uintptr)&regs.pc_p);
	raw_and_l_ri(REG_PC_TMP,TAGMASK);
	raw_jmp_m_indexed((uintptr)cache_tags,REG_PC_TMP,sizeof(cacheline));

	/* exit points */
	align_target(16);
	popall_do_nothing=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)do_nothing);
	align_target(16);
	popall_execute_normal=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)execute_normal);
	align_target(16);
	popall_cache_miss=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)cache_miss);
	align_target(16);
	popall_smc_miss=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)smc_miss);
	align_target(16);
	popall_recompile_block=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)recompile_block);
	align_target(16);
	popall_exec_nostats=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)exec_nostats);
	align_target(16);
	popall_check_checksum=get_target();
	raw_pop_preserved_regs();
	raw_jmp((uintptr)check_checksum);

	flush_cpu_icache((void *)popallspace, (void *)get_target());
	current_compile_p=get_target();
}
