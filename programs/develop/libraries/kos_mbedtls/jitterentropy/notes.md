# Jitterentropy

[jitterentropy (v3.7.0)](https://github.com/smuellerDD/jitterentropy-library)

## What was modified

`jitterentropy-base-user.h` — the platform layer. It was
replaced with a KolibriOS-specific version providing:

- `jent_get_nstime` via RDTSC (no serializing instruction; the
  library needs the jittery raw cycle count, not a deterministic
  read).
- `jent_zalloc` / `jent_zfree` routed through `mbedtls_calloc` /
  `mbedtls_free`, so jitterentropy shares the Mbed TLS heap.
- `jent_ncpu` returns 1, which disables the library's internal timer
  thread.
- `jent_cache_size_roundup` returns 0, telling the library to use its
  built-in default.
- `jent_fips_enabled` returns 0. FIPS mode is not applicable.

## Build notes

- The `.c` files are compiled with `-O0`. The `-O0` is required because 
  the noise generation depends on execution-timing jitter; optimization 
  changes the timing characteristics in ways the library's entropy model 
  does not account for.
