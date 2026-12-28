/* lib/sys/windows/c/math.c -- the functions of <math.h> and <fenv.h> that
 * ucrtbase.dll does not have.
 *
 * Mostly those of `long double`: Microsoft's is a `double`, C here has
 * x87's 80 bits (as MinGW's). What rounds, takes apart or compares a
 * number is right to the last of them; `sinl` and its kin go through
 * `double`, so their results have its 53 bits, not 64. (<math.h> asks for
 * no more: 5.2.4.2.2p6 leaves the accuracy to the implementation.)
 *
 * No header is read, as in stdio.c.
 */

typedef long double ld;

/* An 80-bit number's parts. */
union parts {
	ld x;
	struct {
		unsigned long long mantissa;
		unsigned short exponent; /* with the sign, its highest bit */
	} p;
};

#define BIAS 16383
#define INF __builtin_inf()

/* --- Through `double` ---------------------------------------------------- */

#define ONE(NAME) \
	extern double NAME(double); \
	ld NAME##l(ld x) { return NAME((double)x); }
#define TWO(NAME) \
	extern double NAME(double, double); \
	ld NAME##l(ld x, ld y) { return NAME((double)x, (double)y); }

ONE(acos) ONE(asin) ONE(atan) ONE(cos) ONE(sin) ONE(tan)
ONE(acosh) ONE(asinh) ONE(atanh) ONE(cosh) ONE(sinh) ONE(tanh)
ONE(exp) ONE(exp2) ONE(expm1) ONE(log) ONE(log10) ONE(log1p) ONE(log2)
ONE(cbrt) ONE(erf) ONE(erfc) ONE(lgamma) ONE(tgamma)
TWO(atan2) TWO(hypot) TWO(pow)

/* --- Exact --------------------------------------------------------------- */

static int exponent_of(ld x) {
	union parts u = {x};
	return u.p.exponent & 0x7FFF;
}

/* Infinite or not a number. */
static int is_special(ld x) {
	return exponent_of(x) == 0x7FFF;
}

ld fabsl(ld x) {
	union parts u = {x};
	u.p.exponent &= 0x7FFF;
	return u.x;
}

ld copysignl(ld x, ld y) {
	union parts u = {x}, v = {y};
	u.p.exponent = (u.p.exponent & 0x7FFF) | (v.p.exponent & 0x8000);
	return u.x;
}

/* Toward zero: the mantissa's bits below 1 are cleared. */
ld truncl(ld x) {
	union parts u = {x};
	int whole = exponent_of(x) - BIAS;
	if (whole < 0) return copysignl(0.0L, x);
	if (whole >= 63) return x;
	u.p.mantissa &= ~0ULL << (63 - whole);
	return u.x;
}

ld floorl(ld x) {
	ld t = truncl(x);
	return t > x ? t - 1.0L : t;
}

ld ceill(ld x) {
	ld t = truncl(x);
	return t < x ? copysignl(t + 1.0L, x) : t;
}

/* Halves away from zero. */
ld roundl(ld x) {
	ld t = truncl(x);
	if (fabsl(x - t) >= 0.5L) t += copysignl(1.0L, x);
	return copysignl(t, x);
}

/* By the rounding direction: past 2^63 no bit is below 1, and the addition
 * rounds. */
ld rintl(ld x) {
	const ld big = 0x1p63L;
	if (fabsl(x) >= big || is_special(x)) return x;
	volatile ld sum = x < 0 ? x - big : x + big;
	return copysignl(x < 0 ? sum + big : sum - big, x);
}

ld nearbyintl(ld x) { return rintl(x); }

long lrintl(ld x) { return (long)rintl(x); }
long long llrintl(ld x) { return (long long)rintl(x); }
long lroundl(ld x) { return (long)roundl(x); }
long long llroundl(ld x) { return (long long)roundl(x); }

