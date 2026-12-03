/*
 * Minimal PSA RNG smoke test for KolibriOS Mbed TLS.
 */

#include "mbedtls/build_info.h"
#include "psa/crypto.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

extern int mbedtls_load(void);
extern void mbedtls_psa_crypto_free(void);
extern int mbedtls_psa_get_random(void *p_rng, unsigned char *output,
                                  size_t output_size);

static void print_hex(const unsigned char *buf, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        printf("%02x%c", buf[i],
               ((i + 1) % 16 == 0 || i + 1 == len) ? '\n' : ' ');
    }
}

static int is_all_byte(const unsigned char *buf, size_t len,
                       unsigned char value)
{
    for (size_t i = 0; i < len; ++i) {
        if (buf[i] != value) {
            return 0;
        }
    }
    return 1;
}

static int check_draw(const char *name, const unsigned char *buf, size_t len)
{
    if (is_all_byte(buf, len, 0x00)) {
        printf("FAIL: %s is all zeros\n", name);
        return -1;
    }
    if (is_all_byte(buf, len, 0xFF)) {
        printf("FAIL: %s is all ones\n", name);
        return -1;
    }
    return 0;
}

int main(void)
{
    unsigned char draw1[32];
    unsigned char draw2[32];
    int exit_code = 1;

    if (mbedtls_load() != 0) {
        printf("FAIL: mbedtls_load failed\n");
        return 1;
    }

    if (psa_crypto_init() != PSA_SUCCESS) {
        printf("FAIL: psa_crypto_init failed\n");
        return 1;
    }

    if (mbedtls_psa_get_random(NULL, draw1, sizeof(draw1)) != 0) {
        printf("FAIL: First mbedtls_psa_get_random call failed\n");
        goto exit;
    }

    if (mbedtls_psa_get_random(NULL, draw2, sizeof(draw2)) != 0) {
        printf("FAIL: Second mbedtls_psa_get_random call failed\n");
        goto exit;
    }

    if (check_draw("draw 1", draw1, sizeof(draw1)) != 0) {
        goto exit;
    }
    if (check_draw("draw 2", draw2, sizeof(draw2)) != 0) {
        goto exit;
    }

    if (memcmp(draw1, draw2, sizeof(draw1)) == 0) {
        printf("FAIL: RNG returned duplicate consecutive outputs\n");
        goto exit;
    }

    printf("SUCCESS: RNG smoke test passed.\n");
    printf("Draw 1:\n");
    print_hex(draw1, sizeof(draw1));
    printf("Draw 2:\n");
    print_hex(draw2, sizeof(draw2));

    exit_code = 0;

exit:
    mbedtls_psa_crypto_free();
    return exit_code;
}