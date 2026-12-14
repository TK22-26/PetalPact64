"""Build the Linux x86-64 hardware runtime from the same source as Windows."""
from __future__ import annotations

import argparse
import ctypes
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys

from build_core import digest, prepare, verify


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--work", type=Path, default=Path("build/linux-core-work"))
    parser.add_argument("--output", type=Path, default=Path("build/core.so"))
    parser.add_argument("--jobs", type=int, default=min(10, os.cpu_count() or 1))
    args = parser.parse_args()
    if (sys.platform != "linux" or platform.machine() not in ("x86_64", "amd64")
            or ctypes.sizeof(ctypes.c_void_p) != 8):
        parser.error("Use x86-64 Linux Python")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    work, output = args.work.resolve(), args.output.resolve()
    work.mkdir(parents=True, exist_ok=True)
    source = work / "source-native"
    prepare(source)
    flags = [
        "platform=unix", "ARCH=x86_64", "HAVE_OPENGL=0", "HAVE_PARALLEL=0",
        "HAVE_PARALLEL_RSP=0", "HAVE_THR_AL=1", "WITH_DYNAREC=",
        "CPPFLAGS=-DN64_RECOMP_DIAGNOSTICS -DSLJIT_DEBUG=0 -DSLJIT_ARGUMENT_CHECKS=1 -DSLJIT_WX_EXECUTABLE_ALLOCATOR=1",
    ]
    subprocess.run(["make", "-s", "-j", str(args.jobs), *flags], cwd=source, check=True)
    built = source / "parallel_n64_libretro.so"

    verify(built)

    output.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(built, output)
    header = source / "libretro-common" / "include" / "libretro.h"
    shutil.copyfile(header, output.with_name("libretro.h"))
    print(f"{digest(output)}  {output}")


if __name__ == "__main__":
    main()
