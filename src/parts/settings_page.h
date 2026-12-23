// ---------------------------------------------------------------- settings page: the "Enable Cheat Menu" row
static void AddCheatMenuRow();

static void BuildOptionsHook(void *options, uint32_t width, uint32_t height) {
    g_buildOptions(options, width, height);
    AddCheatMenuRow();
}

static void AddCheatMenuRow() {
    Option *stuck = FindOption(kIdStuck);
    if (!stuck || FindOption(kIdCheatMenu)) return;
    Option entry = *stuck;
    memset(entry.label, 0, sizeof(entry.label));
    wcscpy_s(entry.label, L"Enable Cheat Menu");
    entry.id = kIdCheatMenu;
    entry.action = 0; // a row with a value: our checkbox
    entry.row = 1;
    At<InsertOptionFn>(kInsertOption)(MainOptions(), stuck, &entry);
}

static bool IsCheckboxHook(int32_t optionId) { // replaces the game's function, which only reads this table
    return optionId == kIdCheatMenu || optionId == kIdFreezeHealth || optionId == kIdFreezeEnergy ||
           At<const uint8_t *>(0x14097F490)[optionId] != 0;
}

// ---------------------------------------------------------------- settings page: "Change Controls (P3)" and "(P4)"
// Group 2 of the page: row 0 "Change Controls (P1)", 1 "(P2)", 2 empty, 3 to 6 the links to other pages.
// With players 3 and 4, the game's two rows are hidden once the page is built and four buttons of ours take their
// place, two side by side in each row: P1 | P3 above, P2 | P4 below (user's wish). Text widgets bake the place of
// their text when they are made, so the game's rows can't simply be made narrower.
static int32_t ShownExtraControls() { return g_enabled ? g_coopPlayers - 2 : 0; }
static bool IsExtraControls(int32_t id) { return id == kIdControlsP3 || id == kIdControlsP4; }

static void ReplaceLastTwo(wchar_t *text, wchar_t digit) { // "Change Controls (P2)" in any language -> (P3)
    if (wchar_t *two = text ? wcsrchr(text, L'2') : nullptr) *two = digit;
}

static void ArrangeSettingsRows(void *menu, int32_t screen) {
    OptionList *list = MainOptions();
    for (Option *o = list->begin; o != list->end;) // rows of an older version of this mod
        if (IsExtraControls(o->id)) {
            memmove(o, o + 1, (list->end - o - 1) * sizeof(Option));
            --list->end;
        } else ++o;
    // Row 1 belongs to "Delete Save Data", which the game only shows from the main menu.
    Option *cheat = FindOption(kIdCheatMenu), *stuck = FindOption(kIdStuck);
    if (cheat && stuck) {
        cheat->row = (IsFromMainMenu(screen) || DeleteSaveShown(menu)) ? 2 : 1;
        stuck->row = cheat->row + 1;
    }
}

static void *g_controlButtons[4]; // P1, P2, P3, P4 while the settings page shows ours (P3/P4 null when not shown)

static int32_t ControlsButton(const void *widget) {
    for (int32_t i = 0; i < 4; ++i)
        if (widget && widget == g_controlButtons[i]) return i;
    return -1;
}

static void *AddText(void *menu, Vec2 position, Vec2 size, int32_t type, int32_t id, const wchar_t *text, uint32_t align);
static wchar_t *WidgetText(void *widget);
static void Select(void *menu, void *widget);

// Where a text object puts its text (ctor 0x1405A42E0): +0x4020 x (double), +0x4030 width (int), +0x4038 alignment.
struct TextPlace { float x, width; uint32_t align; };
static const uintptr_t kDualElementClass = 0x140881DA0; // settings row with a label and a value, e.g. the volumes

static bool TextBoxOf(void *object, TextPlace &box) {
    if (!object) return false;
    box = { (float)Field<double>(object, 0x4020), (float)Field<int32_t>(object, 0x4030), Field<uint32_t>(object, 0x4038) & 0x2A };
    return box.width > 0;
}

// Label and value box of the nearest label-and-value row above y.
static bool VolumeBoxes(void *menu, float y, TextPlace boxes[2]) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    uint8_t *nearest = nullptr;
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*w && *(void **)*w == At<void *>(kDualElementClass) && WidgetPosition(*w).y < y &&
            (!nearest || WidgetPosition(*w).y > WidgetPosition(nearest).y))
            nearest = *w;
    return nearest && TextBoxOf(Field<void *>(nearest, 0x90), boxes[0]) && TextBoxOf(Field<void *>(nearest, 0x1B8), boxes[1]) &&
           boxes[1].x > boxes[0].x;
}

