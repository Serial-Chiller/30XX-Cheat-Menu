// ---------------------------------------------------------------- "Mods" in the settings and its page
// The page is the game's Visibility page with our rows instead of its own, the dialog one of the game's with two
// buttons. Both get their texts from GetTextHook while they are built.
static OpenScreenFn g_openScreen;
static ActivateFn g_activate;
static MenuFn g_back, g_refreshValues;
static BuildOptionsFn g_buildOptions;
static GetTextFn g_getText;

static enum { kNoPage, kListPage, kDialogPage } g_page; // which of ours is open
static bool g_opening;                                  // the next screen to open is ours
static bool g_building;                                 // it is being built
static int32_t g_returnScreen;                          // settings page to go back to
static size_t g_firstMod;                               // first one on the page
static Mod *g_dialogMod;
static void *g_info;                                    // text below the rows

static bool PageOpen(void *menu)   { return g_page == kListPage && MenuScreen(menu) == kVisibilityPage; }
static bool DialogOpen(void *menu) { return g_page == kDialogPage && MenuScreen(menu) == kTwoButtonDialog; }

static Option *FindOption(int32_t id) {
    OptionList *list = MainOptions();
    for (Option *o = list->begin; o != list->end; ++o)
        if (o->id == id) return o;
    return nullptr;
}

static void BuildOptionsHook(void *options, uint32_t width, uint32_t height) {
    g_buildOptions(options, width, height);
    Option *stuck = FindOption(kIdStuck);
    if (!stuck || FindOption(kIdMods)) return;
    Option entry = *stuck;
    memset(entry.label, 0, sizeof entry.label);
    wcscpy_s(entry.label, L"Mods");
    entry.id = kIdMods;
    entry.action = kPlainAction;
    entry.row = 1;
    At<InsertOptionFn>(kInsertOption)(MainOptions(), stuck, &entry);
}

static bool IsCheckboxHook(int32_t option) { // replaces the game's function, which only reads this table
    return (option >= kIdModRows && option < kIdModRows + kRowsPerPage) || At<const uint8_t *>(kCheckboxTable)[option] != 0;
}

static void ArrangeRows(void *menu, int32_t screen) { // row 1 belongs to "Delete Save Data", shown only from the main menu
    Option *mods = FindOption(kIdMods), *stuck = FindOption(kIdStuck);
    if (!mods || !stuck) return;
    mods->row = IsFromMainMenu(screen) || DeleteSaveShown(menu) ? 2 : 1;
    stuck->row = mods->row + 1;
}

static void OpenScreenHook(void *menu, int32_t screen, uint8_t fadeOld, uint8_t force) {
    if (!g_opening) g_page = kNoPage; // the game or a mod opens a screen of its own
    g_building = g_opening;
    g_opening = false;
    if (IsSettings(screen)) ArrangeRows(menu, screen);
    g_openScreen(menu, screen, fadeOld, force);
    g_building = false;
}

// Through the game's function, so that mods which watch the screens see ours too.
static void OpenOwnScreen(void *menu, int32_t screen) {
    g_opening = true;
    At<OpenScreenFn>(kOpenScreen)(menu, screen, 1, 1);
    g_opening = false;
}

static void *FindRow(void *menu, int32_t id) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*w && (WidgetType(*w) == kCheckbox ? WidgetOption(*w) : WidgetId(*w)) == id) return *w;
    return nullptr;
}

static void SelectRow(void *menu, int32_t id) {
    void *row = FindRow(menu, id), *&selected = Field<void *>(menu, 0x228);
    if (!row || row == selected) return;
    if (selected) At<SelectStateFn>(kSelectState)(selected, 0, 1);
    selected = row;
    At<SelectStateFn>(kSelectState)(selected, 1, 1);
}

static Mod *ModOfRow(int32_t id) {
    const size_t row = (size_t)(id - kIdModRows);
    return id >= kIdModRows && row < kRowsPerPage && g_firstMod + row < g_mods.size() ? g_mods[g_firstMod + row] : nullptr;
}

