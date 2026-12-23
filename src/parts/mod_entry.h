// ---------------------------------------------------------------- called by the mod loader before the game starts
// Before the loader existed, the switch was "Enabled" in CheatMenu.ini: it moves to the loader's Mods.ini.
static void MoveOldSwitch() {
    const UINT old = GetPrivateProfileIntW(L"CheatMenu", L"Enabled", 2, g_configPath);
    if (old == 2) return;
    g_host->setEnabled(g_mod, old == 1);
    WritePrivateProfileStringW(L"CheatMenu", L"Enabled", nullptr, g_configPath);
}

extern "C" __declspec(dllexport) const char *ModLoad(const ModHost *host, Mod *mod, ModInfo *info) {
    g_host = host;
    g_mod = mod;
    info->label = L"Enable Cheat Menu";
    info->dialogTitle = L"Cheat Menu";
    info->dialogText = L"Cheat responsibly!";
    info->dialogYes = L"Okay";
    info->dialogNo = L"No";
    info->setEnabled = SetEnabled;
    if (wcslen(host->gameFolder) + 14 > MAX_PATH) return "The path of the 30XX folder is too long";
    swprintf_s(g_configPath, L"%lsCheatMenu.ini", host->gameFolder);
    MoveOldSwitch();
    LoadConfig();
    g_enabled = host->isEnabled(mod);
    return Install();
}
