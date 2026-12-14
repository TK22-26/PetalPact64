"""Build a cartridge-specific x86-64 game on Windows or Linux."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
import shlex
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from src.icon import build_icon
from src.menu_tools import prepare_menu, SOURCES

ROOT = Path(__file__).resolve().parent
REV = 'ffb39cdad1da5de07eaaa48bd1db4a89a7986771'
TOOL = 'https://github.com/N64Recomp/N64Recomp.git'


def run(*args, env=None):
    subprocess.run([str(a) for a in args], cwd=ROOT, check=True, env=env)


def recompiler(work):
    source = work/'N64Recomp'
    if not source.exists():
        run('git', 'init', '-q', source)
        run('git', '-C', source, 'config', 'core.autocrlf', 'false')
        run('git', '-C', source, 'remote', 'add', 'origin', TOOL)
        run('git', '-C', source, 'fetch', '-q', '--depth=1', 'origin', REV)
        run('git', '-C', source, 'checkout', '-q', '--detach', REV)
    actual = subprocess.check_output(['git', '-C', source, 'rev-parse', 'HEAD'], text=True).strip()
    if actual != REV:
        raise ValueError('Unexpected N64Recomp revision')
    run('git', '-C', source, 'diff', '--quiet', '--ignore-submodules', 'HEAD', '--')
    run('git', '-C', source, '-c', 'core.longpaths=true', 'submodule', 'update',
        '--init', '--recursive', '--depth=1', '--jobs=4')
    run('git', '-C', source, 'diff', '--quiet', 'HEAD', '--')
    linux = sys.platform == 'linux'
    out = work/('petal-linux' if linux else 'petal-win')
    options = ['-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release'] if linux else [
        '-G', 'Visual Studio 17 2022', '-A', 'x64']
    run('cmake', '-S', ROOT/'src', '-B', out, '-DN64RECOMP='+source.as_posix(), *options)
    run('cmake', '--build', out, '--parallel', '6', '--config', 'Release', '--target', 'game')
    return out/('game.so' if linux else 'Release/game.dll')


def build_linux(stage):
    src = ROOT/'src'
    flags = subprocess.check_output(
        ['pkg-config', '--cflags', '--libs', 'sdl2', 'freetype2', 'fontconfig'], text=True)
    def compile_host(source):
        obj = stage/(source.stem+'.o')
        run('g++', '-std=c++20', '-O2', '-I', stage, '-I', stage/'imgui', '-I', src,
            *shlex.split(flags), '-c', source, '-o', obj)
        return obj

    sources = [src/'linux.cpp', *(stage/'imgui'/name for name in SOURCES)]
    with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as pool:
        objects = list(pool.map(compile_host, sources))
    run('g++', '-s', *objects, '-o', stage/'AppRun', *shlex.split(flags), '-lcrypto', '-ldl', '-pthread')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tools', type=Path, default=ROOT/'build/tools-cache',
                        help='Private cache for pinned compilers and hardware runtime sources')
    args = parser.parse_args()
    info = json.loads((ROOT/'game.json').read_text(encoding='utf-8'))
    cache = args.tools.resolve()
    cache.mkdir(parents=True, exist_ok=True)
    if sys.platform not in ('linux', 'win32'):
        parser.error('Use Windows or Linux on x86-64')
    linux = sys.platform == 'linux'
    play = ROOT/'build'/('linux' if linux else 'play')
    (play/'bin').mkdir(parents=True, exist_ok=True)
    tool = recompiler(cache)
    with tempfile.TemporaryDirectory(dir=None if linux else ROOT/'build') as tmp:
        stage = Path(tmp)
        prepare_menu(cache, stage)
        build_icon(ROOT/"icon.svg", stage, linux)
        if linux:
            run(sys.executable, '-B', ROOT/'src/build_core_linux.py', '--work',
                cache/'linux-runtime', '--output', stage/'core.so')
        else:
            run(sys.executable, ROOT/'src/build_core.py', '--work', cache/'runtime',
                '--output', stage/'core.dll')
            header = cache/'runtime/source-petal/libretro-common/include/libretro.h'
            shutil.copyfile(header, stage/'libretro.h')
        shutil.copyfile(tool, stage/tool.name)
        shutil.copyfile(ROOT/'LICENSE', stage/'LICENSE')
        with (stage/'game.h').open('w', encoding='utf-8') as header:
            for key, value in [('NAME', 'title'), ('ID', 'name'), ('CART_ID', 'id')]:
                print(f'#define GAME_{key} L{json.dumps(info[value])}', file=header)
            print('#define GAME_SHA256', json.dumps(info['sha256']), file=header)
            print('#define ENGLISH_TEXT 1', file=header)
        if linux:
            executable = 'AppRun'
            build_linux(stage)
            libraries, extras = ('core.so', 'game.so'), ()
        else:
            executable = info['name']+'.exe'
            sdk = cache/'sdl2-win64'
            run(sys.executable, ROOT/'src/sdl_windows.py', '--work', sdk, '--output', stage/'SDL2.dll')
            run(ROOT/'src/build.cmd', stage, stage/executable, env=dict(os.environ, SDL2_DIR=str(sdk)))
            libraries, extras = ('core.dll', 'game.dll'), ('SDL2.dll',)
        shutil.copyfile(ROOT/'recomplauncher.json', stage/'recomplauncher.json')
        with tempfile.TemporaryDirectory(dir=play) as out:
            for name in (*libraries, *extras, executable, 'recomplauncher.json', 'LICENSE'):
                path = Path(out)/name
                shutil.copyfile(stage/name, path)
                if linux and name == executable:
                    path.chmod(0o755)
                path.replace((play/'bin' if name in libraries else play)/name)
    print('Build ready at', play/executable)


if __name__ == '__main__':
    main()