static std::wstring InfoText() {
    if (g_mods.empty()) return L"No mods found. Put them into the 30XX folder; their names must start with \"Mod\".";
    for (const Mod *mod : g_mods)
        if (NeedsRestart(*mod)) return L"\"" + mod->name + L"\" takes effect after a restart.";
    for (const Mod *mod : g_mods)
        if (mod->failed) return L"\"" + mod->name + L"\" could not be loaded, see Mods_error.txt.";
    return L" ";
}

static void UpdatePage(void *menu) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*w && WidgetType(*w) == kCheckbox)
            if (const Mod *mod = ModOfRow(WidgetOption(*w))) CheckboxState(*w) = mod->enabled;
    if (void *object = g_info ? Field<void *>(g_info, 0x90) : nullptr) wcscpy_s(&Field<wchar_t>(object, 0x2020), 128, InfoText().c_str());
}

static void AddInfo(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90), u = h / 1080;
    g_info = At<NewFn>(kNew)(0x1B8);
    At<NewTextFn>(kNewText)(g_info, { w / 2 - 670 * u, h * 0.78f }, { 1340 * u, h * 0.03f }, 1, kPanel, 0, "", InfoText().c_str(),
                            nullptr, 0, 0, 0, 0);
    At<AddWidgetFn>(kAddWidget)(menu, g_info);
    if (void *object = Field<void *>(g_info, 0x90)) {
        uint32_t &flags = Field<uint32_t>(object, 0x4038);
        flags = (flags & ~0x2Au) | 2; // horizontally centered
    }
    (*(void (***)(void *))g_info)[0x38 / 8](g_info); // vertically centered
}

static void RefreshValuesHook(void *menu) {
    g_refreshValues(menu);
    if (g_page != kListPage) return;
    if (g_building) AddInfo(menu); // called once while the page is built, after its last row
    if (g_building || PageOpen(menu)) UpdatePage(menu);
}

static void OpenPage(void *menu) {
    static Option rows[kRowsPerPage + 1];
    memset(rows, 0, sizeof rows);
    int32_t count = 0;
    if (g_firstMod >= g_mods.size()) g_firstMod = 0;
    for (; count < kRowsPerPage && g_firstMod + count < g_mods.size(); ++count) {
        rows[count].id = kIdModRows + count;
        rows[count].row = count;
        wcsncpy_s(rows[count].label, g_mods[g_firstMod + count]->label.c_str(), _TRUNCATE);
    }
    if (g_mods.size() > kRowsPerPage) {
        const size_t pages = (g_mods.size() + kRowsPerPage - 1) / kRowsPerPage;
        rows[count].id = kIdNextPage;
        rows[count].row = kRowsPerPage + 1;
        rows[count].action = kPlainAction;
        swprintf_s(rows[count++].label, L"More mods (page %zu of %zu)", g_firstMod / kRowsPerPage + 1, pages);
    }
    OptionList *list = VisibilityOptions(), original = *list; // the game copies the list
    *list = { rows, rows + count, rows + count };
    g_page = kListPage;
    g_info = nullptr;
    OpenOwnScreen(menu, kVisibilityPage);
    *list = original;
}

static void ClosePage(void *menu) {
    At<OpenScreenFn>(kOpenScreen)(menu, g_returnScreen, 1, 0);
    SelectRow(menu, kIdMods);
}

static void OpenDialog(void *menu, Mod *mod) {
    g_dialogMod = mod;
    g_page = kDialogPage;
    OpenOwnScreen(menu, kTwoButtonDialog);
}

static void CloseDialog(void *menu) {
    OpenPage(menu);
    for (int32_t row = 0; row < kRowsPerPage; ++row)
        if (ModOfRow(kIdModRows + row) == g_dialogMod) SelectRow(menu, kIdModRows + row);
}

// The same conditions under which the game itself ignores a click.
static bool ClickIgnored(void *menu, void *widget) {
    const int32_t type = WidgetType(widget);
    return (type >= 0x10 && type <= 0x13) || *At<double *>(kMenuClock) < Field<double>(menu, 0x180) ||
           Field<uint8_t>(menu, 0xD34) || Field<uint8_t>(menu, 0xD35);
}

