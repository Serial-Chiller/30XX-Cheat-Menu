// ---------------------------------------------------------------- "Save data" window
// Values of the whole save file. Each row: minus button, number (opens for typing), plus button.
struct SaveField { const wchar_t *label, *minus, *plus; int32_t step, digits, maximum; uintptr_t get, set; }; // set = 0: get is a variable
static const SaveField kSaveValues[] = {
    { L"Memoria",                 L"-100", L"+100", 100, 7, 9999999, kGetMemoria, kSetMemoria },
    { L"Titan Shards",            L"-10",  L"+10",   10, 7, 9999999, kGetShards,  kSetShards },
    { L"Highest entropy cleared", L"-1",   L"+1",     1, 2, 49,      kEntropyCleared, 0 }, // 49: all conditions at their maximum
};
enum { kSaveRows = ARRAYSIZE(kSaveValues) };

static void *g_numbers[kSaveRows]; // texts, valid while the window is open
static wchar_t g_typed[12];        // starts with the current number

static int32_t GetSaveValue(int32_t row) {
    const SaveField &field = kSaveValues[row];
    return field.set ? At<GetValueFn>(field.get)() : *At<int32_t *>(field.get);
}

static void ShowSaveValues() {
    for (int32_t i = 0; i < kSaveRows; ++i) {
        wchar_t *text = WidgetText(g_numbers[i]);
        if (!text) continue;
        if (i == g_typing) swprintf_s(text, 32, L"%ls%ls", g_typed, GetTickCount64() / 400 % 2 ? L"" : L"_");
        else swprintf_s(text, 32, L"%d", GetSaveValue(i));
    }
}

static bool SetSaveValue(int32_t row, int64_t value) {
    const SaveField &field = kSaveValues[row];
    const int32_t before = GetSaveValue(row);
    if (value < 0) value = 0;
    if (value > field.maximum && value > before) value = max(before, field.maximum);
    if (value == before) return false;
    if (field.set) At<SetValueFn>(field.set)((int32_t)value);
    else *At<int32_t *>(field.get) = (int32_t)value;
    g_saveChanged = true;
    return true;
}

static void StartTyping(int32_t row) {
    g_typing = row;
    swprintf_s(g_typed, L"%d", GetSaveValue(row));
    ShowSaveValues();
}

static void EndTyping(bool accept) {
    const int32_t row = g_typing;
    g_typing = -1;
    if (accept && *g_typed) SetSaveValue(row, _wtoi(g_typed)); // left empty: unchanged
    ShowSaveValues();
}

static int32_t DigitOf(int32_t key) { // DirectInput codes, main keys and number pad
    if (key >= 0x02 && key <= 0x0B) return (key - 1) % 10;
    static const int8_t pad[12] = { 7, 8, 9, -1, 4, 5, 6, -1, 1, 2, 3, 0 }; // 0x47..0x52
    return key >= 0x47 && key <= 0x52 ? pad[key - 0x47] : -1;
}

static bool IsTypingHook(void *menu) {
    return CheatWindowOpen(menu) ? g_typing >= 0 : g_isTyping(menu);
}

static bool TypeKeyHook(void *menu, uint8_t device, int32_t key, uint8_t shift) { // false: the game plays "denied"
    if (!CheatWindowOpen(menu) || g_typing < 0) return g_typeKey(menu, device, key, shift);
    const int32_t digit = DigitOf(key);
    size_t length = wcslen(g_typed);
    if (key == 0x1C || key == 0x9C || key == 0x39) EndTyping(true); // Enter (twice), space
    else if (key == 0x01) EndTyping(false);                         // Esc
    else if (key == 0x0E) {                                         // Backspace
        if (!length) return false;
        g_typed[length - 1] = 0;
    } else if (digit >= 0) {
        if (!wcscmp(g_typed, L"0")) length = 0; // no leading zeros
        if (length >= (size_t)kSaveValues[g_typing].digits) return false;
        g_typed[length] = (wchar_t)(L'0' + digit);
        g_typed[length + 1] = 0;
    } else return false;
    ShowSaveValues();
    return true;
}

