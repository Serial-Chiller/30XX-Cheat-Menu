// Interface between the 30XX mod loader (dinput8.dll) and the mods it loads ("Mod *.dll").
// A mod needs only this file: copy it into the mod's source. Version 1 is frozen: never change or reorder what is
// here. New fields may only be added at the end of ModInfo and ModHost; both carry their size, so old mods keep
// working with a new loader and new mods can check what an old loader offers.
#ifndef MOD_30XX_H // mods may have their own copy of this file
#define MOD_30XX_H
#include <stdint.h>

enum { kModApiVersion = 1 };
struct Mod; // the loader's handle of a mod

// One redirected place in 30XX.exe. Several mods may redirect the same place: the last one loaded is called first,
// and its "original" leads to the mod before it, the last "original" to the game.
//  - Start of a function: `bytes` are the whole instructions there, 5 to 15 bytes. They are moved, so they must not
//    depend on their position (no relative jump, call or [rip+x]). If they do, use kModHookReplace.
//  - A single call: E8 rel32 (5 bytes), FF 15 rel32 (6 bytes, through an import) or "mov rcx, reg; call [rax+x]"
//    (6 bytes, a virtual call with a short offset). Only this call is redirected; "original" is what it called.
enum { kModHookReplace = 1 }; // the function is replaced: "original" is null unless another mod came first
struct ModHook {
    uintptr_t address;   // for the exe's preferred base 0x140000000; the loader moves it to the real one
    uint8_t length;
    uint8_t bytes[15];   // what must be there now; otherwise nothing is changed
    void *detour;        // your function
    void **original;     // receives the function to call for the original behavior, may be null
    uint32_t flags;
};

// What a mod tells the loader about itself. All zero is fine: then the row is called "Enable <file name>".
struct ModInfo {
    uint32_t size;               // set by the loader; check it before writing a field newer than version 1
    const wchar_t *label;        // text of the row on the "Mods" page, e.g. L"Enable Cheat Menu"
    const wchar_t *dialogTitle;  // a dialog shown when the row is clicked; all four texts or none
    const wchar_t *dialogText;
    const wchar_t *dialogYes;    // this button switches the mod on
    const wchar_t *dialogNo;     // this one switches it off
    void (*setEnabled)(bool enabled); // the player switched the mod; null: takes effect after a restart
};

struct ModHost {
    uint32_t size;
    uint32_t version;            // kModApiVersion of the loader
    uintptr_t gameBase;          // where 30XX.exe is loaded
    const wchar_t *gameFolder;   // ends with a backslash
    // Redirects all of the places or none. Returns null, or an error text. Call it only from ModLoad.
    const char *(*hook)(Mod *mod, const ModHook *hooks, uint32_t count);
    bool (*isEnabled)(Mod *mod);
    void (*setEnabled)(Mod *mod, bool enabled); // only saves it, e.g. to take over an older setting
};

// Export this function as "ModLoad":
//     extern "C" __declspec(dllexport) const char *ModLoad(const ModHost *host, Mod *mod, ModInfo *info)
// It is called once, before the game's own code starts, also while the mod is switched off: with setEnabled, install
// your hooks and let them do nothing until it is switched on; without, install them only if host->isEnabled(mod).
// host, and the texts in info, stay valid until the game ends. Return null, or an error text if the mod can't run.
// A DLL without this function is loaded only while it is switched on.
typedef const char *(*ModLoadFn)(const ModHost *host, Mod *mod, ModInfo *info);
#endif