static void ClickPage(void *menu, void *widget) {
    if (WidgetType(widget) == kCheckbox) {
        Mod *mod = ModOfRow(WidgetOption(widget));
        if (!mod) return;
        if (mod->info.dialogText && !mod->failed) {
            OpenDialog(menu, mod);
            return;
        }
        SwitchMod(mod, !mod->enabled);
        UpdatePage(menu);
    } else if (WidgetTarget(widget) == kTargetBack) {
        Field<int32_t>(menu, 0x88C) = kSoundBack; // the sound of this click
        ClosePage(menu);
    } else if (WidgetId(widget) == kIdNextPage) {
        g_firstMod += kRowsPerPage;
        OpenPage(menu);
        SelectRow(menu, kIdNextPage);
    }
}

static int32_t ActivateHook(void *menu, void *widget, uint8_t alternate) {
    if (!widget || ClickIgnored(menu, widget)) return g_activate(menu, widget, alternate);
    if (DialogOpen(menu)) {
        const int32_t code = WidgetCode(widget);
        if (code == kCodeFirstButton || code == kCodeSecondButton) {
            SwitchMod(g_dialogMod, code == kCodeFirstButton);
            CloseDialog(menu);
        }
        return 0;
    }
    if (PageOpen(menu)) {
        ClickPage(menu, widget);
        return 0;
    }
    if (IsSettings(MenuScreen(menu)) && WidgetType(widget) != kCheckbox && WidgetId(widget) == kIdMods) {
        g_returnScreen = IsFromMainMenu(MenuScreen(menu)) ? kSettingsMainMenu : kSettingsInRun;
        g_firstMod = 0;
        OpenPage(menu);
        return 0;
    }
    return g_activate(menu, widget, alternate);
}

static void BackHook(void *menu) {
    if ((!DialogOpen(menu) && !PageOpen(menu)) || Field<uint8_t>(menu, 0xE09) || Field<uint8_t>(menu, 0xD35)) {
        g_back(menu);
        return;
    }
    At<PlaySoundFn>(kPlaySound)(kSoundBack);
    Field<uint8_t>(menu, 0xB0) = 0;
    if (DialogOpen(menu)) CloseDialog(menu);
    else ClosePage(menu);
}

static const wchar_t *GetTextHook(GameString *key) {
    const wchar_t *replacement = nullptr;
    if (g_building) {
        const char *name = key->capacity > 15 ? key->heap : key->local;
        if (g_page == kListPage) {
            if (!strcmp(name, "menu_visibility")) replacement = L"Mods";
        } else if (g_page == kDialogPage) {
            const ModInfo &info = g_dialogMod->info;
            if (!strcmp(name, "menu_entropycluster")) replacement = info.dialogTitle;
            if (!strcmp(name, "warning_entropy_last_session")) replacement = info.dialogText;
            if (!strcmp(name, "warning_entropy_last_session_keep")) replacement = info.dialogYes;
            if (!strcmp(name, "warning_entropy_last_session_remove")) replacement = info.dialogNo;
        }
    }
    const wchar_t *text = g_getText(key); // always call it: it also frees the key
    return replacement ? replacement : text;
}

static const ModHook g_pageHooks[] = {
    { kOpenScreen,    5, { 0x44, 0x88, 0x4C, 0x24, 0x20 }, (void *)OpenScreenHook,    (void **)&g_openScreen },
    { kActivate,      5, { 0x48, 0x89, 0x5C, 0x24, 0x18 }, (void *)ActivateHook,      (void **)&g_activate },
    { kBack,          5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)BackHook,          (void **)&g_back },
    { kBuildOptions,  5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)BuildOptionsHook,  (void **)&g_buildOptions },
    { kGetText,       5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)GetTextHook,       (void **)&g_getText },
    { kRefreshValues, 5, { 0x40, 0x55, 0x53, 0x41, 0x54 }, (void *)RefreshValuesHook, (void **)&g_refreshValues },
    { kIsCheckbox,    5, { 0x48, 0x63, 0xC1, 0x48, 0x8D }, (void *)IsCheckboxHook,    nullptr, kModHookReplace },
};

static const char *InstallPage() {
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(g_base + ((const IMAGE_DOS_HEADER *)g_base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != kExeTimestamp)
        return "This version of 30XX.exe is not supported. Mods are still loaded as set in Mods.ini";
    return HookAll(nullptr, g_pageHooks, ARRAYSIZE(g_pageHooks));
}
