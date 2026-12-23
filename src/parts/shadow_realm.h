// ---------------------------------------------------------------- "Shadow Realm": the augs the game may roll
// Red augs go into the game's own table of blocked items, which every item picker checks; the lists are built again,
// because a few pickers (weapons, powers) only use the lists, which the builder makes without blocked items. Meganut
// not red: it counts as unlocked while the lists are built, and the picker no longer skips it for shops and rewards.
// The default state (only Meganut red) changes nothing. Applied before each level is built and after every change.
struct IntList { int32_t *begin, *end, *capacity; };
typedef void (*BuildItemListsFn)();
typedef uint32_t (*PickItemFn)(IntList *skip, uint8_t fixedRoll, int32_t roll, int32_t kind, uint8_t, uint8_t, uint8_t);
typedef uint64_t (*LoadLevelFn)(void *, void *, uint8_t, uint8_t, uint64_t);
static PickItemFn g_pickItem;
static LoadLevelFn g_loadLevel;
static bool g_blockedByUs[kItemSlots]; // entries of the game's table that we set
static bool g_listsRebuilt;            // the lists were last built by us with some change
static bool g_meganutInLists;          // ... and with Meganut

static bool ShadowRealmChanged() { // anything else than the game's default
    for (const AugPage &page : kShadowPages)
        for (int32_t i = 0; i < page.count; ++i)
            if (g_shadowRed[page.ids[i]] != (page.ids[i] == kMeganut)) return true;
    return false;
}

static bool ShadowRealmActive() { return g_enabled && !CheatsBlocked() && ShadowRealmChanged(); }

// The builder leaves blocked items in some lists (Cores, prototypes, the weapons of Nina and Ace in some modes),
// and a few pickers do not check the table, so red augs are also taken out of every list here. An empty list is fine:
// every picker then gives item 0, as when the builder's own filter empties one.
static void RebuildItemLists(bool meganut, const bool (&red)[kItemSlots]) {
    for (uintptr_t list = kItemLists; list <= kItemLists + 50 * 0x18; list += 0x18)
        if (list != kUnusedLists[0] && list != kUnusedLists[1]) {
            IntList &v = *At<IntList *>(list);
            v.end = v.begin; // the builder only appends (some lists it does not empty itself)
        }
    uint8_t &available = At<uint8_t *>(kItemAvailable)[kMeganut], before = available;
    if (meganut) available = 1; // only while the lists are built: the table is part of the save file
    At<BuildItemListsFn>(kBuildItemLists)();
    available = before;
    g_meganutInLists = meganut;
    for (uintptr_t list = kItemLists; list <= kItemLists + 50 * 0x18; list += 0x18)
        if (list != kUnusedLists[0] && list != kUnusedLists[1]) {
            IntList &v = *At<IntList *>(list);
            int32_t *kept = v.begin;
            for (int32_t *p = v.begin; p != v.end; ++p)
                if (*p < 0 || *p >= kItemSlots || !red[*p]) *kept++ = *p;
            v.end = kept;
        }
}

static void ApplyShadowRealm() {
    if (!At<IntList *>(kGeneralItems)->begin) return; // the game has not built its lists yet (no save file loaded)
    const bool active = ShadowRealmActive();
    uint8_t *blocked = At<uint8_t *>(kItemBlocked);
    static bool red[kItemSlots];
    memset(red, 0, sizeof red);
    for (const AugPage &page : kShadowPages)
        for (int32_t i = 0; i < page.count; ++i) {
            const int32_t id = page.ids[i];
            const bool want = red[id] = active && g_shadowRed[id] && id != kMeganut;
            if (want && !blocked[id]) blocked[id] = g_blockedByUs[id] = true;
            else if (!want && g_blockedByUs[id]) blocked[id] = g_blockedByUs[id] = false;
        }
    if (!active && !g_listsRebuilt) return; // the game's own lists
    RebuildItemLists(active && !g_shadowRed[kMeganut], red);
    g_listsRebuilt = active;
}

static bool InList(const IntList *list, int32_t id) {
    if (list)
        for (const int32_t *p = list->begin; p != list->end; ++p)
            if (*p == id) return true;
    return false;
}

// The level generation's reroll (kRerollReturns) loops forever on a result that is already in the level: with a
// small pool "Nothing" (0) gets placed once and then comes back on every roll. Give it an aug the level hasn't got:
// Meganut if it may, else one of the Shadow Realm page (red or not; better than a frozen game). 0 if none is left.
static int32_t RerollStandIn(const IntList *skip, const IntList *original, int32_t roll) {
    if (!InList(skip, kMeganut)) return kMeganut;
    int32_t total = 0;
    for (const AugPage &page : kShadowPages) total += page.count;
    const int32_t start = (int32_t)((uint32_t)roll % (uint32_t)total);
    for (int32_t n = 0; n < total; ++n) {
        int32_t i = (start + n) % total;
        for (const AugPage &page : kShadowPages) {
            if (i < page.count) {
                if (!InList(original, page.ids[i])) return page.ids[i];
                break;
            }
            i -= page.count;
        }
    }
    return 0;
}

