/* std.c's arm_neon.h: Arm's Advanced SIMD functions for AArch64
   (the "Arm Neon Intrinsics Reference"), written on GNU vectors.

   What C can say lane by lane is said in C, so the optimizer sees it; what
   it cannot say in one step (saturating doubling multiplies, shifts by
   variable signed counts, estimates, tables of bits) is the instruction,
   in `__asm__`. The functions of an extension (dot product, AES, SHA, ...)
   are here when the target has it (`__ARM_FEATURE_*`).

   The functions come from lists: an entry `X(q, S, U, G, N, B)` is one
   vector type: `q` or nothing (16 or 8 bytes), the suffix of its type
   (`s8`), of the unsigned and of the signed one as wide, its lanes, the
   bits of a lane. Inside, a vector type is `__n_s8` or `__nq_s8`, a lane's
   `__e_s8`. Names are reserved ones: a program's macros cannot reach them. */
#ifndef __ARM_NEON_H
#define __ARM_NEON_H
#ifndef __ARM_NEON
#error "NEON is not enabled for this target"
#endif
#include <stdint.h>

typedef __fp16 float16_t;
typedef float float32_t;
typedef double float64_t;
typedef uint8_t poly8_t;
typedef uint16_t poly16_t;
typedef uint64_t poly64_t;
typedef __uint128_t poly128_t;

#define __ai static __inline__ __attribute__((__always_inline__, __nodebug__))

/* --- Types ------------------------------------------------------------ */

/* A vector type, the structs of 2, 3 and 4 of it, and the vectors of as
   many lanes `vld3` and the like read and write at once. */
#define __N_TYPE(T, q, S, N, A) \
	typedef __attribute__((A(N))) T##_t T##x##N##_t; \
	typedef T##x##N##_t __n##q##_##S; \
	typedef T##x##N##_t __nu##q##_##S __attribute__((__aligned__(1))); \
	typedef struct T##x##N##x2_t { T##x##N##_t val[2]; } T##x##N##x2_t; \
	typedef struct T##x##N##x3_t { T##x##N##_t val[3]; } T##x##N##x3_t; \
	typedef struct T##x##N##x4_t { T##x##N##_t val[4]; } T##x##N##x4_t; \
	typedef T##x##N##x2_t __n##q##2_##S; \
	typedef T##x##N##x3_t __n##q##3_##S; \
	typedef T##x##N##x4_t __n##q##4_##S; \
	typedef T##_t __w##q##2_##S __attribute__((__ext_vector_type__(N * 2), __aligned__(1))); \
	typedef T##_t __w##q##3_##S __attribute__((__ext_vector_type__(N * 3), __aligned__(1))); \
	typedef T##_t __w##q##4_##S __attribute__((__ext_vector_type__(N * 4), __aligned__(1)));
#define __N_TYPES(T, S, N, M, A) typedef T##_t __e_##S; __N_TYPE(T, , S, N, A) __N_TYPE(T, q, S, M, A)
__N_TYPES(int8, s8, 8, 16, __neon_vector_type__)
__N_TYPES(int16, s16, 4, 8, __neon_vector_type__)
__N_TYPES(int32, s32, 2, 4, __neon_vector_type__)
__N_TYPES(int64, s64, 1, 2, __neon_vector_type__)
__N_TYPES(uint8, u8, 8, 16, __neon_vector_type__)
__N_TYPES(uint16, u16, 4, 8, __neon_vector_type__)
__N_TYPES(uint32, u32, 2, 4, __neon_vector_type__)
__N_TYPES(uint64, u64, 1, 2, __neon_vector_type__)
__N_TYPES(float16, f16, 4, 8, __neon_vector_type__)
__N_TYPES(float32, f32, 2, 4, __neon_vector_type__)
__N_TYPES(float64, f64, 1, 2, __neon_vector_type__)
__N_TYPES(poly8, p8, 8, 16, __neon_polyvector_type__)
__N_TYPES(poly16, p16, 4, 8, __neon_polyvector_type__)
__N_TYPES(poly64, p64, 1, 2, __neon_polyvector_type__)

/* --- Lists ------------------------------------------------------------ */

#define __L_S8(X) X(, s8, u8, s8, 8, 8) X(q, s8, u8, s8, 16, 8)
#define __L_S16(X) X(, s16, u16, s16, 4, 16) X(q, s16, u16, s16, 8, 16)
#define __L_S32(X) X(, s32, u32, s32, 2, 32) X(q, s32, u32, s32, 4, 32)
#define __L_S64(X) X(, s64, u64, s64, 1, 64) X(q, s64, u64, s64, 2, 64)
#define __L_U8(X) X(, u8, u8, s8, 8, 8) X(q, u8, u8, s8, 16, 8)
#define __L_U16(X) X(, u16, u16, s16, 4, 16) X(q, u16, u16, s16, 8, 16)
#define __L_U32(X) X(, u32, u32, s32, 2, 32) X(q, u32, u32, s32, 4, 32)
#define __L_U64(X) X(, u64, u64, s64, 1, 64) X(q, u64, u64, s64, 2, 64)
#define __L_F16(X) X(, f16, u16, s16, 4, 16) X(q, f16, u16, s16, 8, 16)
#define __L_F32(X) X(, f32, u32, s32, 2, 32) X(q, f32, u32, s32, 4, 32)
#define __L_F64(X) X(, f64, u64, s64, 1, 64) X(q, f64, u64, s64, 2, 64)
#define __L_P8(X) X(, p8, u8, s8, 8, 8) X(q, p8, u8, s8, 16, 8)
#define __L_P16(X) X(, p16, u16, s16, 4, 16) X(q, p16, u16, s16, 8, 16)
#define __L_P64(X) X(, p64, u64, s64, 1, 64) X(q, p64, u64, s64, 2, 64)
#define __L_S(X) __L_S8(X) __L_S16(X) __L_S32(X)
#define __L_U(X) __L_U8(X) __L_U16(X) __L_U32(X)
#define __L_I(X) __L_S(X) __L_U(X)
#define __L_IL(X) __L_I(X) __L_S64(X) __L_U64(X)
#define __L_F(X) __L_F32(X) __L_F64(X)
/* Those computed with: half precision where the machine does. */
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
#define __L_HALF(X) __L_F16(X)
#else
#define __L_HALF(X)
#endif
#define __L_FC(X) __L_HALF(X) __L_F(X)
#define __L_P(X) __L_P8(X) __L_P16(X) __L_P64(X)
#define __L_ALL(X) __L_IL(X) __L_F16(X) __L_F(X) __L_P(X)
/* The types of more than one lane in both sizes. */
#define __L_MANY(X) __L_I(X) __L_F16(X) __L_F32(X) __L_P8(X) __L_P16(X)
/* The 16-byte ones of two lanes. */
#define __L_TWO(X) X(q, s64, u64, s64, 2, 64) X(q, u64, u64, s64, 2, 64) X(q, f64, u64, s64, 2, 64) X(q, p64, u64, s64, 2, 64)
/* Those a multiply by one lane takes. */
#define __L_M(X) __L_S16(X) __L_S32(X) __L_U16(X) __L_U32(X) __L_F32(X)

/* Widening: X(S, W, U, UW, N, B), a lane type, the one twice as wide, both
   unsigned, the lanes of 8 bytes of `S`, the bits of its lane. */
#define __L_WS(X) X(s16, s32, u16, u32, 4, 16) X(s32, s64, u32, u64, 2, 32)
#define __L_WU(X) X(u16, u32, u16, u32, 4, 16) X(u32, u64, u32, u64, 2, 32)
#define __L_WM(X) __L_WS(X) __L_WU(X)
#define __L_WSA(X) X(s8, s16, u8, u16, 8, 8) __L_WS(X)
#define __L_W(X) __L_WSA(X) X(u8, u16, u8, u16, 8, 8) __L_WU(X)

/* One lane on its own: X(l, S, U, G, N, B), the letter of its register. */
#define __L_1S(X) X(b, s8, u8, s8, 8, 8) X(h, s16, u16, s16, 4, 16) X(s, s32, u32, s32, 2, 32) X(d, s64, u64, s64, 1, 64)
#define __L_1U(X) X(b, u8, u8, s8, 8, 8) X(h, u16, u16, s16, 4, 16) X(s, u32, u32, s32, 2, 32) X(d, u64, u64, s64, 1, 64)
#define __L_1D(X) X(d, s64, u64, s64, 1, 64) X(d, u64, u64, s64, 1, 64)
#define __L_1F(X) X(s, f32, u32, s32, 2, 32) X(d, f64, u64, s64, 1, 64)
#define __L_1(X) __L_1S(X) __L_1U(X)

/* --- Lanes of shuffles ------------------------------------------------ */

#define __DUP_1(x) x
#define __DUP_2(x) x, x
#define __DUP_4(x) x, x, x, x
#define __DUP_8(x) __DUP_4(x), __DUP_4(x)
#define __DUP_16(x) __DUP_8(x), __DUP_8(x)
/* `N` lanes from `i`, `k` apart. */
#define __IX_1(i, k) (i)
#define __IX_2(i, k) (i), (i) + (k)
#define __IX_4(i, k) __IX_2(i, k), __IX_2((i) + 2 * (k), k)
#define __IX_8(i, k) __IX_4(i, k), __IX_4((i) + 4 * (k), k)
#define __IX_16(i, k) __IX_8(i, k), __IX_8((i) + 8 * (k), k)
/* Pairs: `N / 2` times lane `i` and lane `i + d`, `k` apart. */
#define __IP_2(i, d, k) (i), (i) + (d)
#define __IP_4(i, d, k) __IP_2(i, d, k), __IP_2((i) + (k), d, k)
#define __IP_8(i, d, k) __IP_4(i, d, k), __IP_4((i) + 2 * (k), d, k)
#define __IP_16(i, d, k) __IP_8(i, d, k), __IP_8((i) + 4 * (k), d, k)
/* Groups of `g` lanes turned around, of `N`. */
#define __IR2_2(i) (i) + 1, (i)
#define __IR2_4(i) __IR2_2(i), __IR2_2((i) + 2)
#define __IR2_8(i) __IR2_4(i), __IR2_4((i) + 4)
#define __IR2_16(i) __IR2_8(i), __IR2_8((i) + 8)
#define __IR4_4(i) (i) + 3, (i) + 2, (i) + 1, (i)
#define __IR4_8(i) __IR4_4(i), __IR4_4((i) + 4)
#define __IR4_16(i) __IR4_8(i), __IR4_8((i) + 8)
#define __IR8_8(i) __IR4_4((i) + 4), __IR4_4(i)
#define __IR8_16(i) __IR8_8(i), __IR8_8((i) + 8)
/* Lane `j` of `k` vectors of `N` lanes one after another, for each `j`. */
#define __IS2(j, N) (j), (j) + (N)
#define __IS3(j, N) __IS2(j, N), (j) + 2 * (N)
#define __IS4(j, N) __IS3(j, N), (j) + 3 * (N)
#define __IS_1(I, j, N) I(j, N)
#define __IS_2(I, j, N) I(j, N), I((j) + 1, N)
#define __IS_4(I, j, N) __IS_2(I, j, N), __IS_2(I, (j) + 2, N)
#define __IS_8(I, j, N) __IS_4(I, j, N), __IS_4(I, (j) + 4, N)
#define __IS_16(I, j, N) __IS_8(I, j, N), __IS_8(I, (j) + 8, N)

#define __sh __builtin_shufflevector

/* --- Instructions ----------------------------------------------------- */

/* Operand `i` as a vector of the type `q`, `B` names. */
#define __O_8(i) "%" #i ".8b"
#define __Oq_8(i) "%" #i ".16b"
#define __O_16(i) "%" #i ".4h"
#define __Oq_16(i) "%" #i ".8h"
#define __O_32(i) "%" #i ".2s"
#define __Oq_32(i) "%" #i ".4s"
#define __O_64(i) "%d" #i
#define __Oq_64(i) "%" #i ".2d"
#define __ASM1(name, op, q, S, B) \
	__ai __n##q##_##S name##q##_##S(__n##q##_##S __a) { \
		__n##q##_##S __r; \
		__asm__(op " " __O##q##_##B(0) ", " __O##q##_##B(1) : "=w"(__r) : "w"(__a)); \
		return __r; \
	}
