/* std.c's cpuid.h: what an x86 CPU has, as GCC's and clang's. */
#ifndef __CPUID_H
#define __CPUID_H

/* Leaf 1: `ecx`, `edx`. */
#define bit_SSE3 0x00000001
#define bit_PCLMULQDQ 0x00000002
#define bit_PCLMUL bit_PCLMULQDQ
#define bit_SSSE3 0x00000200
#define bit_FMA 0x00001000
#define bit_CMPXCHG16B 0x00002000
#define bit_SSE41 0x00080000
#define bit_SSE4_1 bit_SSE41
#define bit_SSE42 0x00100000
#define bit_SSE4_2 bit_SSE42
#define bit_MOVBE 0x00400000
#define bit_POPCNT 0x00800000
#define bit_AESNI 0x02000000
#define bit_AES bit_AESNI
#define bit_XSAVE 0x04000000
#define bit_OSXSAVE 0x08000000
#define bit_AVX 0x10000000
#define bit_F16C 0x20000000
#define bit_RDRND 0x40000000
#define bit_TSC 0x00000010
#define bit_CX8 0x00000100
#define bit_CMOV 0x00008000
#define bit_MMX 0x00800000
#define bit_FXSR 0x01000000
#define bit_SSE 0x02000000
#define bit_SSE2 0x04000000
#define bit_HTT 0x10000000
/* Leaf 7, subleaf 0: `ebx`. */
#define bit_FSGSBASE 0x00000001
#define bit_BMI 0x00000008
#define bit_AVX2 0x00000020
#define bit_BMI2 0x00000100
#define bit_ENH_MOVSB 0x00000200
#define bit_ERMS 0x00000200
#define bit_AVX512F 0x00010000
#define bit_AVX512DQ 0x00020000
#define bit_RDSEED 0x00040000
#define bit_ADX 0x00080000
#define bit_SHA 0x20000000
#define bit_AVX512BW 0x40000000
#define bit_AVX512VL 0x80000000
/* Leaf 0x80000001: `ecx`. */
#define bit_LAHF_LM 0x00000001
#define bit_ABM 0x00000020
#define bit_LZCNT bit_ABM

#define __cpuid(leaf, a, b, c, d) __asm__ __volatile__("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "0"(leaf))
#define __cpuid_count(leaf, count, a, b, c, d) __asm__ __volatile__("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "0"(leaf), "2"(count))

/* The highest leaf of `level` (0 or 0x80000000); in `*sig`, if given, the
   maker's first four letters. */
static __inline__ unsigned int __get_cpuid_max(unsigned int __level, unsigned int *__sig) {
	unsigned int __a, __b, __c, __d;
	__cpuid(__level, __a, __b, __c, __d);
	if (__sig) *__sig = __b;
	return __a;
}

/* Leaf `leaf` into the four; 0 when the CPU does not have it. */
static __inline__ int __get_cpuid(unsigned int __leaf, unsigned int *__a, unsigned int *__b, unsigned int *__c, unsigned int *__d) {
	unsigned int __most = __get_cpuid_max(__leaf & 0x80000000, 0);
	if (__most == 0 || __most < __leaf) return 0;
	__cpuid(__leaf, *__a, *__b, *__c, *__d);
	return 1;
}
static __inline__ int __get_cpuid_count(unsigned int __leaf, unsigned int __count, unsigned int *__a, unsigned int *__b, unsigned int *__c, unsigned int *__d) {
	unsigned int __most = __get_cpuid_max(__leaf & 0x80000000, 0);
	if (__most == 0 || __most < __leaf) return 0;
	__cpuid_count(__leaf, __count, *__a, *__b, *__c, *__d);
	return 1;
}
#endif
