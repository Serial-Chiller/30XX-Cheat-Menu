// ---------------------------------------------------------------- cheat window
static void CloseCheatWindow(void *menu);
static bool CheatWindowOpen(void *menu) {
    return g_cheatWindow != kNoWindow && MenuScreen(menu) == kVisibilityPage;
}

static void AddPanel(void *menu, Vec2 position, Vec2 size) {
    alignas(16) uint8_t colors[3][64];
    for (auto &color : colors) At<LoadColorFn>(kLoadColor)(color, At<void *>(kRowColor));
    void *panel = At<NewFn>(kNew)(0x1B8);
    At<NewPanelFn>(kNewPanel)(panel, position, size, 1, kPanel, 0, colors[0], colors[1], colors[2], 3, 0, 0);
    At<AddWidgetFn>(kAddWidget)(menu, panel);
}

// Text colors (0x1405A4550): bytes of the text object, the first one set wins. +0x404C: red, light red when selected.
enum { kTextRed = 0x404C };

static void *AddText(void *menu, Vec2 position, Vec2 size, int32_t type, int32_t id, const wchar_t *text, uint32_t align) {
    void *widget = At<NewFn>(kNew)(0x1B8);
    At<NewTextFn>(kNewText)(widget, position, size, 1, type, id, "", text, nullptr, 0, 0, 0, 0);
    At<AddWidgetFn>(kAddWidget)(menu, widget);
    if (void *object = Field<void *>(widget, 0x90)) {
        uint32_t &flags = Field<uint32_t>(object, 0x4038);
        flags = (flags & ~0x2Au) | align;
    }
    (*(void (***)(void *))widget)[0x38 / 8](widget); // vertically centered
    return widget;
}

static wchar_t *WidgetText(void *widget) { // may be changed at any time
    void *object = widget ? Field<void *>(widget, 0x90) : nullptr;
    return object ? &Field<wchar_t>(object, 0x2020) : nullptr;
}

static void UpdateStatValues(void *menu) {
    uint8_t *player = CheatPlayer();
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w) {
        int32_t i = WidgetId(*w) - kIdStatValues;
        if (WidgetType(*w) != kPanel || i < 0 || i >= kStatCount) continue;
        void *object = Field<void *>(*w, 0x90);
        const Stat &stat = kStats[i];
        if (!object || (!player && !IsSetting(stat))) continue;
        int64_t value = GetStat(player, stat);
        wchar_t *text = &Field<wchar_t>(object, 0x2020);
        if (stat.type == kSwitch) wcscpy_s(text, 32, value ? L"On" : L"Off");
        else if (stat.type == kGravity) wcscpy_s(text, 32, value ? L"Inverted" : L"Normal");
        else if (stat.type == kHudSide) wcscpy_s(text, 32, value ? L"Left side" : L"Right side");
        else if (stat.type == kCrashReporter || stat.type == kTweak) wcscpy_s(text, 32, value ? L"On" : L"Off");
        else swprintf_s(text, 32, stat.format, value * stat.shown / stat.unit);
    }
}

static void AddHeading(void *menu, const wchar_t *text, Vec2 position) {
    void *widget = At<NewFn>(kNew)(0x1C0);
    At<NewHeadingFn>(kNewHeading)(widget, text, position, Field<uint32_t>(menu, 0x90), 0, *At<Vec2 *>(kZero));
    At<AddWidgetFn>(kAddWidget)(menu, widget);
}

static uint8_t *FindClass(void *menu, uintptr_t widgetClass) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*(void **)*w == At<void *>(widgetClass)) return *w;
    return nullptr;
}

// Horizontal layout of a stat row: label, minus button, value, plus button; x and width each.
struct StatColumns { Vec2 stripe, label, minus, value, plus; };

// The window frame is 1380 x 860 at 1080p and scales with the height of the screen. Two columns fit into it.
static float ColumnLeft(void *menu, int32_t side) {
    const float w = (float)Field<uint32_t>(menu, 0x94), u = (float)Field<uint32_t>(menu, 0x90) / 1080;
    return w / 2 + (side ? 10 : -670) * u;
}

static StatColumns ColumnsOf(void *menu, int32_t side) {
    const float left = ColumnLeft(menu, side), u = (float)Field<uint32_t>(menu, 0x90) / 1080;
    return { { left, 660 * u }, { left, 420 * u }, { left + 430 * u, 60 * u }, { left + 490 * u, 100 * u }, { left + 590 * u, 60 * u } };
}

static void *AddImage(void *menu, Vec2 position, Vec2 size, int32_t scaling, int32_t type, int32_t id,
                      const void *selected, const void *normal);

