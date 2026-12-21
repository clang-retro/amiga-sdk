# Building the sysroot

    BIN=/path/to/clang-retro/bin LLVM_SRC=/path/to/llvm \
    PICOLIBC_SRC=/path/to/picolibc ./build-sysroot.sh m68k-amigaos

builds picolibc and the builtins (with meson, ninja and cmake), and the
AmigaOS headers and `libamiga.a` (with `tools/aros-ndk.py`), into
`m68k-amigaos/include`, `m68k-amigaos/fd` and `m68k-amigaos/lib`. The
AROS headers are fetched by `tools/fetch-aros.sh` at a tested commit
(about 30 MB, headers only), or set `AROS_SRC` to an AROS checkout. Set
`NDK=NDK3.2.lha` to install the NDK's headers instead. The clang-retro
toolchain package (clang-retro/dos-sdk) runs this script.

The script then runs `build-libcxx.sh`, which builds the C++ libraries
(libc++, libc++abi and libunwind) for the 68000 from `LLVM_SRC`. It needs
CMake 3.31 or later. It builds them two times: with exceptions into
`lib/eh`, and without exceptions into `lib`. It also installs the libc++
headers into `include/c++/v1`. Set `CXX=no` to skip this step. Refer to
[C++](cxx.md).
