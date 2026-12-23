// ---------------------------------------------------------------- finding and loading mods, Mods.ini
} // namespace modloader
struct Mod {
    std::wstring file, path, name;   // "Mod Cheat Menu.dll", its full path, "Cheat Menu"
    std::wstring label;              // text of its row
    ModInfo info;
    bool enabled;                    // as saved
    bool started;                    // enabled when the game started
    bool failed;
};
namespace modloader {
static std::vector<Mod *> g_mods;    // never freed: mods keep their pointer
static std::wstring g_folder;        // the game's, ends with a backslash

static std::wstring IniPath() { return g_folder + L"Mods.ini"; }

static std::wstring IniKey(const Mod &mod) { // "=" would end the key
    std::wstring key = mod.file;
    for (wchar_t &c : key)
        if (c == L'=') c = L'_';
    return key;
}

static bool SavedState(const Mod &mod, bool &known) {
    const UINT value = GetPrivateProfileIntW(L"Mods", IniKey(mod).c_str(), 2, IniPath().c_str());
    known = value != 2;
    return value == 1;
}

static void SaveState(Mod *mod, bool enabled) {
    mod->enabled = enabled;
    const std::wstring ini = IniPath();
    HANDLE file = CreateFileW(ini.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) { // new: as UTF-16, or file names outside the system's code page would be lost
        static const wchar_t start[] = L"\xFEFF[Mods]\r\n";
        DWORD written;
        WriteFile(file, start, sizeof start - sizeof(wchar_t), &written, nullptr);
        CloseHandle(file);
    }
    WritePrivateProfileStringW(L"Mods", IniKey(*mod).c_str(), enabled ? L"1" : L"0", ini.c_str());
}

static void ReportError(const wchar_t *what, const char *error) {
    FILE *f;
    if (_wfopen_s(&f, (g_folder + L"Mods_error.txt").c_str(), L"a, ccs=UTF-8")) return;
    fwprintf(f, L"%s: %hs\n", what, error);
    fclose(f);
}

static bool IsModFile(const wchar_t *name) {
    const size_t length = wcslen(name);
    return length > 7 && !_wcsnicmp(name, L"mod", 3) && !_wcsicmp(name + length - 4, L".dll");
}

static std::wstring ModName(const std::wstring &file) { // "Mod my new character.dll" -> "my new character"
    std::wstring name = file.substr(0, file.size() - 4);
    const size_t start = name.find_first_not_of(L" _-", 3);
    if (start != std::wstring::npos) name = name.substr(start);
    if (name.size() > 40) name = name.substr(0, 37) + L"...";
    return name;
}

static void FindMods() { // the game's folder, "mod" and "mods", without their subfolders
    for (const wchar_t *sub : { L"", L"mod\\", L"mods\\" }) {
        const std::wstring folder = g_folder + sub;
        std::vector<std::wstring> files;
        WIN32_FIND_DATAW found;
        HANDLE search = FindFirstFileW((folder + L"*").c_str(), &found);
        if (search == INVALID_HANDLE_VALUE) continue;
        do {
            if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && IsModFile(found.cFileName)) files.push_back(found.cFileName);
        } while (FindNextFileW(search, &found));
        FindClose(search);
        std::sort(files.begin(), files.end(), [](const std::wstring &a, const std::wstring &b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
        for (const std::wstring &file : files) {
            bool known = false;
            for (const Mod *mod : g_mods) known = known || !_wcsicmp(mod->file.c_str(), file.c_str());
            if (known) continue; // the same file in two folders: the first one counts
            Mod *mod = new Mod();
            mod->file = file;
            mod->path = folder + file;
            mod->name = ModName(file);
            mod->label = L"Enable " + mod->name;
            g_mods.push_back(mod);
        }
    }
}

enum FileKind { kNoMod, kPlainDll, kModDll };
static FileKind KindOf(const std::wstring &path) { // without running any of its code
    HMODULE map = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!map) return kNoMod;
    const uint8_t *image = (const uint8_t *)((uintptr_t)map & ~(uintptr_t)3);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(image + ((const IMAGE_DOS_HEADER *)image)->e_lfanew);
    FileKind kind = kNoMod;
    if (nt->FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64) {
        kind = kPlainDll;
        const IMAGE_DATA_DIRECTORY &directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
        if (directory.Size) {
            const IMAGE_EXPORT_DIRECTORY *exports = (const IMAGE_EXPORT_DIRECTORY *)(image + directory.VirtualAddress);
            const DWORD *names = (const DWORD *)(image + exports->AddressOfNames);
            for (DWORD i = 0; i < exports->NumberOfNames; ++i)
                if (!strcmp((const char *)image + names[i], "ModLoad")) kind = kModDll;
        }
    }
    FreeLibrary(map);
    return kind;
}

static bool HostIsEnabled(Mod *mod) { return mod->enabled; }
static ModHost g_host = { sizeof(ModHost), kModApiVersion, 0, nullptr, HookAll, HostIsEnabled, SaveState };

static const char *LoadMod(Mod *mod) {
    const FileKind kind = KindOf(mod->path);
    if (kind == kNoMod) return "This is not a 64-bit DLL";
    if (kind == kPlainDll && !mod->enabled) return nullptr;
    HMODULE dll = LoadLibraryExW(mod->path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH); // finds DLLs next to it
    if (!dll) {
        static char message[80];
        sprintf_s(message, "The DLL could not be loaded (Windows error %lu)", GetLastError());
        return message;
    }
    ModLoadFn load = (ModLoadFn)GetProcAddress(dll, "ModLoad");
    if (!load) return nullptr;
    ModInfo info = {};
    info.size = sizeof info;
    if (const char *error = load(&g_host, mod, &info)) return error;
    if (info.label && *info.label) mod->label = info.label;
    if (!info.dialogTitle || !info.dialogText || !info.dialogYes || !info.dialogNo) info.dialogText = nullptr;
    mod->info = info;
    return nullptr;
}

static void LoadMods() {
    g_host.gameBase = g_base;
    g_host.gameFolder = g_folder.c_str();
    FindMods();
    for (Mod *mod : g_mods) {
        bool known;
        mod->enabled = SavedState(*mod, known); // a new mod starts switched off
        if (const char *error = LoadMod(mod)) {
            mod->failed = true;
            ReportError(mod->file.c_str(), error);
        }
        mod->started = mod->enabled;
        SavedState(*mod, known);
        if (!known) SaveState(mod, mod->enabled); // so that every mod is listed in the file
    }
}

static void SwitchMod(Mod *mod, bool enabled) {
    if (mod->enabled == enabled) return;
    SaveState(mod, enabled);
    if (!mod->failed && mod->info.setEnabled) mod->info.setEnabled(enabled);
}
static bool NeedsRestart(const Mod &mod) { return !mod.failed && !mod.info.setEnabled && mod.enabled != mod.started; }
