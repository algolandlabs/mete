/* lib/sys/windows/c/stdio.c -- the functions of <stdio.h> and <wchar.h>
 * that ucrtbase.dll does not have by their names.
 *
 * The DLL has one function for each kind of target (`__stdio_common_v*`):
 * Microsoft's headers and MinGW's static library make `printf` and its kin
 * of them. Nothing of either is linked into a Mete program, so they are
 * here, in C, since Mete has no variadic functions of its own.
 *
 * `long double` is the reason for more than a call: C here has x87's 80
 * bits (as MinGW's), the DLL takes a `double` for `%Lf`. An argument past
 * `...` is a slot of 8 bytes on Win64, whatever its type; one of 16 bytes
 * is the address of a copy. So the slots are copied, and those of `%Lf`
 * get the number as a `double`.
 *
 * No header is read: these are definitions of what headers only declare,
 * some of them `inline` there.
 */

typedef unsigned long long size_t;
typedef unsigned short wchar_t;
typedef __builtin_va_list va_list;
typedef struct _iobuf FILE;
typedef unsigned long long u64;

#define va_start __builtin_va_start
#define va_end __builtin_va_end
#define NULL ((void *)0)

/* What the DLL is asked for (Microsoft's corecrt_stdio_config.h). */
#define ENDS_WITH_ZERO 1ULL /* `_vsnprintf`: -1 when it does not fit */
#define SNPRINTF 2ULL       /* C99's: the length it would have had */
#define WIDE_AS_BEFORE 4ULL /* `%s` in a wide format is a wide string */
#define EVEN_TIES 32ULL     /* `%.1f` of 2.25 is 2.2, as C's rounding mode says,
                             * not 2.3 as before Windows 10 2004 */
#define SCAN_WIDE 2ULL

extern FILE *__acrt_iob_func(unsigned index);
extern int __stdio_common_vfprintf(u64, FILE *, const char *, void *, va_list);
extern int __stdio_common_vsprintf(u64, char *, size_t, const char *, void *, va_list);
extern int __stdio_common_vfscanf(u64, FILE *, const char *, void *, va_list);
extern int __stdio_common_vsscanf(u64, const char *, size_t, const char *, void *, va_list);
extern int __stdio_common_vfwprintf(u64, FILE *, const wchar_t *, void *, va_list);
extern int __stdio_common_vswprintf(u64, wchar_t *, size_t, const wchar_t *, void *, va_list);
extern int __stdio_common_vfwscanf(u64, FILE *, const wchar_t *, void *, va_list);
extern int __stdio_common_vswscanf(u64, const wchar_t *, size_t, const wchar_t *, void *, va_list);
extern void *malloc(size_t);
extern void free(void *);

#define stdin (__acrt_iob_func(0))
#define stdout (__acrt_iob_func(1))

/* The next unit of a format, of bytes or of 16 bits. */
static unsigned unit(const void *format, int wide, size_t i) {
	return wide ? ((const wchar_t *)format)[i] : ((const unsigned char *)format)[i];
}

/* One conversion of a format. */
struct conversion {
	int stars;    /* arguments its width and precision take (printf) */
	int skipped;  /* `*` right after `%` (scanf): nothing is stored */
	int long_;    /* `L` before a floating conversion */
	unsigned kind; /* its letter, 0 at the end of the format */
};

