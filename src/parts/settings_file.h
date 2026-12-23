// ---------------------------------------------------------------- settings file
static const wchar_t *const kKeyEntries[2][2] = { { L"KeyP1", L"ButtonP1" }, { L"KeyP2", L"ButtonP2" } };

static int32_t MaxCode(int32_t device) { return device ? 0x1F : 0xFF; }

// "P3Keys=200,20,208,22,...": the 17 bindings of the game, keyboard and controller each.
static void LoadExtraPlayer(int32_t extra) {
    wchar_t name[16], text[512];
    memcpy(g_extraKeys[extra], kDefaultBindings, sizeof kDefaultBindings);
    swprintf_s(name, L"P%dKeys", extra + 3);
    GetPrivateProfileStringW(L"CheatMenu", name, L"", text, ARRAYSIZE(text), g_configPath);
    int32_t values[17 * 2], count = 0;
    for (wchar_t *p = text, *end; count < 17 * 2 && *p; p = *end == L',' ? end + 1 : end) {
        const long value = wcstol(p, &end, 10);
        if (end == p) break;
        values[count++] = (int32_t)value;
    }
    if (count == 17 * 2)
        for (int32_t i = 0; i < 17 * 2; ++i)
            if (values[i] >= 0 && values[i] <= MaxCode(i % 2)) g_extraKeys[extra][i / 2][i % 2] = values[i];
    swprintf_s(name, L"P%dDevice", extra + 3);
    const int32_t device = (int32_t)GetPrivateProfileIntW(L"CheatMenu", name, extra + 3, g_configPath);
    g_extraDevice[extra] = device >= 0 && device <= 16 ? device : extra + 3;
}

static bool OnShadowPage(int32_t id) {
    for (const AugPage &page : kShadowPages)
        for (int32_t i = 0; i < page.count; ++i)
            if (page.ids[i] == id) return true;
    return false;
}

// "ShadowRealm=1C5,2A3": the red augs by hexadecimal ID. Missing: the game's default, only Meganut. Empty: none.
static void LoadShadowRealm() {
    memset(g_shadowRed, 0, sizeof g_shadowRed);
    wchar_t text[4096];
    GetPrivateProfileStringW(L"CheatMenu", L"ShadowRealm", L"default", text, ARRAYSIZE(text), g_configPath);
    if (!wcscmp(text, L"default")) {
        g_shadowRed[kMeganut] = true;
        return;
    }
    for (wchar_t *p = text, *end; *p; p = *end == L',' ? end + 1 : end) {
        const long id = wcstol(p, &end, 16);
        if (end == p) break;
        if (id > 0 && id < kItemSlots && OnShadowPage(id)) g_shadowRed[id] = true;
    }
}

static void SaveShadowRealm() {
    wchar_t text[4096] = L"";
    for (int32_t id = 0; id < kItemSlots; ++id)
        if (g_shadowRed[id] && OnShadowPage(id))
            swprintf_s(text + wcslen(text), ARRAYSIZE(text) - wcslen(text), *text ? L",%X" : L"%X", id);
    WritePrivateProfileStringW(L"CheatMenu", L"ShadowRealm", text, g_configPath);
}

static void LoadConfig() {
    g_enabled = GetPrivateProfileIntW(L"CheatMenu", L"Enabled", 0, g_configPath) == 1;
    LoadShadowRealm();
    for (int p = 0; p < 2; ++p)
        for (int d = 0; d < 2; ++d) {
            int32_t code = (int32_t)GetPrivateProfileIntW(L"CheatMenu", kKeyEntries[p][d], kDefaultKeys[d], g_configPath);
            g_keys[p][d] = code >= 0 && code <= MaxCode(d) ? code : kDefaultKeys[d];
        }
    const int32_t players = (int32_t)GetPrivateProfileIntW(L"CheatMenu", L"CoopPlayers", 2, g_configPath);
    g_coopPlayers = players >= 2 && players <= kMaxCoopPlayers ? players : 2;
    g_extraHudLeft = GetPrivateProfileIntW(L"CheatMenu", L"ExtraHudLeft", 0, g_configPath) == 1;
    g_crashReporter = GetPrivateProfileIntW(L"CheatMenu", L"CrashReporter", 1, g_configPath) != 0;
    for (int32_t i = 0; i < kTweakCount; ++i) g_tweaks[i] = GetPrivateProfileIntW(L"CheatMenu", kTweakKeys[i], 0, g_configPath) == 1;
    for (int32_t extra = 0; extra < kExtraPlayers; ++extra) LoadExtraPlayer(extra);
}

static void SaveValue(const wchar_t *name, int32_t value) {
    wchar_t text[16];
    swprintf_s(text, L"%d", value);
    WritePrivateProfileStringW(L"CheatMenu", name, text, g_configPath);
}

static void SaveConfig() {
    SaveValue(L"Enabled", g_enabled);
    for (int p = 0; p < 2; ++p)
        for (int d = 0; d < 2; ++d) SaveValue(kKeyEntries[p][d], g_keys[p][d]);
    SaveValue(L"CoopPlayers", g_coopPlayers);
    SaveValue(L"ExtraHudLeft", g_extraHudLeft);
    SaveValue(L"CrashReporter", g_crashReporter);
    SaveShadowRealm();
    for (int32_t i = 0; i < kTweakCount; ++i) SaveValue(kTweakKeys[i], g_tweaks[i]);
    for (int32_t extra = 0; extra < kExtraPlayers; ++extra) {
        wchar_t name[16], text[512] = L"";
        for (int32_t i = 0; i < 17 * 2; ++i)
            swprintf_s(text + wcslen(text), ARRAYSIZE(text) - wcslen(text), i ? L",%d" : L"%d", g_extraKeys[extra][i / 2][i % 2]);
        swprintf_s(name, L"P%dKeys", extra + 3);
        WritePrivateProfileStringW(L"CheatMenu", name, text, g_configPath);
        swprintf_s(name, L"P%dDevice", extra + 3);
        SaveValue(name, g_extraDevice[extra]);
    }
}

// ---------------------------------------------------------------- our key
static int32_t *GameKey(int32_t player, int32_t index, int32_t device) {
    return At<int32_t *>(kBindings) + player * 34 + index * 2 + device;
}

static bool UsedByGame(int32_t player, int32_t device, int32_t code) {
    for (int32_t i = 0; i < kGameKeys; ++i)
        if (*GameKey(player, i, device) == code) return true;
    return false;
}

// The game's own bindings always win: ours counts as unassigned (-1) while the game uses the same key.
static int32_t OurKey(int32_t player, int32_t device) {
    int32_t code = g_keys[player][device];
    return UsedByGame(player, device, code) ? -1 : code;
}
