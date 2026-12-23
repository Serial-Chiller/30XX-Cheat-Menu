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

extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE a, DWORD b, REFIID c, LPVOID *d, LPUNKNOWN e) {
    auto f = (HRESULT(WINAPI *)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN))SystemFunction("DirectInput8Create");
    return f ? f(a, b, c, d, e) : E_FAIL;
}
extern "C" HRESULT WINAPI Proxy_DllCanUnloadNow() { return S_FALSE; }
extern "C" HRESULT WINAPI Proxy_DllGetClassObject(REFCLSID a, REFIID b, LPVOID *c) {
    auto f = (HRESULT(WINAPI *)(REFCLSID, REFIID, LPVOID *))SystemFunction("DllGetClassObject");
    return f ? f(a, b, c) : CLASS_E_CLASSNOTAVAILABLE;
}
extern "C" const void *WINAPI Proxy_GetdfDIJoystick() {
    auto f = (const void *(WINAPI *)())SystemFunction("GetdfDIJoystick");
    return f ? f() : nullptr;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    HMODULE exe = GetModuleHandleW(nullptr);
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(exe, path, MAX_PATH);
    const wchar_t *name = n && n < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
    if (!name || _wcsicmp(name + 1, L"30XX.exe")) return TRUE; // not the game: only forward DirectInput
    wcscpy_s(g_configPath, path);
    wcscpy_s(g_configPath + (name + 1 - path), MAX_PATH - (name + 1 - path), L"CheatMenu.ini");
    LoadConfig();
    if (const char *error = Install((uintptr_t)exe)) {
        FILE *f;
        if (!_wfopen_s(&f, L"CheatMenu_error.txt", L"w")) {
            fprintf(f, "Cheat menu not loaded: %s\nThe game runs without it.\n", error);
            fclose(f);
        }
    }
    return TRUE;
}