/* Reads the conversion after the `%` before `i`; the place after it. */
static size_t conversion(const void *format, int wide, int scan, size_t i, struct conversion *c) {
	unsigned u;
	c->stars = c->skipped = c->long_ = 0;
	for (;; i++) {
		u = unit(format, wide, i);
		if (u == '*') {
			if (scan) c->skipped = 1;
			else c->stars++;
			continue;
		}
		if (u == 'L') {
			c->long_ = 1;
			continue;
		}
		/* Microsoft's `I64`, `I32` and `I`. */
		if (u == '-' || u == '+' || u == ' ' || u == '#' || u == '.' || u == '\'' || (u >= '0' && u <= '9')
			|| u == 'h' || u == 'l' || u == 'j' || u == 'z' || u == 't' || u == 'w' || u == 'I')
			continue;
		break;
	}
	c->kind = u;
	if (u == 0) return i;
	i++;
	if (scan && u == '[') {
		/* The set's first `]` is one of it. */
		if (unit(format, wide, i) == '^') i++;
		if (unit(format, wide, i) == ']') i++;
		while (unit(format, wide, i) != 0 && unit(format, wide, i) != ']') i++;
		if (unit(format, wide, i) != 0) i++;
	}
	if (c->long_) {
		unsigned low = u | 0x20;
		c->long_ = low == 'f' || low == 'e' || low == 'g' || low == 'a';
	}
	return i;
}

/* How many arguments `format` takes; 0 when none is a `long double`. */
static size_t slots_to_change(const void *format, int wide, int scan) {
	size_t n = 0, i = 0;
	int found = 0;
	while (unit(format, wide, i) != 0) {
		struct conversion c;
		if (unit(format, wide, i++) != '%') continue;
		i = conversion(format, wide, scan, i, &c);
		if (c.kind == 0) break;
		if (c.kind == '%') continue;
		n += c.stars + !c.skipped;
		found |= c.long_ && !c.skipped;
	}
	return found ? n : 0;
}

/* The slots of `from` with each `long double` of `format` as a `double`. */
static void as_doubles(const void *format, int wide, const u64 *from, u64 *to) {
	size_t i = 0;
	while (unit(format, wide, i) != 0) {
		struct conversion c;
		if (unit(format, wide, i++) != '%') continue;
		i = conversion(format, wide, 0, i, &c);
		if (c.kind == 0) break;
		if (c.kind == '%') continue;
		while (c.stars-- > 0) *to++ = *from++;
		if (c.long_) *(double *)to = (double)**(const long double *const *)from;
		else *to = *from;
		to++;
		from++;
	}
}

/* `CALL` with `args`, whose `long double`s are `double`s. */
#define PRINT(FORMAT, WIDE, CALL) \
	size_t n = slots_to_change(FORMAT, WIDE, 0); \
	if (n != 0) { \
		u64 *slots = __builtin_alloca(n * 8); \
		as_doubles(FORMAT, WIDE, (const u64 *)args, slots); \
		args = (va_list)slots; \
	} \
	return CALL;

static int print_file(FILE *f, const char *format, va_list args) {
	PRINT(format, 0, __stdio_common_vfprintf(EVEN_TIES, f, format, NULL, args))
}

static int print_text(u64 how, char *to, size_t n_to, const char *format, va_list args) {
	PRINT(format, 0, __stdio_common_vsprintf(EVEN_TIES | how, to, n_to, format, NULL, args))
}

static int print_wide_file(FILE *f, const wchar_t *format, va_list args) {
	PRINT(format, 1, __stdio_common_vfwprintf(EVEN_TIES | WIDE_AS_BEFORE, f, format, NULL, args))
}

static int print_wide(u64 how, wchar_t *to, size_t n_to, const wchar_t *format, va_list args) {
	PRINT(format, 1, __stdio_common_vswprintf(EVEN_TIES | WIDE_AS_BEFORE | how, to, n_to, format, NULL, args))
}

/* Reading: the DLL stores a `double` where the program has a `long
 * double`, so it is given places of ours, and what it stored is copied. */

/* The slots of `from`, each `long double *` a place of `numbers`. */
static void as_places(const void *format, int wide, const u64 *from, u64 *to, double *numbers) {
	size_t i = 0;
	while (unit(format, wide, i) != 0) {
		struct conversion c;
		if (unit(format, wide, i++) != '%') continue;
		i = conversion(format, wide, 1, i, &c);
		if (c.kind == 0) break;
		if (c.kind == '%' || c.skipped) continue;
		*to++ = c.long_ ? (u64)numbers++ : *from;
		from++;
	}
}

