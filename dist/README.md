# C5P Doom 0.2.0 · Install and play

**[Download the ready-to-install package](https://github.com/diego-stl/C5P-Doom/raw/refs/heads/main/dist/c5p-doom-0.2.0.tar.gz)** · [Download the SHA-256 checksum](https://github.com/diego-stl/C5P-Doom/raw/refs/heads/main/dist/c5p-doom-0.2.0.tar.gz.sha256)

The 18.7 MiB archive includes the native MIPS application, HappyPlugin, both Freedoom 0.11.3 IWADs, source code and licenses. All 68 maps are included. You can play without a PC once installed.

![Freedoom Phase 1 with the map selector](../docs/menu.png)

## Check compatibility

- Flashforge **Creator 5 Pro** with four nozzles, **OpenCreator in SoC mode** and **HappyScreen 0.8.1** with HappyPlugins.
- SSH access as `opencreator`, the `oc-plugin` command on the printer and about 180 MiB of free storage for installation.
- An idle printer with all heater targets at zero. Finish any print or calibration first. A paused print still counts as busy.

This package is intended for OpenCreator. Do not flash it as firmware or send it as a print job. If you already have C5P Doom, see [Updating](#updating) before installing another copy.

## 1. Download and transfer

Save the two files above in the same folder on your computer. If the checksum opens as text, use **Save As** and keep the exact filename `c5p-doom-0.2.0.tar.gz.sha256`. Leave the archive compressed so the Linux executable permission is preserved.

Open PowerShell or a terminal in that folder. Replace each `PRINTER_IP` with your printer's address. Run the first command to create a temporary directory. If it already exists, inspect it before proceeding.

```sh
ssh opencreator@PRINTER_IP "mkdir -m 700 /usr/data/opencreator/c5p-doom-stage-020"
```

Copy both files and connect to the printer.

```sh
scp c5p-doom-0.2.0.tar.gz c5p-doom-0.2.0.tar.gz.sha256 opencreator@PRINTER_IP:/usr/data/opencreator/c5p-doom-stage-020/
ssh opencreator@PRINTER_IP
```

## 2. Verify and install

Run the following commands **in the printer's SSH session**.

```sh
cd /usr/data/opencreator/c5p-doom-stage-020
sha256sum -c c5p-doom-0.2.0.tar.gz.sha256
```

Continue only if the result is `c5p-doom-0.2.0.tar.gz: OK`. If it fails, download both files again. The SHA-256 digest for this release is

```text
ed71c5768ec6e68f93ce5a24957260908c44b66756bf2789d5cf3db1f07ce706
```

Extract the package and install the extracted folder using OpenCreator.

```sh
tar -xzf c5p-doom-0.2.0.tar.gz && oc-plugin install ./c5p-doom --no-restart
oc-plugin list
```

Check that the list shows `c5p-doom` version `0.2.0`. Once the plugin works, you can remove the temporary `c5p-doom-stage-020` folder using your file transfer client. The installed copy lives in `/usr/data/opencreator/plugins/c5p-doom`.

## 3. Open the game

1. On the touchscreen, open **Settings → HappyPlugins → C5P Doom**. Review the native application and Moonraker permissions, then turn the switch on.
2. Tap **Open** or the **C5P Doom** tile. Choose **Test** and tap all four corners until they turn turquoise. Tap **Done**.
3. Select **Phase 1** for 36 maps or **Phase 2** for 32 maps. Use **‹** and **›** to choose a level, then tap **Play**.
4. Tap **Exit** before starting any print. The game is silent and does not save progress.

![Touch controls around the game view](../docs/game.png)

| Control | Action |
| --- | --- |
| **Forward**, **Back**, **‹**, **›** | Move and turn. Slide toward a corner to turn while moving. |
| **Fire** or tap the game view | Shoot. |
| **Auto** | Toggle continuous fire for one-finger play. |
| **Use** | Open doors, operate switches or respawn. |
| **Weapon** | Switch weapons. |
| **Map** | Show or hide the automap. |
| **Exit** | Close the game and return to HappyScreen. |

If the screen just woke up, allow a few seconds for the chamber light command to finish. If the game still closes, check the notification and the [troubleshooting guide](../README.md#troubleshooting). The plugin checks printer status through Moonraker and sends no G-code.

## Disable or uninstall

Exit the game and turn off **C5P Doom** in **Settings → HappyPlugins**. You can stop here to keep the plugin installed but hidden.

For full removal, wait for the printer to idle. Back up any custom files added to the plugin folder, then run these commands in the printer's SSH session.

```sh
oc-plugin remove c5p-doom --no-restart
oc-plugin list
```

Check that `c5p-doom` is absent. The manager removes its installed copy and screen link. Your downloaded archive stays on your computer.

## Updating

For an archive installation, verify the new package first. Keep the previous archive for rollback. Then [uninstall the old copy](#disable-or-uninstall), install the new one and re-enable the touchscreen switch. For installations made directly from Git, follow the [Git update instructions](../README.md#updating).
