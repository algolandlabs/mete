/* lib/sys/windows/c/posix.c -- the rest of what C programs call and
 * ucrtbase.dll does not have by its name: the end of the
 * process, `setjmp`, C's time functions, the names of POSIX MinGW gives
 * (`strdup`, `open`, `opendir`, `gettimeofday`), `getopt`.
 *
 * A name here gives a program nothing when it does not call it: the
 * linker leaves out what is not reached.
 *
 * No header is read, as in stdio.c.
 */

typedef unsigned long long size_t;
typedef long long intptr_t;
typedef unsigned short wchar_t;
typedef long long i64;
typedef struct _iobuf FILE;
typedef void (*fn)(void);

#define NULL ((void *)0)

extern int *_errno(void);
#define errno (*_errno())
#define ENOENT 2
#define ENOMEM 12
#define EINVAL 22
#define ERANGE 34

extern void *malloc(size_t);
extern void *memcpy(void *, const void *, size_t);
extern void free(void *);
extern size_t strlen(const char *);
extern int strcmp(const char *, const char *);
extern int strncmp(const char *, const char *, size_t);
extern FILE *__acrt_iob_func(unsigned);
extern int fputs(const char *, FILE *);
extern int fputc(int, FILE *);

/* --- The start of the process -------------------------------------------- */

/* A program with C starts here (`link_windows_program`): the functions C
 * marks `constructor` run, by their priorities, then the runtime's own
 * start. Those marked `destructor` run at the end, the last first, after
 * all the program itself puts there with `atexit`. The linker gathers both
 * lists between these names (of this compiler). */
extern fn __xc_a[], __xc_z[], __xt_a[], __xt_z[];
extern void mainCRTStartup(void);
extern int _crt_atexit(fn);

static void destructors(void) {
	for (fn *f = __xt_z; f != __xt_a;) (*--f)();
}

void mete_start_with_c(void) {
	/* As the runtime does for its threads (fpu_windows_x86_64.mete). */
	__asm__ volatile("fninit");
	if (__xt_a != __xt_z) _crt_atexit(destructors);
	for (fn *f = __xc_a; f != __xc_z; f++) (*f)();
	mainCRTStartup();
}

/* --- The end of the process ---------------------------------------------- */

extern int _crt_at_quick_exit(fn);
extern int raise(int);
extern void _exit(int);

int atexit(fn f) { return _crt_atexit(f); }
int at_quick_exit(fn f) { return _crt_at_quick_exit(f); }
fn _onexit(fn f) { return _crt_atexit(f) == 0 ? f : NULL; }
fn onexit(fn f) { return _onexit(f); }

/* `SIGABRT` to the program's handler, then exit code 3. The DLL's own
 * reports the end as a crash of the program's (a "fast fail"), with a
 * window on some systems. */
void abort(void) {
	raise(22);
	_exit(3);
	__builtin_unreachable();
}

/* --- setjmp.h ------------------------------------------------------------ */

/* The DLL's `longjmp` unwinds the frames between by Windows' tables when
 * the second argument says which frame called; there are none for Mete's
 * code and C's. With 0 it only gives the registers back. */
__attribute__((naked)) int __intrinsic_setjmpex(void *buf, void *frame) {
	__asm__("xorl %edx, %edx\n\tjmp __intrinsic_setjmp");
}

__attribute__((naked)) int _setjmpex(void *buf, void *frame) {
	__asm__("xorl %edx, %edx\n\tjmp __intrinsic_setjmp");
}

__attribute__((naked)) int _setjmp(void *buf, void *frame) {
	__asm__("xorl %edx, %edx\n\tjmp __intrinsic_setjmp");
}

/* --- time.h -------------------------------------------------------------- */

/* `time_t` has 64 bits: the DLL's names say so, C's do not. */
struct tm;
extern i64 _time64(i64 *), _mktime64(struct tm *), _mkgmtime64(struct tm *);
extern struct tm *_gmtime64(const i64 *), *_localtime64(const i64 *);
extern char *_ctime64(const i64 *);
extern wchar_t *_wctime64(const i64 *);
extern double _difftime64(i64, i64);
extern void _tzset(void);
extern int *__daylight(void);
extern long *__timezone(void);
extern char **__tzname(void);
extern int _timespec64_get(void *, int);

