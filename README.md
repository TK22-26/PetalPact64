<p align="center">
  <img src="icon.svg" width="118" height="118" alt="">
</p>
<h1 align="center">PetalPact64</h1>
<p align="center">
  <strong>64 Hanafuda: Tenshi no Yakusoku</strong><br>
  Play the Nintendo 64 card game in English or Japanese on Windows and Linux.
</p>
<p align="center">
  <a href="https://github.com/TK22-26/PetalPact64/releases/download/v0.1.0/PetalPact64-0.1.0-Windows-x64.zip"><strong>Windows x64 ZIP</strong></a>  ·  
  <a href="https://github.com/TK22-26/PetalPact64/releases/download/v0.1.0/PetalPact64-0.1.0-Linux-x64.AppImage"><strong>Linux x64 AppImage</strong></a>  ·  
  <a href="https://github.com/TK22-26/PetalPact64/releases/download/v0.1.0/PetalPact64-0.1.0-Linux-x64.tar.gz"><strong>Linux x64 tarball</strong></a>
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
| AppImage | Run `chmod +x PetalPact64-0.1.0-Linux-x64.AppImage`, then `./PetalPact64-0.1.0-Linux-x64.AppImage`. |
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

This first release has been tested on selected routes. A full playthrough, every piece of lettering and compatibility with saves from other software remain unverified. AI assisted with development, translation, testing and documentation.

## Build from source

PetalPact64 uses [N64Recomp](https://github.com/N64Recomp/N64Recomp) to compile supported integer instruction blocks in memory after validating your cartridge. [ParaLLEl N64](https://github.com/libretro/parallel-n64) handles the other instructions, control flow, graphics, sound and devices. The build itself takes no cartridge input.

Use 64-bit Python 3.10 or later, Git and CMake 3.20 or later. The first build downloads pinned dependencies.

* **Windows x64** requires Visual Studio 2022 with Desktop development with C++ and the Windows SDK. Run `python build.py` and open `build/play/PetalPact64.exe`.
* **Linux x64** requires GCC with C++20, Make, Ninja, pkg-config and development headers for SDL2, OpenGL, FreeType, Fontconfig and OpenSSL. Run `python3 build.py` and open `build/linux/AppRun`. Run `python3 src/package_linux.py` to create the tarball.

PetalPact64 is an unofficial fan project. See [LICENSE](LICENSE) for credits and third-party terms. The [release](https://github.com/TK22-26/PetalPact64/releases/tag/v0.1.0) also includes the modified hardware runtime source.
