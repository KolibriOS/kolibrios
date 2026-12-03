/*
 * KolibriOS entropy source for Mbed TLS / TF-PSA-Crypto.
 *
 * Two sources are combined:
 *   1. jitterentropy. Timing-jitter source that works on any x86 CPU with RDTSC.
 *   2. RDRAND/RDSEED, XORed in when the CPU supports them.
 */

#include "psa/crypto.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(MBEDTLS_PSA_CRYPTO_EXTERNAL_RNG) || \
    defined(MBEDTLS_PSA_DRIVER_GET_ENTROPY)

#if !defined(__i386__) && !defined(__x86_64__)
#error "Kolibri entropy source requires x86 (RDTSC for jitterentropy)"
#endif

static int hw_rng_initialized = 0;
static int has_rdrand = 0;
static int has_rdseed = 0;

/*
 * Detect RDRAND/RDSEED via CPUID
 */
static void kolibri_init_hw_rng_features(void)
{
    uint32_t eax, ebx, ecx, edx;
    uint32_t max_leaf = 0;

    __asm__ volatile("cpuid"
                     : "=a"(max_leaf), "=b"(ebx), "=c"(ecx), "=d"(edx)
                     : "a"(0)
                     : "cc");

    has_rdrand = 0;
    has_rdseed = 0;

    // RDRAND: CPUID.01H:ECX[30]
    if (max_leaf >= 1) {
        __asm__ volatile("cpuid"
                         : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
                         : "a"(1)
                         : "cc");
        has_rdrand = (ecx & (1u << 30)) != 0;
    }

    // RDSEED: CPUID.(EAX=07H,ECX=0H):EBX[18]
    if (max_leaf >= 7) {
        __asm__ volatile("cpuid"
                         : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
                         : "a"(7), "c"(0)
                         : "cc");
        has_rdseed = (ebx & (1u << 18)) != 0;
    }

    hw_rng_initialized = 1;
}

static int kolibri_rdrand32(uint32_t *value)
{
    unsigned char ok;

    __asm__ volatile("rdrand %0; setc %1"
                     : "=r"(*value), "=qm"(ok)
                     :
                     : "cc");

    return ok != 0;
}

static int kolibri_rdseed32(uint32_t *value)
{
    unsigned char ok;

    __asm__ volatile("rdseed %0; setc %1"
                     : "=r"(*value), "=qm"(ok)
                     :
                     : "cc");

    return ok != 0;
}

static int kolibri_fill_random_bytes(uint8_t *output, size_t len)
{
    size_t offset = 0;
    int rejects = 0;

    if (!hw_rng_initialized) {
        kolibri_init_hw_rng_features();
    }

    if (!has_rdseed && !has_rdrand) {
        return -1;
    }

    while (offset < len) {
        uint32_t value = 0;
        int retries;
        int got_value = 0;

        if (has_rdseed) {
            retries = 32;
            while (retries-- > 0) {
                if (kolibri_rdseed32(&value)) {
                    got_value = 1;
                    break;
                }
            }
        }

        if (!got_value && has_rdrand) {
            retries = 32;
            while (retries-- > 0) {
                if (kolibri_rdrand32(&value)) {
                    got_value = 1;
                    break;
                }
            }
        }

        if (!got_value) {
            return -1;
        }

        // reject all-0s / all-1s to prevent stuck hardware RNGs from generating insecure keys
        if (value == 0u || value == 0xFFFFFFFFu) {
            if (++rejects >= 256) {
                return -1;
            }
            continue;
        }
        rejects = 0;

        for (size_t i = 0; i < sizeof(value) && offset < len; i++) {
            output[offset++] = (uint8_t) (value >> (8 * i));
        }
    }

    return 0;
}

#endif /* MBEDTLS_PSA_CRYPTO_EXTERNAL_RNG || MBEDTLS_PSA_DRIVER_GET_ENTROPY */


#if defined(MBEDTLS_PSA_DRIVER_GET_ENTROPY)

#include <psa/crypto_driver_random.h>
#include "mbedtls/platform.h"
#include "mbedtls/platform_util.h"

#include "jitterentropy.h"

static struct rand_data *jent_ec = NULL;
static int jent_available = 0;
static int jent_init_done = 0;

/*
 * Initialize jitterentropy once per process
 */
static void kolibri_jitterentropy_lazy_init(void)
{
    if (jent_init_done) {
        return;
    }
    jent_init_done = 1;

    if (jent_entropy_init() != 0) {
        return;
    }

    jent_ec = jent_entropy_collector_alloc(0, 0);
    if (jent_ec != NULL) {
        jent_available = 1;
    }
}

static int kolibri_hw_rng_available(void)
{
    if (!hw_rng_initialized) {
        kolibri_init_hw_rng_features();
    }
    return has_rdrand || has_rdseed;
}

/*
 * Entropy source callback for the Mbed TLS entropy collector
 */
int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags,
                                 size_t *estimate_bits,
                                 unsigned char *output,
                                 size_t output_size)
{
    // No flags are defined as of TF-PSA-Crypto 1.0
    if (flags != PSA_DRIVER_GET_ENTROPY_FLAGS_NONE) {
        return PSA_ERROR_NOT_SUPPORTED;
    }

    if (estimate_bits == NULL || output == NULL) {
        return PSA_ERROR_INSUFFICIENT_ENTROPY;
    }

    *estimate_bits = 0;

    if (output_size == 0) {
        return 0;
    }

    kolibri_jitterentropy_lazy_init();

#ifdef KOS_RNG_TEST_HW_OFF
    // Build with -DKOS_RNG_TEST_HW_OFF to simulate a CPU without RDRAND/RDSEED
    has_rdrand = 0;
    has_rdseed = 0;
    hw_rng_initialized = 1;
#endif
#ifdef KOS_RNG_TEST_JENT_OFF
    // Build with -DKOS_RNG_TEST_JENT_OFF to simulate jitterentropy being unavailable
    jent_available = 0;
#endif

    int got_any = 0;

    memset(output, 0, output_size);

    // Primary: jitterentropy
    if (jent_available) {
        ssize_t ret = jent_read_entropy(jent_ec, (char *) output, output_size);
        if (ret == (ssize_t) output_size) {
            got_any = 1;
        } else {
            jent_available = 0;
            memset(output, 0, output_size);
        }
    }

    // Secondary: RDRAND/RDSEED, XORed in when available
    if (kolibri_hw_rng_available()) {
        uint8_t hw_buf[64];
        size_t offset = 0;
        while (offset < output_size) {
            size_t chunk = output_size - offset;
            if (chunk > sizeof(hw_buf)) {
                chunk = sizeof(hw_buf);
            }
            if (kolibri_fill_random_bytes(hw_buf, chunk) != 0) {
                break;
            }
            for (size_t i = 0; i < chunk; i++) {
                output[offset + i] ^= hw_buf[i];
            }
            offset += chunk;
        }

        mbedtls_platform_zeroize(hw_buf, sizeof(hw_buf));
        if (offset == output_size) {
            got_any = 1;
        }
    }

    if (!got_any) {
        return PSA_ERROR_INSUFFICIENT_ENTROPY;
    }

    *estimate_bits = 8 * output_size;
    return 0;
}

#endif /* MBEDTLS_PSA_DRIVER_GET_ENTROPY */