i64 time(i64 *to) { return _time64(to); }
i64 mktime(struct tm *t) { return _mktime64(t); }
i64 _mkgmtime(struct tm *t) { return _mkgmtime64(t); }
i64 timegm(struct tm *t) { return _mkgmtime64(t); }
struct tm *gmtime(const i64 *t) { return _gmtime64(t); }
struct tm *localtime(const i64 *t) { return _localtime64(t); }
char *ctime(const i64 *t) { return _ctime64(t); }
wchar_t *_wctime(const i64 *t) { return _wctime64(t); }
double difftime(i64 a, i64 b) { return _difftime64(a, b); }

/* The DLL gives functions for these three, POSIX names variables. */
int daylight;
long timezone;
char *tzname[2];
void tzset(void) {
	_tzset();
	daylight = *__daylight();
	timezone = *__timezone();
	tzname[0] = __tzname()[0];
	tzname[1] = __tzname()[1];
}

int timespec_get(void *to, int base) { return _timespec64_get(to, base); }

/* POSIX's clocks. `long` has 32 bits here, so does `tv_nsec`. */
struct timespec { i64 tv_sec; long tv_nsec; };
struct timeval { long tv_sec; long tv_usec; };
struct timezone { int tz_minuteswest; int tz_dsttime; };

extern void GetSystemTimePreciseAsFileTime(i64 *);
extern int QueryPerformanceCounter(i64 *), QueryPerformanceFrequency(i64 *);
extern void *GetCurrentProcess(void), *GetCurrentThread(void);
extern int GetProcessTimes(void *, i64 *, i64 *, i64 *, i64 *);
extern int GetThreadTimes(void *, i64 *, i64 *, i64 *, i64 *);
extern void Sleep(unsigned);

/* Windows counts 100 ns from 1601: seconds from there to 1970. */
#define FROM_1601 11644473600LL
#define TICKS 10000000LL

static i64 ticks_now(void) {
	i64 now;
	GetSystemTimePreciseAsFileTime(&now);
	return now - FROM_1601 * TICKS;
}

static void as_timespec(struct timespec *to, i64 ticks) {
	to->tv_sec = ticks / TICKS;
	to->tv_nsec = (long)(ticks % TICKS * 100);
}

/* The clocks' numbers are those of MinGW's <pthread_time.h>. */
int clock_gettime(int clock, struct timespec *to) {
	i64 a, b, kernel, user;
	switch (clock) {
	case 0: /* CLOCK_REALTIME */
	case 4: /* CLOCK_REALTIME_COARSE */
		as_timespec(to, ticks_now());
		return 0;
	case 1: /* CLOCK_MONOTONIC */
		QueryPerformanceFrequency(&a);
		QueryPerformanceCounter(&b);
		to->tv_sec = b / a;
		to->tv_nsec = (long)((double)(b % a) * 1e9 / (double)a);
		return 0;
	case 2: /* CLOCK_PROCESS_CPUTIME_ID */
		GetProcessTimes(GetCurrentProcess(), &a, &b, &kernel, &user);
		as_timespec(to, kernel + user);
		return 0;
	case 3: /* CLOCK_THREAD_CPUTIME_ID */
		GetThreadTimes(GetCurrentThread(), &a, &b, &kernel, &user);
		as_timespec(to, kernel + user);
		return 0;
	}
	errno = EINVAL;
	return -1;
}

int clock_getres(int clock, struct timespec *to) {
	i64 rate;
	if (clock < 0 || clock > 4) {
		errno = EINVAL;
		return -1;
	}
	if (to == NULL) return 0;
	QueryPerformanceFrequency(&rate);
	to->tv_sec = 0;
	to->tv_nsec = clock == 1 ? (long)((1000000000 + rate - 1) / rate) : 100;
	return 0;
}

int gettimeofday(struct timeval *to, struct timezone *zone) {
	i64 now = ticks_now();
	if (to != NULL) {
		to->tv_sec = (long)(now / TICKS);
		to->tv_usec = (long)(now % TICKS / 10);
	}
	if (zone != NULL) zone->tz_minuteswest = zone->tz_dsttime = 0;
	return 0;
}