// Rows with only two values (On/Off and the like) have no - and +: the value itself is the button and switches
// (user's wish, as the flips in "Screen effects"). It takes the plus button's ID.
static bool IsToggle(const Stat &stat) { return stat.maximum - stat.minimum == 1; }

static void AddStatRow(void *menu, const StatColumns &x, float y, float height, int32_t stat, bool stripe) {
    if (stripe) AddPanel(menu, { x.stripe.x, y }, { x.stripe.y, height });
    AddText(menu, { x.label.x, y }, { x.label.y, height }, kPanel, 0, kStats[stat].label, kAlignRight);
    if (IsToggle(kStats[stat])) {
        const void *normal = At<void *>(kFieldImage), *selected = At<void *>(kFieldSelected);
        if (!*(void *const *)normal || !*(void *const *)selected) normal = At<void *>(kRowColor), selected = At<void *>(kSelectedColor);
        const Vec2 place = { x.minus.x, y }, size = { x.plus.x + x.plus.y - x.minus.x, height };
        AddImage(menu, place, size, 1, kClickable, kIdStatButtons + stat * 2 + 1, selected, normal);
        AddText(menu, place, size, kPanel, kIdStatValues + stat, L"0", kAlignCenter);
        return;
    }
    AddText(menu, { x.minus.x, y }, { x.minus.y, height }, kClickable, kIdStatButtons + stat * 2, L"-", kAlignCenter);
    AddText(menu, { x.value.x, y }, { x.value.y, height }, kPanel, kIdStatValues + stat, L"0", kAlignCenter);
    AddText(menu, { x.plus.x, y }, { x.plus.y, height }, kClickable, kIdStatButtons + stat * 2 + 1, L"+", kAlignCenter);
}

// The game draws the label right-aligned in the first 40 % of the width and the box at 48.5 %.
static void AddCheckbox(void *menu, const StatColumns &x, float y, float height, const Cheat &cheat) {
    const float width = x.label.y * 800 / 420; // less would break the label into two lines
    void *widget = At<NewFn>(kNew)(0x1C0);
    At<NewCheckboxFn>(kNewCheckbox)(widget, { x.label.x + x.label.y - width * 0.4f, y }, { width, height }, 1, cheat.id, cheat.label);
    At<AddWidgetFn>(kAddWidget)(menu, widget);
    (*(void (***)(void *))widget)[0x38 / 8](widget); // vertically centered
    Field<Vec2>(widget, 0x6C).x = x.stripe.x + x.stripe.y - WidgetPosition(widget).x; // for the mouse: end with the column
    CheckboxState(widget) = PlayerFreeze(g_cheatPlayer).*cheat.freeze;
}

static void AddMainWindow(void *menu) {
    const float h = (float)Field<uint32_t>(menu, 0x90), row = h * 0.03f, gap = row, left = ColumnLeft(menu, 0) - h * 10 / 1080;
    const StatColumns x[2] = { ColumnsOf(menu, 0), ColumnsOf(menu, 1) };
    const float cheats = h * 0.18f + row; // below the page's own heading
    int32_t count[2] = {};
    for (const Cheat &cheat : kCheats) { // buttons on the left, checkboxes on the right
        const int32_t side = cheat.freeze != nullptr, line = count[side]++;
        const float y = cheats + line * row;
        if (line % 2 == 0) AddPanel(menu, { x[side].stripe.x, y }, { x[side].stripe.y, row });
        if (cheat.freeze) AddCheckbox(menu, x[side], y, row, cheat);
        else AddText(menu, { x[side].label.x, y }, { x[side].label.y, row }, kClickable, cheat.id, cheat.label, kAlignRight);
    }
    const float stats = cheats + max(count[0], count[1]) * row + gap;
    AddHeading(menu, L"Stats", { left, stats });
    for (int32_t i = 0; i < kMainStatCount; ++i) {
        const int32_t side = StatSide(i), line = side ? i - kMainLeftCount : i;
        AddStatRow(menu, x[side], stats + (line + 1) * row, row, i, line % 2 == 0);
    }
    const float more = stats + (kMainLeftCount + 1) * row, spawn = more + row + gap, save = spawn + 4 * row + gap;
    const Vec2 label = x[0].label;
    AddText(menu, { label.x, more }, { label.y, row }, kClickable, kIdMoreStats, L"More stats", kAlignRight);
    AddHeading(menu, L"Spawn", { left, spawn });
    AddText(menu, { label.x, spawn + row }, { label.y, row }, kClickable, kIdSpawnAugs, L"Spawn augs", kAlignRight);
    AddText(menu, { label.x, spawn + 2 * row }, { label.y, row }, kClickable, kIdSpawnObjects, L"Spawn objects", kAlignRight);
    AddText(menu, { label.x, spawn + 3 * row }, { label.y, row }, kClickable, kIdSpawnEnemies, L"Spawn enemies", kAlignRight);
    AddHeading(menu, L"View", { ColumnLeft(menu, 1) - h * 10 / 1080, spawn });
    AddText(menu, { x[1].label.x, spawn + row }, { x[1].label.y, row }, kClickable, kIdViewport, L"Screen effects", kAlignRight);
    AddHeading(menu, L"Gameplay", { ColumnLeft(menu, 1) - h * 10 / 1080, spawn + 2 * row }); // the two free rows below "View"
    AddText(menu, { x[1].label.x, spawn + 3 * row }, { x[1].label.y, row }, kClickable, kIdTweaks, L"Gameplay Tweaks", kAlignRight);
    AddHeading(menu, L"Save data", { left, save });
    AddText(menu, { label.x, save + row }, { label.y, row }, kClickable, kIdSaveData, L"Memoria, Shards, Entropy", kAlignRight);
    AddHeading(menu, L"Aug pool", { left, save + 2 * row }); // the two free rows at the bottom left
    AddText(menu, { label.x, save + 3 * row }, { label.y, row }, kClickable, kIdShadow, L"Shadow Realm", kAlignRight);
    AddHeading(menu, L"Miscellaneous", { ColumnLeft(menu, 1) - h * 10 / 1080, save });
    AddText(menu, { x[1].label.x, save + row }, { x[1].label.y, row }, kClickable, kIdTapes, L"VHS tapes", kAlignRight);
    AddText(menu, { x[1].label.x, save + 2 * row }, { x[1].label.y, row }, kClickable, kIdWarps, L"Warps", kAlignRight);
    void *danger = AddText(menu, { x[1].label.x, save + 3 * row }, { x[1].label.y, row }, kClickable, kIdDanger, L"Danger Zone", kAlignRight);
    if (void *object = Field<void *>(danger, 0x90)) Field<uint8_t>(object, kTextRed) = 1;
}

