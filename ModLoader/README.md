# 30XX Mod Loader

Loads mods into [30XX](https://store.steampowered.com/app/1029210/30XX/) and adds a **Mods** page to the game's settings, where you turn them on and off. It doesn't change any game files.

## Using it

1. Copy `dinput8.dll` into your 30XX folder, next to `30XX.exe`. In Steam: right-click 30XX > Manage > Browse local files.
2. Copy your mods into the same folder. You can also use a `mod` or `mods` folder inside it.
3. Start the game, open the settings and select **Mods**. New mods start turned off.

A mod is a `.dll` file whose name starts with "Mod", for example `Mod Cheat Menu.dll`. Subfolders aren't searched. If the same file name exists in more than one of the folders, only the first one is loaded.

Mods are programs. Only install them from people you trust. Mods made for this loader are also started while they are turned off, so that you can turn them on without a restart. To keep one from running at all, remove its file.

## Files

- `Mods.ini` remembers which mods are turned on.
- `Mods_error.txt` appears if a mod couldn't be loaded and says why.

To uninstall, delete these two files, `dinput8.dll` and your mods.

## Making a mod

Copy `src/30xx_mod.h` into your project. It's the only file you need, and it explains everything. A small example:

```cpp
#include "30xx_mod.h"

static bool g_on;
static void SetEnabled(bool on) { g_on = on; }

extern "C" __declspec(dllexport) const char *ModLoad(const ModHost *host, Mod *mod, ModInfo *info) {
    info->label = L"Enable my character"; // without it: "Enable " and the file name
    info->setEnabled = SetEnabled;        // without it: takes effect after a restart
    g_on = host->isEnabled(mod);
    // return host->hook(mod, hooks, count) to redirect functions of the game
    return nullptr;                       // or an error text
}
```

Build it as a 64-bit DLL called `Mod <name>.dll`. Several mods can redirect the same game function. For that to work, every mod has to use `host->hook` and call `original`.

An ordinary DLL without `ModLoad` works too. It's only loaded while it's turned on, and changes take effect after a restart.

## Building

You need Windows and Visual Studio 2022 with "Desktop development with C++". The loader is part of the Cheat Menu project: run `build.bat` in the folder above this one. It creates `build\dinput8.dll`, along with the Cheat Menu.

The Mods page is made for version 1.4.1 of the game. With any other version the page is missing, but mods are still loaded as set in `Mods.ini`.

## Disclaimer

Unofficial fan project, not affiliated with Batterystaple Games. Use at your own risk.
