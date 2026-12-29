/* The generated code of the x86-64 JIT reaches the bank tables with 32-bit absolute
 * displacements, which is impossible for the static data of a position independent
 * shared library (it sits above 4GB). They are allocated below 2GB here instead. */
#include "sysconfig.h"
#include "sysdeps.h"
#include "options.h"
#include "memory_uae.h"

#if defined(__LIBRETRO_JIT_ENABLE__) && defined(__x86_64__)
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

addrbank **mem_banks;
uae_u8 **baseaddr;

static void *alloc_below_2gb(size_t size)
{
	/* top of the first 2GB; the area from 16MB up is used by the Amiga memory */
	uintptr_t hint;
	for (hint = 0x7ff00000; hint > 0x70000000; hint -= 0x00100000) {
#ifdef _WIN32
		void *p = VirtualAlloc((void *) hint, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		if (p)
			return p;
#else
		void *p = mmap((void *) hint, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (p == (void *) hint)
			return p;
		if (p != MAP_FAILED)
			munmap(p, size);
#endif
	}
	return NULL;
}

static void __attribute__((constructor)) alloc_low_bank_tables(void)
{
	mem_banks = (addrbank **) alloc_below_2gb(MEMORY_BANKS * sizeof(addrbank *));
	baseaddr = (uae_u8 **) alloc_below_2gb(MEMORY_BANKS * sizeof(uae_u8 *));
	if (!mem_banks || !baseaddr) {
		write_log("JIT: can't allocate bank tables below 2GB\n");
		abort();
	}
}
#endif
