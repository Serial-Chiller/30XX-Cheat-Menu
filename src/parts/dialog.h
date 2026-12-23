// ---------------------------------------------------------------- "Cheat responsibly!" dialog
static bool DialogOpen(void *menu) {
    return g_returnScreen != 0 && MenuScreen(menu) == kTwoButtonDialog;
}

static void OpenDialog(void *menu) {
    g_returnScreen = IsFromMainMenu(MenuScreen(menu)) ? kSettingsMainMenu : kSettingsInRun;
    g_texts = kDialogTexts;
    OpenScreenHook(menu, kTwoButtonDialog, 1, 0);
    g_texts = kGameTexts;
}

static void CloseDialog(void *menu) {
    OpenScreenHook(menu, g_returnScreen, 1, 0);
}

static void ApplyShadowRealm();
static void SetEnabled(bool enabled) {
    if (g_enabled == enabled) return;
    g_enabled = enabled;
    SaveConfig();
    ApplyShadowRealm();
}