/* x * 2^n, in steps no one of which leaves the range too early. */
ld scalbnl(ld x, int n) {
	while (n > 16000) {
		x *= 0x1p16000L;
		n -= 16000;
		if (is_special(x)) return x;
	}
	while (n < -16000) {
		x *= 0x1p-16000L;
		n += 16000;
		if (x == 0) return x;
	}
	union parts two = {1.0L};
	two.p.exponent = (unsigned short)(BIAS + n);
	return x * two.x;
}

ld ldexpl(ld x, int n) { return scalbnl(x, n); }

ld scalblnl(ld x, long n) {
	return scalbnl(x, n);
}

/* x = the result (0.5 to 1) * 2^*e. */
ld frexpl(ld x, int *e) {
	union parts u = {x};
	*e = 0;
	if (x == 0 || is_special(x)) return x;
	if (exponent_of(x) == 0) {
		u.x *= 0x1p64L;
		*e = -64;
	}
	*e += (u.p.exponent & 0x7FFF) - (BIAS - 1);
	u.p.exponent = (u.p.exponent & 0x8000) | (BIAS - 1);
	return u.x;
}

ld modfl(ld x, ld *whole) {
	*whole = truncl(x);
	return copysignl(is_special(x) && x == x ? 0.0L : x - *whole, x);
}

int ilogbl(ld x) {
	int e;
	if (x == 0) return (int)0x80000000;
	if (is_special(x)) return x == x ? 0x7FFFFFFF : (int)0x80000000;
	frexpl(x, &e);
	return e - 1;
}

ld logbl(ld x) {
	if (x == 0) return -INF;
	return is_special(x) ? x * x : (ld)ilogbl(x);
}

/* The remainder of the division: long division in twos, exact. */
static ld divide(ld x, ld y, unsigned *quotient) {
	int ex, ey;
	ld a, b;
	*quotient = 0;
	if (x != x || y != y || y == 0 || is_special(x)) return (x * y) / (x * y);
	if (is_special(y) || fabsl(x) < fabsl(y)) return x;
	a = frexpl(fabsl(x), &ex);
	b = frexpl(fabsl(y), &ey);
	for (int k = ex - ey; k >= 0; k--) {
		*quotient <<= 1;
		if (a >= b) {
			a -= b;
			*quotient |= 1;
		}
		if (k > 0) a *= 2;
	}
	return copysignl(scalbnl(a, ey), x);
}

ld fmodl(ld x, ld y) {
	unsigned q;
	return divide(x, y, &q);
}

/* The quotient rounded to the nearest, halves to even. */
ld remquol(ld x, ld y, int *quotient) {
	unsigned q;
	ld r = divide(x, y, &q);
	*quotient = 0;
	if (r != r || is_special(y)) return r;
	ld size = fabsl(r), by = fabsl(y);
	/* `size > by / 2`, with nothing lost below. */
	if (size > by - size || (size == by - size && (q & 1))) {
		r = copysignl(by - size, -r);
		q++;
	}
	int low = q & 0x7FFFFFFF;
	*quotient = (x < 0) != (y < 0) ? -low : low;
	return r == 0 ? copysignl(0.0L, x) : r;
}

ld remainderl(ld x, ld y) {
	int q;
	return remquol(x, y, &q);
}

ld fmaxl(ld x, ld y) { return x != x ? y : y != y ? x : x > y ? x : y; }
ld fminl(ld x, ld y) { return x != x ? y : y != y ? x : x < y ? x : y; }
ld fdiml(ld x, ld y) { return x != x || y != y ? x + y : x > y ? x - y : 0.0L; }

/* The product in two parts, then the sum: one rounding but where the sum
 * of the parts has more bits than both. */
ld fmal(ld x, ld y, ld z) {
	if (is_special(x) || is_special(y) || is_special(z) || x == 0 || y == 0) return x * y + z;
	const ld split = 0x1p32L + 1;
	ld p = x * y;
	if (is_special(p)) return p + z;
	ld a = x * split, b = y * split;
	ld x1 = a - (a - x), y1 = b - (b - y);
	ld x2 = x - x1, y2 = y - y1;
	ld low = ((x1 * y1 - p) + x1 * y2 + x2 * y1) + x2 * y2;
	ld s = p + z, t = s - p;
	ld rest = (p - (s - t)) + (z - t);
	return s + (rest + low);
}

