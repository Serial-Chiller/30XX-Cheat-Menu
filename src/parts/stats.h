// ---------------------------------------------------------------- character stats
// Character stats. The game keeps permanent gains a second time, as "bonus": a saved run stores only those.
// Stats without a bonus come from the items of the run.
enum StatType { kInt64, kInt32, kSwitch, kGravity, kNuts, kScrapbits, kItemRerolls, kCoopPlayers, kHudSide, kCrashReporter, kTweak }; // the last seven are no fields of the player
struct Stat {
    const wchar_t *label;
    size_t value, bonus;  // fields of the player; bonus is an int64_t, 0 = none
    int32_t step, unit;   // one click; unit = 100 for values stored x100
    int64_t minimum;
    uintptr_t change = 0; // the game's function, 0 = the game just adds
    StatType type = kInt32;
    int32_t shown = 1;    // what one unit means for the player, e.g. 20 %
    const wchar_t *format = L"%lld";
    int64_t maximum = INT32_MAX;
};
static const wchar_t kPercent[] = L"%lld%%", kPlusPercent[] = L"%+lld%%", kPlus[] = L"%+lld";
enum { kGravityInverted = 0x495 /* uint8_t */, kGravityTouched = 0x955, kSetGravity = 0x208 /* vtable */ };
enum { kCorePoints = 0x8C8, kUsedCorePoints = 0x208 /* int64_t */, kReproSpeedCounter = 0x894 };

static const Stat kStats[] = {
    // Cheat window. SPD and JMP: the game treats everything below -5 like -5.
    { L"Attack (ATK)",      0x628,   0x1B80,    1,   1,  -18, kChangeAttack, kInt64 },
    { L"Power (PWR)",       0x658,   0x1B88,    1,   1,  -18, kChangePower,  kInt64 },
    { L"Speed (SPD)",       0x610,   0x1B90,    1,   1,   -5, 0,             kInt64 },
    { L"Jump height (JMP)", 0x620,   0x1B98,    1,   1,   -5, 0,             kInt64 },
    { L"Max HP",            kMaxHp,  0x1B70, 1000, 100, 1000, kChangeMaxHp,  kInt64 },
    { L"Max NRG",           kMaxNrg, 0x1B78, 1000, 100,    0, kChangeMaxNrg, kInt64 },
    { L"Armor",             kArmor,  0,      1000, 100,    0, 0,             kInt64 },
    { L"Core Points",   kCorePoints, 0x1BA0,    1,   1,    0 },
    { L"Nuts",              0,       0,        10,   1,    0, 0,             kNuts, 1, L"%lld", 99999 },
    { L"Scrapbits",         0,       0,         1,   1,    0, 0,             kScrapbits, 1, L"%lld", 999 },
    { L"Rerolls",           0,       0,         1,   1,    0, 0,             kItemRerolls, 1, L"%lld", 999 },
    // "More stats" window, left side
    { L"Attack speed",             0x670, 0,  1, 1,  -4, 0, kInt32, 20, kPlusPercent }, // at -5 the game divides by zero
    { L"Max shots on screen",      0x59C, 0,  1, 1,   1 },
    { L"Shot speed",               0x668, 0,  1, 1,  -1, 0, kInt32, 50, kPlusPercent }, // at -2 shots stand still
    { L"Charged attack damage",    0x788, 0,  1, 1,   0, 0, kInt32, 20, kPlusPercent },
    { L"Melee damage (Ace)",       0x7E8, 0,  1, 1,   0, 0, kInt32, 5, kPlus },
    { L"Attack damage",            0x708, 0, 10, 1, -90, 0, kInt32, 1, kPlusPercent },  // the game's own limit
    { L"Power damage",             0x70C, 0, 10, 1, -90, 0, kInt32, 1, kPlusPercent },
    { L"Chance of a free power",   0x66C, 0,  5, 1,   0, 0, kInt32, 1, kPercent, 100 },
    { L"Attacks go through walls", 0x772, 0,  1, 1,   0, 0, kSwitch, 1, nullptr, 1 },
    { L"Extra air jumps",          0x660, 0,  1, 1,   0 },
    { L"Extra air dashes",         0x664, 0,  1, 1,   0 },
    { L"Wall cling",               0x776, 0,  1, 1,   0, 0, kSwitch, 1, nullptr, 1 },
    { L"Double invulnerability",   0x771, 0,  1, 1,   0, 0, kSwitch, 1, nullptr, 1 },
    { L"Gravity",                  kGravityInverted, 0, 1, 1, 0, 0, kGravity, 1, nullptr, 1 },
    { L"Repro damage",             0x67C, 0,  1, 1,   0, 0, kInt32, 25, kPlusPercent },
    { L"Repro attack speed", kReproSpeedCounter, 0, 1, 1, 0, 0, kInt32, 30, kPlusPercent },
    // right side
    { L"Luck",                     0x6E8, 0,  1, 1,   0 },
    { L"Nut drops",                0x6E0, 0,  1, 1,   0 },
    { L"Health drops",             0x6D8, 0,  1, 1,   0 },
    { L"Energy drops",             0x6DC, 0,  1, 1,   0 },
    { L"Armor drops",              0x6E4, 0,  1, 1,   0 },
    { L"Shop items on sale",       0x8BC, 0,  1, 1,   0 },
    { L"Interest on unspent nuts", 0x724, 0,  1, 1,   0, 0, kInt32, 20, kPlusPercent },
    { L"Attack (ATK)",             0x630, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Power (PWR)",              0x638, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Speed (SPD)",              0x648, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Jump height (JMP)",        0x650, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Max HP",                   0x8A4, 0, 10, 1,   0, 0, kInt32, 1, kPlus },
    { L"Max NRG",                  0x640, 0,  1, 1,   0, 0, kInt64, 10, kPlus },
    { L"HP refill",                0x8A0, 0,  1, 1,   0, 0, kInt32, 10, kPlus },
    { L"Energy refill",            0x8A8, 0,  1, 1,   0, 0, kInt32, 10, kPlus },
    { L"Armor",                    0x8AC, 0,  1, 1,   0, 0, kInt32, 10, kPlus },
    { L"Core Points",              0x8B0, 0,  1, 1,   0, 0, kInt32, 1, kPlus },
    { L"Item rerolls",             0x8B4, 0,  1, 1,   0, 0, kInt32, 1, kPlus },
    // "Danger Zone" window
    { L"Local co-op players", 0,     0,         1,   1,    2, 0,             kCoopPlayers, 1, L"%lld", kMaxCoopPlayers },
    { L"P3/P4 health bars",   0,     0,         1,   1,    0, 0,             kHudSide, 1, nullptr, 1 },
    { L"Crash reporter",      0,     0,         1,   1,    0, 0,             kCrashReporter, 1, nullptr, 1 },
    // "Gameplay Tweaks" window: value = index in g_tweaks
    { L"Flamewheel limit",    kTweakFlamewheel, 0, 1, 1,   0, 0,             kTweak, 1, nullptr, 1 },
    { L"VVVVVV Mode",         kTweakVvvvvv,     0, 1, 1,   0, 0,             kTweak, 1, nullptr, 1 },
    { L"No aerial scythe intro", kTweakScytheIntro, 0, 1, 1, 0, 0,           kTweak, 1, nullptr, 1 },
    { L"Scythe spin on ground", kTweakGroundSpin, 0, 1, 1, 0, 0,             kTweak, 1, nullptr, 1 },
    { L"Upright view",        kTweakUpright,    0, 1, 1,   0, 0,             kTweak, 1, nullptr, 1 },
};
enum { kStatCount = ARRAYSIZE(kStats), kMainStatCount = 11, kMainLeftCount = 6 /* stats in the left column of the main window */,
       kFirstTweakStat = kStatCount - kTweakCount /* the "Gameplay Tweaks" window */,
       kCoopStat = kFirstTweakStat - 3, kHudSideStat = kCoopStat + 1, kCrashStat = kCoopStat + 2 /* the "Danger Zone" window */ };