int mingw_gettimeofday(struct timeval *to, struct timezone *zone) { return gettimeofday(to, zone); }

/* Whole milliseconds, never less than was asked. */
static void sleep_ms(i64 ms) {
	while (ms > 0) {
		unsigned part = ms > 1000000000 ? 1000000000 : (unsigned)ms;
		Sleep(part);
		ms -= part;
	}
}

int nanosleep(const struct timespec *time, struct timespec *left) {
	if (time->tv_sec < 0 || time->tv_nsec < 0 || time->tv_nsec > 999999999) {
		errno = EINVAL;
		return -1;
	}
	sleep_ms(time->tv_sec * 1000 + (time->tv_nsec + 999999) / 1000000);
	if (left != NULL) left->tv_sec = left->tv_nsec = 0;
	return 0;
}

int usleep(unsigned us) {
	sleep_ms(((i64)us + 999) / 1000);
	return 0;
}

unsigned sleep(unsigned seconds) {
	sleep_ms((i64)seconds * 1000);
	return 0;
}

/* --- Numbers of `long double` (their digits past a `double`'s are lost) --- */

extern double strtod(const char *, char **), wcstod(const wchar_t *, wchar_t **);
extern float strtof(const char *, char **), wcstof(const wchar_t *, wchar_t **);

long double strtold(const char *s, char **end) { return strtod(s, end); }
long double wcstold(const wchar_t *s, wchar_t **end) { return wcstod(s, end); }
double __strtod(const char *s, char **end) { return strtod(s, end); }
double __mingw_strtod(const char *s, char **end) { return strtod(s, end); }
float __mingw_strtof(const char *s, char **end) { return strtof(s, end); }
long double __mingw_strtold(const char *s, char **end) { return strtod(s, end); }
double __mingw_wcstod(const wchar_t *s, wchar_t **end) { return wcstod(s, end); }
float __mingw_wcstof(const wchar_t *s, wchar_t **end) { return wcstof(s, end); }
long double __mingw_wcstold(const wchar_t *s, wchar_t **end) { return wcstod(s, end); }

/* --- Older names: the DLL has them with `_` in front ---------------------- */

#define A1(R, NAME, A) extern R _##NAME(A); R NAME(A a) { return _##NAME(a); }
#define A2(R, NAME, A, B) extern R _##NAME(A, B); R NAME(A a, B b) { return _##NAME(a, b); }
#define A3(R, NAME, A, B, C) extern R _##NAME(A, B, C); R NAME(A a, B b, C c) { return _##NAME(a, b, c); }
#define A4(R, NAME, A, B, C, D) extern R _##NAME(A, B, C, D); R NAME(A a, B b, C c, D d) { return _##NAME(a, b, c, d); }

typedef const char *str;
typedef char *text;
typedef const wchar_t *wstr;
typedef wchar_t *wtext;

