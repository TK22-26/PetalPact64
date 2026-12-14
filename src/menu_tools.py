"""Fetch and verify the in-game menu's build-only dependencies."""
import hashlib
import io
from pathlib import Path
import tempfile
import urllib.request
import zipfile

IMGUI = '277ae93c41314ba5f4c7444f37c4319cdf07e8cf'
FONTS = '66928797f271fed5ee428544e7229685e2d90127'
SOURCES = ('imgui.cpp', 'imgui_draw.cpp', 'imgui_widgets.cpp', 'imgui_tables.cpp',
           'backends/imgui_impl_sdlrenderer2.cpp')


def download(path, url, expected):
    def valid(data):
        return hashlib.sha256(data).hexdigest() == expected

    if path.is_file():
        data = path.read_bytes()
        if valid(data):
            return data
    with urllib.request.urlopen(url, timeout=90) as src:
        data = src.read()
    if not valid(data):
        raise ValueError(f'Checksum mismatch for {path.name}')
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        tmp.write(data)
    Path(tmp.name).replace(path)
    return data


def prepare_menu(cache, stage):
    work = cache/'overlay'
    work.mkdir(exist_ok=True)
    gui = download(work/'imgui.zip', f'https://codeload.github.com/ocornut/imgui/zip/{IMGUI}',
                   'e4bc7fb36a75366e6d0146c5330bfb490450b3cc9a7788593b0c706416476e83')
    font = download(work/'font.ttf',
                    f'https://raw.githubusercontent.com/google/fonts/{FONTS}/ofl/fredoka/'
                    'Fredoka%5Bwdth,wght%5D.ttf',
                    '2ba02e68b152868aef9ba28e24b3648c7d457fe6f25c761f2c2c53fb61a73fc8')
    json = download(work/'json.hpp',
                    'https://raw.githubusercontent.com/nlohmann/json/v3.12.0/single_include/nlohmann/json.hpp',
                    'aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63')
    (stage/'nlohmann').mkdir()
    (stage/'nlohmann/json.hpp').write_bytes(json)
    with (stage/'fredoka.inc').open('w', encoding='ascii') as f:
        for i in range(0, len(font), 32):
            f.write(','.join(str(v) for v in font[i:i+32])+',\n')
    (stage/'imgui/backends').mkdir(parents=True)
    headers = ('imgui.h', 'imconfig.h', 'imgui_internal.h', 'imstb_rectpack.h',
               'imstb_textedit.h', 'imstb_truetype.h', 'backends/imgui_impl_sdlrenderer2.h')
    with zipfile.ZipFile(io.BytesIO(gui)) as archive:
        for name in (*SOURCES, *headers):
            (stage/'imgui'/name).write_bytes(archive.read(f'imgui-{IMGUI}/{name}'))
