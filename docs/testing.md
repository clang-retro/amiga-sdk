# Testing

- `vamos hello` (from `pip install amitools machine68k==0.3.0`) runs CLI
  programs without a ROM.
- `tools/fsuae-test.sh` boots a Workbench disk in FS-UAE under Xvfb with a
  host folder as `DH1:` and takes a screenshot. Kickstart ROMs and
  Workbench disks are your own and are never committed.
  With `SERIAL=/dev/pts/N` the Amiga's serial port goes to that terminal,
  where debug.lib's output appears.
- `python3 -m unittest discover -s tests` checks the stub generator and
  the LHA reader. With `AMIGA_NDK_ARCHIVE=path/to/NDK3.2.lha` (your own
  copy) it also installs the NDK headers. Nothing is downloaded.
- `python3 tools/completeness.py` counts the NDK 3.2 items that the SDK
  supplies (see [Completeness](completeness.md)).
- `tools/ndk-compare.py` compares the SDK's headers with an NDK you have
  (see [os/README.md](../os/README.md)).

The examples run in FS-UAE on Kickstart 1.3 (A500), 2.04 (A3000) and 3.1
(A500 and A1200), with Workbench 1.3, 2.x and 3.1.

<figure markdown>
![hello and abitest on Kickstart 1.3 (A500)](images/hello-abitest-ks13-a500.png)
<figcaption>hello and abitest on Kickstart 1.3 (A500).</figcaption>
</figure>
