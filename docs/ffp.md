# FFP and ARexx functions

This page tells you about the amiga.lib FFP conversions and the ARexx
variable functions in `libamiga.a`. `examples/ffptest.c` tests them.

## FFP numbers

An FFP (Motorola fast floating point) number has 32 bits:

| Bits | Contents |
| --- | --- |
| 31-8 | Mantissa (24 bits). Bit 31 is 1, but not in zero. |
| 7 | Sign. 1 is negative. |
| 6-0 | Binary exponent, excess 64. |

The value is mantissa / 2^24 * 2^(exponent - 64). Zero has all bits 0.
For example, 1.0 is `$80000041` and 0.1 is `$CCCCCD3D`.

The prototypes use `FLOAT` for FFP numbers. The bits in the `FLOAT` are
FFP bits, not IEEE bits. Do not calculate with them in C. Use
mathffp.library, or convert them to and from text with the functions
below.

The NDK does not give the string formats of `fpa`, `arnd` and `fpbcd`.
The SDK uses the formats on this page.

## afp

`FLOAT afp(CONST_STRPTR string)`

Converts text to an FFP number. The text format is
`{sign}{digits}{.}{digits}{E{sign}{digits}}`. The signs, the decimal
point and the exponent are optional. The text can start with the
decimal point. The conversion stops at the first character that is not
part of the number.

The result is rounded to the nearest FFP number. A value that is too
large becomes the largest FFP number, with the same sign. A value that
is too small becomes zero.

## fpa

`LONG fpa(FLOAT fnum, STRPTR string)`

Converts an FFP number to text. `string` must have space for 16 bytes.
The text has this format, with a NUL at the end (15 bytes):

    +.DDDDDDDDE+XX

- The sign of the number (`+` or `-`).
- A decimal point and 8 digits, rounded.
- `E`, the sign of the exponent and 2 exponent digits.

The result is the base-ten exponent. The value is
0.DDDDDDDD * 10^exponent. Zero gives `+.00000000E+00` and 0.

## arnd

`VOID arnd(LONG place, LONG exp, STRPTR string)`

Rounds text from `fpa`. `exp` is the result of `fpa`. `place` is the
number of digits after the decimal point of the value to keep. A
negative `place` rounds to the left of the decimal point.

The text keeps the `fpa` format. The digits after the rounding position
become 0. If the rounding adds a digit (for example, 9.996 to 10.00),
the exponent in the text becomes one larger. If no digit stays, the
text becomes `+.00000000E+00`.

## dbf

`FLOAT dbf(ULONG exp, ULONG mant)`

Converts a dual-binary number to an FFP number:

- Bit 16 of `exp` is the sign of the number. 1 is negative.
- Bits 15-0 of `exp` are the base-ten exponent, a signed 16-bit
  integer.
- `mant` is the mantissa, an unsigned integer.

The value is mant * 10^exponent, rounded as `afp` does.

## fpbcd

`VOID fpbcd(FLOAT fnum, STRPTR string)`

Converts an FFP number to binary-coded decimal. `string` must have
space for 6 bytes:

| Byte | Contents |
| --- | --- |
| 0-3 | The 8 digits of `fpa`, as packed BCD. The first digit is in the high half of byte 0. |
| 4 | The absolute value of the base-ten exponent, as packed BCD. |
| 5 | Bit 7: the sign of the number. Bit 6: the sign of the exponent. 1 is negative. The other bits are 0. |

## ARexx variables

`CheckRexxMsg`, `GetRexxVar` and `SetRexxVar` open rexxsyslib.library
when you call them. The program does not have to open it.

- `CheckRexxMsg` gives TRUE when the message is from ARexx. It checks
  that the message is a RexxMsg, that `rm_LibBase` is the
  rexxsyslib.library base, and that `rm_TaskBlock` is not NULL. It
  operates with all versions of rexxsyslib.library.
- `GetRexxVar` and `SetRexxVar` use `GetRexxVarFromMsg` and
  `SetRexxVarFromMsg` of rexxsyslib.library. These functions are
  available from V45 (AmigaOS 3.9, 3.1.4 and 3.2). With an older
  rexxsyslib.library, the two functions return error 14 ("required
  library not found").

Error codes:

| Code | Meaning |
| --- | --- |
| 0 | Success. |
| 3 | Not sufficient memory. |
| 9 | The value is longer than 65535 characters. |
| 10 | The message is not from ARexx. |
| 14 | rexxsyslib.library is not available, or is older than V45. |

Other codes come from rexxsyslib.library.

Limits:

- `GetRexxVar` gives a pointer to a buffer in `libamiga.a`. Do not
  change the value. The value stays valid until the next `GetRexxVar`
  call. A value longer than 255 characters gives an error.
- `SetRexxVar` copies the value and adds a NUL. The value ends at its
  first NUL character.

`examples/ffptest.c` tests only messages that are not from ARexx,
because vamos has no ARexx. To test with ARexx, run a program that has
an ARexx port on AmigaOS 3.9 or later.
