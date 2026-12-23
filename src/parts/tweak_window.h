// ---------------------------------------------------------------- "Gameplay Tweaks" window
// Switches that change the game's rules, one stat row each (On/Off), with the selected row's notes below.
static const int32_t kTweakNoteLines = 4;
static void *g_tweakNotes[kTweakNoteLines];
static int32_t g_tweakStat = -1; // whose notes are shown
static const wchar_t *const kTweakNotes[kTweakCount][kTweakNoteLines] = {
    { L"Nina and Devotion's End (level 10): after a Flamewheel, they use at least",
      L"5 other attacks before they can cast it again.",
      L"Off: the game's own rules, where it can come several times in a row." },
    { L"Every press of the jump button flips your gravity instead, also in mid-air.",
      L"No jumps at all: double jumps, the wing panels and the boots of Dracopent,",
      L"Owlhawk, Armatort and Zookeeper do nothing. Gravity fields still work.",
      L"The same gravity as in \"More stats\". Turning this off keeps it." },
    { L"Ace and Delta: the scythe in mid-air skips its intro animations. The character",
      L"spins (scytheaerial) at once, and so does the blade (scytheweaponaerial).",
      L"Only the animations change, the attack itself works as before.",
      L"Off: the game's own animations." },
    { L"Ace and Delta: the scythe on the ground does the spinning aerial attack too,",
      L"without lifting off. It lasts as long as in the air, and each further press",
      L"keeps it going, as in mid-air. Works together with \"No aerial scythe intro\".",
      L"Off: the game's own two swings on the ground." },
    { L"While your gravity is inverted, the screen flips vertically, so your character",
      L"never stands on its head; normal gravity flips it back. Texts stay readable.",
      L"Your directions follow the screen. Only with one local player:",
      L"in local co-op it does nothing." },
};

static void ShowTweakNotes(void *menu) {
    const int32_t button = StatButton(Field<void *>(menu, 0x228));
    int32_t stat = button < 0 ? g_tweakStat : button / 2;
    if (stat < kFirstTweakStat || stat >= kStatCount) stat = kFirstTweakStat;
    g_tweakStat = stat;
    for (int32_t i = 0; i < kTweakNoteLines; ++i) {
        const wchar_t *line = kTweakNotes[stat - kFirstTweakStat][i];
        if (wchar_t *text = WidgetText(g_tweakNotes[i])) wcscpy_s(text, 128, line ? line : L" ");
    }
}

static void AddTweaks(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, row = h * 0.03f, top = h * 0.18f + row, left = w / 2 - 425 * u, wide = w / 2 - 670 * u;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Gameplay Tweaks");
    // labels 460 wide: "No aerial scythe intro" wrapped into a second line at 360 (user)
    const StatColumns x = { { left, 850 * u }, { left, 460 * u }, { left + 470 * u, 60 * u }, { left + 530 * u, 260 * u }, { left + 790 * u, 60 * u } };
    for (int32_t i = 0; i < kTweakCount; ++i) AddStatRow(menu, x, top + i * row, row, kFirstTweakStat + i, i % 2 == 0);
    for (int32_t i = 0; i < kTweakNoteLines; ++i)
        g_tweakNotes[i] = AddText(menu, { wide, top + (kTweakCount + 1 + i) * row }, { 1340 * u, row }, kPanel, 0, L" ", kAlignCenter);
    AddText(menu, { wide, top + (kTweakCount + 2 + kTweakNoteLines) * row }, { 1340 * u, row }, kPanel, 0,
            L"Only while the cheat menu is on; not in Daily, Weekly or Seed Racer runs.", kAlignCenter);
    UpdateStatValues(menu);
}

// The Flamewheel limit. The picker sets the new state at +0x9CC; it re-rolls only if that equals the current state,
// which is often a pause state between attacks, so the same attack can come several times in a row.
enum { kBossState = 0x9CC, kBossTier1 = 0x985, kStateFlamewheel = 8, kFlamewheelRoll = 1, kFlamewheelGap = 5 };
enum { kStatePause = 6, kStateUltStart = 0x18, kStateUlt = 0x19 }; // not attacks of their own: not counted
typedef void (*PickAttackFn)(uint8_t *boss);
typedef int (*RandFn)();
static PickAttackFn g_pickAttack;
static uint8_t *g_pickingBoss; // while the game's picker runs
static struct { void *boss; int32_t attacks; } g_bossMemory[8]; // attacks since the last Flamewheel, per boss
static int32_t g_bossMemoryNext;

static int32_t &AttacksSinceFlamewheel(void *boss) {
    for (auto &m : g_bossMemory)
        if (m.boss == boss) return m.attacks;
    auto &m = g_bossMemory[g_bossMemoryNext++ % ARRAYSIZE(g_bossMemory)];
    m.boss = boss;
    m.attacks = kFlamewheelGap; // a new boss may start with it
    return m.attacks;
}

static bool FlamewheelLimited() { return g_enabled && g_tweaks[kTweakFlamewheel] && !CheatsBlocked(); }

static int PickRandHook() { // replaces the picker's call of rand(); the game's own rand, so its sequence stays the game's
    const RandFn rand = *At<RandFn *>(kRandSlot);
    int roll = rand();
    if (g_pickingBoss && FlamewheelLimited() && AttacksSinceFlamewheel(g_pickingBoss) < kFlamewheelGap) {
        const int sides = Field<uint8_t>(g_pickingBoss, kBossTier1) ? 6 : 8; // as the picker
        for (int i = 0; i < 1000 && roll % sides == kFlamewheelRoll; ++i) roll = rand(); // the other attacks keep their odds
    }
    return roll;
}

static void PickAttackHook(uint8_t *boss) {
    g_pickingBoss = boss;
    g_pickAttack(boss);
    g_pickingBoss = nullptr;
    const int32_t state = Field<int32_t>(boss, kBossState);
    int32_t &attacks = AttacksSinceFlamewheel(boss); // counted also while the tweak is off
    if (state == kStateFlamewheel) attacks = 0;
    else if (state != kStatePause && state != kStateUltStart && state != kStateUlt && attacks < 1000) ++attacks;
}

static bool ClickWarpWindow(void *menu, int32_t id) { // false: no warp, the window stays open
    const int32_t i = id - kIdWarpRows;
    if (i < 0 || i >= kWarpCount) return true;
    Vec2 place = {};
    const wchar_t *reason = !LivingCheatPlayer() ? L"Only while you are alive." :
                            *At<uint8_t *>(kSceneActive) ? L"Not while a scene is running." :
                            !FindWarp(kWarps[i], place) ? kWarps[i].missing : nullptr;
    if (reason) {
        if (wchar_t *info = WidgetText(g_warpInfo)) wcscpy_s(info, 128, reason);
        return false;
    }
    SetClickSound(menu, kSoundResume); // ends the pause sound's muffled music, as leaving with Back does
    CloseCheatWindow(menu);
    At<WarpFn>(kWarp)(place.x, place.y, 1, g_cheatPlayer, 0, 1); // the debug menu's arguments
    return true;
}
