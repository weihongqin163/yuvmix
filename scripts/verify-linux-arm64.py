#!/usr/bin/env python3
"""Check architecture, system-only dependencies, ABI baseline and C exports."""
import pathlib
import re
import subprocess
import sys

library = pathlib.Path(sys.argv[1]).resolve()

def readelf(*args):
    return subprocess.check_output(["readelf", *args, str(library)], text=True)

header = readelf("-h")
if not re.search(r"Machine:\s+AArch64", header):
    sys.exit("Expected AArch64 ELF")
dynamic = readelf("-d")
needed = re.findall(r"\(NEEDED\).*?\[(.*?)\]", dynamic)
allowed = {"libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2",
           "librt.so.1", "ld-linux-aarch64.so.1"}
unexpected = set(needed) - allowed
if unexpected:
    sys.exit(f"Unexpected dynamic dependencies: {sorted(unexpected)}")
if "(RPATH)" in dynamic or "(RUNPATH)" in dynamic:
    sys.exit("Build paths must not be embedded in the delivery library")
versions = readelf("--version-info")
glibc = sorted({tuple(map(int, v.split(".")))
                for v in re.findall(r"GLIBC_([0-9.]+)", versions)})
if not glibc or glibc[-1] > (2, 27):
    sys.exit(f"glibc baseline exceeds 2.27 or is missing: {glibc}")
if "GLIBC_PRIVATE" in versions or "GLIBCXX_" in versions or "CXXABI_" in versions:
    sys.exit("Unexpected private glibc or shared C++ ABI requirement")
symbols = readelf("--dyn-syms", "--wide")
header_path = pathlib.Path(__file__).resolve().parents[1] / "src/video/mix_yuv_c.h"
expected = set(re.findall(r"\b(yuvmix_\w+)\s*\(", header_path.read_text()))
exported = {line.split()[-1] for line in symbols.splitlines()
            if " GLOBAL " in line and " DEFAULT " in line and " UND " not in line}
if not expected or expected - exported:
    sys.exit(f"Missing C exports: {sorted(expected - exported)}")
print("Architecture: AArch64 (ARM64)")
print("Dynamic dependencies: " + ", ".join(needed))
print("Maximum required glibc: " + ".".join(map(str, glibc[-1])))
print(f"C API: {len(expected)} required exports present")
print("No external third-party or C++ runtime shared libraries required")
print("No RPATH/RUNPATH")