#define __ASM2(name, op, q, S, T, B) \
	__ai __n##q##_##S name##q##_##S(__n##q##_##S __a, __n##q##_##T __b) { \
		__n##q##_##S __r; \
		__asm__(op " " __O##q##_##B(0) ", " __O##q##_##B(1) ", " __O##q##_##B(2) : "=w"(__r) : "w"(__a), "w"(__b)); \
		return __r; \
	}
#define __ASM3(name, op, q, S, T, B) \
	__ai __n##q##_##S name##q##_##S(__n##q##_##S __a, __n##q##_##T __b, __n##q##_##T __c) { \
		__asm__(op " " __O##q##_##B(0) ", " __O##q##_##B(1) ", " __O##q##_##B(2) : "+w"(__a) : "w"(__b), "w"(__c)); \
		return __a; \
	}

/* --- Making, taking apart, casts -------------------------------------- */

#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vdup##q##_n_##S(__e_##S __x) { return (__n##q##_##S){__DUP_##N(__x)}; } \
	__ai __n##q##_##S vmov##q##_n_##S(__e_##S __x) { return (__n##q##_##S){__DUP_##N(__x)}; } \
	__ai __e_##S vget##q##_lane_##S(__n##q##_##S __a, const int __n) { return __a[__n]; } \
	__ai __n##q##_##S vset##q##_lane_##S(__e_##S __x, __n##q##_##S __a, const int __n) { __a[__n] = __x; return __a; } \
	__ai __n##q##_##S vdup##q##_lane_##S(__n_##S __a, const int __n) { return vdup##q##_n_##S(__a[__n]); } \
	__ai __n##q##_##S vdup##q##_laneq_##S(__nq_##S __a, const int __n) { return vdup##q##_n_##S(__a[__n]); } \
	__ai __n##q##_##S vcopy##q##_lane_##S(__n##q##_##S __a, const int __n, __n_##S __b, const int __m) { __a[__n] = __b[__m]; return __a; } \
	__ai __n##q##_##S vcopy##q##_laneq_##S(__n##q##_##S __a, const int __n, __nq_##S __b, const int __m) { __a[__n] = __b[__m]; return __a; }
__L_ALL(__D)
#undef __D

#define __D(S, N, M) \
	__ai __n_##S vget_low_##S(__nq_##S __a) { return (__n_##S)__sh(__a, __a, __IX_##N(0, 1)); } \
	__ai __n_##S vget_high_##S(__nq_##S __a) { return (__n_##S)__sh(__a, __a, __IX_##N(N, 1)); } \
	__ai __nq_##S vcombine_##S(__n_##S __a, __n_##S __b) { return (__nq_##S)__sh(__a, __b, __IX_##M(0, 1)); } \
	__ai __n_##S vcreate_##S(uint64_t __x) { return (__n_##S)__x; }
__D(s8, 8, 16) __D(s16, 4, 8) __D(s32, 2, 4) __D(s64, 1, 2)
__D(u8, 8, 16) __D(u16, 4, 8) __D(u32, 2, 4) __D(u64, 1, 2)
__D(f16, 4, 8) __D(f32, 2, 4) __D(f64, 1, 2)
__D(p8, 8, 16) __D(p16, 4, 8) __D(p64, 1, 2)
#undef __D

#define __D(l, S) \
	__ai __e_##S vdup##l##_lane_##S(__n_##S __a, const int __n) { return __a[__n]; } \
	__ai __e_##S vdup##l##_laneq_##S(__nq_##S __a, const int __n) { return __a[__n]; }
__D(b, s8) __D(b, u8) __D(b, p8) __D(h, s16) __D(h, u16) __D(h, p16) __D(h, f16)
__D(s, s32) __D(s, u32) __D(s, f32) __D(d, s64) __D(d, u64) __D(d, f64) __D(d, p64)
#undef __D

/* The bits of a vector as another's: from `S` to each other type. */
#define __D1(q, T, S) __ai __n##q##_##T vreinterpret##q##_##T##_##S(__n##q##_##S __a) { return (__n##q##_##T)__a; }
#define __D8(q, S) __D1(q, s16, S) __D1(q, s32, S) __D1(q, s64, S) __D1(q, u16, S) __D1(q, u32, S) __D1(q, u64, S) __D1(q, f16, S) __D1(q, f32, S) __D1(q, f64, S) __D1(q, p16, S) __D1(q, p64, S)
#define __D16(q, S) __D1(q, s8, S) __D1(q, s32, S) __D1(q, s64, S) __D1(q, u8, S) __D1(q, u32, S) __D1(q, u64, S) __D1(q, f32, S) __D1(q, f64, S) __D1(q, p8, S) __D1(q, p64, S)
#define __D32(q, S) __D1(q, s8, S) __D1(q, s16, S) __D1(q, s64, S) __D1(q, u8, S) __D1(q, u16, S) __D1(q, u64, S) __D1(q, f16, S) __D1(q, f64, S) __D1(q, p8, S) __D1(q, p16, S) __D1(q, p64, S)
#define __D64(q, S) __D1(q, s8, S) __D1(q, s16, S) __D1(q, s32, S) __D1(q, u8, S) __D1(q, u16, S) __D1(q, u32, S) __D1(q, f16, S) __D1(q, f32, S) __D1(q, p8, S) __D1(q, p16, S)
#define __D(q) \
	__D8(q, s8) __D1(q, u8, s8) __D1(q, p8, s8) __D8(q, u8) __D1(q, s8, u8) __D1(q, p8, u8) __D8(q, p8) __D1(q, s8, p8) __D1(q, u8, p8) \
	__D16(q, s16) __D1(q, u16, s16) __D1(q, p16, s16) __D1(q, f16, s16) __D16(q, u16) __D1(q, s16, u16) __D1(q, p16, u16) __D1(q, f16, u16) \
	__D16(q, p16) __D1(q, s16, p16) __D1(q, u16, p16) __D1(q, f16, p16) __D16(q, f16) __D1(q, s16, f16) __D1(q, u16, f16) __D1(q, p16, f16) \
	__D32(q, s32) __D1(q, u32, s32) __D1(q, f32, s32) __D32(q, u32) __D1(q, s32, u32) __D1(q, f32, u32) __D32(q, f32) __D1(q, s32, f32) __D1(q, u32, f32) \
	__D64(q, s64) __D1(q, u64, s64) __D1(q, f64, s64) __D1(q, p64, s64) __D64(q, u64) __D1(q, s64, u64) __D1(q, f64, u64) __D1(q, p64, u64) \
	__D64(q, f64) __D1(q, s64, f64) __D1(q, u64, f64) __D1(q, p64, f64) __D64(q, p64) __D1(q, s64, p64) __D1(q, u64, p64) __D1(q, f64, p64)
__D() __D(q)
#undef __D
#undef __D1
#undef __D8
#undef __D16
#undef __D32
#undef __D64
#define __D(S) \
	__ai poly128_t vreinterpretq_p128_##S(__nq_##S __a) { return (poly128_t)__a; } \
	__ai __nq_##S vreinterpretq_##S##_p128(poly128_t __a) { return (__nq_##S)__a; }
__D(s8) __D(s16) __D(s32) __D(s64) __D(u8) __D(u16) __D(u32) __D(u64) __D(f16) __D(f32) __D(f64) __D(p8) __D(p16) __D(p64)
#undef __D

/* --- Memory ----------------------------------------------------------- */

#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vld1##q##_##S(const __e_##S *__p) { return *(const __nu##q##_##S *)__p; } \
	__ai void vst1##q##_##S(__e_##S *__p, __n##q##_##S __a) { *(__nu##q##_##S *)__p = __a; } \
	__ai __n##q##_##S vld1##q##_dup_##S(const __e_##S *__p) { return vdup##q##_n_##S(*__p); } \
	__ai __n##q##_##S vld1##q##_lane_##S(const __e_##S *__p, __n##q##_##S __a, const int __n) { __a[__n] = *__p; return __a; } \
	__ai void vst1##q##_lane_##S(__e_##S *__p, __n##q##_##S __a, const int __n) { *__p = __a[__n]; } \
	__DK(q, S, N, 2) __DK(q, S, N, 3) __DK(q, S, N, 4) \
	__ai __n##q##2_##S vld2##q##_##S(const __e_##S *__p) { \
		__w##q##2_##S __w = *(const __w##q##2_##S *)__p; \
		return (__n##q##2_##S){{(__n##q##_##S)__sh(__w, __w, __IX_##N(0, 2)), (__n##q##_##S)__sh(__w, __w, __IX_##N(1, 2))}}; \
	} \
	__ai __n##q##3_##S vld3##q##_##S(const __e_##S *__p) { \
		__w##q##3_##S __w = *(const __w##q##3_##S *)__p; \
		return (__n##q##3_##S){{(__n##q##_##S)__sh(__w, __w, __IX_##N(0, 3)), (__n##q##_##S)__sh(__w, __w, __IX_##N(1, 3)), (__n##q##_##S)__sh(__w, __w, __IX_##N(2, 3))}}; \
	} \
	__ai __n##q##4_##S vld4##q##_##S(const __e_##S *__p) { \
		__w##q##4_##S __w = *(const __w##q##4_##S *)__p; \
		return (__n##q##4_##S){{(__n##q##_##S)__sh(__w, __w, __IX_##N(0, 4)), (__n##q##_##S)__sh(__w, __w, __IX_##N(1, 4)), (__n##q##_##S)__sh(__w, __w, __IX_##N(2, 4)), (__n##q##_##S)__sh(__w, __w, __IX_##N(3, 4))}}; \
	} \
	__ai void vst2##q##_##S(__e_##S *__p, __n##q##2_##S __a) { \
		*(__w##q##2_##S *)__p = (__w##q##2_##S)__sh(__a.val[0], __a.val[1], __IS_##N(__IS2, 0, N)); \
	} \
	__ai void vst3##q##_##S(__e_##S *__p, __n##q##3_##S __a) { \
		__w##q##2_##S __l = (__w##q##2_##S)__sh(__a.val[0], __a.val[1], __IX_##N(0, 1), __IX_##N(N, 1)); \
		__w##q##2_##S __h = (__w##q##2_##S)__sh(__a.val[2], __a.val[2], __IX_##N(0, 1), __IX_##N(0, 1)); \
		*(__w##q##3_##S *)__p = (__w##q##3_##S)__sh(__l, __h, __IS_##N(__IS3, 0, N)); \
	} \
	__ai void vst4##q##_##S(__e_##S *__p, __n##q##4_##S __a) { \
		__w##q##2_##S __l = (__w##q##2_##S)__sh(__a.val[0], __a.val[1], __IX_##N(0, 1), __IX_##N(N, 1)); \
		__w##q##2_##S __h = (__w##q##2_##S)__sh(__a.val[2], __a.val[3], __IX_##N(0, 1), __IX_##N(N, 1)); \
		*(__w##q##4_##S *)__p = (__w##q##4_##S)__sh(__l, __h, __IS_##N(__IS4, 0, N)); \
	}
/* `k` vectors: one after another in memory, one lane, one value each. */
#define __DK(q, S, N, k) \
	__ai __n##q##k##_##S vld1##q##_##S##_x##k(const __e_##S *__p) { \
		__n##q##k##_##S __r; \
		__builtin_memcpy(&__r, __p, sizeof __r); \
		return __r; \
	} \
	__ai void vst1##q##_##S##_x##k(__e_##S *__p, __n##q##k##_##S __a) { __builtin_memcpy(__p, &__a, sizeof __a); } \
	__ai __n##q##k##_##S vld##k##q##_dup_##S(const __e_##S *__p) { \
		__n##q##k##_##S __r; \
		for (int __i = 0; __i < k; __i++) __r.val[__i] = vdup##q##_n_##S(__p[__i]); \
		return __r; \
	} \
	__ai __n##q##k##_##S vld##k##q##_lane_##S(const __e_##S *__p, __n##q##k##_##S __a, const int __n) { \
		for (int __i = 0; __i < k; __i++) __a.val[__i][__n] = __p[__i]; \
		return __a; \
	} \
	__ai void vst##k##q##_lane_##S(__e_##S *__p, __n##q##k##_##S __a, const int __n) { \
		for (int __i = 0; __i < k; __i++) __p[__i] = __a.val[__i][__n]; \
	}
