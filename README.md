# 30XX Cheat Menu

A mod for [30XX](https://store.steampowered.com/app/1029210/30XX/) that adds a cheat menu to the game. It opens right inside your run, looks like the game's own menus and works with keyboard, mouse and controller. It doesn't change any game files.

## What can it do?

The menu lets you bend the rules of your run in all sorts of ways. For example, you can freeze your health, change your character's stats or spawn the augs you want. Have a look around in the menu to see everything it offers.

To keep things fair, the menu is disabled in Daily and Weekly Challenges and in Seed Racer. If you want to enable it anyway, you have to edit the source code and build the mod yourself, I can't stop you.

## Installation

1. Download `Mod Cheat Menu.dll` and the mod loader `dinput8.dll` from the Releases page.
2. Copy both into your 30XX folder, next to `30XX.exe`. In Steam: right-click 30XX > Manage > Browse local files.
3. Start the game, open the settings, select **Mods** and turn on **Enable Cheat Menu**.
4. During a run, press **C** (keyboard) or **Select** (controller). You can change both in the controls settings. If a default is already in use, the Cheat Menu key starts unassigned.

**Updating from a version without the mod loader:** replace the old `dinput8.dll` and add `Mod Cheat Menu.dll`. Your settings are kept.

To uninstall, delete `Mod Cheat Menu.dll` and `CheatMenu.ini` from the 30XX folder. If you don't use any other mods, also delete `dinput8.dll` and `Mods.ini`.

## Good to know

- **Back up your save first.** Some cheats permanently change your save file.
- **Saving a run:** not every change survives "Save and quit".
- **Other tools:** the mod loader can't be combined with another tool that also needs its own `dinput8.dll` in the game folder.
- **Something doesn't load?** Have a look at `Mods_error.txt` in the 30XX folder.

## Building

You need Windows and Visual Studio 2022 with "Desktop development with C++". Run `build.bat`; it creates both files, `build\Mod Cheat Menu.dll` and `build\dinput8.dll`. The source of the mod loader is in the `ModLoader` folder; its [readme](ModLoader/README.md) also explains how to make your own mods for it. If you don't have the Community edition in its default folder, change the path to `vcvars64.bat` in `build.bat`.

## Disclaimer

Unofficial fan project, not affiliated with Batterystaple Games. Use at your own risk.