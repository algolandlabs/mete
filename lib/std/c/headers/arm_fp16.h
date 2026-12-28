/* std.c's arm_fp16.h: AArch64's functions of one half-precision
   number. What C computes the same way is C; the rest is the instruction
   by name. */
#ifndef __ARM_FP16_H
#define __ARM_FP16_H
#include <stdint.h>

typedef __fp16 float16_t;

#ifdef __ARM_FEATURE_FP16_SCALAR_ARITHMETIC
#define __ai static __inline__ __attribute__((__always_inline__, __nodebug__))

/* `+ - * /` through `float` round as they do at once: it has more than
   twice the bits and two. */
#define __D(name, op) __ai float16_t name(float16_t __a, float16_t __b) { return (float16_t)(__a op __b); }
__D(vaddh_f16, +) __D(vsubh_f16, -) __D(vmulh_f16, *) __D(vdivh_f16, /)
#undef __D
#define __D(name, op) \
	__ai uint16_t vc##name##h_f16(float16_t __a, float16_t __b) { return __a op __b ? 0xffff : 0; } \
	__ai uint16_t vc##name##zh_f16(float16_t __a) { return __a op 0 ? 0xffff : 0; }
__D(eq, ==) __D(ge, >=) __D(gt, >) __D(le, <=) __D(lt, <)
#undef __D
#define __D(name, op) __ai uint16_t vca##name##h_f16(float16_t __a, float16_t __b) { return __builtin_fabsf(__a) op __builtin_fabsf(__b) ? 0xffff : 0; }
__D(ge, >=) __D(gt, >) __D(le, <=) __D(lt, <)
#undef __D

#define __D(name, op) __ai float16_t name(float16_t __a) { float16_t __r; __asm__(op " %h0, %h1" : "=w"(__r) : "w"(__a)); return __r; }
__D(vabsh_f16, "fabs") __D(vnegh_f16, "fneg") __D(vsqrth_f16, "fsqrt") __D(vrecpeh_f16, "frecpe") __D(vrecpxh_f16, "frecpx") __D(vrsqrteh_f16, "frsqrte")
__D(vrndh_f16, "frintz") __D(vrndah_f16, "frinta") __D(vrndih_f16, "frinti") __D(vrndmh_f16, "frintm") __D(vrndnh_f16, "frintn") __D(vrndph_f16, "frintp") __D(vrndxh_f16, "frintx")
#undef __D
#define __D(name, op) __ai float16_t name(float16_t __a, float16_t __b) { float16_t __r; __asm__(op " %h0, %h1, %h2" : "=w"(__r) : "w"(__a), "w"(__b)); return __r; }
__D(vabdh_f16, "fabd") __D(vmaxh_f16, "fmax") __D(vminh_f16, "fmin") __D(vmaxnmh_f16, "fmaxnm") __D(vminnmh_f16, "fminnm")
__D(vmulxh_f16, "fmulx") __D(vrecpsh_f16, "frecps") __D(vrsqrtsh_f16, "frsqrts")
#undef __D
#define __D(name, op) __ai float16_t name(float16_t __a, float16_t __b, float16_t __c) { float16_t __r; __asm__(op " %h0, %h1, %h2, %h3" : "=w"(__r) : "w"(__b), "w"(__c), "w"(__a)); return __r; }
__D(vfmah_f16, "fmadd") __D(vfmsh_f16, "fmsub")
#undef __D

/* Integers: `u` is the instructions' sign, `c` and `r` the constraint and
   the width of the register the integer is in. */
#define __DC(name, op, I, c, r) __ai I##_t name(float16_t __a) { I##_t __r; __asm__(op " %" r "0, %h1" : "=" c(__r) : "w"(__a)); return __r; }
#define __D(I, S, u, c, r) \
	__ai float16_t vcvth_f16_##S(I##_t __a) { return (float16_t)__a; } \
	__DC(vcvth_##S##_f16, "fcvtz" u, I, c, r) __DC(vcvtah_##S##_f16, "fcvta" u, I, c, r) __DC(vcvtmh_##S##_f16, "fcvtm" u, I, c, r) \
	__DC(vcvtnh_##S##_f16, "fcvtn" u, I, c, r) __DC(vcvtph_##S##_f16, "fcvtp" u, I, c, r)
__D(int16, s16, "s", "w", "h") __D(uint16, u16, "u", "w", "h") __D(int32, s32, "s", "r", "w") __D(uint32, u32, "u", "r", "w") __D(int64, s64, "s", "r", "x") __D(uint64, u64, "u", "r", "x")
#undef __D
#undef __DC

/* With `n` bits after the point: macros, for `n` is the instruction's.
   The whole integer counts, of 32 and 64 bits too (clang's own header
   takes the low 16 bits of it). */
#define __N_TO(a, n, T, op, c, r) __extension__({ float16_t __r; T __s = (a); __asm__(op " %h0, %" r "1, %2" : "=w"(__r) : c(__s), "i"(n)); __r; })
#define __N_FROM(a, n, T, op, c, r) __extension__({ T __r; float16_t __s = (a); __asm__(op " %" r "0, %h1, %2" : "=" c(__r) : "w"(__s), "i"(n)); __r; })
#define vcvth_n_f16_s16(a, n) __N_TO(a, n, int16_t, "scvtf", "w", "h")
#define vcvth_n_f16_u16(a, n) __N_TO(a, n, uint16_t, "ucvtf", "w", "h")
#define vcvth_n_f16_s32(a, n) __N_TO(a, n, int32_t, "scvtf", "r", "w")
#define vcvth_n_f16_u32(a, n) __N_TO(a, n, uint32_t, "ucvtf", "r", "w")
#define vcvth_n_f16_s64(a, n) __N_TO(a, n, int64_t, "scvtf", "r", "x")
#define vcvth_n_f16_u64(a, n) __N_TO(a, n, uint64_t, "ucvtf", "r", "x")
#define vcvth_n_s16_f16(a, n) __N_FROM(a, n, int16_t, "fcvtzs", "w", "h")
#define vcvth_n_u16_f16(a, n) __N_FROM(a, n, uint16_t, "fcvtzu", "w", "h")
#define vcvth_n_s32_f16(a, n) __N_FROM(a, n, int32_t, "fcvtzs", "r", "w")
#define vcvth_n_u32_f16(a, n) __N_FROM(a, n, uint32_t, "fcvtzu", "r", "w")
#define vcvth_n_s64_f16(a, n) __N_FROM(a, n, int64_t, "fcvtzs", "r", "x")
#define vcvth_n_u64_f16(a, n) __N_FROM(a, n, uint64_t, "fcvtzu", "r", "x")
#undef __ai
#endif
#endif
