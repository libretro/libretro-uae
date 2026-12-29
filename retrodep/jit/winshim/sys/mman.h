/* Windows replacement of <sys/mman.h> for the JIT builds: anonymous mappings only.
 * (Only used when building with HAVE_JIT=1 for platform=win; see Makefile.) */
#ifndef JIT_WIN_MMAN_H
#define JIT_WIN_MMAN_H
#include <stddef.h>
#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
#define MAP_SHARED 1
#define MAP_PRIVATE 2
#define MAP_FIXED 0x10
#define MAP_ANONYMOUS 0x20
#define MAP_ANON MAP_ANONYMOUS
#define MAP_NORESERVE 0x4000
#define MAP_FAILED ((void *)-1)
#define _SC_PAGESIZE 1
#define _SC_PHYS_PAGES 2
#ifdef __cplusplus
extern "C" {
#endif
void *jitwin_mmap(void *addr, size_t len, int prot, int flags);
int jitwin_munmap(void *addr, size_t len);
long long jitwin_sysconf(int name);
int mprotect(void *addr, size_t len, int prot);
#ifdef __cplusplus
}
#endif
#define mmap(a, l, p, f, fd, o) jitwin_mmap((a), (l), (p), (f))
#define munmap(a, l) jitwin_munmap((a), (l))
#define sysconf(n) jitwin_sysconf(n)
#endif
