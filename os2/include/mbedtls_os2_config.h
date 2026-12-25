/* mbedtls_os2_config.h - MBEDTLS_USER_CONFIG_FILE: changes to the default config */
#undef MBEDTLS_HAVE_ASM                 /* GCC/MSVC inline asm only */
#undef MBEDTLS_AESNI_C
#undef MBEDTLS_AESCE_C
#undef MBEDTLS_PADLOCK_C
#undef MBEDTLS_NET_C                    /* OpenVPN does its own network I/O */
#undef MBEDTLS_TIMING_C
#undef MBEDTLS_PSA_CRYPTO_STORAGE_C
#undef MBEDTLS_PSA_ITS_FILE_C
#undef MBEDTLS_SELF_TEST
#define MBEDTLS_NO_PLATFORM_ENTROPY     /* mbedtls_os2.c supplies entropy ... */
#define MBEDTLS_ENTROPY_HARDWARE_ALT
#define MBEDTLS_PLATFORM_MS_TIME_ALT    /* ... and the clock */
/* Buffers passed to PSA calls are private to this process, so PSA need not copy
 * them first.  (The copying macros also use syntax Watcom rejects.) */
#define MBEDTLS_PSA_ASSUME_EXCLUSIVE_BUFFERS
/* Watcom advertises memset_s() but its library has none; see mbedtls_os2.c */
#define MBEDTLS_PLATFORM_ZEROIZE_ALT
