// ---------------------------------------------------------------- moving, opening and closing
// The game only moves up and down on this page and ignores columns. Up/down: stay in the column by hiding the
// others for a moment. Left/right: go to the nearest button of the next column, among the cheats or among the stats.
static bool MoveHook(void *menu, uint32_t direction) {
    if (!CheatWindowOpen(menu)) {
        if (IsSettings(MenuScreen(menu)) && g_controlButtons[0]) return MoveInSettings(menu, direction, g_move);
        return g_move(menu, direction);
    }
    if (g_cheatWindow == kAugWindow || g_cheatWindow == kShadowWindow) return MoveInAugWindow(menu, direction);
    if (g_cheatWindow == kSaveWindow) return MoveInSaveWindow(menu, direction);
    if (g_cheatWindow == kEnemyWindow) return MoveInEnemyWindow(menu, direction);
    if (g_cheatWindow == kViewWindow) return MoveInViewWindow(menu, direction);
    PointerList &widgets = Field<PointerList>(menu, 0);
    void *selected = Field<void *>(menu, 0x228);
    const int32_t column = StatColumn(selected), side = CheatSide(selected);
    if (column >= 0) g_statColumn = column;
    if (side >= 0 && g_statColumn / 2 != side) g_statColumn = side * 2 + 1;
    if (direction <= kRight && g_cheatWindow == kMainWindow && !InputBlocked(menu)) { // buttons side by side below the stats
        const int32_t id = SelectedId(menu);
        const int32_t other = id == kIdSaveData ? kIdTapes : id == kIdTapes || id == kIdWarps ? kIdSaveData : id == kIdViewport ? kIdSpawnAugs :
                              id == kIdShadow ? kIdDanger : id == kIdDanger ? kIdShadow :
                              id == kIdTweaks ? kIdSpawnEnemies : id == kIdSpawnEnemies ? kIdTweaks :
                              id >= kIdSpawnAugs && id <= kIdSpawnObjects ? kIdViewport : 0; // kIdSaveData is handled before
        if (void *button = other ? FindClickable(menu, other) : nullptr) {
            Select(menu, button);
            return true;
        }
    }
    if (direction >= kUp && g_cheatWindow == kMainWindow && !InputBlocked(menu)) { // the buttons below the stats, column by column
        static const int32_t left[] = { kIdSpawnAugs, kIdSpawnObjects, kIdSpawnEnemies, kIdSaveData, kIdShadow };
        static const int32_t right[] = { kIdViewport, kIdTweaks, kIdTapes, kIdWarps, kIdDanger };
        static const struct { const int32_t *ids; int32_t count; } stacks[] = { { left, ARRAYSIZE(left) }, { right, ARRAYSIZE(right) } };
        const int32_t id = SelectedId(menu);
        for (const auto &stack : stacks)
            for (int32_t i = 0; i < stack.count; ++i) {
                const int32_t next = i + (direction == kDown ? 1 : -1);
                if (id != stack.ids[i] || next < 0 || next >= stack.count) continue; // at the ends: the game's own move
                if (void *button = FindClickable(menu, stack.ids[next])) {
                    Select(menu, button);
                    return true;
                }
            }
    }
    if (direction <= kRight) {
        if ((column < 0 && side < 0) || InputBlocked(menu)) return false;
        const int32_t target = side >= 0 ? 1 - side :
                               IsToggleButton(selected) ? (1 - column / 2) * 2 + (direction == kRight ? 0 : 1) : // the other side
                               (column + (direction == kRight ? 1 : 3)) % 4;
        uint8_t *nearest = nullptr;
        float best = 0;
        for (uint8_t **w = widgets.begin; w != widgets.end; ++w) {
            if (*w == selected || (side >= 0 ? CheatSide(*w) != target : !InStatColumn(*w, target))) continue;
            float distance = WidgetPosition(*w).y - WidgetPosition(selected).y;
            if (distance < 0) distance = -distance;
            if (!nearest || distance < best) nearest = *w, best = distance;
        }
        if (!nearest) return false;
        g_statColumn = side >= 0 ? target * 2 + 1 : target;
        Select(menu, nearest);
        return true;
    }
    auto inColumns = [](void *w) { return StatButton(w) >= 0 || CheatSide(w) >= 0; };
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (inColumns(*w)) Selectable(*w) = StatButton(*w) >= 0 ? InStatColumn(*w, g_statColumn) : CheatSide(*w) == g_statColumn / 2;
    bool moved = g_move(menu, direction);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (inColumns(*w)) Selectable(*w) = true;
    return moved;
}

