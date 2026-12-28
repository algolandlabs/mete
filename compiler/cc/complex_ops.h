/*
 * What `*` and `/` of C's complex types do when the plain formula does
 * not: cc adds these functions to a unit that has complex
 * numbers, and writes the ones its code calls (lower.mete
 * `complex_float`). The answers are those of Annex G (6.5.5, G.5.1's two
 * examples): a product or a quotient with an infinity is one, and a
 * quotient's scale does not overflow on the way. compiler-rt's `__muldc3`
 * and `__divdc3` follow the same text.
 *
 * Each is given the two numbers' parts and where to put the result's. A
 * number's exponent is read from its top 16 bits: unit K of N, from bit
 * S, under MASK, biased by BIAS; LEAD is set when the mantissa's first
 * bit is written (x87's).
 */

#define __METE_COMPLEX(T, NAME, N, K, S, MASK, BIAS, LEAD, COPYSIGN) \
/* 2^n, n the exponent of a normal number. */ \
static inline T __mete_pow2_##NAME(int n) { \
	union { T v; unsigned short p[N]; } u = {0}; \
	u.p[K] = (unsigned short)((n + BIAS) << S); \
	if (LEAD) u.p[K - 1] = 0x8000; \
	return u.v; \
} \
/* x * 2^n, rounded once: where two steps are needed, a result that is not \
   normal after the first is 0 after the second. */ \
static inline T __mete_scale_##NAME(T x, int n) { \
	int half = n / 2; \
	if (n > -BIAS && n <= BIAS) return x * __mete_pow2_##NAME(n); \
	return x * __mete_pow2_##NAME(half) * __mete_pow2_##NAME(n - half); \
} \
/* The exponent of x, positive and finite. */ \
static inline int __mete_log_##NAME(T x) { \
	union { T v; unsigned short p[N]; } u; \
	int n; \
	u.v = x; \
	n = u.p[K] >> S & MASK; \
	if (n) return n - BIAS; \
	u.v = x * (T)0x1p120; \
	return (u.p[K] >> S & MASK) - BIAS - 120; \
} \
/* 1 for an infinity, 0 for another, with x's sign. */ \
static inline T __mete_box_##NAME(T x) { \
	return COPYSIGN(__builtin_isinf(x) ? 1 : 0, x); \
} \
static inline T __mete_no_nan_##NAME(T x) { \
	return __builtin_isnan(x) ? COPYSIGN(0, x) : x; \
} \
/* (a + bi)(c + di), whose plain formula gave two NaNs. */ \
static void __mete_mul_##NAME(T a, T b, T c, T d, T *out) { \
	T ac = a * c, bd = b * d, ad = a * d, bc = b * c; \
	int again = 0; \
	if (__builtin_isinf(a) || __builtin_isinf(b)) { \
		a = __mete_box_##NAME(a); \
		b = __mete_box_##NAME(b); \
		c = __mete_no_nan_##NAME(c); \
		d = __mete_no_nan_##NAME(d); \
		again = 1; \
	} \
	if (__builtin_isinf(c) || __builtin_isinf(d)) { \
		c = __mete_box_##NAME(c); \
		d = __mete_box_##NAME(d); \
		a = __mete_no_nan_##NAME(a); \
		b = __mete_no_nan_##NAME(b); \
		again = 1; \
	} \
	if (!again && (__builtin_isinf(ac) || __builtin_isinf(bd) || __builtin_isinf(ad) || __builtin_isinf(bc))) { \
		a = __mete_no_nan_##NAME(a); \
		b = __mete_no_nan_##NAME(b); \
		c = __mete_no_nan_##NAME(c); \
		d = __mete_no_nan_##NAME(d); \
		again = 1; \
	} \
	out[0] = again ? (T)__builtin_inf() * (a * c - b * d) : ac - bd; \
	out[1] = again ? (T)__builtin_inf() * (a * d + b * c) : ad + bc; \
} \
/* (a + bi) / (c + di). */ \
static void __mete_div_##NAME(T a, T b, T c, T d, T *out) { \
	T pc = c < 0 ? -c : c, pd = d < 0 ? -d : d; \
	T top = pc > pd || pd != pd ? pc : pd; \
	int infinite = top > 0 && __builtin_isinf(top); \
	int n = 0; \
	T below, x, y; \
	if (top > 0 && !infinite) { \
		n = __mete_log_##NAME(top); \
		c = __mete_scale_##NAME(c, -n); \
		d = __mete_scale_##NAME(d, -n); \
	} \
	below = c * c + d * d; \
	x = __mete_scale_##NAME((a * c + b * d) / below, -n); \
	y = __mete_scale_##NAME((b * c - a * d) / below, -n); \
	if (x != x && y != y) { \
		if (below == 0 && (a == a || b == b)) { \
			T inf = COPYSIGN((T)__builtin_inf(), c); \
			x = inf * a; \
			y = inf * b; \
		} else if ((__builtin_isinf(a) || __builtin_isinf(b)) && __builtin_isfinite(c) && __builtin_isfinite(d)) { \
			a = __mete_box_##NAME(a); \
			b = __mete_box_##NAME(b); \
			x = (T)__builtin_inf() * (a * c + b * d); \
			y = (T)__builtin_inf() * (b * c - a * d); \
		} else if (infinite && __builtin_isfinite(a) && __builtin_isfinite(b)) { \
			c = __mete_box_##NAME(c); \
			d = __mete_box_##NAME(d); \
			x = 0 * (a * c + b * d); \
			y = 0 * (b * c - a * d); \
		} \
	} \
	out[0] = x; \
	out[1] = y; \
}

__METE_COMPLEX(float, float, 2, 1, 7, 255, 127, 0, __builtin_copysignf)
__METE_COMPLEX(double, double, 4, 3, 4, 2047, 1023, 0, __builtin_copysign)
#if __LDBL_MANT_DIG__ == 64
__METE_COMPLEX(long double, long_double, 8, 4, 0, 32767, 16383, 1, __builtin_copysignl)
#elif __LDBL_MANT_DIG__ == 113
__METE_COMPLEX(long double, long_double, 8, 7, 0, 32767, 16383, 0, __builtin_copysignl)
#else
__METE_COMPLEX(long double, long_double, 4, 3, 4, 2047, 1023, 0, __builtin_copysignl)
#endif
