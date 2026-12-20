# 30XX Cheat Menu

A mod for [30XX](https://store.steampowered.com/app/1029210/30XX/) that adds a cheat menu to the game. It opens right inside your run, looks like the game's own menus and works with keyboard, mouse and controller. The whole mod is a single DLL and doesn't change any game files.

## What can it do?

The menu lets you bend the rules of your run in all sorts of ways. For example, you can freeze your health, change your character's stats or spawn the augs you want. Have a look around in the menu to see everything it offers.

To keep things fair, the menu is disabled in Daily and Weekly Challenges and in Seed Racer. If you want to enable it anyway, you have to edit the source code and build the mod yourself, I can't stop you.

## Installation

1. Download `dinput8.dll` from the Releases page.
2. Copy it into your 30XX folder, next to `30XX.exe`. In Steam: right-click 30XX > Manage > Browse local files.
3. Start the game, open the settings and turn on **Enable Cheat Menu**.
4. During a run, press **C** (keyboard) or **Select** (controller). You can change both in the controls settings. If a default is already in use, the Cheat Menu key starts unassigned.

To uninstall, delete `dinput8.dll` and `CheatMenu.ini` from the 30XX folder.

## Good to know

- **Back up your save first.** Some cheats permanently change your save file.
- **Saving a run:** not every change survives "Save and quit".
- **Other tools:** the mod can't be combined with another tool that also needs its own `dinput8.dll` in the game folder.
- **Linux / Steam Deck (untested):** try the launch option `WINEDLLOVERRIDES="dinput8=n,b" %command%`.

## Building

You need Windows and Visual Studio 2022 with "Desktop development with C++". Run `build.bat`; the result is `build\dinput8.dll`. If you don't have the Community edition in its default folder, change the path to `vcvars64.bat` in `build.bat`.

## Disclaimer

Unofficial fan project, not affiliated with Batterystaple Games. Use at your own risk.