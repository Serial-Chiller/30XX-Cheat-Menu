// 30XX mod loader - loaded by the game as dinput8.dll from its folder.
// Forwards DirectInput to the system DLL, loads every "Mod*.dll" and adds the "Mods" page to the settings, where they
// are switched on and off. It contains nothing that belongs to a single mod and changes no game file.
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
#include "30xx_mod.h"

namespace modloader {
#include "game.h"
#include "hooks.h"
#include "mods.h" // leaves the namespace for struct Mod
#include "page.h"

// ---------------------------------------------------------------- start
static void Start(HMODULE exe, const wchar_t *folder) {
    g_base = (uintptr_t)exe;
    g_folder = folder;
    DeleteFileW((g_folder + L"Mods_error.txt").c_str()); // of the last start
    if (const char *error = InstallPage()) ReportError(L"\"Mods\" page not available", error); // first: mods build on it
    LoadMods();
}

// Mods are loaded when Windows starts the game's own code: all of its DLLs are ready by then, nothing of the game has
// run yet, and other DLLs may be loaded, which isn't allowed inside DllMain.
static uint8_t g_entryBytes[14], *g_entry;
static wchar_t g_startFolder[MAX_PATH];

static bool WriteEntry(const uint8_t *bytes) {
    DWORD old;
    if (!VirtualProtect(g_entry, sizeof g_entryBytes, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(g_entry, bytes, sizeof g_entryBytes);
    VirtualProtect(g_entry, sizeof g_entryBytes, old, &old);
    FlushInstructionCache(GetCurrentProcess(), g_entry, sizeof g_entryBytes);
    return true;
}

static DWORD WINAPI EntryHook(void *argument) {
    WriteEntry(g_entryBytes);
    Start(GetModuleHandleW(nullptr), g_startFolder);
    return ((DWORD(WINAPI *)(void *))g_entry)(argument);
}

static void HookEntry() {
    HMODULE exe = GetModuleHandleW(nullptr);
    const DWORD n = GetModuleFileNameW(exe, g_startFolder, MAX_PATH);
    wchar_t *name = n && n < MAX_PATH ? wcsrchr(g_startFolder, L'\\') : nullptr;
    if (!name || _wcsicmp(name + 1, L"30XX.exe")) return; // not the game: only forward DirectInput
    name[1] = 0;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)((uint8_t *)exe + ((const IMAGE_DOS_HEADER *)exe)->e_lfanew);
    g_entry = (uint8_t *)exe + nt->OptionalHeader.AddressOfEntryPoint;
    memcpy(g_entryBytes, g_entry, sizeof g_entryBytes);
    uint8_t jump[14];
    WriteAbsoluteJump(jump, (const void *)EntryHook);
    WriteEntry(jump);
}

// ---------------------------------------------------------------- dinput8 forwarding
static FARPROC SystemFunction(const char *name) {
    static HMODULE dll;
    if (!dll) {
        wchar_t path[MAX_PATH];
        UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (!n || n + 13 > MAX_PATH) return nullptr;
        wcscat_s(path, L"\\dinput8.dll");
        dll = LoadLibraryW(path);
    }
    return dll ? GetProcAddress(dll, name) : nullptr;
}
} // namespace modloader

extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE a, DWORD b, REFIID c, LPVOID *d, LPUNKNOWN e) {
    auto f = (HRESULT(WINAPI *)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN))modloader::SystemFunction("DirectInput8Create");
    return f ? f(a, b, c, d, e) : E_FAIL;
}
extern "C" HRESULT WINAPI Proxy_DllCanUnloadNow() { return S_FALSE; }
extern "C" HRESULT WINAPI Proxy_DllGetClassObject(REFCLSID a, REFIID b, LPVOID *c) {
    auto f = (HRESULT(WINAPI *)(REFCLSID, REFIID, LPVOID *))modloader::SystemFunction("DllGetClassObject");
    return f ? f(a, b, c) : CLASS_E_CLASSNOTAVAILABLE;
}
extern "C" const void *WINAPI Proxy_GetdfDIJoystick() {
    auto f = (const void *(WINAPI *)())modloader::SystemFunction("GetdfDIJoystick");
    return f ? f() : nullptr;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID atStart) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    if (atStart) modloader::HookEntry(); // null: loaded later by a program, whose entry point has already run
    return TRUE;
}