static_assert(kIdStatButtons + kStatCount * 2 <= kIdStatValues, "widget IDs overlap");

struct StatGroup { const wchar_t *heading; int32_t side, count; };
static const StatGroup kMoreGroups[] = {
    { L"Attack", 0, 9 }, { L"Movement and defense", 0, 5 }, { L"Repros", 0, 2 },
    { L"Luck and resources", 1, 7 }, { L"Gained with each level", 1, 11 },
};
static_assert(kMainStatCount + 9 + 5 + 2 + 7 + 11 == kCoopStat, "stat groups");
static_assert(kHudSideStat == kCoopStat + 1 && kCrashStat == kCoopStat + 2, "Danger Zone rows");
static_assert(kCrashStat + 1 == kFirstTweakStat, "Gameplay Tweaks rows follow the Danger Zone");
static bool IsSetting(const Stat &stat) { return stat.type == kCoopPlayers || stat.type == kHudSide || stat.type == kCrashReporter || stat.type == kTweak; }

static int32_t StatSide(int32_t stat) { // column of the window
    if (stat < kMainStatCount) return stat >= kMainLeftCount;
    int32_t next = kMainStatCount;
    for (const StatGroup &group : kMoreGroups)
        if (stat >= next && stat < (next += group.count)) return group.side;
    return 0;
}

