# C5P Doom

Play **Freedoom Phase 1 and Phase 2** on the Flashforge Creator 5 Pro touchscreen. This native HappyPlugin runs on the printer's MIPS processor. It includes 68 maps, a touch test and an English menu. The PC can disconnect after installation.

![Phase 1 menu with the map selector and Play button](docs/menu.png)

| Phase 2 | In game |
| --- | --- |
| ![Phase 2 menu](docs/phase-2.png) | ![Touch controls around the game view](docs/game.png) |

## Before you install

- **Target** — Flashforge Creator 5 Pro, OpenCreator in SoC mode, HappyScreen 0.8.1 with HappyPlugins and the `oc-plugin` command. This build is specific to the four-nozzle C5 Pro configuration. Stock firmware, other printers and external SBC builds are untested.
- **Included** — the prebuilt MIPS executable and both Freedoom 0.11.3 IWADs. No extra game files or compiler are needed to play.
- **Access** — SSH access to your own printer as the OpenCreator user. Allow approximately 180 MiB of free storage for a local installation, including temporary files.
- **Printer state** — finish any print or calibration, let the printer idle and check that all heater targets are zero. A paused job still counts as busy. Close the game before starting a print, including a remote print.

This is an unofficial community plugin. It requests native app execution and read-only Moonraker status queries. It sends no G-code, adds no startup service and runs the game only while its page is open. Audio and saved games are disabled.

## Install