/* The next number after x toward y. */
ld nextafterl(ld x, ld y) {
	union parts u = {x};
	if (x != x || y != y) return x + y;
	if (x == y) return y;
	if (x == 0) {
		u.p.mantissa = 1;
		u.p.exponent = y < 0 ? 0x8000 : 0;
		return u.x;
	}
	if ((x < y) == (x > 0)) {
		/* Away from zero: past the mantissa's end the next power of two. */
		if (++u.p.mantissa == 0) {
			u.p.mantissa = 1ULL << 63;
			u.p.exponent++;
		} else if (u.p.mantissa == 1ULL << 63 && (u.p.exponent & 0x7FFF) == 0) {
			u.p.exponent++;
		}
	} else {
		if (u.p.mantissa == 1ULL << 63 && (u.p.exponent & 0x7FFF) != 0) {
			u.p.exponent--;
			u.p.mantissa = (u.p.exponent & 0x7FFF) == 0 ? ~0ULL >> 1 : ~0ULL;
		} else {
			u.p.mantissa--;
		}
	}
	return u.x;
}

ld nexttowardl(ld x, ld y) { return nextafterl(x, y); }

extern double nextafter(double, double);
extern float nextafterf(float, float);

double nexttoward(double x, ld y) {
	return x != x || y != y ? (double)(x + y) : x == y ? (double)y : nextafter(x, x < y ? INF : -INF);
}

float nexttowardf(float x, ld y) {
	return x != x || y != y ? (float)(x + y) : x == y ? (float)y : nextafterf(x, x < y ? INF : -INF);
}

/* x87's own instruction: right to the last bit. */
ld sqrtl(ld x) {
	ld r;
	__asm__("fldt %1\n\tfsqrt\n\tfstpt %0" : "=m"(r) : "m"(x));
	return r;
}

ld nanl(const char *tag) {
	(void)tag;
	return __builtin_nan("");
}

/* --- Classes ------------------------------------------------------------- */

/* The values of MinGW's <math.h>. */
#define FP_NAN 0x0100
#define FP_NORMAL 0x0400
#define FP_ZERO 0x4000

#define CLASS(NAME, T, SMALLEST) \
	int NAME(T x) { \
		if (x != x) return FP_NAN; \
		if (x == 0) return FP_ZERO; \
		if (x - x != 0) return FP_NAN | FP_NORMAL; \
		return (x < 0 ? -x : x) < SMALLEST ? FP_NORMAL | FP_ZERO : FP_NORMAL; \
	}

CLASS(__fpclassify, double, 0x1p-1022)
CLASS(__fpclassifyf, float, 0x1p-126f)
CLASS(__fpclassifyl, ld, 0x1p-16382L)

int __isnan(double x) { return x != x; }
int __isnanf(float x) { return x != x; }
int __isnanl(ld x) { return x != x; }

int __signbit(double x) { return *(long long *)&x < 0; }
int __signbitf(float x) { return *(int *)&x < 0; }
int __signbitl(ld x) {
	union parts u = {x};
	return u.p.exponent >> 15;
}

/* --- What Microsoft's <math.h> has inline, and older names --------------- */

extern double _hypot(double, double), _copysign(double, double), _chgsign(double);
extern double frexp(double, int *), ldexp(double, int), sin(double), cos(double);
extern double _j0(double), _j1(double), _jn(int, double), _y0(double), _y1(double), _yn(int, double);
extern float sinf(float), cosf(float);
extern int _finite(double), _fpclass(double);
extern void _fpreset(void);

float fabsf(float x) {
	unsigned bits = *(unsigned *)&x & 0x7FFFFFFF;
	return *(float *)&bits;
}

float frexpf(float x, int *e) { return (float)frexp(x, e); }
float ldexpf(float x, int e) { return (float)ldexp(x, e); }
float hypotf(float x, float y) { return (float)_hypot(x, y); }
double j0(double x) { return _j0(x); }
double j1(double x) { return _j1(x); }
double jn(int n, double x) { return _jn(n, x); }
double y0(double x) { return _y0(x); }
double y1(double x) { return _y1(x); }
double yn(int n, double x) { return _yn(n, x); }
double chgsign(double x) { return _chgsign(x); }
int finite(double x) { return _finite(x); }
int fpclass(double x) { return _fpclass(x); }
void fpreset(void) { _fpreset(); }