// Builds the game's Visibility page without any of its rows; RefreshValuesHook adds ours.
static void ShowPage(void *menu, decltype(g_cheatWindow) window, decltype(g_texts) texts) {
    OptionList *list = VisibilityOptions(), original = *list;
    list->end = list->begin;
    g_statColumn = 1;
    g_texts = texts;
    g_cheatWindow = window;
    OpenScreenHook(menu, kVisibilityPage, 1, 1); // 1: even if the page is already open
    g_texts = kGameTexts;
    *list = original;
}

static void ShowMainWindow(void *menu) {
    ShowPage(menu, kMainWindow, kCheatTexts);
    if (void *first = FindClickable(menu, kCheats[0].id)) Select(menu, first);
}

struct SubWindow { int32_t id; decltype(g_cheatWindow) window; decltype(g_texts) texts; };
static const SubWindow kSubWindows[] = { // the button in the main window and what it opens
    { kIdMoreStats, kMoreWindow, kMoreTexts }, { kIdSpawnAugs, kAugWindow, kAugTexts }, { kIdSaveData, kSaveWindow, kSaveTexts },
    { kIdSpawnObjects, kObjectWindow, kObjectTexts }, { kIdSpawnEnemies, kEnemyWindow, kEnemyTexts },
    { kIdViewport, kViewWindow, kViewTexts }, { kIdTapes, kTapeWindow, kTapeTexts },
    { kIdWarps, kWarpWindow, kWarpTexts }, { kIdDanger, kDangerWindow, kDangerTexts }, { kIdTweaks, kTweakWindow, kTweakTexts },
    { kIdShadow, kShadowWindow, kShadowTexts },
};

static void ShowSubWindow(void *menu, const SubWindow &sub) {
    ShowPage(menu, sub.window, sub.texts);
    if (sub.window == kAugWindow || sub.window == kShadowWindow) {
        const AugBrowser b = Browser();
        if (b.tile >= b.pages[b.page].count) b.tile = 0;
        Select(menu, g_augs.tiles[b.tile]);
        ShowAugInfo(menu);
    } else if (sub.window == kSaveWindow) {
        if (void *first = FindClickable(menu, kIdSaveRows + 1)) Select(menu, first);
    } else if (sub.window == kObjectWindow) {
        if (void *first = FindClickable(menu, kIdObjectRows)) Select(menu, first);
    } else if (sub.window == kTapeWindow) {
        if (void *first = FindClickable(menu, kIdTapeRows)) Select(menu, first);
    } else if (sub.window == kWarpWindow) {
        if (void *first = FindClickable(menu, kIdWarpRows)) Select(menu, first);
    } else if (sub.window == kDangerWindow) {
        g_statColumn = 1;
        if (void *plus = FindClickable(menu, kIdStatButtons + kCoopStat * 2 + 1)) Select(menu, plus);
        g_dangerStat = -1;
        ShowDangerNotes(menu);
    } else if (sub.window == kTweakWindow) {
        g_statColumn = 1;
        if (void *plus = FindClickable(menu, kIdStatButtons + kFirstTweakStat * 2 + 1)) Select(menu, plus);
        g_tweakStat = -1;
        ShowTweakNotes(menu);
    } else if (sub.window == kViewWindow) {
        if (void *first = FindClickable(menu, kIdViewRows + 1)) Select(menu, first);
    } else if (sub.window == kEnemyWindow) {
        if (g_enemyTile >= kEnemyTabs[g_enemyTab].count) g_enemyTile = 0;
        *g_enemyStatus = 0;
        Select(menu, g_enemies.tiles[g_enemyTile]);
        ShowEnemyInfo(menu);
    }
}

static void CloseSubWindow(void *menu) {
    int32_t from = 0;
    for (const SubWindow &sub : kSubWindows)
        if (sub.window == g_cheatWindow) from = sub.id;
    ShowMainWindow(menu);
    if (void *button = FindClickable(menu, from)) Select(menu, button); // where the player came from
}

