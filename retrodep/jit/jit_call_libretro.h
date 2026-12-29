/*
 *  jit_call_libretro.h
 *
 *  Call into the translated code. Included by retrodep/jit/compemu.h, after
 *  sysdeps.h, so that sysdeps.h stays the original UAE file.
 *
 *  The generated code changes registers, flags and memory: tell the compiler,
 *  otherwise -O3 keeps values in registers across the call.
 */
#ifndef JIT_CALL_LIBRETRO_H
#define JIT_CALL_LIBRETRO_H

#if defined(__GNUC__)
#  undef CALL_CODE_DIRECT
#  if defined(__aarch64__)
     /* the entry stub keeps the AAPCS64 call rules: a plain call is enough */
#    define CALL_CODE_DIRECT(ptr) { ((void (*)(void))(void *)(ptr))(); }
#  elif defined(__x86_64__)
#    define CALL_CODE_DIRECT(ptr) { void *jit_call_ = (void*)(ptr); __asm__ __volatile__("call *%0" : "+a" (jit_call_) : : "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "memory", "cc"); }
#  else
#    define CALL_CODE_DIRECT(ptr) { void *jit_call_ = (void*)(ptr); __asm__ __volatile__("call *%0" : "+a" (jit_call_) : : "ecx", "edx", "memory", "cc"); }
#  endif
#endif

#endif
