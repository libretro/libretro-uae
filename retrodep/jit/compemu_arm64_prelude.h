/*
 *  compemu_arm64_prelude.h
 *
 *  AArch64 back end: names, error handling and the emitter that the AArch64 files take from the master engine.
 *  Included by compemu_support.c only with CPU_arm64.
 */
#include "flags_arm.h"
/* names used by the AArch64 files (from the master branch engine) */
static void invalidate_block(blockinfo* bi);
static void raise_in_cl_list(blockinfo* bi);
#define unlock2(r) unlock(r)
/* while a64_probe() tries every opcode, a missing piece must not abort the run */
#include <setjmp.h>
#include <stdarg.h>
#include <unistd.h>
static jmp_buf a64_probe_jb;
static int a64_probing;
static char a64_probe_msg[160];
static void a64_abort(const char *fmt, ...)
{
	char b[256];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(b, sizeof b, fmt, ap);
	va_end(ap);
	if (a64_probing) {
		strncpy(a64_probe_msg, b, sizeof a64_probe_msg - 1);
		longjmp(a64_probe_jb, 1);
	}
	/* the core's stderr is not usable (sysconfig.h): say it with write(2) too */
	if (write(2, b, strlen(b)) < 0) { }
	(jit_abort)("%s", b);
}
#define jit_abort(...) a64_abort(__VA_ARGS__)
#include "codegen_arm64.c"

