"""Build the pinned Windows x64 hardware runtime without a game image."""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

SOURCE = "https://github.com/libretro/parallel-n64.git"
REVISION = "df52ac47ba39cc9708ce493cd046950d8a51c886"
PATCHED_TREE = "4739b059f32810943020bd1f972862ec19a686df"
PATCH = Path(__file__).resolve().with_name("native-dispatch.patch")
KIT_NAME = "w64devkit-x64-2.12.0.7z.exe"
KIT_URL = "https://github.com/skeeto/w64devkit/releases/download/v2.12.0/" + KIT_NAME
KIT_HASH = "1d4842404cc394b15e49978707e8995c8ba29da366bcd2c34561381ddd556d5e"


def digest(path: Path) -> str:
    sha = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            sha.update(block)
    return sha.hexdigest()


def toolchain(work: Path, existing: Path | None) -> Path:
    kit = existing.resolve() if existing else work / "w64devkit"
    if not existing and not kit.exists():
        archive = work / KIT_NAME
        if not archive.exists():
            subprocess.run(["curl.exe", "-fLsS", "--retry", "3", "-o", archive, KIT_URL],
                           check=True)
        if digest(archive) != KIT_HASH:
            raise SystemExit(f"w64devkit checksum mismatch at {archive}")
        subprocess.run([archive, "-y"], cwd=work, check=True,
                       creationflags=subprocess.CREATE_NO_WINDOW)
    if (kit / "VERSION.txt").read_text().strip() != "2.12.0":
        raise SystemExit(f"Expected w64devkit 2.12.0 at {kit}")
    return kit / "bin"


def cartridge_audio(source: Path) -> None:
    # Replace the upstream lookup table before compilation. Its contents
    # come from the verified cartridge in retro_load_game at run time.
    audio = source / "mupen64plus-rsp-hle/src/audio.c"
    header = audio.with_suffix(".h")
    text = audio.read_text(encoding="utf-8")
    start = text.index("const int16_t RESAMPLE_LUT[64 * 4] = {")
    end = text.index("};", start) + 2
    text = text[:start] + "int16_t RESAMPLE_LUT[64 * 4];" + text[end:]
    audio.write_text(text, encoding="utf-8", newline="\n")
    decl = header.read_text(encoding="utf-8").replace("extern const int16_t RESAMPLE_LUT",
                                                     "extern int16_t RESAMPLE_LUT")
    header.write_text(decl, encoding="utf-8", newline="\n")


def prepare_compiler(work: Path) -> None:
    dest = work / "petal"
    dest.mkdir(exist_ok=True)
    repo = dest / "sljit"
    revision = "f6326087b3404efb07c6d3deed97b3c3b8098c0c"
    if not repo.exists():
        with tempfile.TemporaryDirectory(dir=work) as staging:
            checkout = Path(staging) / "sljit"
            subprocess.run(["git", "init", "-q", checkout], check=True)
            subprocess.run(["git", "-C", checkout, "config", "core.autocrlf", "false"], check=True)
            subprocess.run(["git", "-C", checkout, "fetch", "-q", "--depth=1",
                            "https://github.com/zherczeg/sljit.git", revision], check=True)
            subprocess.run(["git", "-C", checkout, "checkout", "-q", "--detach", revision], check=True)
            checkout.rename(repo)
    head = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True)
    if head.strip() != revision:
        raise ValueError("Unexpected SLJIT revision")
    subprocess.run(["git", "-C", repo, "diff", "--quiet", "HEAD"], check=True)
    for name in ("program.c", "services.h"):
        src = PATCH.with_name(name)
        if not (dest / name).is_file() or digest(src) != digest(dest / name):
            shutil.copyfile(src, dest / name)


def prepare(source: Path) -> None:
    prepare_compiler(source.parent)
    def git(*args: str) -> str:
        return subprocess.check_output(["git", *args], cwd=source, text=True).strip()

    if not source.exists():
        source.mkdir()
        git("init", "--quiet")
        git("config", "--local", "core.autocrlf", "false")
        git("fetch", "--quiet", "--depth=1", SOURCE, REVISION)
        git("checkout", "--quiet", "--detach", REVISION)
        subprocess.run(["git", "apply", "--index", "-"], cwd=source, check=True,
                       input=PATCH.read_bytes().replace(b"\r\n", b"\n"))
        cartridge_audio(source)
        git("add", "mupen64plus-rsp-hle/src/audio.c", "mupen64plus-rsp-hle/src/audio.h")
    if (git("rev-parse", "HEAD") != REVISION or git("write-tree") != PATCHED_TREE
            or git("diff", "--name-only") or git("ls-files", "--others", "--exclude-standard")):
        raise SystemExit(f"Unexpected source changes in {source}. Use a fresh --work directory.")


def verify(dll: Path) -> None:
    runtime = ctypes.CDLL(str(dll))
    if runtime.retro_api_version() != 1:
        raise RuntimeError("Incompatible libretro API")
    for symbol in ("retro_load_game", "retro_run", "retro_unload_game",
                   "n64_prepare", "n64_program_error", "n64_release", "n64_before_graphics"):
        getattr(runtime, symbol)
    for name in ("n64_recomp_blocks", "n64_recomp_instructions"):
        fn = getattr(runtime, name)
        fn.restype = ctypes.c_uint64
        if fn() != 0:
            raise RuntimeError(f"{name} did not reset")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--work", type=Path, default=Path("build/core-work"))
    parser.add_argument("--output", type=Path, default=Path("build/core.dll"))
    parser.add_argument("--toolchain", type=Path, help="Existing w64devkit 2.12.0 root")
    parser.add_argument("--jobs", type=int, default=min(10, os.cpu_count() or 1))
    args = parser.parse_args()
    if sys.platform != "win32" or ctypes.sizeof(ctypes.c_void_p) != 8:
        parser.error("Use 64-bit Windows Python")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    work, output = args.work.resolve(), args.output.resolve()
    work.mkdir(parents=True, exist_ok=True)
    source = work / "source-native"
    prepare(source)
    kit = toolchain(work, args.toolchain)
    env = os.environ.copy()
    env["PATH"] = str(kit) + os.pathsep + env["PATH"]
    flags = [
        "platform=win", "ARCH=x86_64", "HAVE_OPENGL=0", "HAVE_PARALLEL=0",
        "HAVE_PARALLEL_RSP=0", "HAVE_THR_AL=1", "WITH_DYNAREC=",
        "LIBS=-Wl,--no-insert-timestamp",
        "CPPFLAGS=-DN64_RECOMP_DIAGNOSTICS -DSLJIT_DEBUG=0 -DSLJIT_ARGUMENT_CHECKS=1 -DSLJIT_WX_EXECUTABLE_ALLOCATOR=1",
    ]
    subprocess.run([kit / "make.exe", "-s", "-j", str(args.jobs), *flags],
                   cwd=source, env=env, check=True)
    built = source / "parallel_n64_libretro.dll"
    verify(built)
    output.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(built, output)
    print(f"{digest(output)}  {output}")


if __name__ == "__main__":
    main()