void sincos(double x, double *s, double *c) {
	*s = sin(x);
	*c = cos(x);
}

void sincosf(float x, float *s, float *c) {
	*s = sinf(x);
	*c = cosf(x);
}

void sincosl(ld x, ld *s, ld *c) {
	*s = sinl(x);
	*c = cosl(x);
}

/* --- <fenv.h> ------------------------------------------------------------ */

/* `fenv_t` of MinGW's header: what `fnstenv` stores, then the vector
 * unit's word. Both units are kept in step: `double` is the vector
 * unit's, `long double` the x87's. */
typedef struct {
	unsigned short control, unused0, status, unused1, tags, unused2;
	unsigned int ip;
	unsigned short ip_selector, opcode;
	unsigned int data;
	unsigned short data_selector, unused3;
	unsigned int mxcsr;
} fenv_t;

#define ALL 0x3F
#define ROUNDING 0x0C00

static unsigned get_mxcsr(void) {
	unsigned v;
	__asm__ __volatile__("stmxcsr %0" : "=m"(v));
	return v;
}

static void set_mxcsr(unsigned v) {
	__asm__ __volatile__("ldmxcsr %0" : : "m"(v));
}

static void get_x87(fenv_t *e) {
	/* `fnstenv` masks every exception, so the state is put back. */
	__asm__ __volatile__("fnstenv %0\n\tfldenv %0" : "+m"(*e));
}

static void set_x87(const fenv_t *e) {
	fenv_t copy = *e;
	__asm__ __volatile__("fldenv %0" : : "m"(copy));
}

int fegetenv(fenv_t *e) {
	get_x87(e);
	e->mxcsr = get_mxcsr();
	return 0;
}

/* 0 and the header's -1, -2 are the state a program starts with (-2 with
 * 53 bits of mantissa). */
int fesetenv(const fenv_t *e) {
	long long which = (long long)e;
	if (which == 0 || which == -1 || which == -2) {
		fenv_t start;
		get_x87(&start);
		start.control = which == -2 ? 0x027F : 0x037F;
		start.status &= ~0xFF;
		set_x87(&start);
		set_mxcsr(0x1F80);
		return 0;
	}
	set_x87(e);
	set_mxcsr(e->mxcsr);
	return 0;
}

int feclearexcept(int which) {
	fenv_t e;
	get_x87(&e);
	/* The summary bits (7, 15) go with the last flag. */
	e.status &= ~(which & ALL);
	if ((e.status & ALL) == 0) e.status &= ~0x8080;
	set_x87(&e);
	set_mxcsr(get_mxcsr() & ~(which & ALL));
	return 0;
}

int fetestexcept(int which) {
	fenv_t e;
	get_x87(&e);
	return (e.status | get_mxcsr()) & which & ALL;
}

int fegetexceptflag(unsigned short *flags, int which) {
	*flags = (unsigned short)fetestexcept(which);
	return 0;
}

int fesetexceptflag(const unsigned short *flags, int which) {
	feclearexcept(which);
	set_mxcsr(get_mxcsr() | (*flags & which & ALL));
	return 0;
}

/* The flags are set; no handler is called (every exception is masked
 * unless a program unmasks it by instructions of its own). */
int feraiseexcept(int which) {
	set_mxcsr(get_mxcsr() | (which & ALL));
	return 0;
}

int feholdexcept(fenv_t *e) {
	fegetenv(e);
	feclearexcept(ALL);
	set_mxcsr(get_mxcsr() | (ALL << 7));
	return 0;
}

int feupdateenv(const fenv_t *e) {
	int raised = fetestexcept(ALL);
	fesetenv(e);
	return feraiseexcept(raised);
}

int fegetround(void) {
	fenv_t e;
	get_x87(&e);
	return e.control & ROUNDING;
}