A1(text, strdup, str) A1(text, strlwr, text) A1(text, strupr, text) A1(text, strrev, text)
A2(text, strset, text, int) A3(text, strnset, text, int, size_t)
A2(int, stricmp, str, str) A3(int, strnicmp, str, str, size_t)
A3(int, memicmp, const void *, const void *, size_t)
A1(wtext, wcsdup, wstr) A1(wtext, wcslwr, wtext) A1(wtext, wcsupr, wtext) A1(wtext, wcsrev, wtext)
A2(wtext, wcsset, wtext, wchar_t) A3(wtext, wcsnset, wtext, wchar_t, size_t)
A2(int, wcsicmp, wstr, wstr) A3(int, wcsnicmp, wstr, wstr, size_t) A2(int, wcsicoll, wstr, wstr)
A2(int, access, str, int) A1(int, chdir, str) A2(int, chmod, str, int) A2(int, chsize, int, long)
A1(int, close, int) A2(int, creat, str, int) A1(int, dup, int) A2(int, dup2, int, int) A1(int, eof, int)
A1(long, filelength, int) A1(int, isatty, int) A3(long, lseek, int, long, int)
A1(int, mkdir, str)
A2(int, setmode, int, int) A1(long, tell, int) A1(int, umask, int) A1(int, unlink, str) A1(int, rmdir, str)
A2(text, getcwd, text, int) A1(text, mktemp, text) A2(text, tempnam, str, str) A1(int, putenv, str)
A2(FILE *, fdopen, int, str) A1(int, fileno, FILE *) A1(int, fputchar, int) A1(int, getw, FILE *) A2(int, putw, int, FILE *)
A2(FILE *, popen, str, str) A1(int, pclose, FILE *)
A3(text, itoa, int, text, int) A3(text, ltoa, long, text, int) A3(text, ultoa, unsigned long, text, int)
A4(text, ecvt, double, int, int *, int *) A4(text, fcvt, double, int, int *, int *) A3(text, gcvt, double, int, text)
A4(intptr_t, spawnve, int, str, const text *, const text *) A4(intptr_t, spawnvpe, int, str, const text *, const text *)
A3(intptr_t, spawnv, int, str, const text *) A3(intptr_t, spawnvp, int, str, const text *)
A2(intptr_t, execv, str, const text *) A2(intptr_t, execvp, str, const text *)
A3(intptr_t, execve, str, const text *, const text *) A3(intptr_t, execvpe, str, const text *, const text *)
A3(intptr_t, cwait, int *, intptr_t, int)

extern int _read(int, void *, unsigned), _write(int, const void *, unsigned);
int read(int fd, void *to, unsigned n) { return _read(fd, to, n); }
int write(int fd, const void *from, unsigned n) { return _write(fd, from, n); }

extern int _getpid(void), _fcloseall(void), _flushall(void), _rmtmp(void), _fgetchar(void);
int getpid(void) { return _getpid(); }
int fcloseall(void) { return _fcloseall(); }
int flushall(void) { return _flushall(); }
int rmtmp(void) { return _rmtmp(); }
int fgetchar(void) { return _fgetchar(); }

extern void _swab(char *, char *, int);
void swab(char *from, char *to, int n) { _swab(from, to, n); }

extern void *_memccpy(void *, const void *, int, size_t);
void *memccpy(void *to, const void *from, int c, size_t n) { return _memccpy(to, from, c, n); }

extern char *_i64toa(i64, char *, int), *_ui64toa(unsigned long long, char *, int);
char *lltoa(i64 n, char *to, int base) { return _i64toa(n, to, base); }
char *ulltoa(unsigned long long n, char *to, int base) { return _ui64toa(n, to, base); }

/* The mode is there only when a file may be made (_O_CREAT, 0x100). */
extern int _open(const char *, int, ...), _sopen(const char *, int, int, ...), _wopen(const wchar_t *, int, ...);

#define MODE(LAST) \
	int mode = 0; \
	if (flags & 0x100) { \
		__builtin_va_list args; \
		__builtin_va_start(args, LAST); \
		mode = __builtin_va_arg(args, int); \
		__builtin_va_end(args); \
	}

int open(const char *path, int flags, ...) {
	MODE(flags)
	return _open(path, flags, mode);
}

int wopen(const wchar_t *path, int flags, ...) {
	MODE(flags)
	return _wopen(path, flags, mode);
}

int sopen(const char *path, int flags, int share, ...) {
	MODE(share)
	return _sopen(path, flags, share, mode);
}

extern i64 _lseeki64(int, i64, int), _telli64(int);
extern int _chsize_s(int, i64);
extern FILE *fopen(const char *, const char *);
extern int fgetpos(FILE *, i64 *), fsetpos(FILE *, const i64 *);

i64 lseek64(int fd, i64 to, int from) { return _lseeki64(fd, to, from); }
FILE *fopen64(const char *path, const char *mode) { return fopen(path, mode); }
int fgetpos64(FILE *f, i64 *at) { return fgetpos(f, at); }
int fsetpos64(FILE *f, const i64 *at) { return fsetpos(f, at); }

/* `_chsize_s` gives the error's number, POSIX -1 and `errno`. */
int ftruncate64(int fd, i64 size) {
	int e = _chsize_s(fd, size);
	if (e == 0) return 0;
	errno = e;
	return -1;
}