/* The first `stored` conversions stored something: their numbers copied. */
static void copy_back(const void *format, int wide, const u64 *to, const double *numbers, int stored) {
	size_t i = 0;
	while (unit(format, wide, i) != 0) {
		struct conversion c;
		if (unit(format, wide, i++) != '%') continue;
		i = conversion(format, wide, 1, i, &c);
		if (c.kind == 0) break;
		if (c.kind == '%' || c.skipped) continue;
		/* `%n` stores and is not counted. */
		if (c.kind != 'n' && stored-- <= 0) break;
		if (c.long_) **(long double *const *)to = *numbers++;
		to++;
	}
}

#define SCAN(FORMAT, WIDE, CALL) \
	size_t n = slots_to_change(FORMAT, WIDE, 1); \
	if (n == 0) return CALL; \
	u64 *slots = __builtin_alloca(n * 8); \
	double *numbers = __builtin_alloca(n * 8); \
	const u64 *given = (const u64 *)args; \
	as_places(FORMAT, WIDE, given, slots, numbers); \
	args = (va_list)slots; \
	int stored = CALL; \
	copy_back(FORMAT, WIDE, given, numbers, stored); \
	return stored;

static int scan_file(FILE *f, const char *format, va_list args) {
	SCAN(format, 0, __stdio_common_vfscanf(0, f, format, NULL, args))
}

static int scan_text(const char *from, const char *format, va_list args) {
	SCAN(format, 0, __stdio_common_vsscanf(0, from, (size_t)-1, format, NULL, args))
}

static int scan_wide_file(FILE *f, const wchar_t *format, va_list args) {
	SCAN(format, 1, __stdio_common_vfwscanf(SCAN_WIDE, f, format, NULL, args))
}

static int scan_wide(const wchar_t *from, const wchar_t *format, va_list args) {
	SCAN(format, 1, __stdio_common_vswscanf(SCAN_WIDE, from, (size_t)-1, format, NULL, args))
}

/* The result of `CALL` with the arguments after `LAST`. */
#define REST(LAST, CALL) \
	va_list args; \
	va_start(args, LAST); \
	int result = CALL; \
	va_end(args); \
	return result;

/* The names, each family once for C's names, for `__mingw_*` (a program
 * that defines __USE_MINGW_ANSI_STDIO) and for `__ms_*`. */
#define BYTES(P) \
	int P##vfprintf(FILE *f, const char *format, va_list args) { return print_file(f, format, args); } \
	int P##vprintf(const char *format, va_list args) { return print_file(stdout, format, args); } \
	int P##fprintf(FILE *f, const char *format, ...) { REST(format, print_file(f, format, args)) } \
	int P##printf(const char *format, ...) { REST(format, print_file(stdout, format, args)) } \
	int P##vsprintf(char *to, const char *format, va_list args) { return print_text(SNPRINTF, to, (size_t)-1, format, args); } \
	int P##sprintf(char *to, const char *format, ...) { REST(format, print_text(SNPRINTF, to, (size_t)-1, format, args)) } \
	int P##vsnprintf(char *to, size_t n, const char *format, va_list args) { return print_text(SNPRINTF, to, n, format, args); } \
	int P##snprintf(char *to, size_t n, const char *format, ...) { REST(format, print_text(SNPRINTF, to, n, format, args)) } \
	int P##vfscanf(FILE *f, const char *format, va_list args) { return scan_file(f, format, args); } \
	int P##vscanf(const char *format, va_list args) { return scan_file(stdin, format, args); } \
	int P##vsscanf(const char *from, const char *format, va_list args) { return scan_text(from, format, args); } \
	int P##fscanf(FILE *f, const char *format, ...) { REST(format, scan_file(f, format, args)) } \
	int P##scanf(const char *format, ...) { REST(format, scan_file(stdin, format, args)) } \
	int P##sscanf(const char *from, const char *format, ...) { REST(format, scan_text(from, format, args)) }

BYTES()
BYTES(__mingw_)
BYTES(__ms_)

/* C99's `vswprintf` gives a negative number when it does not fit;
 * `_vsnwprintf` stores what fits, and -1. */
