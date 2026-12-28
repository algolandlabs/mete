/* std.c's headers of Intel's vector functions: <mmintrin.h>,
   <xmmintrin.h>, <emmintrin.h>, <pmmintrin.h>, <tmmintrin.h>,
   <smmintrin.h>, <nmmintrin.h>, <wmmintrin.h> and those that include
   them, all this one file: MMX, SSE to SSE4.2, AES and CLMUL, as the
   "Intel Intrinsics Guide" gives them, written on GNU vectors.

   What C can say lane by lane is said in C, so the optimizer sees it; the
   rest (saturating packs, rounding as the mode says, string compares) is
   the instruction, in `__asm__`. A function is here whether the target has
   its instruction or not: a program asks the CPU (<cpuid.h>) or a macro
   (`__SSE4_1__`) before it calls one past SSE2. The `__m64` functions use
   no MMX register but the low half of an SSE one, so `_mm_empty` has
   nothing to do. Inside, names are reserved ones: a program's macros
   cannot reach them. */
#ifndef __X86_INTRIN_H
#define __X86_INTRIN_H
#ifndef __SSE2__
#error "SSE2 is not enabled for this target"
#endif
#include <mm_malloc.h>

typedef long long __m64 __attribute__((__vector_size__(8), __aligned__(8)));
typedef float __m128 __attribute__((__vector_size__(16), __aligned__(16)));
typedef double __m128d __attribute__((__vector_size__(16), __aligned__(16)));
typedef long long __m128i __attribute__((__vector_size__(16), __aligned__(16)));
typedef float __m128_u __attribute__((__vector_size__(16), __aligned__(1)));
typedef double __m128d_u __attribute__((__vector_size__(16), __aligned__(1)));
typedef long long __m128i_u __attribute__((__vector_size__(16), __aligned__(1)));

typedef float __v4sf __attribute__((__vector_size__(16)));
typedef double __v2df __attribute__((__vector_size__(16)));
typedef signed char __v16qs __attribute__((__vector_size__(16)));
typedef unsigned char __v16qu __attribute__((__vector_size__(16)));
typedef char __v16qi __attribute__((__vector_size__(16)));
typedef short __v8hi __attribute__((__vector_size__(16)));
typedef unsigned short __v8hu __attribute__((__vector_size__(16)));
typedef int __v4si __attribute__((__vector_size__(16)));
typedef unsigned int __v4su __attribute__((__vector_size__(16)));
typedef long long __v2di __attribute__((__vector_size__(16)));
typedef unsigned long long __v2du __attribute__((__vector_size__(16)));
typedef float __v2sf __attribute__((__vector_size__(8)));
typedef int __v2si __attribute__((__vector_size__(8)));
typedef unsigned int __v2su __attribute__((__vector_size__(8)));
typedef short __v4hi __attribute__((__vector_size__(8)));
typedef unsigned short __v4hu __attribute__((__vector_size__(8)));
typedef signed char __v8qs __attribute__((__vector_size__(8)));
typedef unsigned char __v8qu __attribute__((__vector_size__(8)));

#define __ai static __inline__ __attribute__((__always_inline__, __nodebug__))
#define __N_SH __builtin_shufflevector
#define __up(x) __N_SH((__m64)(x), (__m64){0}, 0, 1)
#define __low(x) ((__m64)__N_SH((__v2di)(x), (__v2di)(x), 0))
#define __high(x) ((__m64)__N_SH((__v2di)(x), (__v2di)(x), 1))
#define __cat(a, b) ((__m128i)__N_SH((__m64)(a), (__m64)(b), 0, 1))

/* `name(a, b)` lane by lane on vectors of type `V`, `E` its value. */
#define __OP2(name, T, V, E) __ai T name(T __a, T __b) { V __x = (V)__a, __y = (V)__b; return (T)(E); }
#define __OP1(name, T, V, E) __ai T name(T __a) { V __x = (V)__a; return (T)(E); }
/* ... by the instruction `op`. */
#define __INS2(name, T, op) __ai T name(T __a, T __b) { __asm__(op " %1, %0" : "+x"(__a) : "x"(__b)); return __a; }
#define __INS1(name, R, T, op) __ai R name(T __a) { R __r; __asm__(op " %1, %0" : "=x"(__r) : "x"(__a)); return __r; }
/* With a constant in the instruction: macros, as it has to be one there. */
#define __N_IMM1(R, T, op, a, n) __extension__({ R __r; __asm__(op " %2, %1, %0" : "=x"(__r) : "x"((T)(a)), "i"(n)); __r; })
#define __N_IMM2(T, op, a, b, n) __extension__({ T __r = (T)(a); __asm__(op " %2, %1, %0" : "+x"(__r) : "x"((T)(b)), "i"(n)); __r; })

/* --- SSE -------------------------------------------------------------- */

#define _MM_HINT_NTA 0
#define _MM_HINT_T0 3
#define _MM_HINT_T1 2
#define _MM_HINT_T2 1
#define _MM_HINT_ET0 7
#define _MM_HINT_ET1 6
#define _mm_prefetch(a, sel) (__builtin_prefetch((const void *)(a), ((sel) >> 2) & 1, (sel) & 3))

#define _MM_SHUFFLE(z, y, x, w) (((z) << 6) | ((y) << 4) | ((x) << 2) | (w))
#define _MM_EXCEPT_INVALID 0x0001
#define _MM_EXCEPT_DENORM 0x0002
#define _MM_EXCEPT_DIV_ZERO 0x0004
#define _MM_EXCEPT_OVERFLOW 0x0008
#define _MM_EXCEPT_UNDERFLOW 0x0010
#define _MM_EXCEPT_INEXACT 0x0020
#define _MM_EXCEPT_MASK 0x003f
#define _MM_MASK_INVALID 0x0080
#define _MM_MASK_DENORM 0x0100
#define _MM_MASK_DIV_ZERO 0x0200
#define _MM_MASK_OVERFLOW 0x0400
#define _MM_MASK_UNDERFLOW 0x0800
#define _MM_MASK_INEXACT 0x1000
#define _MM_MASK_MASK 0x1f80
#define _MM_ROUND_NEAREST 0x0000
#define _MM_ROUND_DOWN 0x2000
#define _MM_ROUND_UP 0x4000
#define _MM_ROUND_TOWARD_ZERO 0x6000
#define _MM_ROUND_MASK 0x6000
#define _MM_FLUSH_ZERO_MASK 0x8000
#define _MM_FLUSH_ZERO_ON 0x8000
#define _MM_FLUSH_ZERO_OFF 0x0000
#define _MM_DENORMALS_ZERO_MASK 0x0040
#define _MM_DENORMALS_ZERO_ON 0x0040
#define _MM_DENORMALS_ZERO_OFF 0x0000
__ai unsigned int _mm_getcsr(void) { unsigned int __r; __asm__ __volatile__("stmxcsr %0" : "=m"(__r)); return __r; }
__ai void _mm_setcsr(unsigned int __a) { __asm__ __volatile__("ldmxcsr %0" : : "m"(__a)); }
#define _MM_GET_EXCEPTION_MASK() (_mm_getcsr() & _MM_MASK_MASK)
#define _MM_GET_EXCEPTION_STATE() (_mm_getcsr() & _MM_EXCEPT_MASK)
#define _MM_GET_FLUSH_ZERO_MODE() (_mm_getcsr() & _MM_FLUSH_ZERO_MASK)
#define _MM_GET_ROUNDING_MODE() (_mm_getcsr() & _MM_ROUND_MASK)
#define _MM_GET_DENORMALS_ZERO_MODE() (_mm_getcsr() & _MM_DENORMALS_ZERO_MASK)
#define _MM_SET_EXCEPTION_MASK(x) (_mm_setcsr((_mm_getcsr() & ~_MM_MASK_MASK) | (x)))
#define _MM_SET_EXCEPTION_STATE(x) (_mm_setcsr((_mm_getcsr() & ~_MM_EXCEPT_MASK) | (x)))
#define _MM_SET_FLUSH_ZERO_MODE(x) (_mm_setcsr((_mm_getcsr() & ~_MM_FLUSH_ZERO_MASK) | (x)))
#define _MM_SET_ROUNDING_MODE(x) (_mm_setcsr((_mm_getcsr() & ~_MM_ROUND_MASK) | (x)))
#define _MM_SET_DENORMALS_ZERO_MODE(x) (_mm_setcsr((_mm_getcsr() & ~_MM_DENORMALS_ZERO_MASK) | (x)))
__ai void _mm_sfence(void) { __asm__ __volatile__("sfence" : : : "memory"); }
__ai void _mm_lfence(void) { __asm__ __volatile__("lfence" : : : "memory"); }
__ai void _mm_mfence(void) { __asm__ __volatile__("mfence" : : : "memory"); }
__ai void _mm_pause(void) { __asm__ __volatile__("pause"); }
__ai void _mm_clflush(const void *__p) { __asm__ __volatile__("clflush %0" : : "m"(*(const char *)__p) : "memory"); }