int ftruncate(int fd, long size) { return ftruncate64(fd, size); }

int truncate64(const char *path, i64 size) {
	int fd = _open(path, 2); /* _O_RDWR */
	if (fd < 0) return -1;
	int r = ftruncate64(fd, size);
	int e = errno;
	_close(fd);
	errno = e;
	return r;
}

int truncate(const char *path, long size) { return truncate64(path, size); }

/* --- Files: what they are ------------------------------------------------- */

/* The structs differ only in `st_size` (32 bits in the first) and what is
 * after it: MinGW's `struct stat` is `_stat64i32` when `off_t` has 32 bits
 * (its default), `_stat64` with _FILE_OFFSET_BITS=64. */
struct head {
	unsigned st_dev;
	unsigned short st_ino, st_mode;
	short st_nlink, st_uid, st_gid;
	unsigned st_rdev;
};
struct small { struct head h; long st_size; i64 atime, mtime, ctime; };
struct large { struct head h; i64 st_size; i64 atime, mtime, ctime; };

extern int _stat64(const char *, struct large *), _fstat64(int, struct large *);
extern int _stat64i32(const char *, struct small *), _fstat64i32(int, struct small *);
extern int _wstat64i32(const wchar_t *, struct small *);

/* POSIX knows a folder by its name with `/` at the end too. */
static char *without_slash(const char *path, char *room, size_t size) {
	size_t n = strlen(path);
	if (n < 2 || n >= size || (path[n - 1] != '/' && path[n - 1] != '\\') || path[n - 2] == ':') return (char *)path;
	memcpy(room, path, n);
	while (n > 1 && (room[n - 1] == '/' || room[n - 1] == '\\')) n--;
	room[n] = 0;
	return room;
}

int stat(const char *path, struct small *to) {
	char room[1024];
	return _stat64i32(without_slash(path, room, sizeof room), to);
}

int stat64(const char *path, struct large *to) {
	char room[1024];
	return _stat64(without_slash(path, room, sizeof room), to);
}

int fstat(int fd, struct small *to) { return _fstat64i32(fd, to); }
int fstat64(int fd, struct large *to) { return _fstat64(fd, to); }
int _stat(const char *path, struct small *to) { return _stat64i32(path, to); }
int _wstat(const wchar_t *path, struct small *to) { return _wstat64i32(path, to); }
int wstat(const wchar_t *path, struct small *to) { return _wstat64i32(path, to); }
int _fstat(int fd, struct small *to) { return _fstat64i32(fd, to); }

struct utimbuf { i64 actime, modtime; };
extern int _utime64(const char *, const struct utimbuf *), _futime64(int, const struct utimbuf *);
int utime(const char *path, const struct utimbuf *times) { return _utime64(path, times); }
int _utime(const char *path, const struct utimbuf *times) { return _utime64(path, times); }
int _futime(int fd, const struct utimbuf *times) { return _futime64(fd, times); }

/* A file of a name no other has: the last six letters, `XXXXXX`, are
 * changed until one can be made. */
int mkstemp(char *name) {
	static const char letters[] = "abcdefghijklmnopqrstuvwxyz0123456789";
	extern int rand_s(unsigned *);
	size_t n = strlen(name);
	if (n < 6 || strcmp(name + n - 6, "XXXXXX") != 0) {
		errno = EINVAL;
		return -1;
	}
	for (int tries = 0; tries < 1000; tries++) {
		for (size_t i = n - 6; i < n; i++) {
			unsigned r;
			rand_s(&r);
			name[i] = letters[r % 36];
		}
		/* _O_RDWR | _O_CREAT | _O_EXCL | _O_BINARY, read and write. */
		int fd = _open(name, 0x8502, 0x180);
		if (fd >= 0 || errno != 17) return fd;
	}
	return -1;
}

/* --- dirent.h ------------------------------------------------------------- */

/* As MinGW's header has them (`dd_name` goes on past its end). */
struct finddata {
	unsigned attrib;
	i64 created, accessed, written;
	unsigned size;
	char name[260];
};
struct dirent {
	long d_ino;
	unsigned short d_reclen, d_namlen;
	char d_name[260];
};
typedef struct {
	struct finddata data;
	struct dirent entry;
	intptr_t handle;
	int at; /* 0: not started; -1: past the end */
	char pattern[1];
} DIR;

