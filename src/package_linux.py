"""Package an x86-64 Linux build from an explicit file list."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile

RUNTIME_SHA256 = '617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46'


def package(root, runtime, output):
    name = 'PetalPact64'
    game = root/'build/linux'
    output.mkdir(exist_ok=True, parents=True)
    files = ['AppRun', 'LICENSE', 'recomplauncher.json', 'bin/core.so', 'bin/game.so']
    archive = output/(name+'-0.1.0-Linux-x64.tar.gz')
    with tarfile.open(archive, 'w:gz', format=tarfile.USTAR_FORMAT) as tar:
        for filename in files:
            source = game/filename
            entry = tarfile.TarInfo(name+'/'+filename)
            entry.mode = 0o755 if filename == 'AppRun' else 0o644
            entry.size = source.stat().st_size
            with source.open('rb') as data:
                tar.addfile(entry, data)
    print(archive)
    if not runtime:
        return
    code = runtime.read_bytes()
    if hashlib.sha256(code).hexdigest() != RUNTIME_SHA256:
        raise ValueError('Unexpected x86-64 AppImage runtime')
    with tempfile.TemporaryDirectory() as tmp:
        stage = Path(tmp)/'AppDir'
        (stage/'bin').mkdir(parents=True)
        for file in files:
            shutil.copyfile(game/file, stage/file)
            (stage/file).chmod(0o755 if file == 'AppRun' else 0o644)
        shutil.copyfile(root/'icon.svg', stage/(name+'.svg'))
        (stage/'.DirIcon').symlink_to(name+'.svg')
        (stage/(name+'.desktop')).write_text(
            f'[Desktop Entry]\nName={name}\nType=Application\nExec=AppRun %f\n'
            f'Icon={name}\nTerminal=false\nCategories=Game;\n', encoding='utf-8')
        payload = Path(tmp)/'image.squashfs'
        subprocess.run(['mksquashfs', stage, payload, '-noappend', '-all-root',
                        '-comp', 'gzip', '-no-progress', '-quiet', '-processors', '2'], check=True)
        image = output/(name+'-0.1.0-Linux-x64.AppImage')
        with image.open('wb') as target:
            target.write(code)
            with payload.open('rb') as source:
                shutil.copyfileobj(source, target)
        image.chmod(0o755)
        print(image)


if __name__ == '__main__':
    repo = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime', type=Path, help='Pinned AppImage type 2 runtime')
    parser.add_argument('--output', type=Path, default=repo/'build/packages')
    args = parser.parse_args()
    package(repo, args.runtime, args.output)