static void AddSaveValues(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, left = w / 2 - 670 * u, row = h * 0.03f, top = h * 0.18f + 2 * row, height = 52 * u;
    const void *normal = At<void *>(kFieldImage), *selected = At<void *>(kFieldSelected);
    if (!*(void *const *)normal || !*(void *const *)selected) normal = At<void *>(kRowColor), selected = At<void *>(kSelectedColor);
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Save data");
    for (int32_t i = 0; i < kSaveRows; ++i) {
        const float y = top + i * 70 * u;
        const int32_t id = kIdSaveRows + i * 3;
        AddText(menu, { left, y }, { 460 * u, height }, kPanel, 0, kSaveValues[i].label, kAlignRight);
        AddText(menu, { left + 480 * u, y }, { 110 * u, height }, kClickable, id, kSaveValues[i].minus, kAlignCenter);
        AddImage(menu, { left + 600 * u, y }, { 220 * u, height }, 1, kClickable, id + 1, selected, normal);
        g_numbers[i] = AddText(menu, { left + 620 * u, y }, { 190 * u, height }, kPanel, 0, L"0", kAlignLeft);
        AddText(menu, { left + 830 * u, y }, { 110 * u, height }, kClickable, id + 2, kSaveValues[i].plus, kAlignCenter);
    }
    static const wchar_t *const notes[] = {
        L"Select a number and press OK to edit it with the keyboard.",
        L"Backspace removes digits, Enter confirms, Esc cancels.",
        // in pairs; about 85 characters fit, longer lines wrap and run into the one above
        L"These values belong to your save file and stay after the run.",
        L"Highest entropy cleared goes up to 49 and counts for both modes.",
        L"Standard and Mega Mode have separate Memoria and Titan Shards.",
        L"You see those of the current mode.",
        L"If you raise the entropy level, the game may pay out",
        L"the Titan Shards for these levels the next time it starts.",
    };
    const float below = top + (kSaveRows * 70 + 30) * u;
    for (int32_t i = 0; i < (int32_t)ARRAYSIZE(notes); ++i)
        AddText(menu, { left, below + (i * 1.1f + i / 2 * 0.6f) * row }, { 1340 * u, row }, kPanel, 0, notes[i], kAlignCenter);
    ShowSaveValues();
}

static uint8_t *FindClickable(void *menu, int32_t id) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (WidgetType(*w) == kClickable && WidgetId(*w) == id && WidgetTarget(*w) != kTargetBack) return *w;
    return nullptr;
}

static bool MoveInSaveWindow(void *menu, uint32_t direction) { // rows, then BACK, and from there on to the rows again
    if (InputBlocked(menu) || g_typing >= 0) return false;
    static int32_t column = 1;
    const int32_t place = SelectedId(menu) - kIdSaveRows;
    const bool inRows = place >= 0 && place < kSaveRows * 3;
    int32_t row = inRows ? place / 3 : direction == kUp ? kSaveRows : -1;
    if (inRows) column = place % 3;
    if (direction <= kRight) {
        if (!inRows) return false;
        column = (column + (direction == kRight ? 1 : 2)) % 3;
    } else row += direction == kUp ? -1 : 1;
    void *target = row >= 0 && row < kSaveRows ? FindClickable(menu, kIdSaveRows + row * 3 + column) : FindBackButton(menu);
    if (!target) return false;
    Select(menu, target);
    return true;
}

static bool ClickSaveWindow(int32_t id) {
    const int32_t place = id - kIdSaveRows;
    if (place < 0 || place >= kSaveRows * 3) return true;
    const SaveField &value = kSaveValues[place / 3];
    bool done = true;
    if (place % 3 == 1) StartTyping(place / 3);
    else done = SetSaveValue(place / 3, (int64_t)GetSaveValue(place / 3) + (place % 3 ? value.step : -value.step));
    ShowSaveValues();
    return done;
}