extern intptr_t _findfirst64i32(const char *, struct finddata *);
extern int _findnext64i32(intptr_t, struct finddata *), _findclose(intptr_t);

intptr_t _findfirst(const char *p, struct finddata *d) { return _findfirst64i32(p, d); }
int _findnext(intptr_t h, struct finddata *d) { return _findnext64i32(h, d); }

DIR *opendir(const char *path) {
	struct small info;
	if (path == NULL || *path == 0) {
		errno = path == NULL ? 14 : ENOENT;
		return NULL;
	}
	if (stat(path, &info) != 0) return NULL;
	if ((info.h.st_mode & 0xF000) != 0x4000) {
		errno = 20; /* ENOTDIR */
		return NULL;
	}
	size_t n = strlen(path);
	DIR *d = malloc(sizeof(DIR) + n + 3);
	if (d == NULL) return NULL;
	memcpy(d->pattern, path, n);
	if (path[n - 1] != '/' && path[n - 1] != '\\') d->pattern[n++] = '/';
	d->pattern[n] = '*';
	d->pattern[n + 1] = 0;
	d->handle = -1;
	d->at = 0;
	d->entry.d_ino = 0;
	d->entry.d_reclen = 0;
	return d;
}

struct dirent *readdir(DIR *d) {
	if (d->at < 0) return NULL;
	int before = errno;
	int found;
	if (d->at == 0) {
		d->handle = _findfirst64i32(d->pattern, &d->data);
		found = d->handle != -1;
	} else {
		found = _findnext64i32(d->handle, &d->data) == 0;
	}
	if (!found) {
		/* The end is no error. */
		if (errno == ENOENT) errno = before;
		if (d->handle != -1) _findclose(d->handle);
		d->handle = -1;
		d->at = -1;
		return NULL;
	}
	d->at++;
	size_t n = strlen(d->data.name);
	d->entry.d_namlen = (unsigned short)n;
	memcpy(d->entry.d_name, d->data.name, n + 1);
	return &d->entry;
}

void rewinddir(DIR *d) {
	if (d->handle != -1) _findclose(d->handle);
	d->handle = -1;
	d->at = 0;
}

int closedir(DIR *d) {
	int r = d->handle != -1 ? _findclose(d->handle) : 0;
	free(d);
	return r;
}

long telldir(DIR *d) { return d->at; }

void seekdir(DIR *d, long to) {
	rewinddir(d);
	while (d->at < to && readdir(d) != NULL) {}
}

/* --- string.h, wchar.h, stdlib.h ----------------------------------------- */

int strcasecmp(const char *a, const char *b) { return _stricmp(a, b); }
int strncasecmp(const char *a, const char *b, size_t n) { return _strnicmp(a, b, n); }

size_t strnlen(const char *s, size_t most) {
	size_t n = 0;
	while (n < most && s[n] != 0) n++;
	return n;
}

size_t wcsnlen(const wchar_t *s, size_t most) {
	size_t n = 0;
	while (n < most && s[n] != 0) n++;
	return n;
}

char *strndup(const char *s, size_t most) {
	size_t n = strnlen(s, most);
	char *to = malloc(n + 1);
	if (to == NULL) return NULL;
	memcpy(to, s, n);
	to[n] = 0;
	return to;
}

extern char *strtok_s(char *, const char *, char **);
char *strtok_r(char *s, const char *apart, char **at) { return strtok_s(s, apart, at); }

void *mempcpy(void *to, const void *from, size_t n) { return (char *)memcpy(to, from, n) + n; }

wchar_t *wmemcpy(wchar_t *to, const wchar_t *from, size_t n) { return memcpy(to, from, n * 2); }
wchar_t *wmempcpy(wchar_t *to, const wchar_t *from, size_t n) { return wmemcpy(to, from, n) + n; }

wchar_t *wmemmove(wchar_t *to, const wchar_t *from, size_t n) {
	extern void *memmove(void *, const void *, size_t);
	return memmove(to, from, n * 2);
}

