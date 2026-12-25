/*
 * mbedtls_os2.c - entropy source and clock for mbedTLS on OS/2
 *
 * OS/2 has no system random generator.  Every poll mixes, through SHA-512:
 *   - RDRAND, when the CPU has it
 *   - a RANDOM.SYS style device (/dev/urandom$, /dev/random$), when installed
 *   - CPU cycle-counter jitter across memory walks and scheduler round trips
 * The jitter is always collected.  When it is the only source, far more of it
 * is taken.
 */
#define INCL_DOSPROCESS
#define INCL_DOSMISC
#define INCL_DOSPROFILE
#include <os2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/timeb.h>
#include "mbedtls/build_info.h"
#include "mbedtls/sha512.h"
#include "mbedtls/entropy.h"
#include "mbedtls/platform_time.h"
#include "mbedtls/platform_util.h"

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen);

extern unsigned long rdtsc_lo(void);
#pragma aux rdtsc_lo = ".586" "rdtsc" value [eax] modify [edx];

extern unsigned long cpuid1_ecx(void);
#pragma aux cpuid1_ecx = ".586" "mov eax,1" "cpuid" value [ecx] modify [eax ebx edx];

/* rdrand eax; setc -> returns 1 on success, value stored at [edi] */
extern int rdrand32(unsigned long *out);
#pragma aux rdrand32 = \
    0x0F 0xC7 0xF0      /* rdrand eax */ \
    0x0F 0x92 0xC1      /* setc cl    */ \
    0x89 0x07           /* mov [edi],eax */ \
    0x0F 0xB6 0xC1      /* movzx eax,cl */ \
    parm [edi] value [eax] modify [ecx];

static unsigned char walk[65536];

static size_t
from_rdrand(unsigned char *buf, size_t len)
{
    size_t n = 0;
    unsigned long prev = 0, v = 0;
    if (!(cpuid1_ecx() & (1UL << 30)))
    {
        return 0;
    }
    while (n + 4 <= len)
    {
        int tries = 10;
        while (tries && !rdrand32(&v))
        {
            --tries;
        }
        /* some CPUs return a constant after a bad resume; distrust repeats */
        if (!tries || (n && v == prev))
        {
            return 0;
        }
        memcpy(buf + n, &v, 4);
        prev = v;
        n += 4;
    }
    return n;
}

static size_t
from_device(unsigned char *buf, size_t len)
{
    static const char *const names[] = { "/dev/urandom$", "/dev/random$", "/dev/urandom" };
    int i;
    for (i = 0; i < 3; ++i)
    {
        FILE *f = fopen(names[i], "rb");
        if (f)
        {
            size_t n;
            setvbuf(f, NULL, _IONBF, 0);
            n = fread(buf, 1, len, f);
            fclose(f);
            if (n == len)
            {
                return n;
            }
        }
    }
    return 0;
}

static int
add_jitter(mbedtls_sha512_context *h, unsigned rounds, unsigned sleeps)
{
    unsigned i, j, idx = 0;
    unsigned long t[64];
    int ret = 0;
    for (i = 0; i < rounds && !ret; ++i)
    {
        for (j = 0; j < 64; ++j)
        {
            unsigned k;
            for (k = 0; k < 32; ++k)
            {
                idx = (idx * 1103515245u + 12345u + walk[idx & 0xffff]) & 0x7fffffff;
                walk[idx & 0xffff] += (unsigned char)idx;
            }
            if ((j & 7) == 0)
            {
                DosSleep(0);
            }
            t[j] = rdtsc_lo();
            idx ^= t[j];
        }
        ret = mbedtls_sha512_update(h, (unsigned char *)t, sizeof(t));
    }
    for (i = 0; i < sleeps && !ret; ++i)
    {
        DosSleep(1);
        t[0] = rdtsc_lo();
        ret = mbedtls_sha512_update(h, (unsigned char *)t, sizeof(t[0]));
    }
    mbedtls_platform_zeroize(t, sizeof(t));
    return ret;
}

int
mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    static uint32_t counter;
    unsigned char seed[64], out[64];
    mbedtls_sha512_context h;
    size_t good = 0, n;
    int ret;
    struct
    {
        QWORD tmr;
        ULONG sys[QSV_MAX];
        struct timeb now;
        PTIB tib;
        PPIB pib;
        ULONG pid;
        uint32_t counter;
    } mix;
    (void)data;

    *olen = 0;
    mbedtls_sha512_init(&h);
    ret = mbedtls_sha512_starts(&h, 0);
    if (!ret && (n = from_rdrand(seed, sizeof(seed))) != 0)
    {
        ret = mbedtls_sha512_update(&h, seed, n);
        good += n;
    }
    if (!ret && (n = from_device(seed, sizeof(seed))) != 0)
    {
        ret = mbedtls_sha512_update(&h, seed, n);
        good += n;
    }

    memset(&mix, 0, sizeof(mix));
    DosTmrQueryTime(&mix.tmr);
    DosQuerySysInfo(1, QSV_MAX, mix.sys, sizeof(mix.sys));
    ftime(&mix.now);
    DosGetInfoBlocks(&mix.tib, &mix.pib);
    mix.pid = mix.pib ? mix.pib->pib_ulpid : 0;
    mix.counter = ++counter;
    if (!ret)
    {
        ret = mbedtls_sha512_update(&h, (unsigned char *)&mix, sizeof(mix));
    }
    if (!ret)
    {
        ret = good ? add_jitter(&h, 4, 0) : add_jitter(&h, 128, 32);
    }
    if (!ret)
    {
        ret = mbedtls_sha512_finish(&h, out);
    }
    if (!ret)
    {
        *olen = len < sizeof(out) ? len : sizeof(out);
        memcpy(output, out, *olen);
    }
    mbedtls_sha512_free(&h);
    mbedtls_platform_zeroize(seed, sizeof(seed));
    mbedtls_platform_zeroize(out, sizeof(out));
    mbedtls_platform_zeroize(&mix, sizeof(mix));
    return ret ? MBEDTLS_ERR_ENTROPY_SOURCE_FAILED : 0;
}

mbedtls_ms_time_t
mbedtls_ms_time(void)
{
    struct timeb t;
    ftime(&t);
    return (mbedtls_ms_time_t)t.time * 1000 + t.millitm;
}

/* Wipe secrets; volatile keeps the optimizer from dropping the writes. */
void
mbedtls_platform_zeroize(void *buf, size_t len)
{
    volatile unsigned char *p = buf;
    while (len--)
    {
        *p++ = 0;
    }
}