int fesetround(int direction) {
	fenv_t e;
	if (direction & ~ROUNDING) return -1;
	get_x87(&e);
	e.control = (unsigned short)((e.control & ~ROUNDING) | direction);
	set_x87(&e);
	set_mxcsr((get_mxcsr() & ~(ROUNDING << 3)) | (direction << 3));
	return 0;
}

/* --- <complex.h> ---------------------------------------------------------- */

/* The DLL has those of `double` and `float`; the simplest are here too:
 * they are shorter than the call. */
#define PARTS(T, C, S) \
	T creal##S(_Complex T z) { return __real__ z; } \
	T cimag##S(_Complex T z) { return __imag__ z; } \
	_Complex T conj##S(_Complex T z) { return ~z; } \
	T cabs##S(_Complex T z) { return (T)C##_abs(__real__ z, __imag__ z); } \
	T carg##S(_Complex T z) { return (T)C##_arg(__imag__ z, __real__ z); }

#define double_abs hypot
#define double_arg atan2
#define long_abs hypotl
#define long_arg atan2l
PARTS(float, double, f)
PARTS(double, double, )
PARTS(long double, long, l)

/* The root with a real part not below 0, the sign of its imaginary part
 * `z`'s (C99 G.6.4.2; Wine has no `csqrt`). Halves are taken so that
 * nothing is subtracted from its like. */
extern double sqrt(double);
_Complex double csqrt(_Complex double z) {
	double a = __real__ z, b = __imag__ z, scale = 1;
	if (a == 0 && b == 0) return __builtin_complex(0.0, b);
	if (__builtin_isinf(b)) return __builtin_complex(INF, b);
	if (__builtin_isnan(a)) return __builtin_complex(a, a);
	if (__builtin_isinf(a)) {
		double other = __builtin_isnan(b) ? b : __builtin_copysign(0.0, b);
		return a > 0 ? __builtin_complex(a, other)
		             : __builtin_complex(__builtin_fabs(other), __builtin_copysign(INF, b));
	}
	if (__builtin_fabs(a) > 0x1p1021 || __builtin_fabs(b) > 0x1p1021) {
		a *= 0.25, b *= 0.25, scale = 2;
	}
	double half = sqrt((__builtin_fabs(a) + hypot(a, b)) * 0.5);
	if (a >= 0) return __builtin_complex(half * scale, b / (2 * half) * scale);
	return __builtin_complex(__builtin_fabs(b) / (2 * half) * scale, __builtin_copysign(half, b) * scale);
}
_Complex float csqrtf(_Complex float z) { return (_Complex float)csqrt((_Complex double)z); }

/* Through `double`, as `sinl` is. */
#define COMPLEX(NAME) \
	extern _Complex double NAME(_Complex double); \
	_Complex long double NAME##l(_Complex long double z) { return NAME((_Complex double)z); }
COMPLEX(cacos) COMPLEX(casin) COMPLEX(catan) COMPLEX(ccos) COMPLEX(csin) COMPLEX(ctan)
COMPLEX(cacosh) COMPLEX(casinh) COMPLEX(catanh) COMPLEX(ccosh) COMPLEX(csinh) COMPLEX(ctanh)
COMPLEX(cexp) COMPLEX(clog) COMPLEX(clog10) COMPLEX(csqrt) COMPLEX(cproj)
extern _Complex double cpow(_Complex double, _Complex double);
_Complex long double cpowl(_Complex long double x, _Complex long double y) {
	return cpow((_Complex double)x, (_Complex double)y);
}

/* --- What the compiler calls ---------------------------------------------- */

/* An 80-bit number as a 16-bit one, rounded once: first to a `double` whose
 * last bit remembers what was cut (round to odd), then to 16 bits. */
_Float16 __truncxfhf2(ld x) {
	union { double d; unsigned long long bits; } u = {(double)x};
	if (x == x && (ld)u.d != x) {
		if (fabsl(u.d) > fabsl(x)) u.bits--;
		u.bits |= 1;
	}
	return (_Float16)u.d;
}
