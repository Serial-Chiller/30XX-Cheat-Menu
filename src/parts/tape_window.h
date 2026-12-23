// ---------------------------------------------------------------- "VHS tapes" window
// Cut content: the HQ once had a VCR for tapes found in the levels. The scripts of three tapes, their texts, the lab
// they take place in and the scene player are still in the game; only the VCR and the tapes are gone.
struct Tape { const char *script; const wchar_t *title, *text; };
static const Tape kTapes[] = {
    { "mcwork1",       L"The Communicator",     L"Eleanor tinkers into the night on some kind of communicator." },
    { "beautycreator", L"The Beauty Projector", L"Alexia shows off her latest, greatest invention." },
    { "dally1",        L"Shaped Like a Friend", L"The gang gets a new friend." },
};
enum { kTapeCount = ARRAYSIZE(kTapes) };
enum { kSceneCreate = 7, kStageHighvault = 7, kSceneShift = -1500, kSoundTape = 0x4EE };
static void *g_tapeInfo; // valid while the window is open
static bool g_tapePlaying, g_tapeAlexiaTurned;

static const char *Chars(const GameString &s) { return s.capacity > 15 ? s.heap : s.local; }

// A CREATE line takes an object that already has the character's name, e.g. the Eleanor of the HQ, away from its place
// instead of making a new one. While a tape plays, such objects are called "#ELEANOR" etc.
static void HideNames(bool hide) {
    static const char *const names[] = { "ELEANOR", "ALEXIASCENE", "DALLYSCENE", "RAMEN", "COMMUNICATOR", "BEAUTY" };
    const PointerList &objects = *At<PointerList *>(kObjects);
    for (uint8_t **o = objects.begin; o != objects.end; ++o) {
        if (!*o) continue;
        GameString &name = Field<GameString>(*o, 0xA0);
        const char *current = Chars(name);
        if (name.capacity < 15 || (!hide && *current != '#')) continue;
        for (const char *n : names)
            if (!strcmp(hide ? current : current + 1, n)) {
                name.size = strlen(n) + hide;
                sprintf_s(const_cast<char *>(Chars(name)), 16, hide ? "#%s" : "%s", n);
                break;
            }
    }
}

static const wchar_t *WhyNoTape() { // null: a tape can be played
    void *network = At<void *>(kNetwork);
    if (*At<uint8_t *>(kSceneActive)) return L"Another scene is still running.";
    if (*At<int32_t *>(kLevel) != 0) return L"Tapes can only be watched in the HQ.";
    if (At<IsOnlineFn>(kIsOnlineB)(network) || At<IsOnlineFn>(kIsOnlineA)(network)) return L"Tapes can't be watched in an online game.";
    return LivingCheatPlayer() ? nullptr : L"Only while you are alive.";
}

// ---- if a tape crashes the game: where it happened, in CheatMenu_tape_error.txt
static AssertFn g_assert;
static int32_t g_tapeErrors;

static void LogTapeError(const wchar_t *what, const uint64_t *stack, size_t count) {
    if (!g_tapePlaying || ++g_tapeErrors > 5) return;
    FILE *f;
    if (_wfopen_s(&f, L"CheatMenu_tape_error.txt", g_tapeErrors == 1 ? L"w" : L"a")) return;
    fprintf(f, "%ls\n", what);
    int32_t shown = 0; // whatever looks like a return address into the game's code
    for (size_t i = 0; i < count && shown < 40; ++i)
        if (stack[i] > g_base + 0x1000 && stack[i] < g_base + 0x78D000)
            fprintf(f, "  %llx\n", (unsigned long long)(stack[i] - g_base + kPreferredBase)), ++shown;
    fclose(f);
}

