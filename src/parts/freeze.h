// ---------------------------------------------------------------- Freeze health and energy
static Freeze *ActiveFreeze(uint8_t *player) {
    if (CheatsBlocked()) return nullptr; // switched on in an earlier run
    if (!g_enabled || !Field<uint8_t>(player, 0xFC2)) return nullptr;
    Freeze &freeze = PlayerFreeze(Field<int32_t>(player, 0x80));
    return freeze.health || freeze.energy ? &freeze : nullptr;
}

static void KeepAtLeast(int64_t &value, int64_t minimum) { if (value < minimum) value = minimum; }

// Before every frame: gives back what was lost in other ways than damage and powers, e.g. to an aug that costs HP.
static uint64_t PlayerUpdateHook(uint8_t *player, double time) {
    if (Freeze *freeze = ActiveFreeze(player)) {
        int64_t &hp = Field<int64_t>(player, kHp), &armor = Field<int64_t>(player, kArmor), &nrg = Field<int64_t>(player, kNrg);
        const int64_t maxHp = Field<int64_t>(player, kMaxHp), maxNrg = Field<int64_t>(player, kMaxNrg);
        const bool alive = Field<uint8_t>(player, 0x1D8) && !Field<uint8_t>(player, 0x84);
        const uint64_t now = GetTickCount64();
        const bool known = alive && freeze->known == player && now - freeze->time < 1000; // not from an earlier run
        if (known && freeze->health) {
            KeepAtLeast(hp, freeze->hp < maxHp ? freeze->hp : maxHp);
            KeepAtLeast(armor, freeze->armor);
        }
        if (known && freeze->energy) KeepAtLeast(nrg, freeze->nrg < maxNrg ? freeze->nrg : maxNrg);
        if (freeze->health) Field<int32_t>(player, kOwnDamage) = 0;
        freeze->hp = hp, freeze->armor = armor, freeze->nrg = nrg;
        freeze->known = alive ? player : nullptr, freeze->time = now;
    }
    return g_playerUpdate(player, time);
}

// The hit itself still happens (knockback, invulnerability, augs that react to it), but with so much HP that nothing
// in there can kill the player.
static void *TakeDamageHook(uint8_t *player, void *result, int64_t damage, uint8_t apply, uint8_t a, uint8_t b, uint8_t c) {
    const Freeze *freeze = ActiveFreeze(player);
    int64_t &maxHp = Field<int64_t>(player, kMaxHp), &hp = Field<int64_t>(player, kHp), &armor = Field<int64_t>(player, kArmor);
    if (!freeze || !freeze->health || damage <= 0 || hp <= 0) return g_takeDamage(player, result, damage, apply, a, b, c);
    const int64_t before[3] = { maxHp, hp, armor }, extra = 1000000000, extraArmor = armor > 0 ? extra : 0;
    maxHp += extra, hp += extra, armor += extraArmor;
    void *returned = g_takeDamage(player, result, damage, apply, a, b, c);
    maxHp -= extra, hp -= extra, armor -= extraArmor;
    KeepAtLeast(maxHp, before[0]);
    KeepAtLeast(hp, before[1]);
    KeepAtLeast(armor, before[2]);
    return returned;
}

static int32_t UseEnergyHook(uint8_t *player, int64_t amount) {
    const Freeze *freeze = ActiveFreeze(player);
    return g_useEnergy(player, freeze && freeze->energy && amount > 0 ? 0 : amount);
}

struct Cheat { int32_t id; const wchar_t *label; bool (*run)(); bool Freeze::*freeze; }; // a button or a checkbox
static const Cheat kCheats[] = {
    { kIdRefillHealth, L"Refill health", RefillHealth },
    { kIdRefillEnergy, L"Refill energy", RefillEnergy },
    { kIdFreezeHealth, L"Freeze health", nullptr, &Freeze::health },
    { kIdFreezeEnergy, L"Freeze energy", nullptr, &Freeze::energy },
};
