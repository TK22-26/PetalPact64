"""Stage a pinned SDL2 x64 development kit and its redistributable DLL."""
import argparse
import hashlib
import io
from pathlib import Path
from tempfile import NamedTemporaryFile
import urllib.request
import zipfile

VERSION = "2.32.10"
ARCHIVE = f"SDL2-devel-{VERSION}-VC.zip"
URL = f"https://github.com/libsdl-org/SDL/releases/download/release-{VERSION}/{ARCHIVE}"
SHA256 = "af347939395a58b365846aaea27391e69f9ec9d4dd650d6ac40802159b418a6e"


def stage(path, data):
    if path.is_file() and path.read_bytes() == data:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    with NamedTemporaryFile(dir=path.parent, delete=False) as stream:
        temp = Path(stream.name)
        stream.write(data)
    try:
        temp.replace(path)
    finally:
        temp.unlink(missing_ok=True)


def install(work, output):
    cache = work / ARCHIVE
    data = cache.read_bytes() if cache.is_file() else b""
    if hashlib.sha256(data).hexdigest() != SHA256:
        with urllib.request.urlopen(URL, timeout=60) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != SHA256:
            raise ValueError(f"SHA-256 mismatch for {ARCHIVE}")
        stage(cache, data)

    root = f"SDL2-{VERSION}/"
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        for name in archive.namelist():
            if name.startswith(root + "include/") and name.endswith(".h"):
                stage(work / "include" / Path(name).name, archive.read(name))
        stage(work / "LICENSE.txt", archive.read(root + "LICENSE.txt"))
        stage(work / "lib/x64/SDL2.lib", archive.read(root + "lib/x64/SDL2.lib"))
        stage(output, archive.read(root + "lib/x64/SDL2.dll"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--work", type=Path, required=True, help="Path to use as SDL2_DIR")
    parser.add_argument("--output", type=Path, required=True, help="SDL2.dll beside the game executable")
    args = parser.parse_args()
    install(args.work, args.output)
