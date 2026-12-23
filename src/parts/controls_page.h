// ---------------------------------------------------------------- controls page: the "Cheat Menu" binding
static bool IsOurKeybind(void *widget) {
    return widget && WidgetType(widget) == kKeybind && KeybindIndex(widget) == kOurKeyIndex;
}

static void ControlsDoneHook(uint32_t width, uint32_t height) {
    void *menu = At<void *>(kMenu);
    if (g_enabled && g_extraControls < 0) { // players 3 and 4 have no cheat key; same size and layout as the game's rows; row 7 is the row of "Accept"
        float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
        Vec2 position = { w * 0.2f, h * 0.28f + 7 * h * 0.03f }, size = { w * 0.3f, h * 0.03f };
        AddPanel(menu, { position.x - 4, position.y }, { size.x - 4, size.y });

        // The widget and the "press a key" prompt read the name from this table; the game leaves our entry empty.
        wcscpy_s(At<wchar_t *>(kKeyNames) + kOurKeyIndex * 256, 256, L"Cheat Menu");
        const int32_t *keys = g_keys[MenuPlayer(menu)];
        void *widget = At<NewFn>(kNew)(0x1E8);
        At<NewKeybindFn>(kNewKeybind)(widget, position, size, 1, kKeybind, kOurKeyIndex, keys[0], keys[1], 0, 0,
                                      Field<int32_t>(menu, 0x838));
        At<AddWidgetFn>(kAddWidget)(menu, widget);
        (*(void (***)(void *))widget)[0x38 / 8](widget);
    }
    g_controlsDone(width, height);
}

static void RefreshValuesHook(void *menu) {
    g_refreshValues(menu);
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (IsOurKeybind(*w)) {
            Field<int32_t>(*w, 0x1E0) = g_keys[MenuPlayer(menu)][0];
            Field<int32_t>(*w, 0x1E4) = g_keys[MenuPlayer(menu)][1];
        }
    // Called once while one of our pages is built, after its last row.
    if (g_texts == kAugTexts || g_texts == kShadowTexts) AddAugs(menu);
    if (g_texts == kSaveTexts) AddSaveValues(menu);
    if (g_texts == kObjectTexts) AddObjects(menu);
    if (g_texts == kEnemyTexts) AddEnemies(menu);
    if (g_texts == kViewTexts) AddViewport(menu);
    if (g_texts == kTapeTexts) AddTapes(menu);
    if (g_texts == kWarpTexts) AddWarps(menu);
    if (g_texts == kDangerTexts) AddDangerZone(menu);
    if (g_texts == kTweakTexts) AddTweaks(menu);
    if (g_texts != kCheatTexts && g_texts != kMoreTexts) return;
    if (g_texts == kCheatTexts) AddMainWindow(menu);
    else AddMoreStats(menu);
    UpdateStatValues(menu);
}

static void DrawKeyHook(void *widget, double time, uint8_t selected) {
    if (!IsOurKeybind(widget) || OurKey(MenuPlayer(At<void *>(kMenu)), 0) >= 0) g_drawKey(widget, time, selected);
}

static void DrawButtonHook(void *widget, double time, uint8_t selected) {
    if (!IsOurKeybind(widget) || OurKey(MenuPlayer(At<void *>(kMenu)), 1) >= 0) g_drawButton(widget, time, selected);
}

static bool RebindHook(void *menu, uint8_t device, int32_t code) {
    void *widget = Field<void *>(menu, 0x228);
    if (!IsOurKeybind(widget) || Field<uint8_t>(menu, 0xC90)) return g_rebind(menu, device, code);
    int32_t player = MenuPlayer(menu), slot = device != 0;
    if (slot) // the game's numbers for the directional pad
        code = code == 10 ? 0x14 : code == 11 ? 0x16 : code == 12 ? 0x15 : code == 13 ? 0x17 : code;
    bool done = code >= 0 && code <= MaxCode(slot) && !UsedByGame(player, slot, code);
    if (done && g_keys[player][slot] != code) {
        g_keys[player][slot] = code;
        SaveConfig();
    }
    RefreshValuesHook(menu);
    Field<uint16_t>(menu, 0xB1) = 0; // no longer waiting for a key
    Field<uint8_t>(menu, 0xC90) = 1;
    if (done) {
        Field<double>(menu, 0x178) = *At<double *>(kMenuClock);
        Field<uint8_t>(menu, 0x220) = 1;
    }
    return done;
}

static void ResetBindingsHook(void *bindings, int32_t player) {
    g_resetBindings(bindings, player);
    int32_t screen = MenuScreen(At<void *>(kMenu));
    if (!IsControls(screen) && !IsSettings(screen)) return; // at game start: keep our saved keys
    if (g_extraControls >= 0) return; // the P2 page shows player 3 or 4: the game reset theirs
    memcpy(g_keys[player == 1], kDefaultKeys, sizeof(kDefaultKeys));
    SaveConfig();
}