static void OpenCheatWindow(void *menu, uint8_t *player) { // the same steps as opening the pause menu
    if (!FindOption(kIdCheatMenu)) return;
    g_cheatPlayer = Field<int32_t>(player, 0x80);
    g_spawned = g_enemiesSpawned = 0; // also forgets where enemies were put: they may have moved
    At<SetMenuPlayerFn>(kSetMenuPlayer)(menu, g_cheatPlayer);
    At<LoadMenuDataFn>(kLoadMenuData)(menu, At<void *>(kPlayers));
    ShowMainWindow(menu);

    PlayMenuSound(kSoundPause);
    *At<uint64_t *>(0x144DAA060) = *At<uint64_t *>(0x144DAA040); // camera position
    At<PauseSoundsFn>(kPauseSounds)(true);
    *At<double *>(0x144B68388) = *At<double *>(kMenuClock);
    void *network = At<void *>(kNetwork);
    Field<uint8_t>(menu, 0xC80) = At<IsOnlineFn>(kIsOnlineB)(network) || At<IsOnlineFn>(kIsOnlineA)(network);
}

static void CloseCheatWindow(void *menu) {
    Field<uint8_t>(menu, 0xCC8) = 1;
    OpenScreenHook(menu, 0, 1, 0);
}

static void ClickCheatWindow(void *menu, void *widget) {
    if (g_typing >= 0) { // clicked with the mouse while typing
        const bool sameNumber = WidgetType(widget) == kClickable && WidgetId(widget) == kIdSaveRows + g_typing * 3 + 1;
        EndTyping(true);
        if (sameNumber) return;
    }
    if (WidgetType(widget) == kCheckbox) {
        Freeze &freeze = PlayerFreeze(g_cheatPlayer);
        for (const Cheat &cheat : kCheats)
            if (cheat.freeze && cheat.id == WidgetOption(widget))
                CheckboxState(widget) = freeze.*cheat.freeze = !(freeze.*cheat.freeze);
        freeze.known = nullptr;
        return;
    }
    if (WidgetType(widget) != kClickable) return;
    const bool subWindow = g_cheatWindow != kMainWindow;
    const int32_t id = WidgetId(widget);
    if (WidgetTarget(widget) == kTargetBack) {
        SetClickSound(menu, subWindow ? kSoundBack : kSoundResume);
        if (subWindow) CloseSubWindow(menu);
        else CloseCheatWindow(menu);
        return;
    }
    if (g_cheatWindow == kAugWindow || g_cheatWindow == kShadowWindow) {
        if (!ClickAugWindow(menu, id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kSaveWindow) {
        if (!ClickSaveWindow(id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kObjectWindow) {
        if (!ClickObjectWindow(id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kEnemyWindow) {
        if (!ClickEnemyWindow(menu, id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kViewWindow) {
        if (!ClickViewWindow(id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kWarpWindow) {
        if (!ClickWarpWindow(menu, id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kTapeWindow) {
        const int32_t tape = id - kIdTapeRows;
        if (tape < 0 || tape >= kTapeCount) return;
        if (const wchar_t *reason = WhyNoTape()) {
            if (wchar_t *info = WidgetText(g_tapeInfo)) wcscpy_s(info, 128, reason);
            SetClickSound(menu, kSoundDenied);
            return;
        }
        SetClickSound(menu, kSoundResume); // unmuffles the music, as with Back
        CloseCheatWindow(menu);
        PlayTape(kTapes[tape]);
        return;
    }
    for (const SubWindow &sub : kSubWindows)
        if (sub.id == id) {
            ShowSubWindow(menu, sub);
            return;
        }
    int32_t button = StatButton(widget);
    bool done = button < 0 || (IsToggle(kStats[button / 2]) ? ChangeStat(kStats[button / 2], true) || ChangeStat(kStats[button / 2], false)
                                                            : ChangeStat(kStats[button / 2], button & 1));
    for (const Cheat &cheat : kCheats)
        if (cheat.run && cheat.id == id) done = cheat.run();
    if (!done) SetClickSound(menu, kSoundDenied);
    UpdateStatValues(menu);
}