wchar_t *wmemset(wchar_t *to, wchar_t c, size_t n) {
	for (size_t i = 0; i < n; i++) to[i] = c;
	return to;
}

wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) {
	for (size_t i = 0; i < n; i++)
		if (s[i] == c) return (wchar_t *)s + i;
	return NULL;
}

int wmemcmp(const wchar_t *a, const wchar_t *b, size_t n) {
	for (size_t i = 0; i < n; i++)
		if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
	return 0;
}

int fwide(FILE *f, int mode) { return mode; }

/* POSIX's over the DLL's, which takes `NAME=VALUE` as `putenv`. */
extern int _putenv_s(const char *, const char *);
extern char *getenv(const char *);

int setenv(const char *name, const char *value, int over) {
	if (!over && getenv(name) != NULL) return 0;
	return _putenv_s(name, value) == 0 ? 0 : -1;
}

int unsetenv(const char *name) { return _putenv_s(name, "") == 0 ? 0 : -1; }

/* MinGW's allocation at a multiple. */
extern void *_aligned_malloc(size_t, size_t), *_aligned_realloc(void *, size_t, size_t);
extern void _aligned_free(void *);
void *__mingw_aligned_malloc(size_t n, size_t align) { return _aligned_malloc(n, align); }
void *__mingw_aligned_realloc(void *p, size_t n, size_t align) { return _aligned_realloc(p, n, align); }
void __mingw_aligned_free(void *p) { _aligned_free(p); }

/* --- getopt.h ------------------------------------------------------------- */

char *optarg;
int optind = 1, opterr = 1, optopt = '?', __mingw_optreset;

/* The place in the argument being read (`-abc`); null between two. */
static char *next_letter;

static int complain(char *const *argv, const char *options, const char *what, const char *name, int short_) {
	if (opterr && *options != ':') {
		FILE *e = __acrt_iob_func(2);
		fputs(argv[0], e);
		fputs(what, e);
		if (short_) fputc(*name, e);
		else fputs(name, e);
		fputs("\n", e);
	}
	return '?';
}

/* Moves argument `from`, an option, before the others passed over (from
 * `to`): GNU's order, unless `+` or POSIXLY_CORRECT asks for POSIX's. */
static void bring(char **argv, int from, int to) {
	char *a = argv[from];
	for (; from > to; from--) argv[from] = argv[from - 1];
	argv[to] = a;
}

struct option {
	const char *name;
	int has_arg;
	int *flag;
	int val;
};

static int long_option(int argc, char **argv, const char *options, const struct option *all, int *index, char *name) {
	size_t n = 0;
	int found = -1, several = 0;
	while (name[n] != 0 && name[n] != '=') n++;
	for (int i = 0; all[i].name != NULL; i++) {
		if (strncmp(all[i].name, name, n) != 0) continue;
		if (strlen(all[i].name) == n) {
			found = i;
			several = 0;
			break;
		}
		if (found >= 0) several = 1;
		found = i;
	}
	optind++;
	optopt = 0;
	if (several) return complain(argv, options, ": ambiguous option -- ", name, 0);
	if (found < 0) return complain(argv, options, ": unknown option -- ", name, 0);
	const struct option *o = &all[found];
	optarg = NULL;
	if (name[n] == '=') {
		if (o->has_arg == 0) {
			optopt = o->flag == NULL ? o->val : 0;
			return complain(argv, options, ": option doesn't take an argument -- ", name, 0);
		}
		optarg = name + n + 1;
	} else if (o->has_arg == 1) {
		if (optind >= argc) {
			optopt = o->flag == NULL ? o->val : 0;
			complain(argv, options, ": option requires an argument -- ", name, 0);
			return *options == ':' ? ':' : '?';
		}
		optarg = argv[optind++];
	}
	if (index != NULL) *index = found;
	if (o->flag == NULL) return o->val;
	*o->flag = o->val;
	return 0;
}