static void AddMoreStats(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float row = h * 0.03f, top = h * 0.18f, u = h / 1080;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"More stats");
    float y[2] = { top, top }, bottom = top;
    int32_t stat = kMainStatCount;
    for (const StatGroup &group : kMoreGroups) {
        const float left = ColumnLeft(menu, group.side);
        const StatColumns x = ColumnsOf(menu, group.side);
        float &line = y[group.side];
        if (&group != kMoreGroups) AddHeading(menu, group.heading, { left - 10 * u, line }); // the page has the first one
        line += row;
        for (int32_t i = 0; i < group.count; ++i, line += row) AddStatRow(menu, x, line, row, stat++, i % 2 == 0);
        if (line > bottom) bottom = line;
    }
    AddText(menu, { w / 2 - 670 * u, bottom + 10 * u }, { 1340 * u, row }, kPanel, 0,
            L"Note: These stats won't be saved when you use \"Save and quit\".", kAlignCenter);
}

static int32_t StatButton(void *widget) { // stat * 2 + (0 minus, 1 plus), -1 = something else
    int32_t button = widget && WidgetType(widget) == kClickable ? WidgetId(widget) - kIdStatButtons : -1;
    return button >= 0 && button < kStatCount * 2 ? button : -1;
}

static int32_t StatColumn(void *widget) { // side * 2 + (0 minus, 1 plus), -1 = something else
    int32_t button = StatButton(widget);
    return button < 0 ? -1 : StatSide(button / 2) * 2 + (button & 1);
}

static bool IsToggleButton(void *widget) {
    const int32_t button = StatButton(widget);
    return button >= 0 && IsToggle(kStats[button / 2]);
}

static bool InStatColumn(void *widget, int32_t column) { // a toggle belongs to both columns of its side
    return StatColumn(widget) == column || (IsToggleButton(widget) && StatColumn(widget) / 2 == column / 2);
}

static int32_t CheatSide(void *widget) { // column of a cheat in the main window, -1 = something else
    if (!widget || g_cheatWindow != kMainWindow) return -1;
    for (const Cheat &cheat : kCheats)
        if (cheat.freeze ? WidgetType(widget) == kCheckbox && WidgetOption(widget) == cheat.id
                         : WidgetType(widget) == kClickable && WidgetId(widget) == cheat.id) return cheat.freeze != nullptr;
    return -1;
}

static void Select(void *menu, void *widget) {
    void *&selected = Field<void *>(menu, 0x228);
    if (selected) At<SelectStateFn>(kSelectState)(selected, 0, 0);
    selected = widget;
    At<SelectStateFn>(kSelectState)(selected, 1, 0);
}