static void PlaceControlsButtons(void *menu) {
    memset(g_controlButtons, 0, sizeof g_controlButtons);
    const int32_t extras = ShownExtraControls();
    if (extras <= 0) return;
    PointerList &widgets = Field<PointerList>(menu, 0);
    uint8_t *row[2] = {};
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*w && WidgetType(*w) != kCheckbox && Selectable(*w)) {
            if (WidgetId(*w) == kIdControlsP1) row[0] = *w;
            if (WidgetId(*w) == kIdControlsP2) row[1] = *w;
        }
    if (!row[0] || !row[1] || !WidgetText(row[0]) || !WidgetText(row[1])) return;
    wchar_t text[4][128];
    for (int32_t i = 0; i < 4; ++i) {
        wcsncpy_s(text[i], WidgetText(row[i == 0 ? 0 : 1]), _TRUNCATE);
        if (i >= 2) ReplaceLastTwo(text[i], L'1' + (wchar_t)i);
    }
    void *object = Field<void *>(row[0], 0x90);
    const uint32_t align = object ? Field<uint32_t>(object, 0x4038) & 0x2A : kAlignCenter;
    const Vec2 size = Field<Vec2>(row[0], 0x6C), place[2] = { WidgetPosition(row[0]), WidgetPosition(row[1]) };
    void *const selected = Field<void *>(menu, 0x228);
    for (uint8_t *r : row) { // hidden: no text, never selected, ignored by clicks
        WidgetText(r)[0] = 0;
        Selectable(r) = false;
        WidgetType(r) = kPanel;
    }
    static const int32_t ids[4] = { kIdControlsP1, kIdControlsP2, kIdControlsP3, kIdControlsP4 };
    // User's wish: P1/P2 under the labels of the volume rows above (Music/Sound Volume), P3/P4 under their values.
    // Those rows (DualElement) have a label text object (+0x90) and a value text object (+0x1B8).
    TextPlace boxes[2];
    const bool volume = VolumeBoxes(menu, place[0].y, boxes);
    const float half = size.x / 2;
    for (int32_t i = 0; i < 2 + extras; ++i) {
        const int32_t line = i % 2, column = i / 2;
        Vec2 at = { place[line].x + column * half, place[line].y }, mouse = { at.x, half };
        uint32_t textAlign = align ? align : kAlignCenter;
        float wide = size.x;
        if (volume) {
            const TextPlace &box = boxes[column];
            at.x = box.x, wide = box.width, textAlign = box.align ? box.align : kAlignLeft;
            // the mouse: from the label's start to the value's start, then the value's box
            mouse = column ? Vec2{ box.x, box.width } : Vec2{ box.x, boxes[1].x - box.x };
        } else // as wide as the game's row, so that the text doesn't wrap, with the text where the game's alignment puts it in this half
            at.x = align & kAlignRight ? at.x + half - size.x : align & kAlignLeft ? at.x : at.x + half / 2 - size.x / 2;
        void *button = AddText(menu, at, { wide, size.y }, kClickable, ids[i], text[i], textAlign);
        WidgetPosition(button) = { mouse.x, place[line].y };
        Field<Vec2>(button, 0x6C).x = mouse.y;
        g_controlButtons[i] = button;
    }
    if (selected == row[0] || selected == row[1]) Select(menu, g_controlButtons[selected == row[1]]);
}

// Left/right between the two columns, up/down inside them; out of the block as from P1's or P2's button.
static bool MoveInSettings(void *menu, uint32_t direction, bool (*move)(void *, uint32_t)) {
    void *const selected = Field<void *>(menu, 0x228);
    const int32_t i = ControlsButton(selected);
    auto go = [&](int32_t to) {
        if (to < 0 || to >= 4 || !g_controlButtons[to]) return false;
        Select(menu, g_controlButtons[to]);
        return true;
    };
    if (i < 0) { // from elsewhere the game moves, but never straight into the right column
        const bool moved = move(menu, direction);
        const int32_t now = ControlsButton(Field<void *>(menu, 0x228));
        if (now >= 2) go(now - 2);
        return moved;
    }
    const int32_t line = i % 2, column = i / 2;
    if (direction == kLeft || direction == kRight) return (direction == kRight) == (column == 0) && go(line + 2 * (1 - column));
    if (direction == kDown && line == 0) return go(i + 1) || go(1);
    if (direction == kUp && line == 1) return go(i - 1);
    for (int32_t k = 0; k < 4; ++k)
        if (g_controlButtons[k] && k != line) Selectable(g_controlButtons[k]) = false;
    if (i != line) Select(menu, g_controlButtons[line]);
    const bool moved = move(menu, direction);
    for (void *b : g_controlButtons)
        if (b) Selectable(b) = true;
    if (!moved && i != line) Select(menu, g_controlButtons[i]);
    return moved;
}

