/*
 * amiga.lib: the Motorola fast floating point (FFP) conversions afp, fpa,
 * arnd, dbf and fpbcd. Part of the Amiga SDK; see os/README.md.
 *
 * An FFP number is 32 bits: a 24-bit mantissa in bits 31-8 (bit 31 is
 * set, except in zero), the sign in bit 7 (1 is negative) and an excess-64
 * binary exponent in bits 6-0. Its value is mantissa / 2^24 * 2^(exp-64).
 * Zero is all zero bits. The functions take and give FFP numbers in FLOAT
 * variables, as the prototypes in clib/alib_protos.h say. The bits are
 * FFP bits, not IEEE bits: use mathffp.library to calculate with them.
 *
 * The decimal strings are the SDK's format; refer to docs/ffp.md.
 */
#include <exec/types.h>
#include <clib/alib_protos.h>

/* The number of significant digits that fpa writes. */
#define FPA_DIGITS 8

/* The largest FFP number: all mantissa bits set, exponent 127. */
#define FFP_MAX 0xffffff7fUL

/* Return the bits of an FFP number in a FLOAT. */
static ULONG ffp_bits(FLOAT f)
{
    union { FLOAT f; ULONG u; } v;

    v.f = f;
    return v.u;
}

/* Return a FLOAT that holds the FFP bits u. */
static FLOAT ffp_float(ULONG u)
{
    union { FLOAT f; ULONG u; } v;

    v.u = u;
    return v.f;
}

/* Return 10 to the power n (n >= 0) as a double. */
static double pow10(LONG n)
{
    double r = 1.0, p = 10.0;

    while (n > 0) {
        if (n & 1)
            r *= p;
        p *= p;
        n >>= 1;
    }
    return r;
}

/*
 * Convert a double to an FFP number, rounded to the nearest. A value too
 * large becomes the largest FFP number (with its sign). A value too small
 * becomes zero.
 */
static ULONG double_to_ffp(double x)
{
    ULONG sign = 0, mant;
    LONG exp = 64;

    if (x < 0) {
        sign = 0x80;
        x = -x;
    }
    if (x == 0)
        return 0;
    /* Bring x into [0.5, 1): then x = x * 2^(exp-64). */
    while (x >= 1.0) {
        x *= 0.5;
        exp++;
        if (exp > 200)
            return FFP_MAX | sign;
    }
    while (x < 0.5) {
        x *= 2.0;
        exp--;
        if (exp < -200)
            return 0;
    }
    mant = (ULONG)(x * 16777216.0 + 0.5);
    if (mant >= 0x1000000UL) {
        mant >>= 1;
        exp++;
    }
    if (exp > 127)
        return FFP_MAX | sign;
    if (exp < 0)
        return 0;
    return (mant << 8) | sign | (ULONG)exp;
}

/* Convert an FFP number to a double (no rounding is necessary). */
static double ffp_to_double(ULONG u)
{
    double x = (double)(u >> 8) / 16777216.0;
    LONG exp = (LONG)(u & 0x7f) - 64;

    if ((u >> 8) == 0)
        return 0.0;
    while (exp > 0) {
        x *= 2.0;
        exp--;
    }
    while (exp < 0) {
        x *= 0.5;
        exp++;
    }
    return (u & 0x80) ? -x : x;
}

/*
 * Convert the ASCII number at string to an FFP number. The format is
 * {sign}{digits}{.}{digits}{E{sign}{digits}}: the signs, the decimal point
 * and the exponent are optional, and the mantissa may start with the
 * decimal point. The conversion stops at the first character that is not
 * part of the number.
 */
FLOAT afp(CONST_STRPTR string)
{
    const UBYTE *s = (const UBYTE *)string;
    double m = 0.0;
    LONG dexp = 0, e = 0, ndig = 0;
    BOOL neg = FALSE, eneg = FALSE;

    if (*s == '+' || *s == '-')
        neg = (*s++ == '-');
    for (; *s >= '0' && *s <= '9'; s++) {
        if (ndig < 18) {
            m = m * 10.0 + (*s - '0');
            if (m != 0)
                ndig++;
        } else
            dexp++;
    }
    if (*s == '.') {
        for (s++; *s >= '0' && *s <= '9'; s++) {
            if (ndig < 18) {
                m = m * 10.0 + (*s - '0');
                if (m != 0)
                    ndig++;
                dexp--;
            }
        }
    }
    if (*s == 'E' || *s == 'e') {
        const UBYTE *t = s + 1;

        if (*t == '+' || *t == '-')
            eneg = (*t++ == '-');
        if (*t >= '0' && *t <= '9') {
            for (; *t >= '0' && *t <= '9'; t++)
                if (e < 1000)
                    e = e * 10 + (*t - '0');
            dexp += eneg ? -e : e;
        }
    }
    if (m != 0) {
        if (dexp > 40)
            return ffp_float(FFP_MAX | (neg ? 0x80 : 0));
        if (dexp < -60)
            return ffp_float(0);
        m = dexp >= 0 ? m * pow10(dexp) : m / pow10(-dexp);
    }
    return ffp_float(double_to_ffp(neg ? -m : m));
}

/*
 * Write the digits of an fpa string: sign, '.', FPA_DIGITS digits, 'E',
 * the exponent's sign and two exponent digits, then a NUL.
 */
