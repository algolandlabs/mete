/* std.c's arm_acle.h: the "Arm C Language Extensions" functions
   of AArch64 that are no vector's: hints, barriers, bits, checksums. */
#ifndef __ARM_ACLE_H
#define __ARM_ACLE_H
#ifndef __ARM_ACLE
#error "ACLE intrinsics support not enabled."
#endif
#include <stdint.h>

#define __ai static __inline__ __attribute__((__always_inline__, __nodebug__))

#define __dmb(i) __asm__ __volatile__("dmb %0" : : "i"(i) : "memory")
#define __dsb(i) __asm__ __volatile__("dsb %0" : : "i"(i) : "memory")
#define __isb(i) __asm__ __volatile__("isb %0" : : "i"(i) : "memory")
#define __nop() __asm__ __volatile__("nop")
#define __yield() __asm__ __volatile__("yield")
#define __wfe() __asm__ __volatile__("wfe")
#define __wfi() __asm__ __volatile__("wfi")
#define __sev() __asm__ __volatile__("sev")
#define __sevl() __asm__ __volatile__("sevl")
#define __pld(p) __builtin_prefetch(p, 0, 3)
#define __pldx(rw, level, keep, p) __builtin_prefetch(p, rw, 3 - (level))

__ai uint32_t __ror(uint32_t __x, uint32_t __n) { return __x >> (__n & 31) | __x << (-__n & 31); }
__ai uint64_t __rorll(uint64_t __x, uint32_t __n) { return __x >> (__n & 63) | __x << (-__n & 63); }
__ai unsigned long __rorl(unsigned long __x, uint32_t __n) { return __rorll(__x, __n); }
__ai unsigned int __clz(uint32_t __x) { return __x ? __builtin_clz(__x) : 32; }
__ai unsigned int __clzll(uint64_t __x) { return __x ? __builtin_clzll(__x) : 64; }
__ai unsigned int __clzl(unsigned long __x) { return __clzll(__x); }
__ai unsigned int __cls(uint32_t __x) { return __clz((__x ^ (uint32_t)((int32_t)__x >> 31)) << 1 | 1); }
__ai unsigned int __clsll(uint64_t __x) { return __clzll((__x ^ (uint64_t)((int64_t)__x >> 63)) << 1 | 1); }
__ai unsigned int __clsl(unsigned long __x) { return __clsll(__x); }
__ai uint32_t __rev(uint32_t __x) { return __builtin_bswap32(__x); }
__ai uint64_t __revll(uint64_t __x) { return __builtin_bswap64(__x); }
__ai unsigned long __revl(unsigned long __x) { return __builtin_bswap64(__x); }
__ai uint32_t __rev16(uint32_t __x) { return __ror(__rev(__x), 16); }
__ai uint64_t __rev16ll(uint64_t __x) { return (uint64_t)__rev16((uint32_t)(__x >> 32)) << 32 | __rev16((uint32_t)__x); }
__ai unsigned long __rev16l(unsigned long __x) { return __rev16ll(__x); }
__ai int16_t __revsh(int16_t __x) { return (int16_t)__builtin_bswap16((uint16_t)__x); }
__ai uint32_t __rbit(uint32_t __x) { uint32_t __r; __asm__("rbit %w0, %w1" : "=r"(__r) : "r"(__x)); return __r; }
__ai uint64_t __rbitll(uint64_t __x) { uint64_t __r; __asm__("rbit %0, %1" : "=r"(__r) : "r"(__x)); return __r; }
__ai unsigned long __rbitl(unsigned long __x) { return __rbitll(__x); }

#ifdef __ARM_FEATURE_CRC32
#define __D(name, op, T, m) __ai uint32_t name(uint32_t __c, T __x) { uint32_t __r; __asm__(op " %w0, %w1, %" m "2" : "=r"(__r) : "r"(__c), "r"(__x)); return __r; }
__D(__crc32b, "crc32b", uint8_t, "w") __D(__crc32h, "crc32h", uint16_t, "w") __D(__crc32w, "crc32w", uint32_t, "w") __D(__crc32d, "crc32x", uint64_t, "x")
__D(__crc32cb, "crc32cb", uint8_t, "w") __D(__crc32ch, "crc32ch", uint16_t, "w") __D(__crc32cw, "crc32cw", uint32_t, "w") __D(__crc32cd, "crc32cx", uint64_t, "x")
#undef __D
#endif

#ifdef __ARM_FEATURE_JCVT
__ai int32_t __jcvt(double __a) { int32_t __r; __asm__("fjcvtzs %w0, %d1" : "=r"(__r) : "w"(__a) : "cc"); return __r; }
#endif

#ifdef __ARM_FEATURE_FRINT
#define __D(n) \
	__ai float __rint##n##zf(float __a) { float __r; __asm__("frint" #n "z %s0, %s1" : "=w"(__r) : "w"(__a)); return __r; } \
	__ai double __rint##n##z(double __a) { double __r; __asm__("frint" #n "z %d0, %d1" : "=w"(__r) : "w"(__a)); return __r; } \
	__ai float __rint##n##xf(float __a) { float __r; __asm__("frint" #n "x %s0, %s1" : "=w"(__r) : "w"(__a)); return __r; } \
	__ai double __rint##n##x(double __a) { double __r; __asm__("frint" #n "x %d0, %d1" : "=w"(__r) : "w"(__a)); return __r; }
__D(32) __D(64)
#undef __D
#endif

/* A system register by its name. */
#define __arm_rsr64(name) __extension__({ uint64_t __r; __asm__ __volatile__("mrs %0, " name : "=r"(__r)); __r; })
#define __arm_rsr(name) ((uint32_t)__arm_rsr64(name))
#define __arm_wsr64(name, x) __extension__({ uint64_t __w = (x); __asm__ __volatile__("msr " name ", %0" : : "r"(__w)); })
#define __arm_wsr(name, x) __arm_wsr64(name, (uint32_t)(x))
#undef __ai
#endif