static LONG CALLBACK TapeException(EXCEPTION_POINTERS *e) {
    const DWORD code = e->ExceptionRecord->ExceptionCode;
    if (g_tapePlaying && code >= 0xC0000000) {
        wchar_t text[128];
        swprintf_s(text, L"exception %08lx at %llx", code,
                   (unsigned long long)((uintptr_t)e->ExceptionRecord->ExceptionAddress - g_base + kPreferredBase));
        const uint64_t *stack = (const uint64_t *)e->ContextRecord->Rsp;
        MEMORY_BASIC_INFORMATION area;
        size_t count = 0;
        if (code != STATUS_STACK_OVERFLOW && VirtualQuery(stack, &area, sizeof(area)))
            count = min(((const uint8_t *)area.BaseAddress + area.RegionSize - (const uint8_t *)stack) / sizeof(uint64_t), (size_t)4096);
        LogTapeError(text, stack, count);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void TapeAssert(const wchar_t *expression, const wchar_t *file, unsigned line) {
    wchar_t text[512];
    _snwprintf_s(text, _TRUNCATE, L"assertion \"%ls\", %ls:%u", expression, file, line);
    void *stack[40];
    LogTapeError(text, (const uint64_t *)stack, RtlCaptureStackBackTrace(0, 40, stack, nullptr));
    g_assert(expression, file, line);
}

static void WatchForErrors() { // once, when the first tape is started
    if (g_assert) return;
    AssertFn *import = At<AssertFn *>(kAssertImport);
    DWORD old;
    g_assert = *import;
    if (VirtualProtect(import, sizeof(*import), PAGE_READWRITE, &old)) {
        *import = TapeAssert;
        VirtualProtect(import, sizeof(*import), old, &old);
    }
    AddVectoredExceptionHandler(1, TapeException);
}

static void PlayTape(const Tape &tape) { // what the old play button did
    WatchForErrors();
    HideNames(true);
    g_tapePlaying = true;
    g_tapeAlexiaTurned = false;
    g_tapeErrors = 0;
    GameString name = {};
    strcpy_s(name.local, tape.script);
    name.size = strlen(tape.script), name.capacity = 15;
    At<StartSceneFn>(kStartScene)(At<void *>(kScene), &name);
    // The scripts are older than the current scene room, which lies 1500 units farther left than the lab once did.
    struct { SceneLine *begin, *end; } &lines = *At<decltype(&lines)>(kScene);
    for (SceneLine *l = lines.begin; l != lines.end; ++l)
        if (l->command == kSceneCreate) {
            if (!strcmp(Chars(l->text), "nil")) l->x += kSceneShift;
            // Places relative to a character no longer fit the pictures: the projector covers Alexia, who should work on it to
            // her left, and Eleanor welds the air beside the communicator. Farther left, the projector
            // touches Alexia's hands, and the communicator covers Eleanor's, as if she worked behind it.
            if (!strcmp(Chars(l->actor), "BEAUTY")) l->x -= 2;
            if (!strcmp(Chars(l->actor), "COMMUNICATOR")) l->x -= 3;
        }
    PlayMenuSound(kSoundTape);
}

// What loading the lab changes in the HQ and the game never puts back
static struct { bool saved; char file[260]; int32_t bounds[4]; Vec2 respawn; } g_hq;

static void SaveHq() {
    const char *file = Chars(*At<GameString *>(kLevelFile));
    g_hq.saved = strlen(file) < sizeof(g_hq.file);
    if (!g_hq.saved) return;
    strcpy_s(g_hq.file, file);
    memcpy(g_hq.bounds, At<void *>(kLevelBounds), sizeof(g_hq.bounds));
    g_hq.respawn = *At<Vec2 *>(kRespawn);
}

static void RestoreHq() {
    GameString &file = *At<GameString *>(kLevelFile);
    if (g_hq.saved && *At<int32_t *>(kLevel) == 0 && file.size == 0) { // otherwise another level was loaded meanwhile
        At<AssignCharsFn>(kAssignChars)(&file, g_hq.file, strlen(g_hq.file));
        memcpy(At<void *>(kLevelBounds), g_hq.bounds, sizeof(g_hq.bounds));
        *At<Vec2 *>(kRespawn) = g_hq.respawn;
    }
    g_hq.saved = false;
}

// A new Alexia is mirrored in the HQ, but the scripts want her as drawn: working to the left, reaching to the right.
static void TurnAlexia() {
    const PointerList &objects = *At<PointerList *>(kObjects);
    for (uint8_t **o = objects.begin; o != objects.end && !g_tapeAlexiaTurned; ++o)
        if (*o && !strcmp(Chars(Field<GameString>(*o, 0xA0)), "ALEXIASCENE")) {
            Field<uint8_t>(*o, 0x158) = 0; // mirrored; later the game sets it when she walks
            g_tapeAlexiaTurned = true;
        }
}

static void WatchTapeEnd() { // every frame without a menu
    if (!g_tapePlaying) return;
    if (*At<uint8_t *>(kSceneActive)) return TurnAlexia();
    g_tapePlaying = false;
    HideNames(false);
    RestoreHq();
}

// The HQ is a file with many rooms ("chunks"). While the player is there, the game also expects chunks in the file of a
// scene and crashes without them, except for "reversaldevice", the only scene room still in use: it gets a place in
// the code that reads the header (or a second load of the same file fails) and one in the code that builds the tiles.
// The lab is a file of the same kind, so it gets the same treatment.
static const char kLabFile[] = "lab_scene";

static size_t FindInHeaderHook(const char *text, size_t size, size_t from, const char *what, size_t length) {
    const size_t found = At<FindCharsFn>(kFindChars)(text, size, from, what, length);
    return found != SIZE_MAX ? found : At<FindCharsFn>(kFindChars)(text, size, 0, kLabFile, sizeof(kLabFile) - 1);
}

static size_t FindInBuilderHook(const GameString *text, const char *what, size_t from) {
    const size_t found = At<FindStringFn>(kFindString)(text, what, from);
    return found != SIZE_MAX ? found : At<FindStringFn>(kFindString)(text, kLabFile, 0);
}

// The room gets the tiles of the current level, but the lab's tiles are part of Highvault's.
static void LoadSceneRoomHook(void *a, void *b, GameString *file) {
    int32_t &stage = *At<int32_t *>(kStage);
    const int32_t before = stage;
    if (strstr(Chars(*file), kLabFile)) {
        stage = kStageHighvault;
        SaveHq();
    }
    g_loadSceneRoom(a, b, file); // frees the string
    stage = before;
}

static void AddTapes(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, row = h * 0.03f, top = h * 0.18f + row, left = w / 2 - 670 * u;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"VHS tapes");
    for (int32_t i = 0; i < kTapeCount; ++i) {
        const float y = top + i * 2.5f * row;
        AddPanel(menu, { w / 2 - 330 * u, y }, { 660 * u, row });
        AddText(menu, { w / 2 - 330 * u, y }, { 660 * u, row }, kClickable, kIdTapeRows + i, kTapes[i].title, kAlignCenter);
        AddText(menu, { left, y + row }, { 1340 * u, row }, kPanel, 0, kTapes[i].text, kAlignCenter);
    }
    static const wchar_t *const notes[] = {
        L"This is cut content: the game once had a VCR for tapes found in the levels.",
        L"The scenes were never finished and may not play correctly.",
        L"They can only be watched in the HQ.",
    };
    const float below = top + kTapeCount * 2.5f * row + row;
    g_tapeInfo = AddText(menu, { left, below }, { 1340 * u, row }, kPanel, 0, L" ", kAlignCenter);
    for (int32_t i = 0; i < (int32_t)ARRAYSIZE(notes); ++i)
        AddText(menu, { left, below + (i + 2) * row }, { 1340 * u, row }, kPanel, 0, notes[i], kAlignCenter);
}
