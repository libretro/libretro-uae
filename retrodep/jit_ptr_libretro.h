#ifndef JIT_PTR_LIBRETRO_H
#define JIT_PTR_LIBRETRO_H
/*
 * Host pointer types of the JIT for the libretro core.
 *
 * The JIT of the original code keeps host addresses in 32 bits. A libretro core
 * is a shared library loaded by the frontend: its data and the memory it maps
 * can be above 4GB, so on 64-bit hosts the pointers used as memory operands
 * must keep their full width. Included by retrodep/jit/compemu.h and
 * compemu_codegen.h (JIT builds only).
 */
#include "sysdeps.h"

#ifdef CPU_64_BIT
typedef uae_u64 uintptr;
typedef uae_s64 intptr;
#define JITPTR (uintptr)
#define JITMEM(x) ((uintptr)(x))
/* host pointers used as memory operands must keep their full width */
#undef PTR_TO_UINT32
#define PTR_TO_UINT32(p) ((uintptr)(p))
#define MEMADDR uintptr
#define MEMR uintptr
#define MEMW uintptr
#define MEMRW uintptr
#else
typedef uae_u32 uintptr;
typedef uae_s32 intptr;
#define JITPTR (uae_u32)(uintptr)
#define JITMEM(x) ((uae_u32)(uintptr)(x))
#define MEMADDR uae_s32
#define MEMR uae_u32
#define MEMW uae_u32
#define MEMRW uae_u32
#endif
#endif
