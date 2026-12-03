# KolibriOS Mbed TLS port

Curent port versions: Mbed TLS (v4.1.0) & TF-PSA-Crypto(v1.1.0).

## Notes:

- Baseline ISA is `-march=pentium-mmx` (32-bit x86, pre-SSE2) so `MBEDTLS_AESNI_C` is disabled as it's only supported on x86-64, or on x86-32 with explicit `-msse2 -maes -mpclmul` flags.
- The library is single-threaded (`MBEDTLS_THREADING_C` is disabled). Callers must not share contexts (SSL, X509, PSA) across threads.
- The PSA RNG uses Mbed TLS's standard entropy collector + CTR_DRBG, seeded from `kos_rng.c`'s `mbedtls_platform_get_entropy()`. Two strong sources are XOR-combined: 
jitterentropy and RDRAND/RDSEED (when the CPU supports them).

- `x509_crt.c` uses the library's built-in software `inet_pton` (enabled via `-DMBEDTLS_TEST_SW_INET_PTON`).

##### Other:

- following functions deleted because they are NOT neccesary for programs/ssl_client1.c
    - mbedtls_net_bind
    - mbedtls_net_accept
    - mbedtls_net_poll
    - mbedtls_net_set_block
    - mbedtls_net_set_nonblock
    - mbedtls_net_usleep
    - mbedtls_net_recv_timeout

- Order in which you list libs in ldflags matter !
