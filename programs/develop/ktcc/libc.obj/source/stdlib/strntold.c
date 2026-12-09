/* Copyright (C) 1994 DJ Delorie, see COPYING.DJ for details */
#include <stddef.h>
#include <stdint.h>

#ifndef unconst
#define unconst(__v, __t) __extension__({union { const __t __cp; __t __p; } __q; __q.__cp = __v; __q.__p; })
#endif

/* Largest exactly representable power of ten: 10^k = 2^k * 5^k is exact
   while 5^k fits the mantissa, 5^27 < 2^64 (80-bit), 5^22 < 2^53 (double) */
#define EXACT_POW10_MAX (sizeof(long double) > sizeof(double) ? 27 : 22)
/* The written exponent saturates here, far above any input length */
#define EXPONENT_MAX    100000000
/* Beyond 10^5000 any result overflows or underflows */
#define SCALE_MAX       5000

static long double pow10_exact(int e)
{
    long double p = 1.0L;

    while (e--)
        p *= 10.0L;
    return p;
}

/* While the significant digits fit the long double mantissa and the
   exponent is within EXACT_POW10_MAX, the result is one multiplication or
   division of two exact numbers, so it is correctly rounded as long double.
   strtod and strtof round it once more, which can miss by one in the last
   bit. */
long double strntold(const char* s, char** sret, size_t n)
{
    uint64_t mant = 0; /* significant digits */
    int e = 0;         /* decimal exponent of mant */
    int sign = 1;
    int flags = 0;
    long double r, big;
    const char* start = s; /* original ptr; endptr on no conversion (per strtod) */

    while (((*s == ' ') || (*s == '\t')) && n) {
        s++;
        n--;
    }

    if (n) {
        if (*s == '+') {
            s++;
            n--;
        } else if (*s == '-') {
            sign = -1;
            s++;
            n--;
        }
    }

    while ((*s >= '0') && (*s <= '9') && n) {
        flags |= 1;
        if (mant <= (UINT64_MAX - 9) / 10)
            mant = mant * 10 + (*s - '0');
        else
            e++;
        s++;
        n--;
    }

    if (*s == '.' && n) {
        s++;
        n--;

        while ((*s >= '0') && (*s <= '9') && n) {
            flags |= 2;
            if (mant <= (UINT64_MAX - 9) / 10) {
                mant = mant * 10 + (*s - '0');
                e--;
            }
            s++;
            n--;
        }
    }

    if (flags == 0) {
        if (sret)
            *sret = unconst(start, char*);
        return 0;
    }

    if (((*s == 'e') || (*s == 'E')) && n) {
        const char* exp_pos = s; /* rewind here if the exponent is malformed */
        int esign = 1;
        int expo = 0;

        s++;
        n--;
        if ((*s == '+') && n) {
            s++;
            n--;
        } else if ((*s == '-') && n) {
            esign = -1;
            s++;
            n--;
        }

        if ((*s < '0') || (*s > '9') || !n) {
            s = exp_pos;
        } else {
            while ((*s >= '0') && (*s <= '9') && n) {
                if (expo < EXPONENT_MAX)
                    expo = expo * 10 + (*s - '0');
                s++;
                n--;
            }
            e += esign * expo;
        }
    }

    if (e > SCALE_MAX)
        e = SCALE_MAX;
    else if (e < -SCALE_MAX)
        e = -SCALE_MAX;

    r = mant;
    big = pow10_exact(EXACT_POW10_MAX);
    while (e > EXACT_POW10_MAX) {
        r *= big;
        e -= EXACT_POW10_MAX;
    }
    while (e < -EXACT_POW10_MAX) {
        r /= big;
        e += EXACT_POW10_MAX;
    }
    if (e >= 0)
        r *= pow10_exact(e);
    else
        r /= pow10_exact(-e);

    if (sret)
        *sret = unconst(s, char*);
    return r * sign;
}
