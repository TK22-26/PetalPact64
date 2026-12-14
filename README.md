<p align="center">
  <img src="icon.svg" width="118" height="118" alt="">
</p>
<h1 align="center">PetalPact64</h1>
<p align="center">
  <strong>64 Hanafuda: Tenshi no Yakusoku</strong><br>
  Play the Nintendo 64 card game in English or Japanese on Windows and Linux.
</p>
<p align="center">
  <a href="https://github.com/TK22-26/PetalPact64/releases/download/v0.2.0/PetalPact64-0.2.0-Windows-x64.zip"><strong>Windows x64 ZIP</strong></a>  ·  
  <a href="https://github.com/TK22-26/PetalPact64/releases/download/v0.2.0/PetalPact64-0.2.0-Linux-x64.AppImage"><strong>Linux x64 AppImage</strong></a>  ·  
  <a href="https://github.com/TK22-26/PetalPact64/releases/download/v0.2.0/PetalPact64-0.2.0-Linux-x64.tar.gz"><strong>Linux x64 tarball</strong></a>
</p>

> [!IMPORTANT]
> Bring your own dump of the **Japanese cartridge (NHFJ)**. PetalPact64 includes no ROM, original artwork, music or game executable. Both languages use the same cartridge.

<p align="center">
  <a href="#get-started">Get started</a> ·
  <a href="#language">Language</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#saves-and-portable-play">Saves</a> ·
  <a href="#help">Help</a> ·
  <a href="#build-from-source">Build from source</a>
</p>

## Get started

