// ---------------------------------------------------------------- crash reporter
// The game's crash reporter (CrashRpt140364.dll, imported by ordinal): crInstallW at startup (0x140508021, IAT slot
// 0x14078D020; on failure the startup takes an error path, so it must not fail), then crSetCrashCallbackW and
// crAddFile2W, whose results are not checked. With the reporter off, the slot gets a stand-in that reports success
// without installing; crashes then go to Windows (event log, no dialog). Switched off during a game: crUninstall.
static const uintptr_t kCrInstallSlot = 0x14078D020;
typedef int (WINAPI *CrInstallFn)(void *info);
static CrInstallFn g_crInstall;

static HMODULE CrashRpt() { return GetModuleHandleW(L"CrashRpt140364.dll"); }

static void RemoveCrashReporter() {
    if (HMODULE dll = CrashRpt())
        if (auto uninstall = (int(WINAPI *)())GetProcAddress(dll, "crUninstall")) uninstall();
}

static int WINAPI CrInstallHook(void *info) {
    if (!g_crashReporter) return 0;
    return g_crInstall ? g_crInstall(info) : 0;
}

static void RedirectCrInstall() { // only if the slot holds CrashRpt's own crInstallW
    HMODULE dll = CrashRpt();
    void *real = dll ? (void *)GetProcAddress(dll, "crInstallW") : nullptr;
    void **slot = At<void **>(kCrInstallSlot);
    DWORD old;
    if (!real || *slot != real || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return;
    g_crInstall = (CrInstallFn)real;
    *slot = (void *)CrInstallHook;
    VirtualProtect(slot, sizeof *slot, old, &old);
}
