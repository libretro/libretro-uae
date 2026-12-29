/* Windows support for the JIT memory code: mmap/munmap/sysconf on top of
 * VirtualAlloc (see winshim/sys/mman.h). Compiled only for platform=win with HAVE_JIT=1. */
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include "winshim/sys/mman.h"
#undef mmap
#undef munmap
#undef sysconf

void *jitwin_mmap(void *addr, size_t len, int prot, int flags)
{
	DWORD p = PAGE_READWRITE;
	void *r;
	if (prot & PROT_EXEC)
		p = PAGE_EXECUTE_READWRITE;
	else if (prot == PROT_NONE)
		p = PAGE_NOACCESS;
#ifdef _WIN64
	/* The generated code reaches the emulator's data (regs, ...) with RIP-relative
	 * 32 bit displacements, so executable memory has to be within 2GB of this DLL. */
	if (!addr && (prot & PROT_EXEC)) {
		uintptr_t ref = (uintptr_t)&jitwin_mmap;
		uintptr_t off;
		for (off = 0x00200000; off < 0x60000000; off += 0x00100000) {
			uintptr_t a[2];
			int k;
			a[0] = (ref + off) & ~(uintptr_t)0xffff;
			a[1] = (ref - off) & ~(uintptr_t)0xffff;
			for (k = 0; k < 2; k++) {
				r = VirtualAlloc((void *)a[k], len, MEM_RESERVE | MEM_COMMIT, p);
				if (r)
					return r;
			}
		}
	}
#endif
	r = VirtualAlloc(addr, len, MEM_RESERVE | MEM_COMMIT, p);
	if (!r && addr && !(flags & MAP_FIXED))
		r = VirtualAlloc(NULL, len, MEM_RESERVE | MEM_COMMIT, p);
	return r ? r : MAP_FAILED;
}

int jitwin_munmap(void *addr, size_t len)
{
	(void)len;
	return VirtualFree(addr, 0, MEM_RELEASE) ? 0 : -1;
}

long long jitwin_sysconf(int name)
{
	if (name == _SC_PAGESIZE) {
		SYSTEM_INFO si;
		GetSystemInfo(&si);
		return (long long)si.dwPageSize;
	}
	if (name == _SC_PHYS_PAGES) {
		MEMORYSTATUSEX ms;
		ms.dwLength = sizeof(ms);
		GlobalMemoryStatusEx(&ms);
		return (long long)(ms.ullTotalPhys / 4096);
	}
	return -1;
}
