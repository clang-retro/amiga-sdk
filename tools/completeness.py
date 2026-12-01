#!/usr/bin/env python3
"""Measure how complete the SDK is, compared with Hyperion's NDK 3.2.

    completeness.py [--ndk NDK_DIR --sysroot SYSROOT] [--json OUT] [--check PCT]

The method is in docs/completeness.md. The tool counts API items in four
areas and gives the percentage of the items that the SDK supplies:

  headers   the C headers of the NDK (not clib/, proto/, inline/, pragmas/);
  libraries the OS library and device functions (os/functions/*.def);
  linklibs  the link library functions that the NDK declares in
            clib/{alib,debug,ddebug,reaction_lib}_protos.h;
  bases     the library bases that proto/*.h declares.

Without --ndk, the tool reads only this repository. The headers area then
uses the result of the last tools/ndk-compare.py run (HEADERS_BASELINE).
With --ndk (your own NDK 3.2, never stored here) and --sysroot (a built
sysroot), the tool counts the headers area again from the two trees.
The tool reads the NDK only to count names. It copies nothing from it.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.path.dirname(HERE)

# The result of the last full tools/ndk-compare.py run (os/README.md): the
# NDK 3.2 headers that it compares, and the headers with no difference.
HEADERS_BASELINE = {"total": 223, "done": 223}

# The link libraries of the NDK and the prototype headers that declare them.
LINK_PROTOS = ["alib_protos.h", "debug_protos.h", "ddebug_protos.h",
               "reaction_lib_protos.h"]

# Directories of an include tree that are not counted as headers. The clib/
# and proto/ files come from the function tables (the libraries area). The
# inline/ and pragmas/ files are for other compilers.
SKIP_DIRS = ("clib/", "proto/", "inline/", "pragma/", "pragmas/", "aros/")

DECL_RE = re.compile(r"^[A-Za-z_][\w\s\*]*?\b(\w+)\s*\([^;{]*\)\s*;", re.M)
C_DEF_RE = re.compile(r"^[A-Za-z_][\w\s\*]*?\b(\w+)\s*\([^;{]*\)\s*\{", re.M)
ASM_GLOBL_RE = re.compile(r"^\s*\.globl\s+(.+)$", re.M)
# A .globl line in a C string (top-level asm in a C file).
STR_GLOBL_RE = re.compile(r"\"\s*\.globl\s+([^\"\\\\]+)")
# A C declaration that makes a name another name of a function.
ALIAS_RE = re.compile(r"\b(\w+)\s*\([^;{]*\)\s*__attribute__\s*\(\(\s*alias\b")


def strip_comments(text):
    """Remove C block comments and line comments from the text."""
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def read_defs():
    """Read os/functions/*.def. Return {library: [function names]}.

    Each function entry gets a call stub in libamiga.a (tools/aros-ndk.py
    makes one for each entry), so each entry is a supplied function.
    """
    sys.path.insert(0, HERE)
    import importlib
    aros_ndk = importlib.import_module("aros-ndk")
    d = os.path.join(SDK, "os", "functions")
    out = {}
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".def"):
            lib = aros_ndk.read_def(os.path.join(d, fn))
            out[lib["name"]] = [f["name"] for f in lib["funcs"]
                                if "Private" not in f["name"]]
    return out


def declared_functions(path):
    """Return the names of the functions that a prototype header declares."""
    with open(path, encoding="latin-1") as f:
        text = strip_comments(f.read())
    text = re.sub(r"^\s*#.*$", "", text, flags=re.M)
    return sorted(set(DECL_RE.findall(text)))


def defined_functions():
    """Return the names of the functions that os/alib defines (C and asm)."""
    d = os.path.join(SDK, "os", "alib")
    names = set()
    for fn in sorted(os.listdir(d)):
        with open(os.path.join(d, fn), encoding="latin-1") as f:
            text = f.read()
        if fn.endswith(".c"):
            for m in STR_GLOBL_RE.findall(text):
                names.update(n.strip() for n in m.split(",") if n.strip())
            names.update(ALIAS_RE.findall(text))
            text = strip_comments(text)
            text = re.sub(r"^\s*#.*$", "", text, flags=re.M)
            names.update(n for n in C_DEF_RE.findall(text)
                         if not re.search(r"\bstatic\b[^;{]*\b%s\s*\(" % n, text))
        elif fn.endswith(".S"):
            for m in ASM_GLOBL_RE.findall(strip_comments(text)):
                names.update(n.strip() for n in m.split(",") if n.strip())
    return names


def link_libraries():
    """Return {header: (declared names, missing names)} for the link libraries."""
    have = defined_functions()
    out = {}
    for h in LINK_PROTOS:
        decl = declared_functions(os.path.join(SDK, "os", "include", "clib", h))
        out[h] = (decl, [n for n in decl if n not in have])
    return out


def library_bases(defs):
    """Return (total, done) for the library bases: one for each table with a base."""
    d = os.path.join(SDK, "os", "functions")
    total = 0
    for fn in sorted(os.listdir(d)):
        if not fn.endswith(".def"):
            continue
        with open(os.path.join(d, fn)) as f:
            text = f.read()
        if re.search(r"^base\s+\w+", text, re.M) and not re.search(r"^nobase", text, re.M):
            total += 1
    return total, total


def header_list(root):
    """Return the counted headers of an include tree, as relative paths."""
    out = []
    for dp, _, fns in os.walk(root):
        for fn in fns:
            if fn.endswith(".h"):
                rel = os.path.relpath(os.path.join(dp, fn), root).replace(os.sep, "/")
                if not rel.startswith(SKIP_DIRS):
                    out.append(rel)
    return sorted(out)


def headers_area(args):
    """Return (total, done, missing) for the headers area."""
    if not args.ndk:
        b = HEADERS_BASELINE
        return b["total"], b["done"], []
    ref_root = args.ndk
    for sub in ("Include_H", "include_h", "include"):
        if os.path.isdir(os.path.join(args.ndk, sub)):
            ref_root = os.path.join(args.ndk, sub)
            break
    ref = header_list(ref_root)
    new = set(header_list(os.path.join(args.sysroot, "include")))
    missing = [h for h in ref if h not in new]
    return len(ref), len(ref) - len(missing), missing


def measure(args):
    """Count every area. Return a dict with the areas and the total."""
    defs = read_defs()
    lib_total = sum(len(v) for v in defs.values())
    areas = {}
    h_total, h_done, h_missing = headers_area(args)
    areas["headers"] = {"total": h_total, "done": h_done, "missing": h_missing}
    areas["libraries"] = {"total": lib_total, "done": lib_total, "missing": [],
                          "count": len(defs)}
    b_total, b_done = library_bases(defs)
    areas["bases"] = {"total": b_total, "done": b_done, "missing": []}
    # A name that two headers declare (cmpstrexec) counts one time.
    ll_all, ll_missing = set(), set()
    per = {}
    for h, (decl, miss) in link_libraries().items():
        ll_all.update(decl)
        ll_missing.update(miss)
        per[h] = {"total": len(decl), "done": len(decl) - len(miss), "missing": miss}
    areas["linklibs"] = {"total": len(ll_all), "done": len(ll_all) - len(ll_missing),
                         "missing": sorted(ll_missing), "headers": per}
    total = sum(a["total"] for a in areas.values())
    done = sum(a["done"] for a in areas.values())
    return {"reference": "NDK 3.2", "areas": areas, "total": total, "done": done,
            "percent": 100.0 * done / total if total else 0.0}


def pct(done, total):
    """Format done/total as a percentage with one decimal."""
    return "%.1f%%" % (100.0 * done / total if total else 0.0)


def main():
    """Parse the arguments, measure, print the report, and write the JSON."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ndk", help="your own NDK 3.2 folder (read only)")
    ap.add_argument("--sysroot", help="a built sysroot (needed with --ndk)")
    ap.add_argument("--json", help="write the result to this file")
    ap.add_argument("--check", type=float,
                    help="exit 1 if the total is below this percentage")
    args = ap.parse_args()
    if args.ndk and not args.sysroot:
        ap.error("--ndk needs --sysroot")
    r = measure(args)
    print("Completeness against %s" % r["reference"])
    for name, a in r["areas"].items():
        print("  %-10s %5d / %-5d %s" % (name, a["done"], a["total"],
                                         pct(a["done"], a["total"])))
        for m in a["missing"]:
            print("      missing: %s" % m)
    print("  %-10s %5d / %-5d %s" % ("total", r["done"], r["total"],
                                     pct(r["done"], r["total"])))
    if args.json:
        with open(args.json, "w") as f:
            json.dump(r, f, indent=1)
    if args.check is not None and r["percent"] < args.check:
        sys.exit(1)


if __name__ == "__main__":
    main()