Download one package from the [latest release](https://github.com/TK22-26/PetalPact64/releases/latest). You can start the game directly without installing a launcher or compiler.

### Windows

Extract the entire ZIP to a writable folder. Open **PetalPact64.exe** and select your cartridge file, or drag the file onto the executable. Keep the `bin` folder and `SDL2.dll` beside the executable.

### Linux

| Download | How to play |
| --- | --- |
| AppImage | Run `chmod +x PetalPact64-0.2.0-Linux-x64.AppImage`, then `./PetalPact64-0.2.0-Linux-x64.AppImage`. |
| Tarball | Extract the archive, open the PetalPact64 folder and run `./AppRun`. This works without FUSE. |

Drop the cartridge file into the window. You can also pass the path on the command line with `./AppRun --play --rom="/path/to/game.z64"`.

Both packages use system SDL2, OpenSSL 3, Fontconfig, FreeType and a system font. The folder picker uses GTK 3. On Ubuntu 22.04, install any missing dependencies with

```sh
sudo apt install libsdl2-2.0-0 libssl3 libfontconfig1 libfreetype6 fonts-dejavu-core libgtk-3-0
```

### RecompLauncher

The [launcher manifest](recomplauncher.json) ships beside the program on both platforms. For a local install, open **Developer tools → Add a build** in [RecompLauncher](https://recomplauncher.com/), select the extracted folder containing the manifest and choose your cartridge in **Easy Setup**. RecompLauncher manages its own profile and can set the starting language, window size, fullscreen mode and volume.

## Language

**English is on by default.** The translation covers 608 story pages, character names, menus, rules, card combinations and match results. It replaces text and lettering in the game before each scene is rendered. The original artwork and Japanese text come from your cartridge.

To play in Japanese, **save in the game first**, press **F2** and confirm **Switch and restart**. You can also change **Video → English text** in the settings menu. Both languages share the same save in a given profile.

## Controls

Press **Esc** or **Start + Back** on the same controller to pause and open settings. On a Switch Pro Controller, press **+ and −** together. Repeat the shortcut to resume. Use **F11** to toggle fullscreen.

| Nintendo 64 | Keyboard | Gamepad |
| --- | --- | --- |
| Stick | W A S D | Left stick |
| A / B | J / K | A / B |
| Start | Enter | Start |
| Z | Space | Left trigger |
| L / R | Q / E | Left / right bumper |
| C buttons | Arrow keys | Right stick |
| D-pad ↑ ↓ ← → | I M U O | D-pad |

In settings, use the mouse or switch tabs with **Page Up / Page Down** or **LB / RB**. Use the arrows or D-pad to move and **Enter / A** to select.

SDL2 supports Xbox, PlayStation, Switch Pro and other compatible gamepads, plus generic USB joysticks. **Controls** lets you pick the first player's controller, remap buttons, swap A and B, and adjust the stick dead zone. Each controller family has its own settings. Multiple pads of the same type get numbered profiles in connection order.

## Saves and portable play

Use the game's save command before quitting or restarting. **Storage** shows the active data folder.

| Platform | Default folder |
| --- | --- |
| Windows | `%LOCALAPPDATA%\PetalPact64` |
| Linux | `$XDG_DATA_HOME/PetalPact64` or `~/.local/share/PetalPact64` |
| RecompLauncher | The folder assigned by `RECOMPLAUNCHER_DATA` |

Your save is `saves/NHFJ.srm`. Settings are in `settings.json`.

* **Move an existing profile.** Open **Storage → Change directory**, choose a writable folder and confirm **Copy and restart**. The game copies missing saves, settings and your private cartridge. Existing destination files take priority. Keep the new folder private. With the imported cartridge in place, the next standalone launch goes directly into the game.
* **Keep everything together.** Choose a folder inside the installation and move it with the game and `storage-location.txt`. For an AppImage, keep these beside the AppImage.
* **Start fresh.** Create an empty `portable.txt` next to the executable or AppImage, or launch with `--portable`. This uses a neighboring `userdata` folder. Use **Change directory** if you need to bring existing saves along.

## Help

**Cartridge rejected?** Extract the file first. The game accepts an 8 MiB `.z64`, `.v64` or `.n64` dump. It normalizes the byte order and checks the SHA-256 in [game.json](game.json). Use the original Japanese release without a translation patch.

**Found a problem?** [Open an issue](https://github.com/TK22-26/PetalPact64/issues) with the version, operating system, language, controller and steps to reproduce it. For a translation issue, include the scene or menu name. Never attach a ROM, extracted assets or your data folder.

Testing covers selected routes, including a Koi-Koi match through the results screen. A full playthrough, every piece of lettering and compatibility with saves from other software remain unverified. AI assisted with development, translation, testing and documentation.

## Build from source

The repository contains the game-specific compiler, the English translation, both desktop hosts and the changes to the hardware runtime. The build downloads pinned dependencies and requires no cartridge. At launch the host verifies your own file, then compiles the main program, startup code and exception handlers to native x86-64 code in memory before starting the game.

* [program.c](src/program.c) maps the executable sections, translates arithmetic and control flow, and handles delay slots. [SLJIT](https://github.com/zherczeg/sljit) emits the machine code.
* [services.h](src/services.h) supplies the compiler with arithmetic, floating-point, memory and device operations. The [hardware changes](src/native-dispatch.patch) remove both R4300 interpreters from the build. An unmapped program address stops the game and identifies the address.
* [ParaLLEl N64](https://github.com/libretro/parallel-n64) supplies devices, interrupt timing, graphics and audio. Graphics still use the Angrylion renderer and CXD4 signal processor. Audio tasks use the high-level mixer.

Use 64-bit Python 3.10 or later and Git. Run the commands in the root of a fresh clone. The first build needs internet access.

### Windows build

Install Visual Studio 2022 with Desktop development with C++ and the Windows SDK. Open PowerShell and run

~~~powershell
python build.py
.\build\play\PetalPact64.exe
~~~

The script uses the installed Microsoft compiler for the host. It downloads and checks w64devkit and SDL2 for the hardware library and input support.

### Linux build

On Ubuntu 22.04, install the development packages and build with

~~~sh
sudo apt install python3 git build-essential pkg-config libgl-dev libsdl2-dev libfreetype-dev libfontconfig-dev libssl-dev fonts-dejavu-core
python3 build.py
./build/linux/AppRun
~~~

Run `python3 src/package_linux.py` to create a tarball. For an AppImage, install `squashfs-tools` and give the packager `--runtime /path/to/runtime-x86_64`. It verifies the [type 2 runtime](https://github.com/AppImage/type2-runtime/tree/fedfad51acc2860b2916a1eef32ba4a500ff31ef) against its pinned SHA-256.

PetalPact64 is an unofficial fan project. See [LICENSE](LICENSE) for credits and third-party terms. The [release](https://github.com/TK22-26/PetalPact64/releases/tag/v0.2.0) also includes the modified hardware runtime source.
