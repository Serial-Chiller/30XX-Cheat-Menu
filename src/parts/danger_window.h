// ---------------------------------------------------------------- "Danger Zone" window
// The experimental features (user's wish: in their own window, with a warning). For now only local co-op with 3-4.
static const int32_t kDangerNoteLines = 5;
static void *g_dangerNotes[kDangerNoteLines];
static int32_t g_dangerStat = -1; // whose notes are shown

// Only the notes of the selected row (user's wish); elsewhere (Back) the last ones stay.
static void ShowDangerNotes(void *menu) {
    static const wchar_t *const coop[] = {
        L"Players 3 and 4 join while local co-op is on.",
        L"Their controls: Settings, \"Change Controls (P3)\" and \"(P4)\".",
        L"After a boss, their rewards appear to the left of the others.",
        L"Bosses get +50 % HP for each player after the first, as with 2 players.",
        L"Not supported: pausing by players 3 and 4, \"Save and quit\" with 3-4 players.",
    };
    static const wchar_t *const hud[] = {
        L"Where the health bars of players 3 and 4 are shown:",
        L"Right side: at the top right. Left side: below those of player 2.",
    };
    static const wchar_t *const crash[] = {
        L"Off: don't annoy Batterystaple Games with crash reports from this mod.",
        L"Off works at once; On again only after a restart.",
    };
    const int32_t button = StatButton(Field<void *>(menu, 0x228));
    const int32_t stat = button < 0 ? (g_dangerStat < 0 ? kCoopStat : g_dangerStat) : button / 2;
    const wchar_t *const *lines = stat == kHudSideStat ? hud : stat == kCrashStat ? crash : coop;
    const int32_t count = stat == kHudSideStat ? ARRAYSIZE(hud) : stat == kCrashStat ? ARRAYSIZE(crash) : ARRAYSIZE(coop);
    g_dangerStat = stat;
    for (int32_t i = 0; i < kDangerNoteLines; ++i)
        if (wchar_t *text = WidgetText(g_dangerNotes[i])) wcscpy_s(text, 128, i < count ? lines[i] : L" ");
}

static void UpdateStatValues(void *menu);
static void AddDangerZone(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, row = h * 0.03f, top = h * 0.18f + row, left = w / 2 - 375 * u, wide = w / 2 - 670 * u;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Danger Zone");
    // the value column is wide enough for "Right side"
    const StatColumns x = { { left, 750 * u }, { left, 360 * u }, { left + 370 * u, 60 * u }, { left + 430 * u, 260 * u }, { left + 690 * u, 60 * u } };
    AddStatRow(menu, x, top, row, kCoopStat, true);
    AddStatRow(menu, x, top + row, row, kHudSideStat, false);
    AddStatRow(menu, x, top + 2 * row, row, kCrashStat, true);
    for (int32_t i = 0; i < kDangerNoteLines; ++i)
        g_dangerNotes[i] = AddText(menu, { wide, top + (i + 4) * row }, { 1340 * u, row }, kPanel, 0, L" ", kAlignCenter);
    void *warning = AddText(menu, { wide, top + (kDangerNoteLines + 5) * row }, { 1340 * u, row }, kPanel, 0,
                            L"Warning: These features are not well tested and may cause issues.", kAlignCenter);
    if (void *object = Field<void *>(warning, 0x90)) Field<uint8_t>(object, kTextRed) = 1;
    UpdateStatValues(menu);
}