__L_ALL(__D)
#undef __D
#undef __DK
__ai poly128_t vldrq_p128(const poly128_t *__p) { return *__p; }
__ai void vstrq_p128(poly128_t *__p, poly128_t __a) { *__p = __a; }

/* --- Moving lanes ----------------------------------------------------- */

#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vzip1##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)__sh(__a, __b, __IP_##N(0, N, 1)); } \
	__ai __n##q##_##S vzip2##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)__sh(__a, __b, __IP_##N(N / 2, N, 1)); } \
	__ai __n##q##_##S vuzp1##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)__sh(__a, __b, __IX_##N(0, 2)); } \
	__ai __n##q##_##S vuzp2##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)__sh(__a, __b, __IX_##N(1, 2)); } \
	__ai __n##q##_##S vtrn1##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)__sh(__a, __b, __IP_##N(0, N, 2)); } \
	__ai __n##q##_##S vtrn2##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)__sh(__a, __b, __IP_##N(1, N, 2)); }
__L_MANY(__D) __L_TWO(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##2_##S vzip##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##2_##S){{vzip1##q##_##S(__a, __b), vzip2##q##_##S(__a, __b)}}; } \
	__ai __n##q##2_##S vuzp##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##2_##S){{vuzp1##q##_##S(__a, __b), vuzp2##q##_##S(__a, __b)}}; } \
	__ai __n##q##2_##S vtrn##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##2_##S){{vtrn1##q##_##S(__a, __b), vtrn2##q##_##S(__a, __b)}}; }
__L_MANY(__D)
#undef __D

#define __D(name, g, q, S, N) __ai __n##q##_##S name##q##_##S(__n##q##_##S __a) { return (__n##q##_##S)__sh(__a, __a, __IR##g##_##N(0)); }
#define __D8(S) __D(vrev16, 2, , S, 8) __D(vrev16, 2, q, S, 16) __D(vrev32, 4, , S, 8) __D(vrev32, 4, q, S, 16) __D(vrev64, 8, , S, 8) __D(vrev64, 8, q, S, 16)
#define __D16(S) __D(vrev32, 2, , S, 4) __D(vrev32, 2, q, S, 8) __D(vrev64, 4, , S, 4) __D(vrev64, 4, q, S, 8)
#define __D32(S) __D(vrev64, 2, , S, 2) __D(vrev64, 2, q, S, 4)
__D8(s8) __D8(u8) __D8(p8) __D16(s16) __D16(u16) __D16(p16) __D(vrev64, 4, , f16, 4) __D(vrev64, 4, q, f16, 8) __D32(s32) __D32(u32) __D32(f32)
#undef __D
#undef __D8
#undef __D16
#undef __D32

/* The lanes from `n` of `a` and `b` one after the other: a macro, for `n`
   is a constant of the shuffle. */
#define __N_EXT(T, N, a, b, n) ((T)__builtin_shufflevector((T)(a), (T)(b), __IX_##N(n, 1)))
#define vext_s8(a, b, n) __N_EXT(int8x8_t, 8, a, b, n)
#define vext_s16(a, b, n) __N_EXT(int16x4_t, 4, a, b, n)
#define vext_s32(a, b, n) __N_EXT(int32x2_t, 2, a, b, n)
#define vext_s64(a, b, n) __N_EXT(int64x1_t, 1, a, b, n)
#define vext_u8(a, b, n) __N_EXT(uint8x8_t, 8, a, b, n)
#define vext_u16(a, b, n) __N_EXT(uint16x4_t, 4, a, b, n)
#define vext_u32(a, b, n) __N_EXT(uint32x2_t, 2, a, b, n)
#define vext_u64(a, b, n) __N_EXT(uint64x1_t, 1, a, b, n)
#define vext_f16(a, b, n) __N_EXT(float16x4_t, 4, a, b, n)
#define vext_f32(a, b, n) __N_EXT(float32x2_t, 2, a, b, n)
#define vext_f64(a, b, n) __N_EXT(float64x1_t, 1, a, b, n)
#define vext_p8(a, b, n) __N_EXT(poly8x8_t, 8, a, b, n)
#define vext_p16(a, b, n) __N_EXT(poly16x4_t, 4, a, b, n)
#define vext_p64(a, b, n) __N_EXT(poly64x1_t, 1, a, b, n)
#define vextq_s8(a, b, n) __N_EXT(int8x16_t, 16, a, b, n)
#define vextq_s16(a, b, n) __N_EXT(int16x8_t, 8, a, b, n)
#define vextq_s32(a, b, n) __N_EXT(int32x4_t, 4, a, b, n)
#define vextq_s64(a, b, n) __N_EXT(int64x2_t, 2, a, b, n)
#define vextq_u8(a, b, n) __N_EXT(uint8x16_t, 16, a, b, n)
#define vextq_u16(a, b, n) __N_EXT(uint16x8_t, 8, a, b, n)
#define vextq_u32(a, b, n) __N_EXT(uint32x4_t, 4, a, b, n)
#define vextq_u64(a, b, n) __N_EXT(uint64x2_t, 2, a, b, n)
#define vextq_f16(a, b, n) __N_EXT(float16x8_t, 8, a, b, n)
#define vextq_f32(a, b, n) __N_EXT(float32x4_t, 4, a, b, n)
#define vextq_f64(a, b, n) __N_EXT(float64x2_t, 2, a, b, n)
#define vextq_p8(a, b, n) __N_EXT(poly8x16_t, 16, a, b, n)
#define vextq_p16(a, b, n) __N_EXT(poly16x8_t, 8, a, b, n)
#define vextq_p64(a, b, n) __N_EXT(poly64x2_t, 2, a, b, n)

/* --- Bits ------------------------------------------------------------- */

#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vand##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a & __b; } \
	__ai __n##q##_##S vorr##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a | __b; } \
	__ai __n##q##_##S veor##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a ^ __b; } \
	__ai __n##q##_##S vbic##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a & ~__b; } \
	__ai __n##q##_##S vorn##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a | ~__b; }
__L_IL(__D)
#undef __D
#define __D(q, S, U, G, N, B) __ai __n##q##_##S vmvn##q##_##S(__n##q##_##S __a) { return ~__a; }
__L_I(__D) __L_P8(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vbsl##q##_##S(__n##q##_##U __m, __n##q##_##S __a, __n##q##_##S __b) { \
		return (__n##q##_##S)((__m & (__n##q##_##U)__a) | (~__m & (__n##q##_##U)__b)); \
	}
__L_ALL(__D)
#undef __D
#define __D(q, S, U, G, N, B) __ai __n##q##_##U vtst##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##U)((__a & __b) != 0); }
__L_IL(__D) __L_P(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vcnt##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_popcount(__a); } \
	__ASM1(vrbit, "rbit", q, S, B)
__L_S8(__D) __L_U8(__D) __L_P8(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vclz##q##_##S(__n##q##_##S __a) { return __builtin_mete_clz(__a); } \
	__ai __n##q##_##G vcls##q##_##S(__n##q##_##S __a) { \
		__n##q##_##G __s = (__n##q##_##G)__a; \
		return __builtin_mete_clz(__s ^ (__s >> (B - 1))) - 1; \
	}
__L_I(__D)
#undef __D

/* --- Arithmetic ------------------------------------------------------- */

#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vadd##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)((__n##q##_##U)__a + (__n##q##_##U)__b); } \
	__ai __n##q##_##S vsub##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)((__n##q##_##U)__a - (__n##q##_##U)__b); } \
	__ai __n##q##_##S vqadd##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_add_sat(__a, __b); } \
	__ai __n##q##_##S vqsub##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_sub_sat(__a, __b); }
__L_IL(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vadd##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a + __b; } \
	__ai __n##q##_##S vsub##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a - __b; } \
	__ai __n##q##_##S vmul##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a * __b; } \
	__ai __n##q##_##S vdiv##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a / __b; } \
	__ai __n##q##_##S vfma##q##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { return __builtin_elementwise_fma(__b, __c, __a); } \
	__ai __n##q##_##S vfms##q##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { return __builtin_elementwise_fma(-__b, __c, __a); } \
	__ai __n##q##_##S vabd##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_abs(__a - __b); } \
	__ai __n##q##_##S vabs##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_abs(__a); } \
	__ai __n##q##_##S vneg##q##_##S(__n##q##_##S __a) { return -__a; } \
	__ai __n##q##_##S vsqrt##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_sqrt(__a); } \
	__ai __n##q##_##S vmax##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_maximum(__a, __b); } \
	__ai __n##q##_##S vmin##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_minimum(__a, __b); } \
	__ai __n##q##_##S vmaxnm##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_max(__a, __b); } \
	__ai __n##q##_##S vminnm##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_min(__a, __b); } \
	__ai __n##q##_##S vrnd##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_trunc(__a); } \
	__ai __n##q##_##S vrnda##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_round(__a); } \
	__ai __n##q##_##S vrndm##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_floor(__a); } \
	__ai __n##q##_##S vrndn##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_roundeven(__a); } \
	__ai __n##q##_##S vrndp##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_ceil(__a); } \
	__ai __n##q##_##U vcage##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##U)(__builtin_elementwise_abs(__a) >= __builtin_elementwise_abs(__b)); } \
	__ai __n##q##_##U vcagt##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##U)(__builtin_elementwise_abs(__a) > __builtin_elementwise_abs(__b)); } \
	__ai __n##q##_##U vcale##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vcage##q##_##S(__b, __a); } \
	__ai __n##q##_##U vcalt##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vcagt##q##_##S(__b, __a); } \
	__ai __n##q##_##S vfma##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, __e_##S __x) { return vfma##q##_##S(__a, __b, vdup##q##_n_##S(__x)); } \
	__ai __n##q##_##S vfms##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, __e_##S __x) { return vfms##q##_##S(__a, __b, vdup##q##_n_##S(__x)); } \
	__ASM1(vrndi, "frinti", q, S, B) \
	__ASM1(vrndx, "frintx", q, S, B) \
	__ASM1(vrecpe, "frecpe", q, S, B) \
	__ASM1(vrsqrte, "frsqrte", q, S, B) \
	__ASM2(vrecps, "frecps", q, S, S, B) \
	__ASM2(vrsqrts, "frsqrts", q, S, S, B) \
	__ASM2(vmulx, "fmulx", q, S, S, B)
__L_FC(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vmla##q##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { return __a + __b * __c; } \
	__ai __n##q##_##S vmls##q##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { return __a - __b * __c; }
__L_F(__D)
#undef __D
__ASM1(vrecpe, "urecpe", , u32, 32) __ASM1(vrecpe, "urecpe", q, u32, 32)
__ASM1(vrsqrte, "ursqrte", , u32, 32) __ASM1(vrsqrte, "ursqrte", q, u32, 32)

/* Adding polynomials is `^`. */
#define __D(q, S, U, G, N, B) __ai __n##q##_##S vadd##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __a ^ __b; }
__L_P(__D)
#undef __D
__ai poly128_t vaddq_p128(poly128_t __a, poly128_t __b) { return __a ^ __b; }
__ASM2(vmul, "pmul", , p8, p8, 8) __ASM2(vmul, "pmul", q, p8, p8, 8)

#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vmul##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##S)((__n##q##_##U)__a * (__n##q##_##U)__b); } \
	__ai __n##q##_##S vmla##q##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { return (__n##q##_##S)((__n##q##_##U)__a + (__n##q##_##U)__b * (__n##q##_##U)__c); } \
	__ai __n##q##_##S vmls##q##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { return (__n##q##_##S)((__n##q##_##U)__a - (__n##q##_##U)__b * (__n##q##_##U)__c); } \
	__ai __n##q##_##S vmax##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_max(__a, __b); } \
	__ai __n##q##_##S vmin##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return __builtin_elementwise_min(__a, __b); }
__L_I(__D)
#undef __D
/* Those of two instructions' names, the signed and the unsigned. */
#define __D(q, S, u, B) \
	__ASM2(vabd, u "abd", q, S, S, B) __ASM3(vaba, u "aba", q, S, S, B) \
	__ASM2(vhadd, u "hadd", q, S, S, B) __ASM2(vrhadd, u "rhadd", q, S, S, B) __ASM2(vhsub, u "hsub", q, S, S, B)
__D(, s8, "s", 8) __D(q, s8, "s", 8) __D(, s16, "s", 16) __D(q, s16, "s", 16) __D(, s32, "s", 32) __D(q, s32, "s", 32)
__D(, u8, "u", 8) __D(q, u8, "u", 8) __D(, u16, "u", 16) __D(q, u16, "u", 16) __D(, u32, "u", 32) __D(q, u32, "u", 32)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vabs##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_abs(__a); } \
	__ai __n##q##_##S vneg##q##_##S(__n##q##_##S __a) { return (__n##q##_##S)(0 - (__n##q##_##U)__a); } \
	__ai __n##q##_##S vqneg##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_sub_sat((__n##q##_##S){0}, __a); } \
	__ai __n##q##_##S vqabs##q##_##S(__n##q##_##S __a) { return __builtin_elementwise_max(__a, vqneg##q##_##S(__a)); } \
	__ASM2A(vuqadd, "suqadd", q, S, U, B)
/* The accumulator is the first operand, read and written. */
#define __ASM2A(name, op, q, S, T, B) \
	__ai __n##q##_##S name##q##_##S(__n##q##_##S __a, __n##q##_##T __b) { \
		__asm__(op " " __O##q##_##B(0) ", " __O##q##_##B(1) : "+w"(__a) : "w"(__b)); \
		return __a; \
	}
__L_S(__D) __L_S64(__D)
#undef __D
#define __D(q, S, U, G, N, B) __ASM2A(vsqadd, "usqadd", q, S, G, B)
__L_U(__D) __L_U64(__D)
#undef __D

#define __D(q, S, U, G, N, B) \
	__ASM2(vqdmulh, "sqdmulh", q, S, S, B) \
	__ASM2(vqrdmulh, "sqrdmulh", q, S, S, B) \
	__ai __n##q##_##S vqdmulh##q##_n_##S(__n##q##_##S __a, __e_##S __x) { return vqdmulh##q##_##S(__a, vdup##q##_n_##S(__x)); } \
	__ai __n##q##_##S vqrdmulh##q##_n_##S(__n##q##_##S __a, __e_##S __x) { return vqrdmulh##q##_##S(__a, vdup##q##_n_##S(__x)); }
__L_S16(__D) __L_S32(__D)
#undef __D

/* --- Comparisons ------------------------------------------------------ */

#define __DC(name, op, q, S, U) \
	__ai __n##q##_##U name##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return (__n##q##_##U)(__a op __b); }
#define __DZ(name, op, q, S, U) __ai __n##q##_##U name##z##q##_##S(__n##q##_##S __a) { return (__n##q##_##U)(__a op 0); }
#define __D(q, S, U, G, N, B) __DC(vceq, ==, q, S, U) __DZ(vceq, ==, q, S, U)
__L_IL(__D) __L_FC(__D) __L_P8(__D) __L_P64(__D)
#undef __D
#define __D(q, S, U, G, N, B) __DC(vcge, >=, q, S, U) __DC(vcgt, >, q, S, U) __DC(vcle, <=, q, S, U) __DC(vclt, <, q, S, U)
__L_IL(__D) __L_FC(__D)
#undef __D
#define __D(q, S, U, G, N, B) __DZ(vcge, >=, q, S, U) __DZ(vcgt, >, q, S, U) __DZ(vcle, <=, q, S, U) __DZ(vclt, <, q, S, U)
__L_S(__D) __L_S64(__D) __L_FC(__D)
#undef __D
#undef __DC
#undef __DZ

/* --- Neighbours and whole vectors ------------------------------------- */

#define __D(q, S, U, G, N, B) __ai __n##q##_##S vpadd##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vadd##q##_##S(vuzp1##q##_##S(__a, __b), vuzp2##q##_##S(__a, __b)); }
__L_I(__D) __L_F32(__D) __L_HALF(__D) __D(q, s64, u64, s64, 2, 64) __D(q, u64, u64, s64, 2, 64) __D(q, f64, u64, s64, 2, 64)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vpmax##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vmax##q##_##S(vuzp1##q##_##S(__a, __b), vuzp2##q##_##S(__a, __b)); } \
	__ai __n##q##_##S vpmin##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vmin##q##_##S(vuzp1##q##_##S(__a, __b), vuzp2##q##_##S(__a, __b)); }
__L_I(__D) __L_F32(__D) __L_HALF(__D) __D(q, f64, u64, s64, 2, 64)
#undef __D
#define __D(q, S) \
	__ai __n##q##_##S vpmaxnm##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vmaxnm##q##_##S(vuzp1##q##_##S(__a, __b), vuzp2##q##_##S(__a, __b)); } \
	__ai __n##q##_##S vpminnm##q##_##S(__n##q##_##S __a, __n##q##_##S __b) { return vminnm##q##_##S(vuzp1##q##_##S(__a, __b), vuzp2##q##_##S(__a, __b)); }
__D(, f32) __D(q, f32) __D(q, f64)
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
__D(, f16) __D(q, f16)
#undef __D
#define __D(op) \
	__ai float16_t v##op##v_f16(float16x4_t __a) { float16_t __r; __asm__("f" #op "v %h0, %1.4h" : "=w"(__r) : "w"(__a)); return __r; } \
	__ai float16_t v##op##vq_f16(float16x8_t __a) { float16_t __r; __asm__("f" #op "v %h0, %1.8h" : "=w"(__r) : "w"(__a)); return __r; }
__D(max) __D(min) __D(maxnm) __D(minnm)
#endif
#undef __D

#define __D(q, S, U, G, N, B) \
	__ai __e_##S vaddv##q##_##S(__n##q##_##S __a) { return __builtin_reduce_add((__n##q##_##U)__a); } \
	__ai __e_##S vmaxv##q##_##S(__n##q##_##S __a) { return __builtin_reduce_max(__a); } \
	__ai __e_##S vminv##q##_##S(__n##q##_##S __a) { return __builtin_reduce_min(__a); }
__L_I(__D)
#undef __D
__ai int64_t vaddvq_s64(int64x2_t __a) { return (int64_t)((uint64_t)__a[0] + (uint64_t)__a[1]); }
__ai uint64_t vaddvq_u64(uint64x2_t __a) { return __a[0] + __a[1]; }
__ai float32_t vaddv_f32(float32x2_t __a) { return __a[0] + __a[1]; }
__ai float32_t vaddvq_f32(float32x4_t __a) { return vaddv_f32(vpadd_f32(vget_low_f32(__a), vget_high_f32(__a))); }
__ai float64_t vaddvq_f64(float64x2_t __a) { return __a[0] + __a[1]; }
#define __D(op) \
	__ai float32_t v##op##v_f32(float32x2_t __a) { return vp##op##_f32(__a, __a)[0]; } \
	__ai float32_t v##op##vq_f32(float32x4_t __a) { return v##op##v_f32(vp##op##_f32(vget_low_f32(__a), vget_high_f32(__a))); } \
	__ai float64_t v##op##vq_f64(float64x2_t __a) { return vp##op##q_f64(__a, __a)[0]; } \
	__ai float32_t vp##op##s_f32(float32x2_t __a) { return v##op##v_f32(__a); } \
	__ai float64_t vp##op##qd_f64(float64x2_t __a) { return v##op##vq_f64(__a); }
__D(max) __D(min) __D(maxnm) __D(minnm)
#undef __D
__ai int64_t vpaddd_s64(int64x2_t __a) { return vaddvq_s64(__a); }
__ai uint64_t vpaddd_u64(uint64x2_t __a) { return vaddvq_u64(__a); }
__ai float64_t vpaddd_f64(float64x2_t __a) { return vaddvq_f64(__a); }
__ai float32_t vpadds_f32(float32x2_t __a) { return vaddv_f32(__a); }

/* --- Twice as wide, half as wide -------------------------------------- */

#define __D(S, W, U, UW, N, B) \
	__ai __nq_##W vmovl_##S(__n_##S __a) { return __builtin_convertvector(__a, __nq_##W); } \
	__ai __nq_##W vmovl_high_##S(__nq_##S __a) { return vmovl_##S(vget_high_##S(__a)); } \
	__ai __nq_##W vaddl_##S(__n_##S __a, __n_##S __b) { return vmovl_##S(__a) + vmovl_##S(__b); } \
	__ai __nq_##W vsubl_##S(__n_##S __a, __n_##S __b) { return vmovl_##S(__a) - vmovl_##S(__b); } \
	__ai __nq_##W vaddw_##S(__nq_##W __a, __n_##S __b) { return vaddq_##W(__a, vmovl_##S(__b)); } \
	__ai __nq_##W vsubw_##S(__nq_##W __a, __n_##S __b) { return vsubq_##W(__a, vmovl_##S(__b)); } \
	__ai __nq_##W vmull_##S(__n_##S __a, __n_##S __b) { return vmovl_##S(__a) * vmovl_##S(__b); } \
	__ai __nq_##W vmlal_##S(__nq_##W __a, __n_##S __b, __n_##S __c) { return vaddq_##W(__a, vmull_##S(__b, __c)); } \
	__ai __nq_##W vmlsl_##S(__nq_##W __a, __n_##S __b, __n_##S __c) { return vsubq_##W(__a, vmull_##S(__b, __c)); } \
	__ai __nq_##W vabdl_##S(__n_##S __a, __n_##S __b) { return (__nq_##W)vmovl_##U((__n_##U)vabd_##S(__a, __b)); } \
	__ai __nq_##W vabal_##S(__nq_##W __a, __n_##S __b, __n_##S __c) { return vaddq_##W(__a, vabdl_##S(__b, __c)); } \
	__DH(vaddl, S, W) __DH(vsubl, S, W) __DH(vmull, S, W) __DH(vabdl, S, W) \
	__DHA(vmlal, S, W) __DHA(vmlsl, S, W) __DHA(vabal, S, W) \
	__ai __nq_##W vaddw_high_##S(__nq_##W __a, __nq_##S __b) { return vaddw_##S(__a, vget_high_##S(__b)); } \
	__ai __nq_##W vsubw_high_##S(__nq_##W __a, __nq_##S __b) { return vsubw_##S(__a, vget_high_##S(__b)); } \
	__ai __nq_##W vshll_n_##S(__n_##S __a, const int __n) { return (__nq_##W)((__nq_##UW)vmovl_##S(__a) << (__e_##UW)__n); } \
	__ai __nq_##W vshll_high_n_##S(__nq_##S __a, const int __n) { return vshll_n_##S(vget_high_##S(__a), __n); }
#define __DH(name, S, W) __ai __nq_##W name##_high_##S(__nq_##S __a, __nq_##S __b) { return name##_##S(vget_high_##S(__a), vget_high_##S(__b)); }
#define __DHA(name, S, W) __ai __nq_##W name##_high_##S(__nq_##W __a, __nq_##S __b, __nq_##S __c) { return name##_##S(__a, vget_high_##S(__b), vget_high_##S(__c)); }
__L_W(__D)
#undef __D

/* Doubling, saturating: only the least value by itself is too big. */
#define __D(S, W, U, UW, N, B) \
	__ai __nq_##W vqdmull_##S(__n_##S __a, __n_##S __b) { __nq_##W __p = vmull_##S(__a, __b); return vqaddq_##W(__p, __p); } \
	__ai __nq_##W vqdmlal_##S(__nq_##W __a, __n_##S __b, __n_##S __c) { return vqaddq_##W(__a, vqdmull_##S(__b, __c)); } \
	__ai __nq_##W vqdmlsl_##S(__nq_##W __a, __n_##S __b, __n_##S __c) { return vqsubq_##W(__a, vqdmull_##S(__b, __c)); } \
	__DH(vqdmull, S, W) __DHA(vqdmlal, S, W) __DHA(vqdmlsl, S, W)
__L_WS(__D)
#undef __D
#undef __DH
#undef __DHA
__ai poly16x8_t vmull_p8(poly8x8_t __a, poly8x8_t __b) {
	poly16x8_t __r;
	__asm__("pmull %0.8h, %1.8b, %2.8b" : "=w"(__r) : "w"(__a), "w"(__b));
	return __r;
}
__ai poly16x8_t vmull_high_p8(poly8x16_t __a, poly8x16_t __b) {
	poly16x8_t __r;
	__asm__("pmull2 %0.8h, %1.16b, %2.16b" : "=w"(__r) : "w"(__a), "w"(__b));
	return __r;
}

/* Pairs added to lanes twice as wide; a pair of 4 bytes makes `d0`'s one
   lane, written `.1d` here. */
#define __OP_8(q) __O##q##_16(0) ", " __O##q##_8(1)
#define __OP_16(q) __O##q##_32(0) ", " __O##q##_16(1)
#define __OP_32(q) __OL##q(0) ", " __O##q##_32(1)
#define __OL(i) "%" #i ".1d"
#define __OLq(i) "%" #i ".2d"
#define __D(q, S, W, u, B) \
	__ai __n##q##_##W vpaddl##q##_##S(__n##q##_##S __a) { \
		__n##q##_##W __r; \
		__asm__(u "addlp " __OP_##B(q) : "=w"(__r) : "w"(__a)); \
		return __r; \
	} \
	__ai __n##q##_##W vpadal##q##_##S(__n##q##_##W __a, __n##q##_##S __b) { \
		__asm__(u "adalp " __OP_##B(q) : "+w"(__a) : "w"(__b)); \
		return __a; \
	}
__D(, s8, s16, "s", 8) __D(q, s8, s16, "s", 8) __D(, s16, s32, "s", 16) __D(q, s16, s32, "s", 16) __D(, s32, s64, "s", 32) __D(q, s32, s64, "s", 32)
__D(, u8, u16, "u", 8) __D(q, u8, u16, "u", 8) __D(, u16, u32, "u", 16) __D(q, u16, u32, "u", 16) __D(, u32, u64, "u", 32) __D(q, u32, u64, "u", 32)
#undef __D
#undef __OP_8
#undef __OP_16
#undef __OP_32
#undef __OL
#undef __OLq
#define __D(S, W) \
	__ai __e_##W vaddlv_##S(__n_##S __a) { return vaddvq_##W(vmovl_##S(__a)); } \
	__ai __e_##W vaddlvq_##S(__nq_##S __a) { return vaddvq_##W(vpaddlq_##S(__a)); }
__D(s8, s16) __D(s16, s32) __D(s32, s64) __D(u8, u16) __D(u16, u32) __D(u32, u64)
#undef __D

/* Narrowing: `S` to lanes of type `W` becomes `W` to `S`. */
#define __DH(name, S, W) __ai __nq_##S name##_high_##W(__n_##S __r, __nq_##W __a) { return vcombine_##S(__r, name##_##W(__a)); }
#define __DH2(name, S, W) __ai __nq_##S name##_high_##W(__n_##S __r, __nq_##W __a, __nq_##W __b) { return vcombine_##S(__r, name##_##W(__a, __b)); }
#define __DHN(name, S, W) __ai __nq_##S name##_high_n_##W(__n_##S __r, __nq_##W __a, const int __n) { return vcombine_##S(__r, name##_n_##W(__a, __n)); }
#define __D(S, W, U, UW, N, B) \
	__ai __n_##S vmovn_##W(__nq_##W __a) { return __builtin_convertvector(__a, __n_##S); } \
	__ai __n_##S vaddhn_##W(__nq_##W __a, __nq_##W __b) { return vmovn_##W(vaddq_##W(__a, __b) >> B); } \
	__ai __n_##S vsubhn_##W(__nq_##W __a, __nq_##W __b) { return vmovn_##W(vsubq_##W(__a, __b) >> B); } \
	__ai __n_##S vraddhn_##W(__nq_##W __a, __nq_##W __b) { return vmovn_##W(vaddq_##W(vaddq_##W(__a, __b), vdupq_n_##W((__e_##W)1 << (B - 1))) >> B); } \
	__ai __n_##S vrsubhn_##W(__nq_##W __a, __nq_##W __b) { return vmovn_##W(vaddq_##W(vsubq_##W(__a, __b), vdupq_n_##W((__e_##W)1 << (B - 1))) >> B); } \
	__ai __n_##S vshrn_n_##W(__nq_##W __a, const int __n) { return vmovn_##W(__a >> (__e_##W)__n); } \
	__ai __n_##S vrshrn_n_##W(__nq_##W __a, const int __n) { return vmovn_##W(vaddq_##W(__a, vdupq_n_##W((__e_##W)1 << (__n - 1))) >> (__e_##W)__n); } \
	__DH(vmovn, S, W) __DH2(vaddhn, S, W) __DH2(vsubhn, S, W) __DH2(vraddhn, S, W) __DH2(vrsubhn, S, W) __DHN(vshrn, S, W) __DHN(vrshrn, S, W)
__L_W(__D)
#undef __D
#define __D(S, W, U, N, least, most, umost) \
	__ai __n_##S vqmovn_##W(__nq_##W __a) { return vmovn_##W(__builtin_mete_select(__a < (__e_##W)(least), vdupq_n_##W(least), __builtin_mete_select(__a > (__e_##W)(most), vdupq_n_##W(most), __a))); } \
	__ai __n_##U vqmovun_##W(__nq_##W __a) { return (__n_##U)vmovn_##W(__builtin_mete_select(__a < 0, vdupq_n_##W(0), __builtin_mete_select(__a > (__e_##W)(umost), vdupq_n_##W(umost), __a))); } \
	__DH(vqmovn, S, W) __DH(vqmovun, U, W)
__D(s8, s16, u8, 8, -128, 127, 255) __D(s16, s32, u16, 4, -32768, 32767, 65535) __D(s32, s64, u32, 2, -2147483647 - 1, 2147483647, 4294967295)
#undef __D
#define __D(S, W, most) \
	__ai __n_##S vqmovn_##W(__nq_##W __a) { return vmovn_##W(__builtin_mete_select(__a > (__e_##W)(most), vdupq_n_##W(most), __a)); } \
	__DH(vqmovn, S, W)
__D(u8, u16, 255) __D(u16, u32, 65535) __D(u32, u64, 4294967295)
#undef __D

/* --- Shifts ----------------------------------------------------------- */

#define __D(q, S, U, G, N, B) __ASM2(vshl, "sshl", q, S, G, B) __ASM2(vrshl, "srshl", q, S, G, B) __ASM2(vqshl, "sqshl", q, S, G, B) __ASM2(vqrshl, "sqrshl", q, S, G, B)
__L_S(__D) __L_S64(__D)
#undef __D
#define __D(q, S, U, G, N, B) __ASM2(vshl, "ushl", q, S, G, B) __ASM2(vrshl, "urshl", q, S, G, B) __ASM2(vqshl, "uqshl", q, S, G, B) __ASM2(vqrshl, "uqrshl", q, S, G, B)
__L_U(__D) __L_U64(__D)
#undef __D
/* By a constant: a shift right by the whole width is one by one less of a
   signed lane, nothing left of an unsigned one. */
#define __D(q, S, U, G, N, B) __ai __n##q##_##S vshr##q##_n_##S(__n##q##_##S __a, const int __n) { return __a >> (__e_##S)(__n == B ? B - 1 : __n); }
__L_S(__D) __L_S64(__D)
#undef __D
#define __D(q, S, U, G, N, B) __ai __n##q##_##S vshr##q##_n_##S(__n##q##_##S __a, const int __n) { return __n == B ? (__n##q##_##S){0} : __a >> (__e_##S)(__n & (B - 1)); }
__L_U(__D) __L_U64(__D)
#undef __D
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vshl##q##_n_##S(__n##q##_##S __a, const int __n) { return (__n##q##_##S)((__n##q##_##U)__a << (__e_##U)__n); } \
	__ai __n##q##_##S vsra##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, const int __n) { return vadd##q##_##S(__a, vshr##q##_n_##S(__b, __n)); } \
	__ai __n##q##_##S vrshr##q##_n_##S(__n##q##_##S __a, const int __n) { return vrshl##q##_##S(__a, vdup##q##_n_##G((__e_##G)-__n)); } \
	__ai __n##q##_##S vrsra##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, const int __n) { return vadd##q##_##S(__a, vrshr##q##_n_##S(__b, __n)); } \
	__ai __n##q##_##S vqshl##q##_n_##S(__n##q##_##S __a, const int __n) { return vqshl##q##_##S(__a, vdup##q##_n_##G((__e_##G)__n)); }
__L_IL(__D)
#undef __D
#define __D(q, S, U, G, N, B) __ai __n##q##_##U vqshlu##q##_n_##S(__n##q##_##S __a, const int __n) { return vqshl##q##_n_##U((__n##q##_##U)__builtin_mete_select(__a < 0, (__n##q##_##S){0}, __a), __n); }
__L_S(__D) __L_S64(__D)
#undef __D
/* `b` shifted, the bits of `a` where no bit of it comes. */
#define __D(q, S, U, G, N, B) \
	__ai __n##q##_##S vsli##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, const int __n) { \
		return (__n##q##_##S)(((__n##q##_##U)__a & (__e_##U)(((uint64_t)1 << __n) - 1)) | ((__n##q##_##U)__b << (__e_##U)__n)); \
	} \
	__ai __n##q##_##S vsri##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, const int __n) { \
		__n##q##_##U __m = vshr##q##_n_##U(vdup##q##_n_##U((__e_##U)~(__e_##U)0), __n); \
		return (__n##q##_##S)(((__n##q##_##U)__a & ~__m) | vshr##q##_n_##U((__n##q##_##U)__b, __n)); \
	}
__L_IL(__D) __L_P(__D)
#undef __D

#define __D(S, W, U, UW, N, B) \
	__ai __n_##S vqshrn_n_##W(__nq_##W __a, const int __n) { return vqmovn_##W(vshrq_n_##W(__a, __n)); } \
	__ai __n_##S vqrshrn_n_##W(__nq_##W __a, const int __n) { return vqmovn_##W(vrshrq_n_##W(__a, __n)); } \
	__DHN(vqshrn, S, W) __DHN(vqrshrn, S, W)
__L_W(__D)
#undef __D
#define __D(S, W, U, UW, N, B) \
	__ai __n_##U vqshrun_n_##W(__nq_##W __a, const int __n) { return vqmovun_##W(vshrq_n_##W(__a, __n)); } \
	__ai __n_##U vqrshrun_n_##W(__nq_##W __a, const int __n) { return vqmovun_##W(vrshrq_n_##W(__a, __n)); } \
	__DHN(vqshrun, U, W) __DHN(vqrshrun, U, W)
__L_WSA(__D)
#undef __D
#undef __DH
#undef __DH2
#undef __DHN

/* --- Integers and floating types -------------------------------------- */

#define __DI(q, F, I, B) \
	__ai __n##q##_##F vcvt##q##_##F##_##I(__n##q##_##I __a) { return __builtin_convertvector(__a, __n##q##_##F); } \
	__ai __n##q##_##I vcvt##q##_##I##_##F(__n##q##_##F __a) { return __builtin_convertvector(__a, __n##q##_##I); } \
	__ai __n##q##_##I vcvta##q##_##I##_##F(__n##q##_##F __a) { return vcvt##q##_##I##_##F(vrnda##q##_##F(__a)); } \
	__ai __n##q##_##I vcvtm##q##_##I##_##F(__n##q##_##F __a) { return vcvt##q##_##I##_##F(vrndm##q##_##F(__a)); } \
	__ai __n##q##_##I vcvtn##q##_##I##_##F(__n##q##_##F __a) { return vcvt##q##_##I##_##F(vrndn##q##_##F(__a)); } \
	__ai __n##q##_##I vcvtp##q##_##I##_##F(__n##q##_##F __a) { return vcvt##q##_##I##_##F(vrndp##q##_##F(__a)); } \
	__ai __n##q##_##F vcvt##q##_n_##F##_##I(__n##q##_##I __a, const int __n) { return vcvt##q##_##F##_##I(__a) * (__e_##F)(1.0 / (2.0 * (double)((uint64_t)1 << (__n - 1)))); } \
	__ai __n##q##_##I vcvt##q##_n_##I##_##F(__n##q##_##F __a, const int __n) { return vcvt##q##_##I##_##F(__a * (__e_##F)(2.0 * (double)((uint64_t)1 << (__n - 1)))); }
#define __D(q, S, U, G, N, B) __DI(q, S, G, B) __DI(q, S, U, B)
__L_F(__D)
#undef __D
#undef __DI
/* Half precision's: by way of `float`, which has room for every integer
   and every scale. */
__ai float32x4_t vcvt_f32_f16(float16x4_t __a) { return __builtin_convertvector(__a, float32x4_t); }
__ai float16x4_t vcvt_f16_f32(float32x4_t __a) { return __builtin_convertvector(__a, float16x4_t); }
__ai float32x4_t vcvt_high_f32_f16(float16x8_t __a) { return vcvt_f32_f16(vget_high_f16(__a)); }
__ai float16x8_t vcvt_high_f16_f32(float16x4_t __r, float32x4_t __a) { return vcombine_f16(__r, vcvt_f16_f32(__a)); }
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
#define __D(q, I) \
	__ai __n##q##_f16 vcvt##q##_f16_##I(__n##q##_##I __a) { return __builtin_convertvector(__a, __n##q##_f16); } \
	__ai __n##q##_##I vcvt##q##_##I##_f16(__n##q##_f16 __a) { return __builtin_convertvector(__a, __n##q##_##I); } \
	__ai __n##q##_##I vcvta##q##_##I##_f16(__n##q##_f16 __a) { return vcvt##q##_##I##_f16(vrnda##q##_f16(__a)); } \
	__ai __n##q##_##I vcvtm##q##_##I##_f16(__n##q##_f16 __a) { return vcvt##q##_##I##_f16(vrndm##q##_f16(__a)); } \
	__ai __n##q##_##I vcvtn##q##_##I##_f16(__n##q##_f16 __a) { return vcvt##q##_##I##_f16(vrndn##q##_f16(__a)); } \
	__ai __n##q##_##I vcvtp##q##_##I##_f16(__n##q##_f16 __a) { return vcvt##q##_##I##_f16(vrndp##q##_f16(__a)); } \
	__ai __n##q##_f16 vcvt##q##_n_f16_##I(__n##q##_##I __a, const int __n) { return __builtin_convertvector(__builtin_convertvector(__a, __w##q##2_f32) * (1.0f / (float)(1 << __n)), __n##q##_f16); } \
	__ai __n##q##_##I vcvt##q##_n_##I##_f16(__n##q##_f16 __a, const int __n) { return __builtin_convertvector(__builtin_convertvector(__a, __w##q##2_f32) * (float)(1 << __n), __n##q##_##I); }
__D(, s16) __D(, u16) __D(q, s16) __D(q, u16)
#undef __D
#endif
__ai float64x2_t vcvt_f64_f32(float32x2_t __a) { return __builtin_convertvector(__a, float64x2_t); }
__ai float32x2_t vcvt_f32_f64(float64x2_t __a) { return __builtin_convertvector(__a, float32x2_t); }
__ai float64x2_t vcvt_high_f64_f32(float32x4_t __a) { return vcvt_f64_f32(vget_high_f32(__a)); }
__ai float32x4_t vcvt_high_f32_f64(float32x2_t __r, float64x2_t __a) { return vcombine_f32(__r, vcvt_f32_f64(__a)); }
__ai float32x2_t vcvtx_f32_f64(float64x2_t __a) {
	float32x2_t __r;
	__asm__("fcvtxn %0.2s, %1.2d" : "=w"(__r) : "w"(__a));
	return __r;
}
__ai float32x4_t vcvtx_high_f32_f64(float32x2_t __r, float64x2_t __a) { return vcombine_f32(__r, vcvtx_f32_f64(__a)); }
__ai float32_t vcvtxd_f32_f64(float64_t __a) { return vcvtx_f32_f64(vdupq_n_f64(__a))[0]; }

/* --- Tables ----------------------------------------------------------- */

#define __tb1(t, i) ((uint8x16_t)__builtin_mete_table((uint8x16_t)(t), (uint8x16_t)(i)))
#define __lo16(i) vcombine_u8(i, vdup_n_u8(0))
#define __D(S) \
	__ai __nq_##S vqtbl1q_##S(__nq_##S __t, uint8x16_t __i) { return (__nq_##S)__tb1(__t, __i); } \
	__ai __nq_##S vqtbl2q_##S(__nq2_##S __t, uint8x16_t __i) { return (__nq_##S)(__tb1(__t.val[0], __i) | __tb1(__t.val[1], __i - 16)); } \
	__ai __nq_##S vqtbl3q_##S(__nq3_##S __t, uint8x16_t __i) { return (__nq_##S)(__tb1(__t.val[0], __i) | __tb1(__t.val[1], __i - 16) | __tb1(__t.val[2], __i - 32)); } \
	__ai __nq_##S vqtbl4q_##S(__nq4_##S __t, uint8x16_t __i) { return (__nq_##S)(__tb1(__t.val[0], __i) | __tb1(__t.val[1], __i - 16) | __tb1(__t.val[2], __i - 32) | __tb1(__t.val[3], __i - 48)); } \
	__ai __n_##S vqtbl1_##S(__nq_##S __t, uint8x8_t __i) { return vget_low_##S(vqtbl1q_##S(__t, __lo16(__i))); } \
	__DK(S, 2) __DK(S, 3) __DK(S, 4) \
	__ai __nq_##S vqtbx1q_##S(__nq_##S __a, __nq_##S __t, uint8x16_t __i) { return vbslq_##S(vcltq_u8(__i, vdupq_n_u8(16)), vqtbl1q_##S(__t, __i), __a); } \
	__ai __n_##S vqtbx1_##S(__n_##S __a, __nq_##S __t, uint8x8_t __i) { return vbsl_##S(vclt_u8(__i, vdup_n_u8(16)), vqtbl1_##S(__t, __i), __a); } \
	__ai __n_##S vtbl1_##S(__n_##S __t, __n_##S __i) { return vqtbl1_##S(vcombine_##S(__t, vdup_n_##S(0)), (uint8x8_t)__i); } \
	__ai __n_##S vtbl2_##S(__n2_##S __t, __n_##S __i) { return vqtbl1_##S(vcombine_##S(__t.val[0], __t.val[1]), (uint8x8_t)__i); } \
	__ai __n_##S vtbl3_##S(__n3_##S __t, __n_##S __i) { \
		return vqtbl2_##S((__nq2_##S){{vcombine_##S(__t.val[0], __t.val[1]), vcombine_##S(__t.val[2], vdup_n_##S(0))}}, (uint8x8_t)__i); \
	} \
	__ai __n_##S vtbl4_##S(__n4_##S __t, __n_##S __i) { \
		return vqtbl2_##S((__nq2_##S){{vcombine_##S(__t.val[0], __t.val[1]), vcombine_##S(__t.val[2], __t.val[3])}}, (uint8x8_t)__i); \
	} \
	__DX(S, 1, __n_##S) __DX(S, 2, __n2_##S) __DX(S, 3, __n3_##S) __DX(S, 4, __n4_##S)
#define __DK(S, k) \
	__ai __n_##S vqtbl##k##_##S(__nq##k##_##S __t, uint8x8_t __i) { return vget_low_##S(vqtbl##k##q_##S(__t, __lo16(__i))); } \
	__ai __nq_##S vqtbx##k##q_##S(__nq_##S __a, __nq##k##_##S __t, uint8x16_t __i) { return vbslq_##S(vcltq_u8(__i, vdupq_n_u8(16 * k)), vqtbl##k##q_##S(__t, __i), __a); } \
	__ai __n_##S vqtbx##k##_##S(__n_##S __a, __nq##k##_##S __t, uint8x8_t __i) { return vbsl_##S(vclt_u8(__i, vdup_n_u8(16 * k)), vqtbl##k##_##S(__t, __i), __a); }
#define __DX(S, k, T) \
	__ai __n_##S vtbx##k##_##S(__n_##S __a, T __t, __n_##S __i) { return vbsl_##S(vclt_u8((uint8x8_t)__i, vdup_n_u8(8 * k)), vtbl##k##_##S(__t, __i), __a); }
__D(u8) __D(s8) __D(p8)
#undef __D
#undef __DK
#undef __DX
#undef __tb1
#undef __lo16

/* --- By one lane ------------------------------------------------------ */

/* `name(a, v[n])`, and with an accumulator `name(a, b, v[n])`. */
#define __DL2(name, q, S) \
	__ai __n##q##_##S name##q##_lane_##S(__n##q##_##S __a, __n_##S __v, const int __n) { return name##q##_##S(__a, vdup##q##_lane_##S(__v, __n)); } \
	__ai __n##q##_##S name##q##_laneq_##S(__n##q##_##S __a, __nq_##S __v, const int __n) { return name##q##_##S(__a, vdup##q##_laneq_##S(__v, __n)); }
#define __DL3(name, q, S) \
	__ai __n##q##_##S name##q##_lane_##S(__n##q##_##S __a, __n##q##_##S __b, __n_##S __v, const int __n) { return name##q##_##S(__a, __b, vdup##q##_lane_##S(__v, __n)); } \
	__ai __n##q##_##S name##q##_laneq_##S(__n##q##_##S __a, __n##q##_##S __b, __nq_##S __v, const int __n) { return name##q##_##S(__a, __b, vdup##q##_laneq_##S(__v, __n)); }
#define __D(q, S, U, G, N, B) \
	__DL2(vmul, q, S) __DL3(vmla, q, S) __DL3(vmls, q, S) \
	__ai __n##q##_##S vmul##q##_n_##S(__n##q##_##S __a, __e_##S __x) { return vmul##q##_##S(__a, vdup##q##_n_##S(__x)); } \
	__ai __n##q##_##S vmla##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, __e_##S __x) { return vmla##q##_##S(__a, __b, vdup##q##_n_##S(__x)); } \
	__ai __n##q##_##S vmls##q##_n_##S(__n##q##_##S __a, __n##q##_##S __b, __e_##S __x) { return vmls##q##_##S(__a, __b, vdup##q##_n_##S(__x)); }
__L_M(__D)
#undef __D
#define __D(q, S, U, G, N, B) __DL2(vqdmulh, q, S) __DL2(vqrdmulh, q, S)
__L_S16(__D) __L_S32(__D)
#undef __D
#define __D(q, S, U, G, N, B) __DL2(vmulx, q, S) __DL3(vfma, q, S) __DL3(vfms, q, S)
__L_FC(__D)
#undef __D
#define __D(q, S, U, G, N, B) __DL2(vmul, q, S) __ai __n##q##_##S vmul##q##_n_##S(__n##q##_##S __a, __e_##S __x) { return vmul##q##_##S(__a, vdup##q##_n_##S(__x)); }
__L_F64(__D) __L_HALF(__D)
#undef __D
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
__ai float16x4_t vmulx_n_f16(float16x4_t __a, float16_t __x) { return vmulx_f16(__a, vdup_n_f16(__x)); }
__ai float16x8_t vmulxq_n_f16(float16x8_t __a, float16_t __x) { return vmulxq_f16(__a, vdupq_n_f16(__x)); }
#endif

/* The widening ones, of the low and the high half. */
#define __DW2(name, S, W) \
	__ai __nq_##W name##_n_##S(__n_##S __a, __e_##S __x) { return name##_##S(__a, vdup_n_##S(__x)); } \
	__ai __nq_##W name##_high_n_##S(__nq_##S __a, __e_##S __x) { return name##_n_##S(vget_high_##S(__a), __x); } \
	__DW2L(name, S, W, lane, __n_##S) __DW2L(name, S, W, laneq, __nq_##S)
#define __DW2L(name, S, W, lane, V) \
	__ai __nq_##W name##_##lane##_##S(__n_##S __a, V __v, const int __n) { return name##_n_##S(__a, __v[__n]); } \
	__ai __nq_##W name##_high_##lane##_##S(__nq_##S __a, V __v, const int __n) { return name##_high_n_##S(__a, __v[__n]); }
#define __DW3(name, S, W) \
	__ai __nq_##W name##_n_##S(__nq_##W __a, __n_##S __b, __e_##S __x) { return name##_##S(__a, __b, vdup_n_##S(__x)); } \
	__ai __nq_##W name##_high_n_##S(__nq_##W __a, __nq_##S __b, __e_##S __x) { return name##_n_##S(__a, vget_high_##S(__b), __x); } \
	__DW3L(name, S, W, lane, __n_##S) __DW3L(name, S, W, laneq, __nq_##S)
#define __DW3L(name, S, W, lane, V) \
	__ai __nq_##W name##_##lane##_##S(__nq_##W __a, __n_##S __b, V __v, const int __n) { return name##_n_##S(__a, __b, __v[__n]); } \
	__ai __nq_##W name##_high_##lane##_##S(__nq_##W __a, __nq_##S __b, V __v, const int __n) { return name##_high_n_##S(__a, __b, __v[__n]); }
#define __D(S, W, U, UW, N, B) __DW2(vmull, S, W) __DW3(vmlal, S, W) __DW3(vmlsl, S, W)
__L_WM(__D)
#undef __D
#define __D(S, W, U, UW, N, B) __DW2(vqdmull, S, W) __DW3(vqdmlal, S, W) __DW3(vqdmlsl, S, W)
__L_WS(__D)
#undef __D
#undef __DW2
#undef __DW2L
#undef __DW3
#undef __DW3L

/* --- One lane on its own ---------------------------------------------- */

/* The vector function of 8 bytes, its first lane. */
#define __S1(name, l, S, R) __ai __e_##R name##l##_##S(__e_##S __a) { return name##_##S(vdup_n_##S(__a))[0]; }
#define __S2(name, l, S, T, R) __ai __e_##R name##l##_##S(__e_##S __a, __e_##T __b) { return name##_##S(vdup_n_##S(__a), vdup_n_##T(__b))[0]; }
#define __SN(name, l, S, R) __ai __e_##R name##l##_n_##S(__e_##S __a, const int __n) { return name##_n_##S(vdup_n_##S(__a), __n)[0]; }
#define __SNA(name, l, S) __ai __e_##S name##l##_n_##S(__e_##S __a, __e_##S __b, const int __n) { return name##_n_##S(vdup_n_##S(__a), vdup_n_##S(__b), __n)[0]; }
#define __D(l, S, U, G, N, B) __S2(vqadd, l, S, S, S) __S2(vqsub, l, S, S, S) __S2(vqshl, l, S, G, S) __S2(vqrshl, l, S, G, S) __SN(vqshl, l, S, S)
__L_1(__D)
#undef __D
#define __D(l, S, U, G, N, B) __S1(vqabs, l, S, S) __S1(vqneg, l, S, S) __S2(vuqadd, l, S, U, S) __SN(vqshlu, l, S, U)
__L_1S(__D)
#undef __D
#define __D(l, S, U, G, N, B) __S2(vsqadd, l, S, G, S)
__L_1U(__D)
#undef __D
#define __D(l, S, U, G, N, B) \
	__S2(vadd, l, S, S, S) __S2(vsub, l, S, S, S) __S2(vshl, l, S, G, S) __S2(vrshl, l, S, G, S) \
	__S2(vceq, l, S, S, U) __S2(vcge, l, S, S, U) __S2(vcgt, l, S, S, U) __S2(vcle, l, S, S, U) __S2(vclt, l, S, S, U) __S2(vtst, l, S, S, U) __S1Z(vceq, l, S, U) \
	__SN(vshl, l, S, S) __SN(vshr, l, S, S) __SN(vrshr, l, S, S) __SNA(vsra, l, S) __SNA(vrsra, l, S) __SNA(vsli, l, S) __SNA(vsri, l, S)
#define __S1Z(name, l, S, R) __ai __e_##R name##z##l##_##S(__e_##S __a) { return name##z_##S(vdup_n_##S(__a))[0]; }
__L_1D(__D)
#undef __D
__S1(vabs, d, s64, s64) __S1(vneg, d, s64, s64)
#define __D(l, S, U, G, N, B) __S1Z(vcge, l, S, U) __S1Z(vcgt, l, S, U) __S1Z(vcle, l, S, U) __S1Z(vclt, l, S, U)
__D(d, s64, u64, s64, 1, 64) __L_1F(__D)
#undef __D
#define __SCV(l, F, I) \
	__ai __e_##F vcvt##l##_##F##_##I(__e_##I __a) { return vcvt_##F##_##I(vdup_n_##I(__a))[0]; } \
	__ai __e_##F vcvt##l##_n_##F##_##I(__e_##I __a, const int __n) { return vcvt_n_##F##_##I(vdup_n_##I(__a), __n)[0]; } \
	__ai __e_##I vcvt##l##_n_##I##_##F(__e_##F __a, const int __n) { return vcvt_n_##I##_##F(vdup_n_##F(__a), __n)[0]; } \
	__SCF(vcvt, l, F, I) __SCF(vcvta, l, F, I) __SCF(vcvtm, l, F, I) __SCF(vcvtn, l, F, I) __SCF(vcvtp, l, F, I)
#define __SCF(name, l, F, I) __ai __e_##I name##l##_##I##_##F(__e_##F __a) { return name##_##I##_##F(vdup_n_##F(__a))[0]; }
#define __D(l, S, U, G, N, B) \
	__S2(vceq, l, S, S, U) __S2(vcge, l, S, S, U) __S2(vcgt, l, S, S, U) __S2(vcle, l, S, S, U) __S2(vclt, l, S, S, U) __S1Z(vceq, l, S, U) \
	__S2(vcage, l, S, S, U) __S2(vcagt, l, S, S, U) __S2(vcale, l, S, S, U) __S2(vcalt, l, S, S, U) \
	__S2(vabd, l, S, S, S) __S2(vmulx, l, S, S, S) __S2(vrecps, l, S, S, S) __S2(vrsqrts, l, S, S, S) __S1(vrecpe, l, S, S) __S1(vrsqrte, l, S, S) \
	__SCV(l, S, G) __SCV(l, S, U) \
	__ai __e_##S vrecpx##l##_##S(__e_##S __a) { __e_##S __r; __asm__("frecpx %" #l "0, %" #l "1" : "=w"(__r) : "w"(__a)); return __r; } \
	__SL2(vmulx, l, S, S, lane, __n_##S) __SL2(vmulx, l, S, S, laneq, __nq_##S) \
	__ai __e_##S vmul##l##_lane_##S(__e_##S __a, __n_##S __v, const int __n) { return __a * __v[__n]; } \
	__ai __e_##S vmul##l##_laneq_##S(__e_##S __a, __nq_##S __v, const int __n) { return __a * __v[__n]; } \
	__SFM(l, S, lane, __n_##S) __SFM(l, S, laneq, __nq_##S)
#define __SL2(name, l, S, R, lane, V) __ai __e_##R name##l##_##lane##_##S(__e_##S __a, V __v, const int __n) { return name##l##_##S(__a, __v[__n]); }
#define __SL3(name, l, S, W, lane, V) __ai __e_##W name##l##_##lane##_##S(__e_##W __a, __e_##S __b, V __v, const int __n) { return name##l##_##S(__a, __b, __v[__n]); }
#define __SFM(l, S, lane, V) \
	__ai __e_##S vfma##l##_##lane##_##S(__e_##S __a, __e_##S __b, V __v, const int __n) { return vfma_n_##S(vdup_n_##S(__a), vdup_n_##S(__b), __v[__n])[0]; } \
	__ai __e_##S vfms##l##_##lane##_##S(__e_##S __a, __e_##S __b, V __v, const int __n) { return vfms_n_##S(vdup_n_##S(__a), vdup_n_##S(__b), __v[__n])[0]; }
__L_1F(__D)
#undef __D
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
#define __D(lane, V) \
	__ai float16_t vmulh_##lane##_f16(float16_t __a, V __v, const int __n) { return __a * __v[__n]; } \
	__ai float16_t vmulxh_##lane##_f16(float16_t __a, V __v, const int __n) { return vmulx_f16(vdup_n_f16(__a), vdup_n_f16(__v[__n]))[0]; } \
	__SFM(h, f16, lane, V)
__D(lane, float16x4_t) __D(laneq, float16x8_t)
#undef __D
#endif
__S1(vrndn, s, f32, f32)
#define __D(l, S, W) \
	__S2(vqdmulh, l, S, S, S) __S2(vqrdmulh, l, S, S, S) \
	__ai __e_##W vqdmull##l##_##S(__e_##S __a, __e_##S __b) { return vqdmull_n_##S(vdup_n_##S(__a), __b)[0]; } \
	__ai __e_##W vqdmlal##l##_##S(__e_##W __a, __e_##S __b, __e_##S __c) { return vqdmlal_n_##S(vdupq_n_##W(__a), vdup_n_##S(__b), __c)[0]; } \
	__ai __e_##W vqdmlsl##l##_##S(__e_##W __a, __e_##S __b, __e_##S __c) { return vqdmlsl_n_##S(vdupq_n_##W(__a), vdup_n_##S(__b), __c)[0]; } \
	__SQL(l, S, W, lane, __n_##S) __SQL(l, S, W, laneq, __nq_##S)
#define __SQL(l, S, W, lane, V) \
	__SL2(vqdmulh, l, S, S, lane, V) __SL2(vqrdmulh, l, S, S, lane, V) __SL2(vqdmull, l, S, W, lane, V) __SL3(vqdmlal, l, S, W, lane, V) __SL3(vqdmlsl, l, S, W, lane, V)
__D(h, s16, s32) __D(s, s32, s64)
#undef __D
#define __D(l, S, W, U) \
	__ai __e_##U vqmovun##l##_##W(__e_##W __a) { return vqmovun_##W(vdupq_n_##W(__a))[0]; } \
	__ai __e_##U vqshrun##l##_n_##W(__e_##W __a, const int __n) { return vqshrun_n_##W(vdupq_n_##W(__a), __n)[0]; } \
	__ai __e_##U vqrshrun##l##_n_##W(__e_##W __a, const int __n) { return vqrshrun_n_##W(vdupq_n_##W(__a), __n)[0]; }
__D(h, s8, s16, u8) __D(s, s16, s32, u16) __D(d, s32, s64, u32)
#undef __D
#define __D(l, S, W) \
	__ai __e_##S vqmovn##l##_##W(__e_##W __a) { return vqmovn_##W(vdupq_n_##W(__a))[0]; } \
	__ai __e_##S vqshrn##l##_n_##W(__e_##W __a, const int __n) { return vqshrn_n_##W(vdupq_n_##W(__a), __n)[0]; } \
	__ai __e_##S vqrshrn##l##_n_##W(__e_##W __a, const int __n) { return vqrshrn_n_##W(vdupq_n_##W(__a), __n)[0]; }
__D(h, s8, s16) __D(s, s16, s32) __D(d, s32, s64) __D(h, u8, u16) __D(s, u16, u32) __D(d, u32, u64)
#undef __D

/* --- Extensions ------------------------------------------------------- */

#ifdef __ARM_FEATURE_QRDMX
#define __D(q, S, U, G, N, B) \
	__ASM3(vqrdmlah, "sqrdmlah", q, S, S, B) __ASM3(vqrdmlsh, "sqrdmlsh", q, S, S, B) __DL3(vqrdmlah, q, S) __DL3(vqrdmlsh, q, S)
__L_S16(__D) __L_S32(__D)
#undef __D
#define __D1(name, l, S) \
	__ai __e_##S name##l##_##S(__e_##S __a, __e_##S __b, __e_##S __c) { return name##_##S(vdup_n_##S(__a), vdup_n_##S(__b), vdup_n_##S(__c))[0]; } \
	__SL3(name, l, S, S, lane, __n_##S) __SL3(name, l, S, S, laneq, __nq_##S)
__D1(vqrdmlah, h, s16) __D1(vqrdmlsh, h, s16) __D1(vqrdmlah, s, s32) __D1(vqrdmlsh, s, s32)
#undef __D1
#endif

/* Complex numbers, a pair of lanes each. */
#ifdef __ARM_FEATURE_COMPLEX
#define __DR(q, S, B, name, rot) \
	__ai __n##q##_##S vcmla##q##name##_##S(__n##q##_##S __a, __n##q##_##S __b, __n##q##_##S __c) { \
		__asm__("fcmla " __O##q##_##B(0) ", " __O##q##_##B(1) ", " __O##q##_##B(2) ", #" #rot : "+w"(__a) : "w"(__b), "w"(__c)); \
		return __a; \
	}
#define __DA(q, S, B, rot) \
	__ai __n##q##_##S vcadd##q##_rot##rot##_##S(__n##q##_##S __a, __n##q##_##S __b) { \
		__n##q##_##S __r; \
		__asm__("fcadd " __O##q##_##B(0) ", " __O##q##_##B(1) ", " __O##q##_##B(2) ", #" #rot : "=w"(__r) : "w"(__a), "w"(__b)); \
		return __r; \
	}
#define __DL(q, name) \
	__ai __n##q##_f32 vcmla##q##name##_lane_f32(__n##q##_f32 __a, __n##q##_f32 __b, __n_f32 __v, const int __n) { return vcmla##q##name##_f32(__a, __b, (__n##q##_f32)vdup##q##_lane_u64((__n_u64)__v, __n)); } \
	__ai __n##q##_f32 vcmla##q##name##_laneq_f32(__n##q##_f32 __a, __n##q##_f32 __b, __nq_f32 __v, const int __n) { return vcmla##q##name##_f32(__a, __b, (__n##q##_f32)vdup##q##_laneq_u64((__nq_u64)__v, __n)); }
#define __D(q, S, B) __DR(q, S, B, , 0) __DR(q, S, B, _rot90, 90) __DR(q, S, B, _rot180, 180) __DR(q, S, B, _rot270, 270) __DA(q, S, B, 90) __DA(q, S, B, 270)
__D(, f32, 32) __D(q, f32, 32) __D(q, f64, 64)
__DL(, ) __DL(, _rot90) __DL(, _rot180) __DL(, _rot270) __DL(q, ) __DL(q, _rot90) __DL(q, _rot180) __DL(q, _rot270)
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
#undef __DL
#define __DL(q, name) \
	__ai __n##q##_f16 vcmla##q##name##_lane_f16(__n##q##_f16 __a, __n##q##_f16 __b, __n_f16 __v, const int __n) { return vcmla##q##name##_f16(__a, __b, (__n##q##_f16)vdup##q##_lane_u32((__n_u32)__v, __n)); } \
	__ai __n##q##_f16 vcmla##q##name##_laneq_f16(__n##q##_f16 __a, __n##q##_f16 __b, __nq_f16 __v, const int __n) { return vcmla##q##name##_f16(__a, __b, (__n##q##_f16)vdup##q##_laneq_u32((__nq_u32)__v, __n)); }
__D(, f16, 16) __D(q, f16, 16)
__DL(, ) __DL(, _rot90) __DL(, _rot180) __DL(, _rot270) __DL(q, ) __DL(q, _rot90) __DL(q, _rot180) __DL(q, _rot270)
#endif
#undef __D
#undef __DR
#undef __DA
#undef __DL
#endif

/* Halves multiplied, added to `float`s: the low lanes or the high. */
#ifdef __ARM_FEATURE_FP16_FML
#define __D(q, name, op, part, to, from) \
	__ai __n##q##_f32 name##q##_##part##_f16(__n##q##_f32 __a, __n##q##_f16 __b, __n##q##_f16 __c) { \
		__asm__(op " %0." to ", %1." from ", %2." from : "+w"(__a) : "w"(__b), "w"(__c)); \
		return __a; \
	} \
	__ai __n##q##_f32 name##q##_lane_##part##_f16(__n##q##_f32 __a, __n##q##_f16 __b, __n_f16 __v, const int __n) { return name##q##_##part##_f16(__a, __b, vdup##q##_lane_f16(__v, __n)); } \
	__ai __n##q##_f32 name##q##_laneq_##part##_f16(__n##q##_f32 __a, __n##q##_f16 __b, __nq_f16 __v, const int __n) { return name##q##_##part##_f16(__a, __b, vdup##q##_laneq_f16(__v, __n)); }
#define __D2(q, to, from) __D(q, vfmlal, "fmlal", low, to, from) __D(q, vfmlal, "fmlal2", high, to, from) __D(q, vfmlsl, "fmlsl", low, to, from) __D(q, vfmlsl, "fmlsl2", high, to, from)
__D2(, "2s", "2h") __D2(q, "4s", "4h")
#undef __D
#undef __D2
#endif

/* Rounded to an integer that fits 32 or 64 bits. */
#ifdef __ARM_FEATURE_FRINT
#define __D(q, S, U, G, N, B) __ASM1(vrnd32x, "frint32x", q, S, B) __ASM1(vrnd32z, "frint32z", q, S, B) __ASM1(vrnd64x, "frint64x", q, S, B) __ASM1(vrnd64z, "frint64z", q, S, B)
__L_F(__D)
#undef __D
#endif

#ifdef __ARM_FEATURE_DOTPROD
#define __D(q, S, T, op) \
	__ai __n##q##_##S vdot##q##_##S(__n##q##_##S __a, __n##q##_##T __b, __n##q##_##T __c) { \
		__asm__(op " " __O##q##_32(0) ", " __O##q##_8(1) ", " __O##q##_8(2) : "+w"(__a) : "w"(__b), "w"(__c)); \
		return __a; \
	} \
	__ai __n##q##_##S vdot##q##_lane_##S(__n##q##_##S __a, __n##q##_##T __b, __n_##T __v, const int __n) { return vdot##q##_##S(__a, __b, (__n##q##_##T)vdup##q##_lane_##S((__n_##S)__v, __n)); } \
	__ai __n##q##_##S vdot##q##_laneq_##S(__n##q##_##S __a, __n##q##_##T __b, __nq_##T __v, const int __n) { return vdot##q##_##S(__a, __b, (__n##q##_##T)vdup##q##_laneq_##S((__nq_##S)__v, __n)); }
__D(, s32, s8, "sdot") __D(q, s32, s8, "sdot") __D(, u32, u8, "udot") __D(q, u32, u8, "udot")
#undef __D
#endif

#ifdef __ARM_FEATURE_AES
#define __D(name, op) __ai uint8x16_t name(uint8x16_t __a, uint8x16_t __k) { __asm__(op " %0.16b, %1.16b" : "+w"(__a) : "w"(__k)); return __a; }
__D(vaeseq_u8, "aese") __D(vaesdq_u8, "aesd")
#undef __D
#define __D(name, op) __ai uint8x16_t name(uint8x16_t __a) { uint8x16_t __r; __asm__(op " %0.16b, %1.16b" : "=w"(__r) : "w"(__a)); return __r; }
__D(vaesmcq_u8, "aesmc") __D(vaesimcq_u8, "aesimc")
#undef __D
__ai poly128_t vmull_p64(poly64_t __a, poly64_t __b) {
	poly64x2_t __r;
	__asm__("pmull %0.1q, %1.1d, %2.1d" : "=w"(__r) : "w"(vdup_n_p64(__a)), "w"(vdup_n_p64(__b)));
	return (poly128_t)__r;
}
__ai poly128_t vmull_high_p64(poly64x2_t __a, poly64x2_t __b) {
	poly64x2_t __r;
	__asm__("pmull2 %0.1q, %1.2d, %2.2d" : "=w"(__r) : "w"(__a), "w"(__b));
	return (poly128_t)__r;
}
#endif

#ifdef __ARM_FEATURE_SHA2
#define __D(name, op) __ai uint32x4_t name(uint32x4_t __a, uint32_t __e, uint32x4_t __w) { __asm__(op " %q0, %s1, %2.4s" : "+w"(__a) : "w"(__e), "w"(__w)); return __a; }
__D(vsha1cq_u32, "sha1c") __D(vsha1mq_u32, "sha1m") __D(vsha1pq_u32, "sha1p")
#undef __D
__ai uint32_t vsha1h_u32(uint32_t __e) { uint32_t __r; __asm__("sha1h %s0, %s1" : "=w"(__r) : "w"(__e)); return __r; }
#define __D(name, op) __ai uint32x4_t name(uint32x4_t __a, uint32x4_t __b) { __asm__(op " %0.4s, %1.4s" : "+w"(__a) : "w"(__b)); return __a; }
__D(vsha1su1q_u32, "sha1su1") __D(vsha256su0q_u32, "sha256su0")
#undef __D
#define __D(name, op, f) __ai uint32x4_t name(uint32x4_t __a, uint32x4_t __b, uint32x4_t __c) { __asm__(op " " f : "+w"(__a) : "w"(__b), "w"(__c)); return __a; }
__D(vsha1su0q_u32, "sha1su0", "%0.4s, %1.4s, %2.4s") __D(vsha256su1q_u32, "sha256su1", "%0.4s, %1.4s, %2.4s")
__D(vsha256hq_u32, "sha256h", "%q0, %q1, %2.4s") __D(vsha256h2q_u32, "sha256h2", "%q0, %q1, %2.4s")
#undef __D
#endif

#ifdef __ARM_FEATURE_SHA512
#define __D(name, op, f) __ai uint64x2_t name(uint64x2_t __a, uint64x2_t __b, uint64x2_t __c) { __asm__(op " " f : "+w"(__a) : "w"(__b), "w"(__c)); return __a; }
__D(vsha512hq_u64, "sha512h", "%q0, %q1, %2.2d") __D(vsha512h2q_u64, "sha512h2", "%q0, %q1, %2.2d") __D(vsha512su1q_u64, "sha512su1", "%0.2d, %1.2d, %2.2d")
#undef __D
__ai uint64x2_t vsha512su0q_u64(uint64x2_t __a, uint64x2_t __b) { __asm__("sha512su0 %0.2d, %1.2d" : "+w"(__a) : "w"(__b)); return __a; }
#endif

/* SHA3's four: what they compute, which the optimizer makes them of. */
#ifdef __ARM_FEATURE_SHA3
#define __D(q, S, U, G, N, B) \
	__ai __nq_##S veor3q_##S(__nq_##S __a, __nq_##S __b, __nq_##S __c) { return __a ^ __b ^ __c; } \
	__ai __nq_##S vbcaxq_##S(__nq_##S __a, __nq_##S __b, __nq_##S __c) { return __a ^ (__b & ~__c); }
__D(q, s8, , , , ) __D(q, s16, , , , ) __D(q, s32, , , , ) __D(q, s64, , , , ) __D(q, u8, , , , ) __D(q, u16, , , , ) __D(q, u32, , , , ) __D(q, u64, , , , )
#undef __D
__ai uint64x2_t vrax1q_u64(uint64x2_t __a, uint64x2_t __b) { return __a ^ (__b << 1 | __b >> 63); }
__ai uint64x2_t vxarq_u64(uint64x2_t __a, uint64x2_t __b, const int __n) { uint64x2_t __x = __a ^ __b; return __x >> (__n & 63) | __x << (-__n & 63); }
#endif

#undef __ai
#undef __sh
#undef __DL2
#undef __DL3
#undef __S1
#undef __S1Z
#undef __S2
#undef __SN
#undef __SNA
#undef __SCV
#undef __SCF
#undef __SL2
#undef __SL3
#undef __SFM
#undef __SQL
#endif