static void put_fpa(STRPTR string, BOOL neg, ULONG digits, LONG exp)
{
    LONG i;

    string[0] = neg ? '-' : '+';
    string[1] = '.';
    for (i = FPA_DIGITS; i > 0; i--) {
        string[1 + i] = '0' + (char)(digits % 10);
        digits /= 10;
    }
    string[FPA_DIGITS + 2] = 'E';
    string[FPA_DIGITS + 3] = exp < 0 ? '-' : '+';
    if (exp < 0)
        exp = -exp;
    string[FPA_DIGITS + 4] = '0' + (char)(exp / 10 % 10);
    string[FPA_DIGITS + 5] = '0' + (char)(exp % 10);
    string[FPA_DIGITS + 6] = 0;
}

/*
 * Get the decimal form of the FFP number u: *digits gets FPA_DIGITS
 * significant digits (rounded) and the result is the base-ten exponent,
 * so that the value is 0.digits * 10^exponent. Zero gives 0 and 0.
 */
static LONG ffp_decimal(ULONG u, ULONG *digits)
{
    double x = ffp_to_double(u & ~0x80UL);
    LONG exp = 0;
    ULONG d;

    if (x == 0) {
        *digits = 0;
        return 0;
    }
    while (x >= 1.0) {
        x /= 10.0;
        exp++;
    }
    while (x < 0.1) {
        x *= 10.0;
        exp--;
    }
    d = (ULONG)(x * pow10(FPA_DIGITS) + 0.5);
    if (d >= 100000000UL) {
        d /= 10;
        exp++;
    }
    *digits = d;
    return exp;
}

/*
 * Convert the FFP number fnum to ASCII at string (16 bytes). The string
 * is "+.DDDDDDDDE+XX": the sign, the decimal point, eight digits, 'E' and
 * the base-ten exponent. The result is that exponent: the value is
 * 0.DDDDDDDD * 10^exponent.
 */
LONG fpa(FLOAT fnum, STRPTR string)
{
    ULONG u = ffp_bits(fnum), digits;
    LONG exp = ffp_decimal(u, &digits);

    put_fpa(string, (u & 0x80) && digits, digits, exp);
    return exp;
}

/*
 * Round the fpa string at string to place digits after the decimal point
 * of the number (place < 0 rounds to the left of the decimal point). exp
 * is the exponent that fpa returned. The string keeps the fpa format: the
 * digits after the rounding position become 0. When the rounding carries
 * into a new digit, the exponent in the string becomes one larger.
 */
VOID arnd(LONG place, LONG exp, STRPTR string)
{
    LONG keep = exp + place, i, e;
    ULONG digits = 0;
    BOOL neg = string[0] == '-';

    if (keep >= FPA_DIGITS)
        return;
    for (i = 0; i < FPA_DIGITS; i++)
        digits = digits * 10 + (ULONG)(string[2 + i] - '0');
    e = (string[FPA_DIGITS + 4] - '0') * 10 + (string[FPA_DIGITS + 5] - '0');
    if (string[FPA_DIGITS + 3] == '-')
        e = -e;
    if (keep < 0) {
        digits = 0;
    } else {
        ULONG scale = 1;

        for (i = keep; i < FPA_DIGITS; i++)
            scale *= 10;
        digits = (digits + scale / 2) / scale * scale;
        if (digits >= 100000000UL) {
            digits = 10000000UL;
            e++;
        }
    }
    if (!digits)
        e = 0;
    put_fpa(string, neg && digits, digits, e);
}

/*
 * Convert a dual-binary number to FFP. Bit 16 of exp is the sign of the
 * number (1 is negative). Bits 15-0 of exp are the base-ten exponent, a
 * signed 16-bit integer. mant is the mantissa, an unsigned integer. The
 * value is mant * 10^exponent.
 */
FLOAT dbf(ULONG exp, ULONG mant)
{
    LONG e = (WORD)(exp & 0xffff);
    double x = (double)mant;

    if (mant == 0)
        return ffp_float(0);
    if (e > 40)
        return ffp_float(FFP_MAX | ((exp & 0x10000) ? 0x80 : 0));
    if (e < -60)
        return ffp_float(0);
    x = e >= 0 ? x * pow10(e) : x / pow10(-e);
    return ffp_float(double_to_ffp((exp & 0x10000) ? -x : x));
}

/*
 * Convert the FFP number fnum to binary-coded decimal at string (6 bytes):
 * bytes 0-3 are the eight digits of fpa as packed BCD, most significant
 * first. Byte 4 is the base-ten exponent (its absolute value) as packed
 * BCD. In byte 5, bit 7 is the sign of the number and bit 6 is the sign
 * of the exponent (1 is negative); the other bits are 0.
 */
VOID fpbcd(FLOAT fnum, STRPTR string)
{
    ULONG u = ffp_bits(fnum), digits;
    LONG exp = ffp_decimal(u, &digits), i;
    UBYTE *b = (UBYTE *)string;

    for (i = 3; i >= 0; i--) {
        b[i] = (UBYTE)(digits % 10);
        digits /= 10;
        b[i] |= (UBYTE)((digits % 10) << 4);
        digits /= 10;
    }
    b[5] = 0;
    if ((u & 0x80) && (u >> 8))
        b[5] |= 0x80;
    if (exp < 0) {
        b[5] |= 0x40;
        exp = -exp;
    }
    b[4] = (UBYTE)(((exp / 10 % 10) << 4) | (exp % 10));
}
