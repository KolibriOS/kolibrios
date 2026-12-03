/*
 * KolibriOS platform layer for the jitterentropy library.
 */

#ifndef _JITTERENTROPY_BASE_USER_H
#define _JITTERENTROPY_BASE_USER_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "mbedtls/platform.h"

#ifndef EAGAIN
#define EAGAIN 11
#endif

#ifndef UINT32_C
#define UINT32_C(c) c ## U
#endif

#ifndef UINT64_C
#define UINT64_C(c) c ## ULL
#endif

typedef uint64_t __u64;

/*
 * Timestamp source (via RDTSC).
 */
static inline void jent_get_nstime(uint64_t *out)
{
    uint32_t lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    *out = ((uint64_t) hi << 32) | (uint64_t) lo;
}

/*
 * Compiler-barrier memset
 */
static inline void jent_memset_secure(void *s, size_t n)
{
    memset(s, 0, n);
    __asm__ __volatile__("" : : "r"(s) : "memory");
}

/*
 * Allocators routed through the Mbed TLS platform layer.
 */
static inline void *jent_zalloc(size_t len)
{
    return mbedtls_calloc(1, len);
}

static inline void jent_zfree(void *ptr, size_t len)
{
    if (ptr == NULL) {
        return;
    }
    jent_memset_secure(ptr, len);
    mbedtls_free(ptr);
}

static inline int jent_fips_enabled(void)
{
    return 0;
}

/*
 * Return a single CPU. 3 reasons to do that:
 * 1. RDTSC provides all the timing resolution we need.
 * 2. The timer thread would introduce threading complexity we cannot support, at the moment.
 * 3. The overhead is unnecessary..
 */
static inline long jent_ncpu(void)
{
    return 1;
}

/*
 * Yield the CPU to the scheduler
 */
static inline void jent_yield(void)
{
    __asm__ __volatile__("int $0x40" : : "a"(5), "b"(0));
}

/*
 * Cache size discovery.
 * Returning 0 tells the library to use its built-in default.
 */
static inline uint32_t jent_cache_size_roundup(int all_caches)
{
    (void) all_caches;
    return 0;
}

/* --- helpers needed in user space -- */

static inline uint64_t rol64(uint64_t x, int n)
{
    return (x << (n & 63)) | (x >> ((64 - n) & 63));
}

#endif /* _JITTERENTROPY_BASE_USER_H */