__ai __m128 _mm_set_ps(float __d, float __c, float __b, float __a) { return (__m128){__a, __b, __c, __d}; }
__ai __m128 _mm_setr_ps(float __a, float __b, float __c, float __d) { return (__m128){__a, __b, __c, __d}; }
__ai __m128 _mm_set1_ps(float __a) { return (__m128){__a, __a, __a, __a}; }
__ai __m128 _mm_set_ps1(float __a) { return (__m128){__a, __a, __a, __a}; }
__ai __m128 _mm_set_ss(float __a) { return (__m128){__a, 0, 0, 0}; }
__ai __m128 _mm_setzero_ps(void) { return (__m128){0}; }
__ai __m128 _mm_undefined_ps(void) { return (__m128){0}; }
__ai float _mm_cvtss_f32(__m128 __a) { return __a[0]; }
__ai __m128 _mm_move_ss(__m128 __a, __m128 __b) { __a[0] = __b[0]; return __a; }
__ai __m128 _mm_movehl_ps(__m128 __a, __m128 __b) { return (__m128)__N_SH(__a, __b, 6, 7, 2, 3); }
__ai __m128 _mm_movelh_ps(__m128 __a, __m128 __b) { return (__m128)__N_SH(__a, __b, 0, 1, 4, 5); }
__ai __m128 _mm_unpacklo_ps(__m128 __a, __m128 __b) { return (__m128)__N_SH(__a, __b, 0, 4, 1, 5); }
__ai __m128 _mm_unpackhi_ps(__m128 __a, __m128 __b) { return (__m128)__N_SH(__a, __b, 2, 6, 3, 7); }
#define _mm_shuffle_ps(a, b, n) ((__m128)__N_SH((__v4sf)(a), (__v4sf)(b), (n) & 3, ((n) >> 2) & 3, (((n) >> 4) & 3) + 4, (((n) >> 6) & 3) + 4))
#define _MM_TRANSPOSE4_PS(r0, r1, r2, r3) do { \
		__m128 __t0 = _mm_unpacklo_ps((r0), (r1)), __t1 = _mm_unpacklo_ps((r2), (r3)); \
		__m128 __t2 = _mm_unpackhi_ps((r0), (r1)), __t3 = _mm_unpackhi_ps((r2), (r3)); \
		(r0) = _mm_movelh_ps(__t0, __t1); \
		(r1) = _mm_movehl_ps(__t1, __t0); \
		(r2) = _mm_movelh_ps(__t2, __t3); \
		(r3) = _mm_movehl_ps(__t3, __t2); \
	} while (0)

__ai __m128 _mm_load_ps(const float *__p) { return *(const __m128 *)__p; }
__ai __m128 _mm_loadu_ps(const float *__p) { return *(const __m128_u *)__p; }
__ai __m128 _mm_load_ss(const float *__p) { return _mm_set_ss(*__p); }
__ai __m128 _mm_load1_ps(const float *__p) { return _mm_set1_ps(*__p); }
#define _mm_load_ps1(p) _mm_load1_ps(p)
__ai __m128 _mm_loadr_ps(const float *__p) { __m128 __a = _mm_load_ps(__p); return (__m128)__N_SH(__a, __a, 3, 2, 1, 0); }
__ai __m128 _mm_loadl_pi(__m128 __a, const __m64 *__p) { __v2di __r = (__v2di)__a; __builtin_memcpy(&__r, __p, 8); return (__m128)__r; }
__ai __m128 _mm_loadh_pi(__m128 __a, const __m64 *__p) { long long __x; __builtin_memcpy(&__x, __p, 8); return (__m128)(__v2di){((__v2di)__a)[0], __x}; }
__ai void _mm_store_ps(float *__p, __m128 __a) { *(__m128 *)__p = __a; }
__ai void _mm_storeu_ps(float *__p, __m128 __a) { *(__m128_u *)__p = __a; }
__ai void _mm_store_ss(float *__p, __m128 __a) { __builtin_memcpy(__p, &__a, 4); }
__ai void _mm_store1_ps(float *__p, __m128 __a) { _mm_store_ps(__p, _mm_set1_ps(__a[0])); }
__ai void _mm_store_ps1(float *__p, __m128 __a) { _mm_store1_ps(__p, __a); }
__ai void _mm_storer_ps(float *__p, __m128 __a) { _mm_store_ps(__p, (__m128)__N_SH(__a, __a, 3, 2, 1, 0)); }
__ai void _mm_storel_pi(__m64 *__p, __m128 __a) { __builtin_memcpy(__p, &__a, 8); }
__ai void _mm_storeh_pi(__m64 *__p, __m128 __a) { long long __x = ((__v2di)__a)[1]; __builtin_memcpy(__p, &__x, 8); }
__ai void _mm_stream_ps(void *__p, __m128 __a) { __asm__ __volatile__("movntps %1, %0" : "=m"(*(__m128 *)__p) : "x"(__a)); }