// The P2 controls page also serves players 3 and 4: while it shows one of them, P2's bindings, device and chosen
// device hold that player's, and P2's own wait here. The game's files are always written with P2's own (SaveSettingsHook).
static int32_t g_extraControls = -1;  // extra player shown on the P2 page, -1 = none
static int32_t g_p2Keys[17][2], g_p2Device[2];

static int32_t *GameKey(int32_t player, int32_t index, int32_t device);
static void ShowExtraOnP2Page(int32_t extra) {
    int32_t *keys = GameKey(1, 0, 0), &device = At<int32_t *>(kPlayerDevice)[1], &chosen = At<int32_t *>(kChosenDevice)[1];
    memcpy(g_p2Keys, keys, sizeof g_p2Keys);
    g_p2Device[0] = device, g_p2Device[1] = chosen;
    memcpy(keys, g_extraKeys[extra], sizeof g_p2Keys);
    device = chosen = g_extraDevice[extra];
    g_extraControls = extra;
}

static void GiveP2PageBack() { // keeps what was changed for the extra player
    const int32_t extra = g_extraControls;
    if (extra < 0) return;
    int32_t *keys = GameKey(1, 0, 0), &device = At<int32_t *>(kPlayerDevice)[1], &chosen = At<int32_t *>(kChosenDevice)[1];
    memcpy(g_extraKeys[extra], keys, sizeof g_p2Keys);
    g_extraDevice[extra] = chosen;
    memcpy(keys, g_p2Keys, sizeof g_p2Keys);
    device = g_p2Device[0], chosen = g_p2Device[1];
    g_extraControls = -1;
}

static int32_t g_controlsRow = kIdControlsP2; // the "Change Controls" row whose page was opened last

// Coming back from a controls page, the game selects every row that leads to the page just left (0x14038FA80): the
// P3/P4 rows lead to the P2 page too. The row that was used gets the cursor, the others lose the selected look.
static void SelectControlsRow(void *menu) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    uint8_t *row = nullptr;
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*w && WidgetType(*w) != kCheckbox && WidgetId(*w) == g_controlsRow) row = *w;
    if (!row) return;
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w) {
        if (!*w || *w == row || WidgetType(*w) == kCheckbox) continue;
        const int32_t id = WidgetId(*w);
        if (id == kIdControlsP1 || id == kIdControlsP2 || IsExtraControls(id)) At<SelectStateFn>(kSelectState)(*w, 0, 1);
    }
    Field<void *>(menu, 0x228) = row;
    At<SelectStateFn>(kSelectState)(row, 1, 1);
}

static void OpenScreenHook(void *menu, int32_t screen, uint8_t fadeOld, uint8_t force) {
    const int32_t from = MenuScreen(menu);
    if (IsControls(screen) && !IsControls(from))
        g_controlsRow = g_extraControls >= 0 ? kIdControlsP3 + g_extraControls : screen == kControlsP1 ? kIdControlsP1 : kIdControlsP2;
    g_typing = -1;
    if (g_saveChanged) At<SetValueFn>(kRequestSave)(0); // whenever the player leaves the "Save data" window
    g_saveChanged = false;
    if (g_texts == kGameTexts) { // the game opens a screen of its own
        g_returnScreen = 0;
        g_cheatWindow = kNoWindow;
    }
    if (g_extraControls >= 0 && screen != kControlsP2 && screen != kDeviceMismatch) {
        GiveP2PageBack();
        SaveConfig();
    }
    if (IsSettings(screen)) ArrangeSettingsRows(menu, screen);
    const bool same = screen == from && !force; // the game does nothing then
    if (!same) memset(g_controlButtons, 0, sizeof g_controlButtons);
    g_openScreen(menu, screen, fadeOld, force);
    if (!same && IsSettings(MenuScreen(menu))) PlaceControlsButtons(menu);
    if (IsSettings(MenuScreen(menu)) && (IsControls(from) || from == kDeviceMismatch) && ShownExtraControls() > 0)
        SelectControlsRow(menu);
    if (IsSettings(MenuScreen(menu))) {
        PointerList &widgets = Field<PointerList>(menu, 0);
        for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
            if (*w && WidgetType(*w) == kCheckbox && WidgetOption(*w) == kIdCheatMenu) CheckboxState(*w) = g_enabled;
    }
}

static uint8_t *FindClass(void *menu, uintptr_t widgetClass);
static wchar_t *WidgetText(void *widget);
static void OpenExtraControls(void *menu, int32_t extra) {
    ShowExtraOnP2Page(extra);
    OpenScreenHook(menu, kControlsP2, 1, 0);
    if (MenuScreen(menu) != kControlsP2) {
        GiveP2PageBack();
        return;
    }
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*w && (*(void **)*w == At<void *>(kTitleClass) || *(void **)*w == At<void *>(kHeadingClass)))
            ReplaceLastTwo(WidgetText(*w), L'3' + (wchar_t)extra);
}
