---
hide:
  - navigation
---

# Amiga SDK

<!-- include README.md "" -->

```sh
clang --target=m68k-amigaos -O2 hello.c -o hello
clang --target=m68k-amigaos -mcpu=68020 -O2 window.c -o window
```

## Contents of the SDK

The SDK has these parts:

- The C library. This is [picolibc](https://github.com/clang-retro/picolibc)
  with an AmigaOS layer (startup code, `malloc`, files and time). The
  compiler-rt builtins are also in the sysroot. All of these are 68000 code.
- The AmigaOS headers. These are compatible with Hyperion's NDK 3.2. They
  are made from the AROS headers, with the changes and additions of the
  SDK. Refer to [The AmigaOS headers](headers.md).
- `libamiga.a`. This library has a stub for each OS library function. It
  also has the helper functions of amiga.lib, debug.lib, ddebug.lib and
  reaction.lib.
- Examples, and scripts that run programs in vamos and FS-UAE.

You can redistribute all of the files. No file comes from the NDK. The
SDK uses the NDK only to make sure that its headers agree with the NDK.
`tools/amiga-ndk.py` can install the headers of the NDK in place of the
SDK headers. You must supply your own copy of the NDK. The script does
not download the NDK, and CI does not use the script.

<div class="grid cards" markdown>

-   :material-rocket-launch: **Write programs**

    ---

    [C programs, OS calls and the link library functions](using.md): what works as in POSIX and how to call the OS.

-   :material-file-tree: **The headers**

    ---

    [The AmigaOS headers and libamiga.a](headers.md): where they come from and how they match the NDK.

-   :material-test-tube: **Run and test**

    ---

    [vamos, FS-UAE and the test suite](testing.md), on Kickstart 1.3 to 3.1.

-   :material-download: **Get it**

    ---

    The sysroot ships in the [clang-retro toolchain package](https://clang-retro.github.io/toolchain/toolchain/), or [build it yourself](building.md).

</div>

<figure markdown>
![A picolibc program and its window on Kickstart 3.1 (A1200, FS-UAE).](images/picolibc-window-ks31-a1200.png){ width="720" }
<figcaption>A picolibc program and its window on Kickstart 3.1 (A1200, FS-UAE).</figcaption>
</figure>