// The game puts Meganut once into the skip list for shops, chests and rewards, as a rule; only that first entry goes.
// Later ones stand for a Meganut already there (the level's items, earlier rolls), so they stay.
static uint32_t PickItemHook(IntList *skip, uint8_t fixedRoll, int32_t roll, int32_t kind, uint8_t a, uint8_t b, uint8_t c) {
    const IntList *original = skip;
    std::vector<int32_t> copy;
    IntList without = {};
    if (skip && g_meganutInLists && g_listsRebuilt) {
        copy.reserve(skip->end - skip->begin);
        bool dropped = false;
        for (int32_t *p = skip->begin; p != skip->end; ++p)
            if (*p != kMeganut || dropped) copy.push_back(*p);
            else dropped = true;
        without = { copy.data(), copy.data() + copy.size(), copy.data() + copy.size() };
        skip = &without;
    }
    uint32_t item = g_pickItem(skip, fixedRoll, roll, kind, a, b, c);
    const uintptr_t from = (uintptr_t)_ReturnAddress() - g_base + kPreferredBase;
    if (item == 0 && g_listsRebuilt && (from == kRerollReturns[0] || from == kRerollReturns[1]))
        item = (uint32_t)RerollStandIn(skip, original, roll);
    return item;
}

// ---- rewards: something instead of nothing (user's wish, 2026-12-22)
// With the pools red, a reward's slot stays empty (the picker gives 0, which the game leaves out), and some slots don't
// use the pools at all (Dally's Blessing: Remnants, Uncertain Blessing, powers from fixed lists). While a reward is
// rolled, an empty or red item becomes an allowed regular aug that this reward doesn't offer yet (OfferStandIn).
typedef void (*RollRewardFn)(uint8_t *reward, int32_t category, int32_t roll, int32_t players, uint32_t, uint32_t);
typedef void (*AddOfferFn)(uint8_t *reward, int32_t *item, int32_t slot, int32_t type);
static RollRewardFn g_rollReward;
static AddOfferFn g_addOffer;
static int32_t g_rollingReward; // depth: only offers made by the reward roller (not those received online)

static uint32_t StandInRandom() { // our own numbers: the game's rand() and roll lists stay as they are
    static uint32_t state = GetTickCount() | 1;
    state ^= state << 13; state ^= state >> 17; state ^= state << 5;
    return state;
}

// An allowed regular aug, chosen by the game's own picker (kind 0x10, the general pool, like the game's reroll), so
// that all its rules hold: unlocks, blocked and red augs, characters present, story items (Time Anchor and the other
// Chronovane parts), offer limits. It skips what this reward already offers and what rewards never give (System
// Restore, Meganut, Nutspewer, Fatal Fury). Nothing left: Meganut (a second one is harmless) unless red, else 0.
static int32_t OfferStandIn(const uint8_t *reward) {
    std::vector<int32_t> skip = { 0x1C1, kMeganut, 0x1DF, 0x222 };
    for (const uint8_t *p = *(uint8_t *const *)(reward + 0x410), *end = *(uint8_t *const *)(reward + 0x418); p < end; p += 0x98)
        skip.push_back(*(const int32_t *)p);
    IntList list = { skip.data(), skip.data() + skip.size(), skip.data() + skip.size() };
    const int32_t id = (int32_t)g_pickItem(&list, 1, (int32_t)(StandInRandom() & 0x7FFFFFFF), 0x10, 0, 1, 0);
    if (id > 0 && id < kItemSlots && !g_shadowRed[id]) return id;
    return g_shadowRed[kMeganut] ? 0 : kMeganut;
}

// A red power (user's wish, 2026-12-22: Echo Shell was offered) becomes another power of the same character that isn't
// red, not offered by this reward yet and not the current stage's (the game's own rule); none left: an aug as above.
static const int32_t kPowerSets[3][8] = {
    { 0x97, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0x9C, 0xA0 },          // Nina
    { 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF },          // Ace
    { 0x265, 0x266, 0x267, 0x268, 0x269, 0x26A, 0x26B, 0x26C },  // Dally
};

static bool Offers(const uint8_t *reward, int32_t id) {
    for (const uint8_t *p = *(uint8_t *const *)(reward + 0x410), *end = *(uint8_t *const *)(reward + 0x418); p < end; p += 0x98)
        if (*(const int32_t *)p == id) return true;
    return false;
}

static int32_t PowerStandIn(const uint8_t *reward, int32_t id) { // -1: not a power
    for (const auto &set : kPowerSets)
        for (int32_t power : set)
            if (power == id) {
                int32_t allowed[8], n = 0;
                for (int32_t other : set)
                    if (!g_shadowRed[other] && !Offers(reward, other) &&
                        At<int32_t (*)(int32_t)>(kPowerStage)(other) != *At<const int32_t *>(kCurrentStage))
                        allowed[n++] = other;
                return n ? allowed[StandInRandom() % n] : OfferStandIn(reward);
            }
    return -1;
}

static void AddOfferHook(uint8_t *reward, int32_t *item, int32_t slot, int32_t type) {
    if (g_rollingReward > 0 && item && reward && ShadowRealmActive()) {
        const int32_t id = *item;
        if (id == 0 || (id > 0 && id < kItemSlots && g_shadowRed[id] && id != kMeganut)) {
            const int32_t power = id ? PowerStandIn(reward, id) : -1;
            *item = power >= 0 ? power : OfferStandIn(reward); // the item's other fields don't depend on the id (0x1400E6680)
        }
    }
    g_addOffer(reward, item, slot, type);
}

static void RollRewardHook(uint8_t *reward, int32_t category, int32_t roll, int32_t players, uint32_t a, uint32_t b) {
    ++g_rollingReward;
    g_rollReward(reward, category, roll, players, a, b);
    --g_rollingReward;
}

static uint64_t LoadLevelHook(void *a, void *b, uint8_t c, uint8_t d, uint64_t e) {
    ApplyShadowRealm(); // the run's mode is known now: none in Daily, Weekly and Seed Racer runs
    return g_loadLevel(a, b, c, d, e);
}
