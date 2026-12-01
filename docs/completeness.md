# Completeness

**Completeness: 99%** (1709 of 1717 items), compared with Hyperion's
NDK 3.2.

This page tells you how we measure this value. You can do the
measurement again with one command.

## Reference

The reference is the AmigaOS 3.2 Native Developer Kit (NDK 3.2) from
Hyperion Entertainment. The SDK must be a drop-in replacement for the
NDK when you compile with clang. Thus, we compare the SDK with the NDK.

The NDK is not redistributable. This repository does not contain it,
and CI does not download it. The tools only read a copy that you
installed yourself.

## Areas and results

We count API items in four areas. One item is one header, one function
or one library base. Each item has the same weight.

| Area | Item | Supplied | Total | Percent |
| --- | --- | ---: | ---: | ---: |
| Headers | NDK C header | 223 | 223 | 100% |
| Libraries | OS library or device function | 1301 | 1301 | 100% |
| Bases | Library base in `proto/*.h` | 76 | 76 | 100% |
| Link libraries | amiga.lib, debug.lib, ddebug.lib, reaction.lib function | 109 | 117 | 93.2% |
| **Total** | | **1709** | **1717** | **99.5%** |

The README shows the total, rounded down to a full percent.

### Headers

An item is one NDK 3.2 C header. We do not count `clib/`, `proto/`,
`inline/` and `pragmas/`. The Libraries area counts the `clib/` and
`proto/` contents. The `inline/` and `pragmas/` files are for other
compilers.

A header is supplied when `tools/ndk-compare.py` finds no difference.
The tool compares the structure layouts, the field offsets, the
integer constants and the prototypes. The last full comparison found
no difference in the 223 headers.

### Libraries

An item is one function of an OS library, device or resource. This
includes the varargs forms (for example, `OpenWindowTags`). We do not
count private functions.

The list comes from `os/functions/*.def`. `tools/aros-ndk.py` makes a
prototype and a call stub in `libamiga.a` for each entry. Thus, each
entry is a supplied item. `tools/ndk-compare.py --fd-ref --fd-new`
makes sure that the names, offsets and registers are the same as in
the NDK `FD/` files.

### Bases

An item is one library base, for example `struct ExecBase *SysBase`.
A base is supplied when `proto/*.h` declares it with the same name and
type as the NDK. `tools/ndk-compare.py --protos` does this check.

### Link libraries

An item is one function that the NDK declares in these headers:

- `clib/alib_protos.h` (amiga.lib)
- `clib/debug_protos.h` (debug.lib)
- `clib/ddebug_protos.h` (ddebug.lib)
- `clib/reaction_lib_protos.h` (reaction.lib)

A function is supplied when a source file in `os/alib/` defines it. A
name that two headers declare counts one time.

These 8 functions are not supplied:

- `afp`, `arnd`, `dbf`, `fpa`, `fpbcd`: they convert Motorola FFP
  numbers. Clang does not use FFP numbers.
- `CheckRexxMsg`, `GetRexxVar`, `SetRexxVar`: the ARexx variable
  functions.

## Not counted

These parts of the NDK are not API items for a clang program. We do
not count them:

- `Include_I/`: the assembler include files. They use Motorola
  assembler syntax, which the clang assembler does not read.
- `inline/` and `pragmas/`: the GCC and SAS/C call headers. The SDK
  calls the libraries through the stubs in `libamiga.a`.
- `SFD/`: the source of the `FD/` files. The SDK writes its `fd/`
  files from `os/functions/*.def`.
- The Autodocs, the examples and the tools.

The toolchain items in [Not done yet](status.md) (for example, C++)
are not NDK API items. This value does not include them.

## Do the measurement

Use this command. It reads only this repository:

    python3 tools/completeness.py

The Headers area then uses the result of the last full
`tools/ndk-compare.py` run. This value is `HEADERS_BASELINE` in the
tool.

To count the Headers area again, give the tool your NDK and a built
sysroot:

    python3 tools/completeness.py --ndk NDK3.2 --sysroot SYSROOT

To make sure that each supplied header is also correct, run
`tools/ndk-compare.py` (refer to [The AmigaOS headers](headers.md)).
If it finds a difference, change `HEADERS_BASELINE`.

Other options:

- `--json OUT`: write the result to a JSON file.
- `--check PCT`: exit with status 1 if the total is less than `PCT`.

`tests/test_completeness.py` runs the tool in CI. The test fails if a
missing item is not in the "Not provided" list of
[The AmigaOS headers](headers.md).

## Update this page

When you add or remove an item, do these steps:

1. Run `python3 tools/completeness.py`.
2. Copy the new values into the table on this page.
3. Change the percent in `README.md` and at the top of this page.
