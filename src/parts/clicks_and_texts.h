// ---------------------------------------------------------------- clicks, back, texts
// The same conditions under which the game itself ignores a click.
static bool ClickIgnored(void *menu, void *widget) {
    int32_t type = WidgetType(widget);
    return (type >= 0x10 && type <= 0x13) ||
           *At<double *>(kMenuClock) < Field<double>(menu, 0x180) ||
           Field<uint8_t>(menu, 0xD34) || Field<uint8_t>(menu, 0xD35);
}

static int32_t ActivateHook(void *menu, void *widget, uint8_t alternate) {
    if (widget && !ClickIgnored(menu, widget)) {
        if (DialogOpen(menu)) {
            int32_t code = WidgetCode(widget);
            if (code == kCodeFirstButton || code == kCodeSecondButton) {
                SetEnabled(code == kCodeFirstButton);
                CloseDialog(menu);
            }
            return 0;
        }
        if (CheatWindowOpen(menu)) {
            ClickCheatWindow(menu, widget);
            return 0;
        }
        if (IsSettings(MenuScreen(menu)) && WidgetType(widget) == kCheckbox && WidgetOption(widget) == kIdCheatMenu) {
            OpenDialog(menu);
            return 0;
        }
        if (IsSettings(MenuScreen(menu)) && ControlsButton(widget) >= 0) { // ours in place of the game's rows
            const int32_t button = ControlsButton(widget);
            if (button >= 2) OpenExtraControls(menu, button - 2);
            else OpenScreenHook(menu, button ? kControlsP2 : kControlsP1, 1, 0);
            return 0;
        }
        if (IsSettings(MenuScreen(menu)) && WidgetType(widget) != kCheckbox && IsExtraControls(WidgetId(widget))) {
            OpenExtraControls(menu, WidgetId(widget) - kIdControlsP3);
            return 0;
        }
    }
    return g_activate(menu, widget, alternate);
}

static void BackHook(void *menu) {
    bool dialog = DialogOpen(menu);
    if (g_typing >= 0 && CheatWindowOpen(menu)) {
        EndTyping(false);
        PlayMenuSound(kSoundBack);
        return;
    }
    if ((dialog || CheatWindowOpen(menu)) && !Field<uint8_t>(menu, 0xE09) && !Field<uint8_t>(menu, 0xD35)) {
        bool subWindow = !dialog && g_cheatWindow != kMainWindow;
        PlayMenuSound(dialog || subWindow ? kSoundBack : kSoundResume);
        Field<uint8_t>(menu, 0xB0) = 0;
        if (dialog) CloseDialog(menu);
        else if (subWindow) CloseSubWindow(menu);
        else CloseCheatWindow(menu);
        return;
    }
    g_back(menu);
}

static const wchar_t *GetTextHook(GameString *key) {
    static const struct { int32_t texts; const char *key; const wchar_t *text; } kTexts[] = {
        { kDialogTexts, "menu_entropycluster", L"Cheat Menu" },
        { kDialogTexts, "warning_entropy_last_session", L"Cheat responsibly!" },
        { kDialogTexts, "warning_entropy_last_session_keep", L"Okay" },
        { kDialogTexts, "warning_entropy_last_session_remove", L"No" },
        { kCheatTexts, "menu_visibility", L"Cheat Menu" },
        { kMoreTexts, "menu_visibility", kMoreGroups[0].heading },
        { kSaveTexts, "menu_visibility", L"Permanent values" },
        { kAugTexts, "menu_visibility", L"Augs" }, // replaced by the name of the section
        { kObjectTexts, "menu_visibility", L"From the HQ" },
        { kEnemyTexts, "menu_visibility", L"Enemies" }, // replaced by the name of the level
        { kViewTexts, "menu_visibility", L"Camera" },
        { kTapeTexts, "menu_visibility", L"Cut content" },
        { kWarpTexts, "menu_visibility", L"Current level" },
        { kDangerTexts, "menu_visibility", L"Local co-op" },
        { kTweakTexts, "menu_visibility", L"Boss attacks" },
        { kShadowTexts, "menu_visibility", L"Augs" }, // replaced by the name of the section
    };
    const wchar_t *replacement = nullptr;
    if (g_texts != kGameTexts) {
        const char *name = key->capacity > 15 ? key->heap : key->local;
        for (const auto &t : kTexts)
            if (t.texts == g_texts && !strcmp(name, t.key)) replacement = t.text;
    }
    const wchar_t *text = g_getText(key); // always call it: it also frees the key
    return replacement ? replacement : text;
}
