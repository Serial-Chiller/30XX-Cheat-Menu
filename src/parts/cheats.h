// ---------------------------------------------------------------- cheats
static uint8_t *CheatPlayer() {
    PointerList *players = At<PointerList *>(kPlayers);
    for (uint8_t **p = players->begin; p != players->end; ++p)
        if (*p && Field<uint8_t>(*p, 0xFC2) && Field<int32_t>(*p, 0x80) == g_cheatPlayer) return *p;
    return nullptr;
}

enum { kMaxHp = 0x1B8, kHp = 0x1C0, kArmor = 0x1D0, kNrg = 0x1F0, kMaxNrg = 0x1F8, // int64_t, x100
       kOwnDamage = 0x36C }; // int32_t: HP the player pays, taken in the next frame

static uint8_t *LivingCheatPlayer() {
    uint8_t *player = CheatPlayer();
    return player && Field<uint8_t>(player, 0x1D8) && !Field<uint8_t>(player, 0x84) ? player : nullptr;
}

static bool Refill(size_t current, size_t maximum) { // the same as the game's own refill items
    uint8_t *player = LivingCheatPlayer();
    if (player) Field<int64_t>(player, current) = Field<int64_t>(player, maximum);
    return player != nullptr;
}
static bool RefillHealth() { return Refill(kHp, kMaxHp); }
static bool RefillEnergy() { return Refill(kNrg, kMaxNrg); }

// Frozen health and energy, per player ID. Lasts until it is switched off or the game is closed.
struct Freeze {
    bool health, energy;
    uint8_t *known; // the player the values below belong to, null = none
    uint64_t time;
    int64_t hp, armor, nrg;
};
static Freeze g_freeze[32], g_unknownPlayer;

static Freeze &PlayerFreeze(int32_t id) { return id >= 0 && id < (int32_t)ARRAYSIZE(g_freeze) ? g_freeze[id] : g_unknownPlayer; }

// No cheats in runs with a shared seed: Daily (6, hardcore 8) and Weekly Challenge (9, hardcore 11), Seed Racer (13).
// 7 and 10 belong to the same group in the game, but nothing seems to start them. 12 is Rush Job.
static bool CheatsBlocked() {
    const int32_t mode = *At<int32_t *>(kRunMode);
    return (mode >= 6 && mode <= 11) || mode == 13;
}
