# Testing

- `vamos hello` (from `pip install amitools machine68k greenlet`) runs CLI
  programs without a ROM. amitools 0.10.1 needs machine68k 0.5 or later.
- `vamos -C 68020 abitest` runs `examples/abitest.c` on a 68020. Compile
  it with `-mcpu=68020 -O2`. It checks 32-bit divides: on the 68020 and
  later, clang makes `divs.l` and `divu.l` for them. A clang before
  clang-retro/llvm commit f430c45 encodes these divides incorrectly. Then
  the divide writes the remainder to `d0`, and abitest shows `FAIL`.
- `vamos -m 4096 cxx26` runs `examples/cxx26.cpp`, the C++26 test of
  libc++ (refer to [C++](cxx.md)). Compile it with
  `clang++ --config=amiga.cfg -std=c++26 -Os`. It shows `PASS` at the
  end. It needs more memory than the vamos default, thus `-m 4096`.
- `tools/fsuae-test.sh` boots a Workbench disk in FS-UAE under Xvfb with a
  host folder as `DH1:` and takes a screenshot. Kickstart ROMs and
  Workbench disks are your own and are never committed.
  With `SERIAL=/dev/pts/N` the Amiga's serial port goes to that terminal,
  where debug.lib's output appears.
- `python3 -m unittest discover -s tests` checks the stub generator and
  the LHA reader. With `AMIGA_NDK_ARCHIVE=path/to/NDK3.2.lha` (your own
  copy) it also installs the NDK headers. Nothing is downloaded.
- `python3 tools/completeness.py` counts the NDK 3.2 items that the SDK
  supplies (refer to [Completeness](completeness.md)).
- `tools/ndk-compare.py` compares the SDK's headers with an NDK you have
  (refer to [os/README.md](../os/README.md)).

The examples run in FS-UAE on Kickstart 1.3 (A500), 2.04 (A3000) and 3.1
(A500 and A1200), with Workbench 1.3, 2.x and 3.1.

<figure markdown>
![hello and abitest on Kickstart 1.3 (A500)](images/hello-abitest-ks13-a500.png)
<figcaption>hello and abitest on Kickstart 1.3 (A500).</figcaption>
</figure>
