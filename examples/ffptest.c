// Exercises the FFP conversions (afp, fpa, arnd, dbf, fpbcd) and the ARexx
// variable functions of libamiga.a. Prints one line per check and "PASS"
// at the end if all of them passed. It runs in vamos: the ARexx checks
// only use messages that are not from ARexx.
#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <rexx/storage.h>
#include <rexx/errors.h>
#include <clib/alib_protos.h>

static int failed;

/* Print the result of one check and remember a failure. */
static void check(const char *what, int ok) {
  printf("%-34s %s\n", what, ok ? "ok" : "FAILED");
  if (!ok)
    failed = 1;
}

/* Return the FFP bits in f. */
static ULONG bits(FLOAT f) {
  union { FLOAT f; ULONG u; } v;
  v.f = f;
  return v.u;
}

/* Return a FLOAT that holds the FFP bits u. */
static FLOAT ffp(ULONG u) {
  union { FLOAT f; ULONG u; } v;
  v.u = u;
  return v.f;
}

/* Check that afp(s) gives the FFP bits want. */
static void check_afp(const char *s, ULONG want) {
  char what[64];
  ULONG got = bits(afp((CONST_STRPTR)s));
  snprintf(what, sizeof what, "afp(\"%s\") = %08lx", s, (unsigned long)got);
  check(what, got == want);
}

/* Check that fpa(u) gives the string want and the exponent wexp. */
static void check_fpa(ULONG u, const char *want, LONG wexp) {
  char what[64], buf[16];
  LONG e = fpa(ffp(u), (STRPTR)buf);
  snprintf(what, sizeof what, "fpa(%08lx) = %s %ld", (unsigned long)u, buf, (long)e);
  check(what, !strcmp(buf, want) && e == wexp);
}

/* Check that arnd(place) on the fpa string of u gives want. */
static void check_arnd(ULONG u, LONG place, const char *want) {
  char what[64], buf[16];
  LONG e = fpa(ffp(u), (STRPTR)buf);
  arnd(place, e, (STRPTR)buf);
  snprintf(what, sizeof what, "arnd(%ld) = %s", (long)place, buf);
  check(what, !strcmp(buf, want));
}

int main(void) {
  struct RexxMsg msg;
  STRPTR value = NULL;
  UBYTE bcd[6];

  check_afp("42", 0xA8000046);
  check_afp(".042e3", 0xA8000046);
  check_afp("+.042e+03", 0xA8000046);
  check_afp("0.000042e6", 0xA8000046);
  check_afp("420000e-4", 0xA8000046);
  check_afp("0000042.00", 0xA8000046);
  check_afp("1", 0x80000041);
  check_afp("-1", 0x800000C1);
  check_afp("0.5", 0x80000040);
  check_afp("0.1", 0xCCCCCD3D);
  check_afp("0", 0);
  check_afp("1e30", 0xFFFFFF7F);
  check_afp("1e-30", 0);

  check_fpa(0xA8000046, "+.42000000E+02", 2);
  check_fpa(0x800000C1, "-.10000000E+01", 1);
  check_fpa(0xCCCCCD3D, "+.10000000E+00", 0);
  check_fpa(0, "+.00000000E+00", 0);
  check_fpa(bits(afp((CONST_STRPTR)"3.14159265")), "+.31415927E+01", 1);
  check_fpa(bits(afp((CONST_STRPTR)"-0.00125")), "-.12500000E-02", -2);

  check_arnd(bits(afp((CONST_STRPTR)"3.14159265")), 2, "+.31400000E+01");
  check_arnd(bits(afp((CONST_STRPTR)"3.14159265")), 3, "+.31420000E+01");
  check_arnd(bits(afp((CONST_STRPTR)"9.996")), 2, "+.10000000E+02");
  check_arnd(bits(afp((CONST_STRPTR)"1234.5")), -2, "+.12000000E+04");
  check_arnd(bits(afp((CONST_STRPTR)"0.004")), 2, "+.00000000E+00");

  check("dbf(0, 42)", bits(dbf(0, 42)) == 0xA8000046);
  check("dbf(-1, 420)", bits(dbf(0xFFFF, 420)) == 0xA8000046);
  check("dbf(1, 42) negative", bits(dbf(0x10000 | 1, 42)) ==
                                    bits(afp((CONST_STRPTR)"-420")));
  check("dbf(0, 0)", bits(dbf(0, 0)) == 0);

  fpbcd(afp((CONST_STRPTR)"-0.00125"), (STRPTR)bcd);
  check("fpbcd(-0.00125)", bcd[0] == 0x12 && bcd[1] == 0x50 && bcd[2] == 0 &&
                               bcd[3] == 0 && bcd[4] == 0x02 && bcd[5] == 0xC0);
  fpbcd(afp((CONST_STRPTR)"42"), (STRPTR)bcd);
  check("fpbcd(42)", bcd[0] == 0x42 && bcd[1] == 0 && bcd[4] == 0x02 &&
                         bcd[5] == 0);

  memset(&msg, 0, sizeof msg);
  check("CheckRexxMsg(not from ARexx)", !CheckRexxMsg(&msg));
  check("GetRexxVar(not from ARexx)",
        GetRexxVar(&msg, (CONST_STRPTR)"X", &value) != 0 && value == NULL);
  check("SetRexxVar(not from ARexx)",
        SetRexxVar(&msg, (CONST_STRPTR)"X", (CONST_STRPTR)"1", 1) != 0);

  printf("%s\n", failed ? "FAIL" : "PASS");
  return failed;
}
