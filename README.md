# Auto Deco (Geode / Android)

Target: Geometry Dash **2.2081**, Geode **5.11.2**, Android arm64 (`android64`).

Auto Deco adds an **Auto Deco** button to the editor pause menu. It creates repeated decoration layouts using object IDs supplied by the player.

## Features

- 10 layout presets: Glow, Modern, Fire, Space, Nature, Tech, Rainbow, Dark, Minimal and Random.
- Density and spacing settings.
- Creates decorations around the level's detected object bounds.
- Uses only object IDs that the player explicitly supplies.
- Ignores malformed IDs and duplicate IDs.

## Important safety note

The mod does **not** ship a guessed list of Geometry Dash object IDs. Object IDs are actual in-game objects; an incorrect ID may create a gameplay block, hazard, or other unwanted object. Enter only IDs you have verified are decorative. Back up your level before generating. Use the editor Undo command if the result is unwanted.

The preset controls placement pattern, not the artwork or color of the supplied objects. To get different visual themes, supply a matching set of decorative object IDs for the selected preset.

## Build for Android

Install the Geode CLI, Android NDK, and Android Geode SDK binaries. From this folder run:

```sh
geode sdk install-binaries -p android64
geode build -p android64
```

The package should be produced under `build-android64/`. Copy the resulting `.geode` file to:

```text
/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/
```

Restart Geometry Dash through the Geode Launcher.

## Build status

This source archive is not itself an installable `.geode` package. A successful Android build and in-game test require the matching Geode SDK binaries and Android NDK. The current environment used to prepare this source did not contain those build dependencies, so no compiled package is claimed.