Use **one** of the following methods. If an earlier version is already installed, see [Updating](#updating).

### From a Git repository

Connect from your computer. Replace `PRINTER_IP` with the address of your printer.

```sh
ssh opencreator@PRINTER_IP
```

In the printer shell, run the following commands. Replace `REPOSITORY_URL` with the HTTPS clone URL of this project. Use a trusted release of the code.

```sh
oc-plugin install REPOSITORY_URL --no-restart
oc-plugin list
```

The repository root contains the OpenCreator manifest. A Git install also allows updates through the plugin manager.

### From the 0.2.0 release archive

Use `c5p-doom-0.2.0.tar.gz` and its matching `.sha256` file. If you have a source checkout instead, run `python build.py pack` on your computer to create both files in `dist/`. This command packages the included executable.

From the folder containing both files, create a new staging directory and transfer the files to the printer. If the directory already exists, stop and check its contents before proceeding.

```sh
ssh opencreator@PRINTER_IP "mkdir -m 700 /usr/data/opencreator/c5p-doom-stage-020"
scp c5p-doom-0.2.0.tar.gz c5p-doom-0.2.0.tar.gz.sha256 opencreator@PRINTER_IP:/usr/data/opencreator/c5p-doom-stage-020/
ssh opencreator@PRINTER_IP
```

In the printer shell, verify the archive first. Continue only if the checksum reports `OK`.

```sh
cd /usr/data/opencreator/c5p-doom-stage-020
sha256sum -c c5p-doom-0.2.0.tar.gz.sha256
```

Extract it and let the plugin manager install its own copy.

```sh
tar -xzf c5p-doom-0.2.0.tar.gz
oc-plugin install ./c5p-doom --no-restart
oc-plugin list
```

After confirming that `c5p-doom` is installed, you can remove the temporary `c5p-doom-stage-020` directory with your file transfer client. Leave the managed copy under `/usr/data/opencreator/plugins/` in place.

## Enable and play

1. On the printer, go to **Settings → HappyPlugins → C5P Doom**. Turn on the switch and check the requested **Native** and **Moonraker** permissions. OpenCreator's enabled status and the touchscreen switch are separate.
2. Tap **Open** or the **C5P Doom** tile. Choose **Test** for a first-run touch check. Tap the four corner targets until all turn turquoise, then tap **Done**.
3. Pick **Phase 1** for 36 maps across four episodes or **Phase 2** for 32 maps. Use **‹** and **›** to select a map. Switching phases resets the selection to map 01.
4. Tap **Play**. The game starts on the easiest difficulty. **Exit** closes the app and discards the session. Reopen the tile to choose a different map.

![Four-point touch test](docs/touch-test.png)

### Touch controls

| Control | Action |
| --- | --- |
| **Forward** / **Back** | Hold to move. Slide toward a corner of the directional pad to turn while moving. |
| **‹** / **›** | Turn left or right. |
| **Fire** or the game view | Shoot. Hold for continuous fire with compatible weapons. |
| **Auto** | Toggle continuous fire so you can aim and move with one finger. Tap again to stop. |
| **Use** | Open a door, operate a switch or respawn after death. |
| **Weapon** | Cycle through available weapons. |
| **Map** | Show or hide the automap. |
| **Exit** | Return to HappyScreen. The screen's back control also closes the app. |

The top strip shows health, ammunition, kills out of total enemies and frame rate. The app requests up to 25 FPS. A user reported 24 FPS on a Creator 5 Pro with version 0.1.1. Actual performance varies by level. Screenshots in this README come from local tests with a simulated clock.

## Troubleshooting

| What you see | What to do |
| --- | --- |
| No tile | Check `oc-plugin list`, then check the HappyPlugins switch and permissions. Allow a few seconds for HappyScreen to rescan. |
| Kalico is busy immediately after waking the screen | Wait a few seconds and try **Open** again. Changing the chamber light can reset the idle timer. |
| Active motor or homed axes | Wait for normal motor idle. Do not force a motor shutdown during a job. |
| Nozzle, bed or chamber target | Wait until all six targets are zero. The check uses the requested temperature. |
| Missing printer field, connection failure or timeout | Check the Moonraker connection and printer configuration. The game requires a complete status response. |
| Low memory | Close other apps and retry when the printer has at least 48 MiB available. |

The app checks the printer about once per second. It accepts `Idle` or `Ready` only with all expected motors disabled, no homed axes, no queued motion, zero toolhead and extruder velocity, no print, pause, active file or manual probe, and all heater targets at zero. During play, failed checks close the app. A missing acknowledgement expires within about 2.5 seconds. These software checks supplement normal printer supervision.

## Updating

Exit the game, switch it off in HappyPlugins and wait for the printer to idle. For a **Git installation**, run the following in the printer shell.

```sh
oc-plugin update c5p-doom --no-restart
oc-plugin list
```

For a **local archive installation**, prepare and verify the new package first. Uninstall the old copy using the steps below, then install the new package. Keep your previous archive if you want to roll back. Turn the HappyPlugins switch back on when ready.

## Disable or uninstall

To hide the game temporarily, exit it and turn off **Settings → HappyPlugins → C5P Doom**.

To uninstall, leave that switch off, wait for the printer to idle and run these commands over SSH. Back up any custom files you added inside the plugin directory first.

```sh
oc-plugin remove c5p-doom --no-restart
oc-plugin list
```

Confirm that `c5p-doom` is absent. OpenCreator removes the managed plugin and its HappyScreen link. No manual edits to printer configuration are needed. For more details, see the [OpenCreator plugin guide](https://opencreatorcfw.github.io/reference/plugins/using/).

## Build and verify

Use Python 3.11 or later and Zig 0.13.0. Put `zig` on your PATH or set `ZIG` to the executable's absolute path. All game data and C sources needed to build are included. Build on a computer, outside the printer.

```sh
python build.py mips pack
python -m pip install -r requirements-test.txt
python verify.py
python test_mips.py
python test_mips.py --all
```

`verify.py` tests the Lua status checks, executable format, archive contents and permissions. The optional `--all` run exercises all 68 maps with a simulated HappyScreen host. On Windows x64, you can also run `python build.py pc` followed by `python test_maps.py` to test game input and map loading. These tests work locally without printer access.

## Credits and licensing

C5P Doom combines [DoomGeneric](https://github.com/FlashForge-C5-Modding-Group/DOOM-C5/tree/a969856e56cea2e3309127128067a429c31153e3/third_party/doomgeneric), [HappyScreen](https://github.com/FlashForge-C5-Modding-Group/HappyScreen/tree/0.8.1) and [Freedoom 0.11.3](https://github.com/freedoom/freedoom/releases/tag/v0.11.3). See [NOTICE.md](NOTICE.md) for provenance, changes and license notices. The native adapter is distributed under [GPL-3.0-or-later](LICENSE). Both game data files are Freedoom IWADs.