/* A function of all lanes, `_ps` or `_pd`, and of the first alone. */
#define __D(op, E) \
	__OP2(_mm_##op##_ps, __m128, __v4sf, E) __OP2(_mm_##op##_pd, __m128d, __v2df, E) \
	__ai __m128 _mm_##op##_ss(__m128 __a, __m128 __b) { return _mm_move_ss(__a, _mm_##op##_ps(__a, __b)); } \
	__ai __m128d _mm_##op##_sd(__m128d __a, __m128d __b) { return (__m128d){_mm_##op##_pd(__a, __b)[0], __a[1]}; }
__D(cmpeq, __x == __y) __D(cmplt, __x < __y) __D(cmple, __x <= __y) __D(cmpgt, __x > __y) __D(cmpge, __x >= __y)
__D(cmpneq, __x != __y) __D(cmpnlt, ~(__x < __y)) __D(cmpnle, ~(__x <= __y)) __D(cmpngt, ~(__x > __y)) __D(cmpnge, ~(__x >= __y))
__D(cmpord, (__x == __x) & (__y == __y)) __D(cmpunord, (__x != __x) | (__y != __y))
/* The second operand where either is a NaN, or both are zeros. */
__D(min, __builtin_mete_select(__x < __y, __x, __y)) __D(max, __builtin_mete_select(__x > __y, __x, __y))
#undef __D
#define __D(op, E) \
	__OP2(_mm_##op##_ps, __m128, __v4sf, __x E __y) __OP2(_mm_##op##_pd, __m128d, __v2df, __x E __y) \
	__ai __m128 _mm_##op##_ss(__m128 __a, __m128 __b) { __a[0] = __a[0] E __b[0]; return __a; } \
	__ai __m128d _mm_##op##_sd(__m128d __a, __m128d __b) { __a[0] = __a[0] E __b[0]; return __a; }
__D(add, +) __D(sub, -) __D(mul, *) __D(div, /)
#undef __D
#define __D(T, s, I) \
	__OP2(_mm_and_##s, T, I, __x & __y) __OP2(_mm_andnot_##s, T, I, ~__x & __y) __OP2(_mm_or_##s, T, I, __x | __y) __OP2(_mm_xor_##s, T, I, __x ^ __y)
__D(__m128, ps, __v4su) __D(__m128d, pd, __v2du) __D(__m128i, si128, __v2du)
#undef __D
#define _mm_cmp_ps(a, b, n) __N_IMM2(__m128, "cmpps", a, b, n)
#define _mm_cmp_ss(a, b, n) __N_IMM2(__m128, "cmpss", a, b, n)
#define _mm_cmp_pd(a, b, n) __N_IMM2(__m128d, "cmppd", a, b, n)
#define _mm_cmp_sd(a, b, n) __N_IMM2(__m128d, "cmpsd", a, b, n)
#define _CMP_EQ_OQ 0
#define _CMP_LT_OS 1
#define _CMP_LE_OS 2
#define _CMP_UNORD_Q 3
#define _CMP_NEQ_UQ 4
#define _CMP_NLT_US 5
#define _CMP_NLE_US 6
#define _CMP_ORD_Q 7
#define __D(op, E) \
	__ai int _mm_comi##op##_ss(__m128 __a, __m128 __b) { return __a[0] E __b[0]; } \
	__ai int _mm_ucomi##op##_ss(__m128 __a, __m128 __b) { return __a[0] E __b[0]; } \
	__ai int _mm_comi##op##_sd(__m128d __a, __m128d __b) { return __a[0] E __b[0]; } \
	__ai int _mm_ucomi##op##_sd(__m128d __a, __m128d __b) { return __a[0] E __b[0]; }
__D(eq, ==) __D(lt, <) __D(le, <=) __D(gt, >) __D(ge, >=) __D(neq, !=)
#undef __D
__OP1(_mm_sqrt_ps, __m128, __v4sf, __builtin_elementwise_sqrt(__x))
__ai __m128 _mm_sqrt_ss(__m128 __a) { return _mm_move_ss(__a, _mm_sqrt_ps(_mm_set_ss(__a[0]))); }
__INS1(_mm_rcp_ps, __m128, __m128, "rcpps") __INS1(_mm_rsqrt_ps, __m128, __m128, "rsqrtps")
__ai __m128 _mm_rcp_ss(__m128 __a) { return _mm_move_ss(__a, _mm_rcp_ps(__a)); }
__ai __m128 _mm_rsqrt_ss(__m128 __a) { return _mm_move_ss(__a, _mm_rsqrt_ps(__a)); }
__ai int _mm_movemask_ps(__m128 __a) { return __builtin_mete_signs((__v4sf)__a); }

/* A float to an integer: as the rounding mode says, or toward zero; what
   does not fit is the least integer. */
#define __D(name, R, T, op) __ai R name(T __a) { R __r; __asm__(op " %1, %0" : "=r"(__r) : "x"(__a)); return __r; }
__D(_mm_cvtss_si32, int, __m128, "cvtss2si") __D(_mm_cvt_ss2si, int, __m128, "cvtss2si") __D(_mm_cvtss_si64, long long, __m128, "cvtss2si")
__D(_mm_cvttss_si32, int, __m128, "cvttss2si") __D(_mm_cvtt_ss2si, int, __m128, "cvttss2si") __D(_mm_cvttss_si64, long long, __m128, "cvttss2si")
__D(_mm_cvtsd_si32, int, __m128d, "cvtsd2si") __D(_mm_cvtsd_si64, long long, __m128d, "cvtsd2si")
__D(_mm_cvttsd_si32, int, __m128d, "cvttsd2si") __D(_mm_cvttsd_si64, long long, __m128d, "cvttsd2si")
#undef __D
#define _mm_cvtsd_si64x _mm_cvtsd_si64
#define _mm_cvttsd_si64x _mm_cvttsd_si64
__ai __m128 _mm_cvtsi32_ss(__m128 __a, int __b) { __a[0] = (float)__b; return __a; }
__ai __m128 _mm_cvt_si2ss(__m128 __a, int __b) { __a[0] = (float)__b; return __a; }
__ai __m128 _mm_cvtsi64_ss(__m128 __a, long long __b) { __a[0] = (float)__b; return __a; }

/* --- SSE2: double ----------------------------------------------------- */

#define _MM_SHUFFLE2(x, y) (((x) << 1) | (y))
__ai __m128d _mm_set_pd(double __b, double __a) { return (__m128d){__a, __b}; }
__ai __m128d _mm_setr_pd(double __a, double __b) { return (__m128d){__a, __b}; }
__ai __m128d _mm_set1_pd(double __a) { return (__m128d){__a, __a}; }
__ai __m128d _mm_set_pd1(double __a) { return (__m128d){__a, __a}; }
__ai __m128d _mm_set_sd(double __a) { return (__m128d){__a, 0}; }
__ai __m128d _mm_setzero_pd(void) { return (__m128d){0}; }
__ai __m128d _mm_undefined_pd(void) { return (__m128d){0}; }
__ai double _mm_cvtsd_f64(__m128d __a) { return __a[0]; }
__ai __m128d _mm_move_sd(__m128d __a, __m128d __b) { return (__m128d){__b[0], __a[1]}; }
__ai __m128d _mm_unpacklo_pd(__m128d __a, __m128d __b) { return (__m128d){__a[0], __b[0]}; }
__ai __m128d _mm_unpackhi_pd(__m128d __a, __m128d __b) { return (__m128d){__a[1], __b[1]}; }
#define _mm_shuffle_pd(a, b, n) ((__m128d)__N_SH((__v2df)(a), (__v2df)(b), (n) & 1, (((n) >> 1) & 1) + 2))
__ai __m128d _mm_load_pd(const double *__p) { return *(const __m128d *)__p; }
__ai __m128d _mm_loadu_pd(const double *__p) { return *(const __m128d_u *)__p; }
__ai __m128d _mm_load_sd(const double *__p) { return _mm_set_sd(*__p); }
__ai __m128d _mm_load1_pd(const double *__p) { return _mm_set1_pd(*__p); }
#define _mm_load_pd1(p) _mm_load1_pd(p)
__ai __m128d _mm_loadr_pd(const double *__p) { __m128d __a = _mm_load_pd(__p); return (__m128d){__a[1], __a[0]}; }
__ai __m128d _mm_loadl_pd(__m128d __a, const double *__p) { return (__m128d){*__p, __a[1]}; }
__ai __m128d _mm_loadh_pd(__m128d __a, const double *__p) { return (__m128d){__a[0], *__p}; }
__ai void _mm_store_pd(double *__p, __m128d __a) { *(__m128d *)__p = __a; }
__ai void _mm_storeu_pd(double *__p, __m128d __a) { *(__m128d_u *)__p = __a; }
__ai void _mm_store_sd(double *__p, __m128d __a) { *__p = __a[0]; }
__ai void _mm_storel_pd(double *__p, __m128d __a) { *__p = __a[0]; }
__ai void _mm_storeh_pd(double *__p, __m128d __a) { *__p = __a[1]; }
__ai void _mm_store1_pd(double *__p, __m128d __a) { _mm_store_pd(__p, _mm_set1_pd(__a[0])); }
__ai void _mm_store_pd1(double *__p, __m128d __a) { _mm_store1_pd(__p, __a); }
__ai void _mm_storer_pd(double *__p, __m128d __a) { _mm_store_pd(__p, (__m128d){__a[1], __a[0]}); }
__ai void _mm_stream_pd(void *__p, __m128d __a) { __asm__ __volatile__("movntpd %1, %0" : "=m"(*(__m128d *)__p) : "x"(__a)); }
__OP1(_mm_sqrt_pd, __m128d, __v2df, __builtin_elementwise_sqrt(__x))
__ai __m128d _mm_sqrt_sd(__m128d __a, __m128d __b) { return _mm_move_sd(__a, _mm_sqrt_pd(_mm_set_sd(__b[0]))); }
__ai int _mm_movemask_pd(__m128d __a) { return __builtin_mete_signs((__v2df)__a); }

__ai __m128 _mm_castpd_ps(__m128d __a) { return (__m128)__a; }
__ai __m128i _mm_castpd_si128(__m128d __a) { return (__m128i)__a; }
__ai __m128d _mm_castps_pd(__m128 __a) { return (__m128d)__a; }
__ai __m128i _mm_castps_si128(__m128 __a) { return (__m128i)__a; }
__ai __m128 _mm_castsi128_ps(__m128i __a) { return (__m128)__a; }
__ai __m128d _mm_castsi128_pd(__m128i __a) { return (__m128d)__a; }

__ai __m128 _mm_cvtepi32_ps(__m128i __a) { return __builtin_convertvector((__v4si)__a, __v4sf); }
__ai __m128d _mm_cvtepi32_pd(__m128i __a) { return __builtin_convertvector((__v2si)__low(__a), __v2df); }
__ai __m128d _mm_cvtps_pd(__m128 __a) { return (__m128d){__a[0], __a[1]}; }
__ai __m128 _mm_cvtpd_ps(__m128d __a) { __v2sf __r = __builtin_convertvector(__a, __v2sf); return (__m128)__N_SH(__r, (__v2sf){0}, 0, 1, 2, 3); }
__ai __m128 _mm_cvtsd_ss(__m128 __a, __m128d __b) { __a[0] = (float)__b[0]; return __a; }
__ai __m128d _mm_cvtss_sd(__m128d __a, __m128 __b) { __a[0] = __b[0]; return __a; }
__ai __m128d _mm_cvtsi32_sd(__m128d __a, int __b) { __a[0] = __b; return __a; }
__ai __m128d _mm_cvtsi64_sd(__m128d __a, long long __b) { __a[0] = (double)__b; return __a; }
#define _mm_cvtsi64x_sd _mm_cvtsi64_sd
__INS1(_mm_cvtps_epi32, __m128i, __m128, "cvtps2dq") __INS1(_mm_cvttps_epi32, __m128i, __m128, "cvttps2dq")
__INS1(_mm_cvtpd_epi32, __m128i, __m128d, "cvtpd2dq") __INS1(_mm_cvttpd_epi32, __m128i, __m128d, "cvttpd2dq")

/* --- SSE2: integers --------------------------------------------------- */

__ai __m128i _mm_set_epi64x(long long __b, long long __a) { return (__m128i){__a, __b}; }
__ai __m128i _mm_set_epi64(__m64 __b, __m64 __a) { return (__m128i){__a[0], __b[0]}; }
__ai __m128i _mm_setr_epi64(__m64 __a, __m64 __b) { return (__m128i){__a[0], __b[0]}; }
__ai __m128i _mm_set_epi32(int __d, int __c, int __b, int __a) { return (__m128i)(__v4si){__a, __b, __c, __d}; }
__ai __m128i _mm_setr_epi32(int __a, int __b, int __c, int __d) { return (__m128i)(__v4si){__a, __b, __c, __d}; }
#define __8(T, p) T p##0, T p##1, T p##2, T p##3, T p##4, T p##5, T p##6, T p##7
#define __8r(T, p) T p##7, T p##6, T p##5, T p##4, T p##3, T p##2, T p##1, T p##0
#define __8v(p) p##0, p##1, p##2, p##3, p##4, p##5, p##6, p##7
__ai __m128i _mm_set_epi16(__8r(short, __a)) { return (__m128i)(__v8hi){__8v(__a)}; }
__ai __m128i _mm_setr_epi16(__8(short, __a)) { return (__m128i)(__v8hi){__8v(__a)}; }
__ai __m128i _mm_set_epi8(__8r(char, __b), __8r(char, __a)) { return (__m128i)(__v16qi){__8v(__a), __8v(__b)}; }
__ai __m128i _mm_setr_epi8(__8(char, __a), __8(char, __b)) { return (__m128i)(__v16qi){__8v(__a), __8v(__b)}; }
__ai __m128i _mm_set1_epi64x(long long __a) { return (__m128i){__a, __a}; }
__ai __m128i _mm_set1_epi64(__m64 __a) { return (__m128i){__a[0], __a[0]}; }
__ai __m128i _mm_set1_epi32(int __a) { return (__m128i)(__v4si){__a, __a, __a, __a}; }
__ai __m128i _mm_set1_epi16(short __a) { return _mm_set_epi16(__a, __a, __a, __a, __a, __a, __a, __a); }
__ai __m128i _mm_set1_epi8(char __a) { return _mm_set_epi8(__a, __a, __a, __a, __a, __a, __a, __a, __a, __a, __a, __a, __a, __a, __a, __a); }
__ai __m128i _mm_setzero_si128(void) { return (__m128i){0}; }
__ai __m128i _mm_undefined_si128(void) { return (__m128i){0}; }
__ai __m128i _mm_cvtsi32_si128(int __a) { return (__m128i)(__v4si){__a, 0, 0, 0}; }
__ai __m128i _mm_cvtsi64_si128(long long __a) { return (__m128i){__a, 0}; }
__ai int _mm_cvtsi128_si32(__m128i __a) { return ((__v4si)__a)[0]; }
__ai long long _mm_cvtsi128_si64(__m128i __a) { return __a[0]; }
#define _mm_cvtsi64x_si128 _mm_cvtsi64_si128
#define _mm_cvtsi128_si64x _mm_cvtsi128_si64

__ai __m128i _mm_load_si128(const __m128i *__p) { return *__p; }
__ai __m128i _mm_loadu_si128(const __m128i_u *__p) { return *__p; }
__ai __m128i _mm_loadl_epi64(const __m128i_u *__p) { long long __x; __builtin_memcpy(&__x, __p, 8); return (__m128i){__x, 0}; }
__ai __m128i _mm_loadu_si64(const void *__p) { return _mm_loadl_epi64((const __m128i_u *)__p); }
__ai __m128i _mm_loadu_si32(const void *__p) { int __x; __builtin_memcpy(&__x, __p, 4); return _mm_cvtsi32_si128(__x); }
__ai __m128i _mm_loadu_si16(const void *__p) { unsigned short __x; __builtin_memcpy(&__x, __p, 2); return _mm_cvtsi32_si128(__x); }
__ai void _mm_store_si128(__m128i *__p, __m128i __a) { *__p = __a; }
__ai void _mm_storeu_si128(__m128i_u *__p, __m128i __a) { *__p = __a; }
__ai void _mm_storel_epi64(__m128i_u *__p, __m128i __a) { __builtin_memcpy(__p, &__a, 8); }
__ai void _mm_storeu_si64(void *__p, __m128i __a) { __builtin_memcpy(__p, &__a, 8); }
__ai void _mm_storeu_si32(void *__p, __m128i __a) { __builtin_memcpy(__p, &__a, 4); }
__ai void _mm_storeu_si16(void *__p, __m128i __a) { __builtin_memcpy(__p, &__a, 2); }
__ai void _mm_stream_si128(void *__p, __m128i __a) { __asm__ __volatile__("movntdq %1, %0" : "=m"(*(__m128i *)__p) : "x"(__a)); }
__ai void _mm_stream_si32(void *__p, int __a) { __asm__ __volatile__("movnti %1, %0" : "=m"(*(int *)__p) : "r"(__a)); }
__ai void _mm_stream_si64(void *__p, long long __a) { __asm__ __volatile__("movnti %1, %0" : "=m"(*(long long *)__p) : "r"(__a)); }
__ai void _mm_maskmoveu_si128(__m128i __a, __m128i __m, char *__p) { __asm__ __volatile__("maskmovdqu %1, %0" : : "x"(__a), "x"(__m), "D"(__p) : "memory"); }

#define __D(s, S, U) \
	__OP2(_mm_add_##s, __m128i, U, __x + __y) __OP2(_mm_sub_##s, __m128i, U, __x - __y) \
	__OP2(_mm_cmpeq_##s, __m128i, U, __x == __y) __OP2(_mm_cmpgt_##s, __m128i, S, __x > __y)
__D(epi8, __v16qs, __v16qu) __D(epi16, __v8hi, __v8hu) __D(epi32, __v4si, __v4su) __D(epi64, __v2di, __v2du)
#undef __D
__OP2(_mm_cmplt_epi8, __m128i, __v16qs, __x < __y) __OP2(_mm_cmplt_epi16, __m128i, __v8hi, __x < __y) __OP2(_mm_cmplt_epi32, __m128i, __v4si, __x < __y)
#define __D(s, V) __OP2(_mm_adds_##s, __m128i, V, __builtin_elementwise_add_sat(__x, __y)) __OP2(_mm_subs_##s, __m128i, V, __builtin_elementwise_sub_sat(__x, __y))
__D(epi8, __v16qs) __D(epi16, __v8hi) __D(epu8, __v16qu) __D(epu16, __v8hu)
#undef __D
#define __D(s, V) __OP2(_mm_min_##s, __m128i, V, __builtin_elementwise_min(__x, __y)) __OP2(_mm_max_##s, __m128i, V, __builtin_elementwise_max(__x, __y))
__D(epi8, __v16qs) __D(epi16, __v8hi) __D(epi32, __v4si) __D(epu8, __v16qu) __D(epu16, __v8hu) __D(epu32, __v4su)
#undef __D
__OP2(_mm_avg_epu8, __m128i, __v16qu, (__x | __y) - ((__x ^ __y) >> 1)) __OP2(_mm_avg_epu16, __m128i, __v8hu, (__x | __y) - ((__x ^ __y) >> 1))
__OP2(_mm_mullo_epi16, __m128i, __v8hu, __x * __y) __OP2(_mm_mullo_epi32, __m128i, __v4su, __x * __y)
__OP2(_mm_mul_epu32, __m128i, __v2du, (__x & 0xffffffff) * (__y & 0xffffffff))
__OP2(_mm_mul_epi32, __m128i, __v2di, (((__v2di)((__v2du)__x << 32)) >> 32) * (((__v2di)((__v2du)__y << 32)) >> 32))
__INS2(_mm_mulhi_epi16, __m128i, "pmulhw") __INS2(_mm_mulhi_epu16, __m128i, "pmulhuw") __INS2(_mm_madd_epi16, __m128i, "pmaddwd") __INS2(_mm_sad_epu8, __m128i, "psadbw")
__INS2(_mm_packs_epi16, __m128i, "packsswb") __INS2(_mm_packs_epi32, __m128i, "packssdw") __INS2(_mm_packus_epi16, __m128i, "packuswb")
__ai int _mm_movemask_epi8(__m128i __a) { return __builtin_mete_signs((__v16qs)__a); }

/* Shifts of every lane by one count; one past the width leaves nothing, or
   the sign. `n` is the count of `_mm_slli`, the low 8 bytes `_mm_sll`'s. */
#define __D(s, S, U, E, B) \
	__ai __m128i _mm_slli_##s(__m128i __a, int __n) { return (unsigned)__n >= B ? (__m128i){0} : (__m128i)((U)__a << (unsigned E)__n); } \
	__ai __m128i _mm_srli_##s(__m128i __a, int __n) { return (unsigned)__n >= B ? (__m128i){0} : (__m128i)((U)__a >> (unsigned E)__n); } \
	__ai __m128i _mm_sll_##s(__m128i __a, __m128i __n) { return _mm_slli_##s(__a, ((__v2du)__n)[0] >= B ? B : (int)__n[0]); } \
	__ai __m128i _mm_srl_##s(__m128i __a, __m128i __n) { return _mm_srli_##s(__a, ((__v2du)__n)[0] >= B ? B : (int)__n[0]); }
__D(epi16, __v8hi, __v8hu, short, 16) __D(epi32, __v4si, __v4su, int, 32) __D(epi64, __v2di, __v2du, long long, 64)
#undef __D
#define __D(s, S, E, B) \
	__ai __m128i _mm_srai_##s(__m128i __a, int __n) { return (__m128i)((S)__a >> (E)((unsigned)__n >= B ? B - 1 : __n)); } \
	__ai __m128i _mm_sra_##s(__m128i __a, __m128i __n) { return _mm_srai_##s(__a, ((__v2du)__n)[0] >= B ? B : (int)__n[0]); }
__D(epi16, __v8hi, short, 16) __D(epi32, __v4si, int, 32)
#undef __D

#define __N_16(F, n) F(0, n), F(1, n), F(2, n), F(3, n), F(4, n), F(5, n), F(6, n), F(7, n), F(8, n), F(9, n), F(10, n), F(11, n), F(12, n), F(13, n), F(14, n), F(15, n)
#define __N_BYL(i, n) (((n) & 0xff) > 15 ? 0 : 16 + (i) - ((n) & 0xff))
#define __N_BYR(i, n) (((n) & 0xff) > 15 ? 16 : (i) + ((n) & 0xff))
#define _mm_bslli_si128(a, n) ((__m128i)__N_SH((__v16qi){0}, (__v16qi)(__m128i)(a), __N_16(__N_BYL, n)))
#define _mm_bsrli_si128(a, n) ((__m128i)__N_SH((__v16qi)(__m128i)(a), (__v16qi){0}, __N_16(__N_BYR, n)))
#define _mm_slli_si128(a, n) _mm_bslli_si128(a, n)
#define _mm_srli_si128(a, n) _mm_bsrli_si128(a, n)
#define _mm_shuffle_epi32(a, n) ((__m128i)__N_SH((__v4si)(__m128i)(a), (__v4si){0}, (n) & 3, ((n) >> 2) & 3, ((n) >> 4) & 3, ((n) >> 6) & 3))
#define _mm_shufflelo_epi16(a, n) ((__m128i)__N_SH((__v8hi)(__m128i)(a), (__v8hi){0}, (n) & 3, ((n) >> 2) & 3, ((n) >> 4) & 3, ((n) >> 6) & 3, 4, 5, 6, 7))
#define _mm_shufflehi_epi16(a, n) ((__m128i)__N_SH((__v8hi)(__m128i)(a), (__v8hi){0}, 0, 1, 2, 3, ((n) & 3) + 4, (((n) >> 2) & 3) + 4, (((n) >> 4) & 3) + 4, (((n) >> 6) & 3) + 4))
#define __D(s, V, lo, hi) __OP2(_mm_unpacklo_##s, __m128i, V, __N_SH(__x, __y, lo)) __OP2(_mm_unpackhi_##s, __m128i, V, __N_SH(__x, __y, hi))
#define __L(...) __VA_ARGS__
__D(epi8, __v16qi, __L(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23), __L(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31))
__D(epi16, __v8hi, __L(0, 8, 1, 9, 2, 10, 3, 11), __L(4, 12, 5, 13, 6, 14, 7, 15))
__D(epi32, __v4si, __L(0, 4, 1, 5), __L(2, 6, 3, 7)) __D(epi64, __v2di, __L(0, 2), __L(1, 3))
#undef __D
#undef __L
__ai int __mete_extract16(__m128i __a, int __n) { return ((__v8hu)__a)[__n & 7]; }
__ai __m128i __mete_insert16(__m128i __a, int __x, int __n) { __v8hi __r = (__v8hi)__a; __r[__n & 7] = (short)__x; return (__m128i)__r; }
#define _mm_extract_epi16(a, n) __mete_extract16(a, n)
#define _mm_insert_epi16(a, x, n) __mete_insert16(a, x, n)
__ai __m128i _mm_move_epi64(__m128i __a) { return (__m128i){__a[0], 0}; }
__ai __m64 _mm_movepi64_pi64(__m128i __a) { return __low(__a); }
__ai __m128i _mm_movpi64_epi64(__m64 __a) { return (__m128i){__a[0], 0}; }

/* --- SSE3, SSSE3 ------------------------------------------------------ */

__ai __m128i _mm_lddqu_si128(const __m128i_u *__p) { return *__p; }
__OP2(_mm_addsub_ps, __m128, __v4sf, __N_SH(__x - __y, __x + __y, 0, 5, 2, 7)) __OP2(_mm_addsub_pd, __m128d, __v2df, __N_SH(__x - __y, __x + __y, 0, 3))
__OP2(_mm_hadd_ps, __m128, __v4sf, __N_SH(__x, __y, 0, 2, 4, 6) + __N_SH(__x, __y, 1, 3, 5, 7)) __OP2(_mm_hsub_ps, __m128, __v4sf, __N_SH(__x, __y, 0, 2, 4, 6) - __N_SH(__x, __y, 1, 3, 5, 7))
__OP2(_mm_hadd_pd, __m128d, __v2df, __N_SH(__x, __y, 0, 2) + __N_SH(__x, __y, 1, 3)) __OP2(_mm_hsub_pd, __m128d, __v2df, __N_SH(__x, __y, 0, 2) - __N_SH(__x, __y, 1, 3))
__OP1(_mm_movehdup_ps, __m128, __v4sf, __N_SH(__x, __x, 1, 1, 3, 3)) __OP1(_mm_moveldup_ps, __m128, __v4sf, __N_SH(__x, __x, 0, 0, 2, 2))
__OP1(_mm_movedup_pd, __m128d, __v2df, __N_SH(__x, __x, 0, 0))
#define _mm_loaddup_pd(p) _mm_load1_pd(p)
__ai void _mm_monitor(const void *__p, unsigned __e, unsigned __h) { __asm__ __volatile__("monitor" : : "a"(__p), "c"(__e), "d"(__h)); }
__ai void _mm_mwait(unsigned __e, unsigned __h) { __asm__ __volatile__("mwait" : : "a"(__h), "c"(__e)); }

__OP1(_mm_abs_epi8, __m128i, __v16qs, __builtin_elementwise_abs(__x)) __OP1(_mm_abs_epi16, __m128i, __v8hi, __builtin_elementwise_abs(__x)) __OP1(_mm_abs_epi32, __m128i, __v4si, __builtin_elementwise_abs(__x))
__OP2(_mm_hadd_epi16, __m128i, __v8hu, __N_SH(__x, __y, 0, 2, 4, 6, 8, 10, 12, 14) + __N_SH(__x, __y, 1, 3, 5, 7, 9, 11, 13, 15))
__OP2(_mm_hsub_epi16, __m128i, __v8hu, __N_SH(__x, __y, 0, 2, 4, 6, 8, 10, 12, 14) - __N_SH(__x, __y, 1, 3, 5, 7, 9, 11, 13, 15))
__OP2(_mm_hadd_epi32, __m128i, __v4su, __N_SH(__x, __y, 0, 2, 4, 6) + __N_SH(__x, __y, 1, 3, 5, 7)) __OP2(_mm_hsub_epi32, __m128i, __v4su, __N_SH(__x, __y, 0, 2, 4, 6) - __N_SH(__x, __y, 1, 3, 5, 7))
__INS2(_mm_hadds_epi16, __m128i, "phaddsw") __INS2(_mm_hsubs_epi16, __m128i, "phsubsw") __INS2(_mm_maddubs_epi16, __m128i, "pmaddubsw") __INS2(_mm_mulhrs_epi16, __m128i, "pmulhrsw")
__INS2(_mm_shuffle_epi8, __m128i, "pshufb") __INS2(_mm_sign_epi8, __m128i, "psignb") __INS2(_mm_sign_epi16, __m128i, "psignw") __INS2(_mm_sign_epi32, __m128i, "psignd")
/* Bytes `n` to `n + 15` of `a` after `b`, zeros after them. */
#define __N_ALR(i, n) ((n) > 31 ? 16 : ((n) & 15) + (i))
#define _mm_alignr_epi8(a, b, n) ((__m128i)__N_SH((n) > 15 ? (__v16qi)(__m128i)(a) : (__v16qi)(__m128i)(b), (n) > 15 ? (__v16qi){0} : (__v16qi)(__m128i)(a), __N_16(__N_ALR, n)))

/* --- SSE4.1 ----------------------------------------------------------- */

#define _MM_FROUND_TO_NEAREST_INT 0x00
#define _MM_FROUND_TO_NEG_INF 0x01
#define _MM_FROUND_TO_POS_INF 0x02
#define _MM_FROUND_TO_ZERO 0x03
#define _MM_FROUND_CUR_DIRECTION 0x04
#define _MM_FROUND_RAISE_EXC 0x00
#define _MM_FROUND_NO_EXC 0x08
#define _MM_FROUND_NINT (_MM_FROUND_RAISE_EXC | _MM_FROUND_TO_NEAREST_INT)
#define _MM_FROUND_FLOOR (_MM_FROUND_RAISE_EXC | _MM_FROUND_TO_NEG_INF)
#define _MM_FROUND_CEIL (_MM_FROUND_RAISE_EXC | _MM_FROUND_TO_POS_INF)
#define _MM_FROUND_TRUNC (_MM_FROUND_RAISE_EXC | _MM_FROUND_TO_ZERO)
#define _MM_FROUND_RINT (_MM_FROUND_RAISE_EXC | _MM_FROUND_CUR_DIRECTION)
#define _MM_FROUND_NEARBYINT (_MM_FROUND_NO_EXC | _MM_FROUND_CUR_DIRECTION)
#define _mm_round_ps(a, n) __N_IMM1(__m128, __m128, "roundps", a, n)
#define _mm_round_pd(a, n) __N_IMM1(__m128d, __m128d, "roundpd", a, n)
#define _mm_round_ss(a, b, n) __N_IMM2(__m128, "roundss", a, b, n)
#define _mm_round_sd(a, b, n) __N_IMM2(__m128d, "roundsd", a, b, n)
#define _mm_ceil_ps(a) _mm_round_ps((a), _MM_FROUND_CEIL)
#define _mm_ceil_pd(a) _mm_round_pd((a), _MM_FROUND_CEIL)
#define _mm_ceil_ss(a, b) _mm_round_ss((a), (b), _MM_FROUND_CEIL)
#define _mm_ceil_sd(a, b) _mm_round_sd((a), (b), _MM_FROUND_CEIL)
#define _mm_floor_ps(a) _mm_round_ps((a), _MM_FROUND_FLOOR)
#define _mm_floor_pd(a) _mm_round_pd((a), _MM_FROUND_FLOOR)
#define _mm_floor_ss(a, b) _mm_round_ss((a), (b), _MM_FROUND_FLOOR)
#define _mm_floor_sd(a, b) _mm_round_sd((a), (b), _MM_FROUND_FLOOR)
#define __N_PICK(i, n, N) (((n) >> (i)) & 1 ? (N) + (i) : (i))
#define _mm_blend_ps(a, b, n) ((__m128)__N_SH((__v4sf)(a), (__v4sf)(b), __N_PICK(0, n, 4), __N_PICK(1, n, 4), __N_PICK(2, n, 4), __N_PICK(3, n, 4)))
#define _mm_blend_pd(a, b, n) ((__m128d)__N_SH((__v2df)(a), (__v2df)(b), __N_PICK(0, n, 2), __N_PICK(1, n, 2)))
#define _mm_blend_epi16(a, b, n) ((__m128i)__N_SH((__v8hi)(__m128i)(a), (__v8hi)(__m128i)(b), __N_PICK(0, n, 8), __N_PICK(1, n, 8), __N_PICK(2, n, 8), __N_PICK(3, n, 8), __N_PICK(4, n, 8), __N_PICK(5, n, 8), __N_PICK(6, n, 8), __N_PICK(7, n, 8)))
__ai __m128 _mm_blendv_ps(__m128 __a, __m128 __b, __m128 __m) { return __builtin_mete_select((__v4si)__m < 0, __b, __a); }
__ai __m128d _mm_blendv_pd(__m128d __a, __m128d __b, __m128d __m) { return __builtin_mete_select((__v2di)__m < 0, __b, __a); }
__ai __m128i _mm_blendv_epi8(__m128i __a, __m128i __b, __m128i __m) { return (__m128i)__builtin_mete_select((__v16qs)__m < 0, (__v16qs)__b, (__v16qs)__a); }
#define _mm_dp_ps(a, b, n) __N_IMM2(__m128, "dpps", a, b, n)
#define _mm_dp_pd(a, b, n) __N_IMM2(__m128d, "dppd", a, b, n)
#define _mm_mpsadbw_epu8(a, b, n) __N_IMM2(__m128i, "mpsadbw", a, b, n)
#define _mm_insert_ps(a, b, n) __N_IMM2(__m128, "insertps", a, b, n)
#define _MM_MK_INSERTPS_NDX(x, y, z) (((x) << 6) | ((y) << 4) | (z))
#define _MM_PICK_OUT_PS(a, n) _mm_insert_ps(_mm_setzero_ps(), (a), _MM_MK_INSERTPS_NDX((n), 0, 0x0e))
#define _MM_EXTRACT_FLOAT(d, a, n) do { (d) = ((__v4sf)(a))[(n) & 3]; } while (0)
#define __D(name, V, U, E, R, M) \
	__ai R __mete_extract##name(__m128i __a, int __n) { return ((U)__a)[__n & M]; } \
	__ai __m128i __mete_insert##name(__m128i __a, R __x, int __n) { V __r = (V)__a; __r[__n & M] = (E)__x; return (__m128i)__r; }
__D(8, __v16qs, __v16qu, signed char, int, 15) __D(32, __v4si, __v4si, int, int, 3) __D(64, __v2di, __v2di, long long, long long, 1)
#undef __D
#define _mm_extract_ps(a, n) __mete_extract32((__m128i)(__m128)(a), n)
#define _mm_extract_epi8(a, n) __mete_extract8(a, n)
#define _mm_extract_epi32(a, n) __mete_extract32(a, n)
#define _mm_extract_epi64(a, n) __mete_extract64(a, n)
#define _mm_insert_epi8(a, x, n) __mete_insert8(a, x, n)
#define _mm_insert_epi32(a, x, n) __mete_insert32(a, x, n)
#define _mm_insert_epi64(a, x, n) __mete_insert64(a, x, n)
__ai __m128i _mm_stream_load_si128(const void *__p) { __m128i __r; __asm__ __volatile__("movntdqa %1, %0" : "=x"(__r) : "m"(*(const __m128i *)__p)); return __r; }
#define __D(name, set) __ai int name(__m128i __m, __m128i __v) { unsigned char __r; __asm__("ptest %2, %1\n\t" set " %0" : "=q"(__r) : "x"(__m), "x"(__v) : "cc"); return __r; }
__D(_mm_testz_si128, "sete") __D(_mm_testc_si128, "setb") __D(_mm_testnzc_si128, "seta")
#undef __D
#define _mm_test_all_ones(a) _mm_testc_si128((a), _mm_set1_epi32(-1))
#define _mm_test_mix_ones_zeros(m, a) _mm_testnzc_si128((m), (a))
#define _mm_test_all_zeros(m, a) _mm_testz_si128((m), (a))
/* The first lanes of `a`, widened. */
#define __D(from, to, F, T, ...) __ai __m128i _mm_cvt##from##_##to(__m128i __a) { return (__m128i)__builtin_convertvector(__N_SH((F)__a, (F)__a, __VA_ARGS__), T); }
__D(epi8, epi16, __v16qs, __v8hi, 0, 1, 2, 3, 4, 5, 6, 7) __D(epi8, epi32, __v16qs, __v4si, 0, 1, 2, 3) __D(epi8, epi64, __v16qs, __v2di, 0, 1)
__D(epi16, epi32, __v8hi, __v4si, 0, 1, 2, 3) __D(epi16, epi64, __v8hi, __v2di, 0, 1) __D(epi32, epi64, __v4si, __v2di, 0, 1)
__D(epu8, epi16, __v16qu, __v8hi, 0, 1, 2, 3, 4, 5, 6, 7) __D(epu8, epi32, __v16qu, __v4si, 0, 1, 2, 3) __D(epu8, epi64, __v16qu, __v2di, 0, 1)
__D(epu16, epi32, __v8hu, __v4si, 0, 1, 2, 3) __D(epu16, epi64, __v8hu, __v2di, 0, 1) __D(epu32, epi64, __v4su, __v2di, 0, 1)
#undef __D
__INS2(_mm_packus_epi32, __m128i, "packusdw") __INS1(_mm_minpos_epu16, __m128i, __m128i, "phminposuw")

/* --- SSE4.2, POPCNT, AES, CLMUL --------------------------------------- */

#define _SIDD_UBYTE_OPS 0x00
#define _SIDD_UWORD_OPS 0x01
#define _SIDD_SBYTE_OPS 0x02
#define _SIDD_SWORD_OPS 0x03
#define _SIDD_CMP_EQUAL_ANY 0x00
#define _SIDD_CMP_RANGES 0x04
#define _SIDD_CMP_EQUAL_EACH 0x08
#define _SIDD_CMP_EQUAL_ORDERED 0x0c
#define _SIDD_POSITIVE_POLARITY 0x00
#define _SIDD_NEGATIVE_POLARITY 0x10
#define _SIDD_MASKED_POSITIVE_POLARITY 0x20
#define _SIDD_MASKED_NEGATIVE_POLARITY 0x30
#define _SIDD_LEAST_SIGNIFICANT 0x00
#define _SIDD_MOST_SIGNIFICANT 0x40
#define _SIDD_BIT_MASK 0x00
#define _SIDD_UNIT_MASK 0x40
/* Strings ended by a 0 (`pcmpistr`) or of a given length (`pcmpestr`): the
   index, the mask, or one flag of the comparison. */
#define _mm_cmpistri(a, b, n) __extension__({ int __r; __asm__("pcmpistri %3, %2, %1" : "=c"(__r) : "x"((__m128i)(a)), "x"((__m128i)(b)), "i"(n) : "cc"); __r; })
#define _mm_cmpistrm(a, b, n) __extension__({ __m128i __r; __asm__("pcmpistrm %3, %2, %1\n\tmovdqa %%xmm0, %0" : "=x"(__r) : "x"((__m128i)(a)), "x"((__m128i)(b)), "i"(n) : "xmm0", "cc"); __r; })
#define _mm_cmpestri(a, la, b, lb, n) __extension__({ int __r; __asm__("pcmpestri %5, %3, %1" : "=c"(__r) : "x"((__m128i)(a)), "a"((int)(la)), "x"((__m128i)(b)), "d"((int)(lb)), "i"(n) : "cc"); __r; })
#define _mm_cmpestrm(a, la, b, lb, n) __extension__({ __m128i __r; __asm__("pcmpestrm %5, %3, %1\n\tmovdqa %%xmm0, %0" : "=x"(__r) : "x"((__m128i)(a)), "a"((int)(la)), "x"((__m128i)(b)), "d"((int)(lb)), "i"(n) : "xmm0", "cc"); __r; })
#define __N_ISTR(set, a, b, n) __extension__({ unsigned char __r; __asm__("pcmpistri %3, %2, %1\n\t" set " %0" : "=q"(__r) : "x"((__m128i)(a)), "x"((__m128i)(b)), "i"(n) : "rcx", "cc"); (int)__r; })
#define __N_ESTR(set, a, la, b, lb, n) __extension__({ unsigned char __r; __asm__("pcmpestri %5, %3, %1\n\t" set " %0" : "=q"(__r) : "x"((__m128i)(a)), "a"((int)(la)), "x"((__m128i)(b)), "d"((int)(lb)), "i"(n) : "rcx", "cc"); (int)__r; })
#define _mm_cmpistra(a, b, n) __N_ISTR("seta", a, b, n)
#define _mm_cmpistrc(a, b, n) __N_ISTR("setb", a, b, n)
#define _mm_cmpistro(a, b, n) __N_ISTR("seto", a, b, n)
#define _mm_cmpistrs(a, b, n) __N_ISTR("sets", a, b, n)
#define _mm_cmpistrz(a, b, n) __N_ISTR("sete", a, b, n)
#define _mm_cmpestra(a, la, b, lb, n) __N_ESTR("seta", a, la, b, lb, n)
#define _mm_cmpestrc(a, la, b, lb, n) __N_ESTR("setb", a, la, b, lb, n)
#define _mm_cmpestro(a, la, b, lb, n) __N_ESTR("seto", a, la, b, lb, n)
#define _mm_cmpestrs(a, la, b, lb, n) __N_ESTR("sets", a, la, b, lb, n)
#define _mm_cmpestrz(a, la, b, lb, n) __N_ESTR("sete", a, la, b, lb, n)
__ai unsigned int _mm_crc32_u8(unsigned int __c, unsigned char __v) { __asm__("crc32b %1, %0" : "+r"(__c) : "q"(__v)); return __c; }
__ai unsigned int _mm_crc32_u16(unsigned int __c, unsigned short __v) { __asm__("crc32w %1, %0" : "+r"(__c) : "r"(__v)); return __c; }
__ai unsigned int _mm_crc32_u32(unsigned int __c, unsigned int __v) { __asm__("crc32l %1, %0" : "+r"(__c) : "r"(__v)); return __c; }
__ai unsigned long long _mm_crc32_u64(unsigned long long __c, unsigned long long __v) { __asm__("crc32q %1, %0" : "+r"(__c) : "r"(__v)); return __c; }
__ai int _mm_popcnt_u32(unsigned int __a) { return __builtin_popcount(__a); }
__ai long long _mm_popcnt_u64(unsigned long long __a) { return __builtin_popcountll(__a); }
__INS2(_mm_aesenc_si128, __m128i, "aesenc") __INS2(_mm_aesenclast_si128, __m128i, "aesenclast") __INS2(_mm_aesdec_si128, __m128i, "aesdec") __INS2(_mm_aesdeclast_si128, __m128i, "aesdeclast")
__INS1(_mm_aesimc_si128, __m128i, __m128i, "aesimc")
#define _mm_aeskeygenassist_si128(a, n) __N_IMM1(__m128i, __m128i, "aeskeygenassist", a, n)
#define _mm_clmulepi64_si128(a, b, n) __N_IMM2(__m128i, "pclmulqdq", a, b, n)

/* --- MMX: the low half of the SSE function ---------------------------- */

__ai void _mm_empty(void) {}
__ai __m64 _mm_cvtsi32_si64(int __a) { return (__m64)(__v2si){__a, 0}; }
__ai int _mm_cvtsi64_si32(__m64 __a) { return ((__v2si)__a)[0]; }
__ai __m64 _mm_cvtsi64_m64(long long __a) { return (__m64){__a}; }
__ai long long _mm_cvtm64_si64(__m64 __a) { return __a[0]; }
#define _mm_cvtsi64x_m64 _mm_cvtsi64_m64
#define _mm_cvtm64_si64x _mm_cvtm64_si64
__ai __m64 _mm_setzero_si64(void) { return (__m64){0}; }
__ai __m64 _mm_set_pi32(int __b, int __a) { return (__m64)(__v2si){__a, __b}; }
__ai __m64 _mm_setr_pi32(int __a, int __b) { return (__m64)(__v2si){__a, __b}; }
__ai __m64 _mm_set1_pi32(int __a) { return (__m64)(__v2si){__a, __a}; }
__ai __m64 _mm_set_pi16(short __d, short __c, short __b, short __a) { return (__m64)(__v4hi){__a, __b, __c, __d}; }
__ai __m64 _mm_setr_pi16(short __a, short __b, short __c, short __d) { return (__m64)(__v4hi){__a, __b, __c, __d}; }
__ai __m64 _mm_set1_pi16(short __a) { return (__m64)(__v4hi){__a, __a, __a, __a}; }
__ai __m64 _mm_set_pi8(__8r(char, __a)) { return (__m64)(__v8qs){__8v(__a)}; }
__ai __m64 _mm_setr_pi8(__8(char, __a)) { return (__m64)(__v8qs){__8v(__a)}; }
__ai __m64 _mm_set1_pi8(char __a) { return _mm_set_pi8(__a, __a, __a, __a, __a, __a, __a, __a); }
#define __D(name, sse) __ai __m64 name(__m64 __a, __m64 __b) { return __low(sse((__m128i)__up(__a), (__m128i)__up(__b))); }
#define __DS(p, s, b) \
	__D(_mm_add_##p##b, _mm_add_##s##b) __D(_mm_sub_##p##b, _mm_sub_##s##b) __D(_mm_cmpeq_##p##b, _mm_cmpeq_##s##b) __D(_mm_cmpgt_##p##b, _mm_cmpgt_##s##b)
__DS(pi, epi, 8) __DS(pi, epi, 16) __DS(pi, epi, 32)
#undef __DS
__D(_mm_add_si64, _mm_add_epi64) __D(_mm_sub_si64, _mm_sub_epi64) __D(_mm_mul_su32, _mm_mul_epu32)
__D(_mm_adds_pi8, _mm_adds_epi8) __D(_mm_adds_pi16, _mm_adds_epi16) __D(_mm_adds_pu8, _mm_adds_epu8) __D(_mm_adds_pu16, _mm_adds_epu16)
__D(_mm_subs_pi8, _mm_subs_epi8) __D(_mm_subs_pi16, _mm_subs_epi16) __D(_mm_subs_pu8, _mm_subs_epu8) __D(_mm_subs_pu16, _mm_subs_epu16)
__D(_mm_madd_pi16, _mm_madd_epi16) __D(_mm_mulhi_pi16, _mm_mulhi_epi16) __D(_mm_mulhi_pu16, _mm_mulhi_epu16) __D(_mm_mullo_pi16, _mm_mullo_epi16)
__D(_mm_and_si64, _mm_and_si128) __D(_mm_andnot_si64, _mm_andnot_si128) __D(_mm_or_si64, _mm_or_si128) __D(_mm_xor_si64, _mm_xor_si128)
__D(_mm_max_pi16, _mm_max_epi16) __D(_mm_min_pi16, _mm_min_epi16) __D(_mm_max_pu8, _mm_max_epu8) __D(_mm_min_pu8, _mm_min_epu8)
__D(_mm_avg_pu8, _mm_avg_epu8) __D(_mm_avg_pu16, _mm_avg_epu16) __D(_mm_sad_pu8, _mm_sad_epu8)
__D(_mm_unpacklo_pi8, _mm_unpacklo_epi8) __D(_mm_unpacklo_pi16, _mm_unpacklo_epi16) __D(_mm_unpacklo_pi32, _mm_unpacklo_epi32)
__D(_mm_maddubs_pi16, _mm_maddubs_epi16) __D(_mm_mulhrs_pi16, _mm_mulhrs_epi16) __D(_mm_sign_pi8, _mm_sign_epi8) __D(_mm_sign_pi16, _mm_sign_epi16) __D(_mm_sign_pi32, _mm_sign_epi32)
__D(_mm_sll_pi16, _mm_sll_epi16) __D(_mm_sll_pi32, _mm_sll_epi32) __D(_mm_sll_si64, _mm_sll_epi64) __D(_mm_srl_pi16, _mm_srl_epi16) __D(_mm_srl_pi32, _mm_srl_epi32) __D(_mm_srl_si64, _mm_srl_epi64)
__D(_mm_sra_pi16, _mm_sra_epi16) __D(_mm_sra_pi32, _mm_sra_epi32)
#undef __D
#define __D(name, sse) __ai __m64 name(__m64 __a, __m64 __b) { return __high(sse((__m128i)__up(__a), (__m128i)__up(__b))); }
__D(_mm_unpackhi_pi8, _mm_unpacklo_epi8) __D(_mm_unpackhi_pi16, _mm_unpacklo_epi16) __D(_mm_unpackhi_pi32, _mm_unpacklo_epi32)
#undef __D
/* Those that put `a`'s lanes before `b`'s. */
#define __D(name, sse) __ai __m64 name(__m64 __a, __m64 __b) { __m128i __c = __cat(__a, __b); return __low(sse(__c, __c)); }
__D(_mm_packs_pi16, _mm_packs_epi16) __D(_mm_packs_pi32, _mm_packs_epi32) __D(_mm_packs_pu16, _mm_packus_epi16)
__D(_mm_hadd_pi16, _mm_hadd_epi16) __D(_mm_hadd_pi32, _mm_hadd_epi32) __D(_mm_hadds_pi16, _mm_hadds_epi16) __D(_mm_hsub_pi16, _mm_hsub_epi16) __D(_mm_hsub_pi32, _mm_hsub_epi32) __D(_mm_hsubs_pi16, _mm_hsubs_epi16)
#undef __D
#define __D(name, sse) __ai __m64 name(__m64 __a, int __n) { return __low(sse((__m128i)__up(__a), __n)); }
__D(_mm_slli_pi16, _mm_slli_epi16) __D(_mm_slli_pi32, _mm_slli_epi32) __D(_mm_slli_si64, _mm_slli_epi64) __D(_mm_srli_pi16, _mm_srli_epi16) __D(_mm_srli_pi32, _mm_srli_epi32) __D(_mm_srli_si64, _mm_srli_epi64)
__D(_mm_srai_pi16, _mm_srai_epi16) __D(_mm_srai_pi32, _mm_srai_epi32)
#undef __D
#define __D(b) __ai __m64 _mm_abs_pi##b(__m64 __a) { return __low(_mm_abs_epi##b((__m128i)__up(__a))); }
__D(8) __D(16) __D(32)
#undef __D
__ai __m64 _mm_shuffle_pi8(__m64 __a, __m64 __b) { return __low(_mm_shuffle_epi8((__m128i)__up(__a), _mm_and_si128((__m128i)__up(__b), _mm_set1_epi8((char)0x87)))); }
#define _mm_alignr_pi8(a, b, n) ((__m64)__N_SH((__v2di)_mm_srli_si128(__N_SH((__m64)(b), (__m64)(a), 0, 1), n), (__v2di){0}, 0))
__ai int _mm_movemask_pi8(__m64 __a) { return __builtin_mete_signs((__v8qs)__a); }
__ai void _mm_maskmove_si64(__m64 __a, __m64 __m, char *__p) { for (int __i = 0; __i < 8; __i++) if (((__v8qs)__m)[__i] < 0) __p[__i] = ((__v8qs)__a)[__i]; }
__ai void _mm_stream_pi(void *__p, __m64 __a) { _mm_stream_si64(__p, __a[0]); }
#define _mm_extract_pi16(a, n) ((int)((__v4hu)(__m64)(a))[(n) & 3])
#define _mm_insert_pi16(a, x, n) __mete_insert_pi16(a, x, n)
__ai __m64 __mete_insert_pi16(__m64 __a, int __x, int __n) { __v4hi __r = (__v4hi)__a; __r[__n & 3] = (short)__x; return (__m64)__r; }
#define _mm_shuffle_pi16(a, n) ((__m64)__N_SH((__v4hi)(__m64)(a), (__v4hi){0}, (n) & 3, ((n) >> 2) & 3, ((n) >> 4) & 3, ((n) >> 6) & 3))
__ai __m64 _mm_cvtps_pi32(__m128 __a) { return __low(_mm_cvtps_epi32(__a)); }
__ai __m64 _mm_cvt_ps2pi(__m128 __a) { return _mm_cvtps_pi32(__a); }
__ai __m64 _mm_cvttps_pi32(__m128 __a) { return __low(_mm_cvttps_epi32(__a)); }
__ai __m64 _mm_cvtt_ps2pi(__m128 __a) { return _mm_cvttps_pi32(__a); }
__ai __m64 _mm_cvtpd_pi32(__m128d __a) { return __low(_mm_cvtpd_epi32(__a)); }
__ai __m64 _mm_cvttpd_pi32(__m128d __a) { return __low(_mm_cvttpd_epi32(__a)); }
__ai __m128 _mm_cvtpi32_ps(__m128 __a, __m64 __b) { __v2si __x = (__v2si)__b; return (__m128){(float)__x[0], (float)__x[1], __a[2], __a[3]}; }
__ai __m128 _mm_cvt_pi2ps(__m128 __a, __m64 __b) { return _mm_cvtpi32_ps(__a, __b); }
__ai __m128d _mm_cvtpi32_pd(__m64 __a) { return __builtin_convertvector((__v2si)__a, __v2df); }
__ai __m128 _mm_cvtpi32x2_ps(__m64 __a, __m64 __b) { return _mm_cvtepi32_ps(__cat(__a, __b)); }
__ai __m128 _mm_cvtpi16_ps(__m64 __a) { return __builtin_convertvector((__v4hi)__a, __v4sf); }
__ai __m128 _mm_cvtpu16_ps(__m64 __a) { return __builtin_convertvector((__v4hu)__a, __v4sf); }
__ai __m128 _mm_cvtpi8_ps(__m64 __a) { return _mm_cvtepi32_ps(_mm_cvtepi8_epi32((__m128i)__up(__a))); }
__ai __m128 _mm_cvtpu8_ps(__m64 __a) { return _mm_cvtepi32_ps(_mm_cvtepu8_epi32((__m128i)__up(__a))); }
__ai __m64 _mm_cvtps_pi16(__m128 __a) { __m128i __x = _mm_cvtps_epi32(__a); return __low(_mm_packs_epi32(__x, __x)); }
__ai __m64 _mm_cvtps_pi8(__m128 __a) { __m128i __x = (__m128i)__up(_mm_cvtps_pi16(__a)); return __low(_mm_packs_epi16(__x, __x)); }

/* The names of the instructions. */
#define _m_empty _mm_empty
#define _m_from_int _mm_cvtsi32_si64
#define _m_from_int64 _mm_cvtsi64_m64
#define _m_to_int _mm_cvtsi64_si32
#define _m_to_int64 _mm_cvtm64_si64
#define _m_packsswb _mm_packs_pi16
#define _m_packssdw _mm_packs_pi32
#define _m_packuswb _mm_packs_pu16
#define _m_punpckhbw _mm_unpackhi_pi8
#define _m_punpckhwd _mm_unpackhi_pi16
#define _m_punpckhdq _mm_unpackhi_pi32
#define _m_punpcklbw _mm_unpacklo_pi8
#define _m_punpcklwd _mm_unpacklo_pi16
#define _m_punpckldq _mm_unpacklo_pi32
#define _m_paddb _mm_add_pi8
#define _m_paddw _mm_add_pi16
#define _m_paddd _mm_add_pi32
#define _m_paddsb _mm_adds_pi8
#define _m_paddsw _mm_adds_pi16
#define _m_paddusb _mm_adds_pu8
#define _m_paddusw _mm_adds_pu16
#define _m_psubb _mm_sub_pi8
#define _m_psubw _mm_sub_pi16
#define _m_psubd _mm_sub_pi32
#define _m_psubsb _mm_subs_pi8
#define _m_psubsw _mm_subs_pi16
#define _m_psubusb _mm_subs_pu8
#define _m_psubusw _mm_subs_pu16
#define _m_pmaddwd _mm_madd_pi16
#define _m_pmulhw _mm_mulhi_pi16
#define _m_pmullw _mm_mullo_pi16
#define _m_psllw _mm_sll_pi16
#define _m_psllwi _mm_slli_pi16
#define _m_pslld _mm_sll_pi32
#define _m_pslldi _mm_slli_pi32
#define _m_psllq _mm_sll_si64
#define _m_psllqi _mm_slli_si64
#define _m_psraw _mm_sra_pi16
#define _m_psrawi _mm_srai_pi16
#define _m_psrad _mm_sra_pi32
#define _m_psradi _mm_srai_pi32
#define _m_psrlw _mm_srl_pi16
#define _m_psrlwi _mm_srli_pi16
#define _m_psrld _mm_srl_pi32
#define _m_psrldi _mm_srli_pi32
#define _m_psrlq _mm_srl_si64
#define _m_psrlqi _mm_srli_si64
#define _m_pand _mm_and_si64
#define _m_pandn _mm_andnot_si64
#define _m_por _mm_or_si64
#define _m_pxor _mm_xor_si64
#define _m_pcmpeqb _mm_cmpeq_pi8
#define _m_pcmpeqw _mm_cmpeq_pi16
#define _m_pcmpeqd _mm_cmpeq_pi32
#define _m_pcmpgtb _mm_cmpgt_pi8
#define _m_pcmpgtw _mm_cmpgt_pi16
#define _m_pcmpgtd _mm_cmpgt_pi32
#define _m_pextrw _mm_extract_pi16
#define _m_pinsrw _mm_insert_pi16
#define _m_pmaxsw _mm_max_pi16
#define _m_pmaxub _mm_max_pu8
#define _m_pminsw _mm_min_pi16
#define _m_pminub _mm_min_pu8
#define _m_pmovmskb _mm_movemask_pi8
#define _m_pmulhuw _mm_mulhi_pu16
#define _m_pshufw _mm_shuffle_pi16
#define _m_maskmovq _mm_maskmove_si64
#define _m_pavgb _mm_avg_pu8
#define _m_pavgw _mm_avg_pu16
#define _m_psadbw _mm_sad_pu8

/* --- The CPU's clock -------------------------------------------------- */

__ai unsigned long long __mete_rdtsc(void) { unsigned int __l, __h; __asm__ __volatile__("rdtsc" : "=a"(__l), "=d"(__h)); return (unsigned long long)__h << 32 | __l; }
__ai unsigned long long __mete_rdtscp(unsigned int *__c) { unsigned int __l, __h; __asm__ __volatile__("rdtscp" : "=a"(__l), "=d"(__h), "=c"(*__c)); return (unsigned long long)__h << 32 | __l; }
#define __rdtsc() __mete_rdtsc()
#define _rdtsc() __mete_rdtsc()
#define __rdtscp(c) __mete_rdtscp(c)

#undef __ai
#undef __up
#undef __low
#undef __high
#undef __cat
#undef __OP1
#undef __OP2
#undef __INS1
#undef __INS2
#undef __8
#undef __8r
#undef __8v
#endif
