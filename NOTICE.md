# C5P Doom 0.2.0

The C5P touchscreen adapter, Lua plugin, build scripts and tests are distributed under the GNU General Public License, version 3 or any later version. See [LICENSE](LICENSE). The bundled components retain their own copyright and license notices.

## Engine

The engine sources and Makefile in [vendor/doomgeneric](vendor/doomgeneric) come from [DoomGeneric in DOOM-C5, revision a969856](https://github.com/FlashForge-C5-Modding-Group/DOOM-C5/tree/a969856e56cea2e3309127128067a429c31153e3/third_party/doomgeneric). They include work by id Software, Simon Howard, the DoomGeneric contributors and others. See the [upstream license](vendor/LICENSE) and individual file headers. Files that specify GPL version 3 or later are covered by the [GPL version 3 text](LICENSE).

The build compiles a temporary copy of the engine with silent sound entry points, GUI error popups disabled and configuration persistence disabled. The C5P application supplies its own touchscreen controls, menu, rendering adapter and status checks. The engine source files remain unmodified in the repository.

## HappyScreen

[happyapp.h](vendor/happyapp.h) and the [Lua API used for tests](vendor/api.lua) come from [HappyScreen 0.8.1](https://github.com/FlashForge-C5-Modding-Group/HappyScreen/tree/0.8.1) by the FlashForge C5 Modding Group and contributors. See [COPYING-HappyScreen](vendor/COPYING-HappyScreen).

## Game data and graphics

Both IWADs come from [Freedoom 0.11.3](https://github.com/freedoom/freedoom/releases/tag/v0.11.3). The menu uses the Freedoom palette, logo, backgrounds, sprites and map titles taken from those files during compilation. Screenshots also show Freedoom assets. Copyright © 2001–2017 Contributors to the Freedoom project. All rights reserved.

The full [Freedoom license](vendor/Freedoom-COPYING.adoc) and [credits](vendor/Freedoom-CREDITS) accompany the data. The build checks the SHA-256 digest of both supplied IWADs. Keep the data and its notices together when distributing the project.

## Toolchain

The MIPS build uses Zig 0.13.0 and static musl libc. The corresponding [Zig license](vendor/Zig-LICENSE) and [musl notices](vendor/musl-COPYRIGHT) are included. The compiler itself is a separate build dependency.

This is an independent community project. Product names identify compatibility and the upstream projects. No endorsement is implied.
