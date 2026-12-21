# amiga-sdk

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: AmigaOS](https://clang-retro.github.io/assets/brand/badges/amiga.svg)](https://clang-retro.github.io/amiga-sdk/)

The Amiga SDK lets you make classic AmigaOS programs with clang from
[clang-retro/llvm](https://github.com/clang-retro/llvm). The programs
operate on Kickstart 1.3 to 3.x and on all 68k CPUs. The SDK has a C
library, the C++ library (C++26, with exceptions), the AmigaOS headers and
stubs for the OS libraries. You can
redistribute all of its files.

Completeness: 100% ([how we measure it](docs/completeness.md))

## Quick start

Install the compiler and the AmigaOS sysroot with one command
(Linux x86_64):

```sh
curl -fsSL https://clang-retro.github.io/install.sh | sh -s -- amiga
export PATH="$HOME/.local/opt/clang-retro/bin:$PATH"
clang --config=amiga.cfg -O2 hello.c -o hello
```

Or use the Docker image (any host that runs Docker):

```sh
docker run --rm -v "$PWD:/src" ghcr.io/clang-retro/amiga clang -O2 hello.c -o hello
```

Refer to [Installing](docs/install.md) for all of the options, and to
[Building](docs/building.md) to build the sysroot yourself.

To start a CMake project, use the [CMake template](https://github.com/clang-retro/cmake-template):

```sh
cmake -B build -DCLANG_RETRO_TARGET=amiga
cmake --build build
```

Refer to [Start a CMake project](docs/cmake.md).

## Documentation

- [Installing](docs/install.md)
- [Using the SDK](docs/using.md)
- [C++](docs/cxx.md)
- [The AmigaOS headers](os/README.md)
- [Building the sysroot](docs/building.md)
- [Testing](docs/testing.md)
- [Completeness](docs/completeness.md)
- [Not done yet](docs/status.md)
- [Documentation site](https://clang-retro.github.io/amiga-sdk/)

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project.
Refer to [LICENSE](LICENSE) and [docs/license.md](docs/license.md).