static int64_t GetStat(uint8_t *player, const Stat &stat) {
    if (stat.type == kNuts) return *At<int32_t *>(kNutCopies[0][1]) - *At<int32_t *>(kNutCopies[0][0]);
    if (stat.type == kScrapbits) return At<ItemCountFn>(kItemCount)(player, kItemScrapbits);
    if (stat.type == kItemRerolls) return *At<int32_t *>(kRerolls);
    if (stat.type == kCoopPlayers) return g_coopPlayers;
    if (stat.type == kHudSide) return g_extraHudLeft;
    if (stat.type == kCrashReporter) return g_crashReporter;
    if (stat.type == kTweak) return g_tweaks[stat.value];
    if (stat.type == kInt64) return Field<int64_t>(player, stat.value);
    return stat.type == kInt32 ? Field<int32_t>(player, stat.value) : Field<uint8_t>(player, stat.value);
}

static void AddToStat(uint8_t *player, const Stat &stat, int64_t amount) {
    if (stat.type == kNuts) { // not the game's own function: that one doubles gains with some augs
        const int32_t nuts = (int32_t)(GetStat(player, stat) + amount);
        for (const auto &copy : kNutCopies) *At<int32_t *>(copy[1]) = *At<int32_t *>(copy[0]) + nuts;
        return;
    }
    if (stat.type == kScrapbits) { // an item like the augs
        for (; amount > 0; --amount) At<AddItemFn>(kAddItem)(player, kItemScrapbits, 0);
        for (; amount < 0; ++amount) At<RemoveItemFn>(kRemoveItem)(player, kItemScrapbits, 1, 0);
        return;
    }
    if (stat.type == kItemRerolls) {
        *At<int32_t *>(kRerolls) += (int32_t)amount;
        return;
    }
    if (stat.type == kGravity) {
        // As a gravity field does: the game's own setter flips the player and plays the sound. It refuses a second
        // flip while the player still touches a field (+0x955, cleared by the game) and in some states.
        uint8_t &touched = Field<uint8_t>(player, kGravityTouched);
        const uint8_t before = touched;
        touched = 0;
        (*(void (***)(uint8_t *, uint8_t, uint8_t))player)[kSetGravity / 8](player, amount > 0, 1);
        touched = before;
        return;
    }
    if (stat.change) At<ChangeFn>(stat.change)(player, amount);
    else if (stat.type == kInt64) Field<int64_t>(player, stat.value) += amount;
    else if (stat.type == kInt32) Field<int32_t>(player, stat.value) += (int32_t)amount;
    else Field<uint8_t>(player, stat.value) = amount > 0;
    if (stat.value == kReproSpeedCounter) *At<int32_t *>(kReproSpeed) += (int32_t)amount; // this one has the effect
}

static bool ChangeStat(const Stat &stat, bool plus) {
    if (stat.type == kCoopPlayers) { // takes effect while local co-op is on (SyncExtraPlayers)
        const int32_t players = g_coopPlayers + (plus ? 1 : -1);
        if (players < stat.minimum || players > stat.maximum) return false;
        g_coopPlayers = players;
        SaveConfig();
        return true;
    }
    if (stat.type == kHudSide) {
        if (g_extraHudLeft == (plus ? 0 : 1)) return false; // minus: left side, plus: right side (user's wish)
        g_extraHudLeft = !plus;
        SaveConfig();
        return true;
    }
    if (stat.type == kCrashReporter) {
        if (g_crashReporter == (plus ? 1 : 0)) return false;
        g_crashReporter = plus;
        SaveConfig();
        if (!plus) RemoveCrashReporter(); // on again: from the next start
        return true;
    }
    if (stat.type == kTweak) { // minus: Off, plus: On
        if (g_tweaks[stat.value] == (plus ? 1 : 0)) return false;
        g_tweaks[stat.value] = plus;
        SaveConfig();
        return true;
    }
    uint8_t *player = LivingCheatPlayer();
    if (!player) return false;
    int64_t before = GetStat(player, stat), minimum = stat.minimum;
    if (stat.value == kCorePoints && minimum < Field<int64_t>(player, kUsedCorePoints))
        minimum = Field<int64_t>(player, kUsedCorePoints); // equipped cores keep their points
    if (plus ? before >= stat.maximum : before <= minimum) return false;
    int64_t target = before + (plus ? stat.step : -stat.step);
    if (plus && target > stat.maximum) target = stat.maximum;
    if (!plus && target < minimum) target = minimum;
    AddToStat(player, stat, target - before);
    int64_t &hp = Field<int64_t>(player, kHp), maxHp = Field<int64_t>(player, kMaxHp);
    if (hp > maxHp) hp = maxHp;
    int64_t change = GetStat(player, stat) - before;
    if (stat.bonus) Field<int64_t>(player, stat.bonus) += change;
    PlayerFreeze(g_cheatPlayer).known = nullptr; // the new values are the ones to keep
    return change != 0;
}