#define WIDE(P) \
	int P##vfwprintf(FILE *f, const wchar_t *format, va_list args) { return print_wide_file(f, format, args); } \
	int P##vwprintf(const wchar_t *format, va_list args) { return print_wide_file(stdout, format, args); } \
	int P##fwprintf(FILE *f, const wchar_t *format, ...) { REST(format, print_wide_file(f, format, args)) } \
	int P##wprintf(const wchar_t *format, ...) { REST(format, print_wide_file(stdout, format, args)) } \
	int P##vswprintf(wchar_t *to, size_t n, const wchar_t *format, va_list args) { return print_wide(0, to, n, format, args); } \
	int P##swprintf(wchar_t *to, size_t n, const wchar_t *format, ...) { REST(format, print_wide(0, to, n, format, args)) } \
	int P##vsnwprintf(wchar_t *to, size_t n, const wchar_t *format, va_list args) { return print_wide(SNPRINTF, to, n, format, args); } \
	int P##snwprintf(wchar_t *to, size_t n, const wchar_t *format, ...) { REST(format, print_wide(SNPRINTF, to, n, format, args)) } \
	int P##vfwscanf(FILE *f, const wchar_t *format, va_list args) { return scan_wide_file(f, format, args); } \
	int P##vwscanf(const wchar_t *format, va_list args) { return scan_wide_file(stdin, format, args); } \
	int P##vswscanf(const wchar_t *from, const wchar_t *format, va_list args) { return scan_wide(from, format, args); } \
	int P##fwscanf(FILE *f, const wchar_t *format, ...) { REST(format, scan_wide_file(f, format, args)) } \
	int P##wscanf(const wchar_t *format, ...) { REST(format, scan_wide_file(stdin, format, args)) } \
	int P##swscanf(const wchar_t *from, const wchar_t *format, ...) { REST(format, scan_wide(from, format, args)) }

WIDE()
WIDE(__mingw_)
WIDE(__ms_)

/* Microsoft's own: no zero at the end when it just fits, -1 when it does
 * not. */
int _vsnprintf(char *to, size_t n, const char *format, va_list args) {
	return print_text(ENDS_WITH_ZERO, to, n, format, args);
}

int _snprintf(char *to, size_t n, const char *format, ...) {
	REST(format, print_text(ENDS_WITH_ZERO, to, n, format, args))
}

int _vscprintf(const char *format, va_list args) {
	return print_text(SNPRINTF, NULL, 0, format, args);
}

int _scprintf(const char *format, ...) {
	REST(format, print_text(SNPRINTF, NULL, 0, format, args))
}

int _vsnwprintf(wchar_t *to, size_t n, const wchar_t *format, va_list args) {
	return print_wide(ENDS_WITH_ZERO, to, n, format, args);
}

int _snwprintf(wchar_t *to, size_t n, const wchar_t *format, ...) {
	REST(format, print_wide(ENDS_WITH_ZERO, to, n, format, args))
}

int _vscwprintf(const wchar_t *format, va_list args) {
	return print_wide(SNPRINTF, NULL, 0, format, args);
}

int _scwprintf(const wchar_t *format, ...) {
	REST(format, print_wide(SNPRINTF, NULL, 0, format, args))
}

/* GNU's: the text in memory of its own. */
int vasprintf(char **to, const char *format, va_list args) {
	int n = _vscprintf(format, args);
	*to = NULL;
	if (n < 0) return -1;
	char *text = malloc((size_t)n + 1);
	if (text == NULL) return -1;
	if (vsnprintf(text, (size_t)n + 1, format, args) < 0) {
		free(text);
		return -1;
	}
	*to = text;
	return n;
}

int asprintf(char **to, const char *format, ...) {
	REST(format, vasprintf(to, format, args))
}

int __mingw_vasprintf(char **to, const char *format, va_list args) {
	return vasprintf(to, format, args);
}

int __mingw_asprintf(char **to, const char *format, ...) {
	REST(format, vasprintf(to, format, args))
}