static int next_option(int argc, char **argv, const char *options, const struct option *all, int *index, int only) {
	int in_order = *options == '+' || getenv("POSIXLY_CORRECT") != NULL;
	int as_ones = *options == '-';
	if (*options == '+' || *options == '-') options++;
	optarg = NULL;
	if (optind == 0 || __mingw_optreset) {
		optind = optind == 0 ? 1 : optind;
		__mingw_optreset = 0;
		next_letter = NULL;
	}
	if (next_letter == NULL || *next_letter == 0) {
		next_letter = NULL;
		int at = optind;
		/* The next option, past what is none. */
		while (at < argc && (argv[at][0] != '-' || argv[at][1] == 0)) {
			if (as_ones) {
				optarg = argv[optind++];
				return 1;
			}
			if (in_order) return -1;
			at++;
		}
		if (at >= argc) return -1;
		if (at != optind) {
			/* With its argument, when that is the next word. */
			char *a = argv[at];
			int takes = 0;
			if (a[1] == '-') {
				size_t n = strlen(a + 2);
				for (int i = 0; all != NULL && all[i].name != NULL; i++)
					if (strncmp(all[i].name, a + 2, n) == 0) takes = all[i].has_arg == 1;
			} else {
				for (char *l = a + 1; *l != 0 && !takes; l++)
					for (const char *o = options; *o != 0; o++)
						if (*o == *l && o[1] == ':') {
							takes = l[1] == 0 && o[2] != ':';
							l += strlen(l) - 1;
							break;
						}
			}
			bring(argv, at, optind);
			if (takes && at + 1 < argc) bring(argv, at + 1, optind + 1);
		}
		char *a = argv[optind];
		if (strcmp(a, "--") == 0) {
			optind++;
			return -1;
		}
		if (all != NULL && a[1] == '-') return long_option(argc, argv, options, all, index, a + 2);
		if (all != NULL && only && a[2] != 0) return long_option(argc, argv, options, all, index, a + 1);
		next_letter = a + 1;
	}
	char letter = *next_letter++;
	const char *o = options;
	while (*o != 0 && (*o != letter || letter == ':')) o++;
	optopt = letter;
	if (*o == 0) {
		if (*next_letter == 0) optind++;
		return complain(argv, options, ": unknown option -- ", &letter, 1);
	}
	if (o[1] != ':') {
		if (*next_letter == 0) optind++;
		return letter;
	}
	optind++;
	if (*next_letter != 0) {
		optarg = next_letter;
	} else if (o[2] != ':') {
		if (optind >= argc) {
			next_letter = NULL;
			complain(argv, options, ": option requires an argument -- ", &letter, 1);
			return *options == ':' ? ':' : '?';
		}
		optarg = argv[optind++];
	}
	next_letter = NULL;
	return letter;
}

int getopt(int argc, char *const *argv, const char *options) {
	return next_option(argc, (char **)argv, options, NULL, NULL, 0);
}

int getopt_long(int argc, char *const *argv, const char *options, const struct option *all, int *index) {
	return next_option(argc, (char **)argv, options, all, index, 0);
}

int getopt_long_only(int argc, char *const *argv, const char *options, const struct option *all, int *index) {
	return next_option(argc, (char **)argv, options, all, index, 1);
}

/* --- ws2tcpip.h ----------------------------------------------------------- */

const struct { unsigned char b[16]; } in6addr_any = {{0}},
	in6addr_loopback = {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}};

extern unsigned FormatMessageA(unsigned, const void *, unsigned, unsigned, char *, unsigned, void *);
extern unsigned FormatMessageW(unsigned, const void *, unsigned, unsigned, wchar_t *, unsigned, void *);

/* The system's own words for the error, on one line; the text is the
 * same for all threads, as the header says of it. */
#define SYSTEM_WORDS 0x12ff /* FROM_SYSTEM | IGNORE_INSERTS | MAX_WIDTH_MASK */
char *gai_strerrorA(int error) {
	static char text[1025];
	if (!FormatMessageA(SYSTEM_WORDS, NULL, error, 0, text, 1024, NULL)) text[0] = 0;
	return text;
}
wchar_t *gai_strerrorW(int error) {
	static wchar_t text[1025];
	if (!FormatMessageW(SYSTEM_WORDS, NULL, error, 0, text, 1024, NULL)) text[0] = 0;
	return text;
}
