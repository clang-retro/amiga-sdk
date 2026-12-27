# amiga-sdk

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: AmigaOS](https://clang-retro.github.io/assets/brand/badges/amiga.svg)](https://clang-retro.github.io/amiga-sdk/)

The Amiga SDK lets you make classic AmigaOS programs with clang from
[clang-retro/llvm](https://github.com/clang-retro/llvm). The programs
operate on Kickstart 1.3 to 3.x and on all 68k CPUs. The SDK has a C
library, the C++ library, the AmigaOS headers and stubs for the OS
libraries. You can redistribute all of its files.

Completeness: 100% ([how we measure it](docs/completeness.md))

## Get started

- [Install the compiler and the SDK](docs/install.md). One command
  installs them on Linux. A Docker image is also available.
- [Start a CMake project](docs/cmake.md).
- [Build the sysroot yourself](docs/building.md).

## Documentation

- [Using the SDK](docs/using.md)
- [C++](docs/cxx.md)
- [The AmigaOS headers](os/README.md)
- [Testing](docs/testing.md)
- [Completeness](docs/completeness.md)
- [Not done yet](docs/status.md)
- [Documentation site](https://clang-retro.github.io/amiga-sdk/)

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project. Refer to [LICENSE](LICENSE) and [docs/license.md](docs/license.md).
