// Exercises the AmigaOS ABI pieces: NDK headers, OS calls through stubs and
// through register-variable inline asm (which loads d2/d3/a6), locals that
// live across those calls, globals in data and bss hunks, struct return and
// pointer returns, and 32-bit divides.
#include <exec/types.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>

static inline LONG InlineWrite(BPTR fh, APTR buf, LONG len) {
  register LONG _r __asm("d0");
  register struct Library *_b __asm("a6") = (struct Library *)DOSBase;
  register BPTR _d1 __asm("d1") = fh;
  register APTR _d2 __asm("d2") = buf;
  register LONG _d3 __asm("d3") = len;
  __asm volatile("jsr (-48,%%a6)"
                 : "=r"(_r), "+r"(_d1)
                 : "r"(_b), "r"(_d2), "r"(_d3)
                 : "a0", "a1", "cc", "memory");
  return _r;
}

static long slen(const char *s) {
  long n = 0;
  while (s[n])
    ++n;
  return n;
}

static void say(const char *s) { InlineWrite(Output(), (APTR)s, slen(s)); }

static void hex(unsigned long v) {
  char b[11];
  b[0] = '$';
  for (int i = 0; i < 8; ++i)
    b[1 + i] = "0123456789ABCDEF"[(v >> (28 - 4 * i)) & 15];
  b[9] = '\n';
  b[10] = 0;
  say(b);
}

struct Big { long a, b, c, d; };
static struct Big __attribute__((noinline)) makeBig(long x) {
  struct Big r = {x, x * 2, x * 3, x * 4};
  return r;
}

// Splits a count of seconds into hours, minutes and seconds as HHMMSS. On
// the 68020 and later, clang makes 32-bit divides (divs.l and divu.l) with
// the quotient in a register that is not d0. Before clang-retro/llvm PR 86,
// the encoding of these divides also wrote the remainder to d0.
static long __attribute__((noinline)) hms(long t, long h, long m) {
  long hr = t / h, rest = t - hr * h, mn = rest / m;
  return hr * 10000 + mn * 100 + (rest - mn * m);
}

// The unsigned version of hms.
static unsigned long __attribute__((noinline))
uhms(unsigned long t, unsigned long h, unsigned long m) {
  unsigned long hr = t / h, rest = t - hr * h, mn = rest / m;
  return hr * 10000 + mn * 100 + (rest - mn * m);
}

volatile long vsec = 4000, vhour = 3600, vmin = 60; // the compiler cannot see these

int counter = 5;       // data hunk
static char buffer[64]; // bss hunk
const char *names[] = {"zero", "one", "two"}; // data with relocations

int main(int argc, char **argv) {
  long locals[4] = {11, 22, 33, 44};
  int ok = 1;
  say("ABI test\n");
  for (int i = 0; i < 3; ++i) {
    say(names[i]);
    say("\n");
    // The inline call sets d2, d3 and a6; the frame (a5) and these locals
    // must survive it.
    if (locals[i] != 11 * (i + 1))
      ok = 0;
  }
  struct Big b = makeBig(7);
  if (b.a != 7 || b.b != 14 || b.c != 21 || b.d != 28)
    ok = 0;
  for (int i = 0; i < 63; ++i)
    buffer[i] = 'a' + i % 26;
  if (buffer[30] != 'e')
    ok = 0;
  if (hms(vsec, vhour, vmin) != 10640 || uhms(vsec, vhour, vmin) != 10640) {
    say("divide: ");
    hex(hms(vsec, vhour, vmin));
    ok = 0;
  }
  counter += argc;
  struct Library *lib = OpenLibrary((STRPTR) "dos.library", 0);
  if (lib != (struct Library *)DOSBase)
    ok = 0;
  CloseLibrary(lib);
  say("SysBase version: ");
  hex(SysBase->LibNode.lib_Version);
  say(ok ? "PASS\n" : "FAIL\n");
  return ok ? 0 : 10;
}
