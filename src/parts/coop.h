// ---------------------------------------------------------------- local co-op with 3 or 4 players
// The game builds player 2 when local co-op starts and removes every player but the first when it ends; players 3
// and 4 are built here the same way as player 2, right behind it in the players vector, and so are removed with it.
typedef uint8_t *(*NewPlayerFn)(void *self, void *world, float x, float y, float, float, int32_t, int32_t, int32_t);
typedef void (*SetCharacterFn)(uint8_t *player, int32_t character, uint8_t megaMode, int32_t, uint8_t);
typedef void (*PlayerFn)(uint8_t *player);
typedef void (*PlayerFlagFn)(uint8_t *player, uint8_t);
typedef void *(*CopyPlayersFn)(void *out, const PointerList *players);
typedef void (*BuildHudFn)(void *hud, uint32_t width, uint32_t height, void *players, uint8_t, int32_t);
typedef void (*DrawHudFn)(void *hud, uint32_t width, uint32_t height, double time, void *players, int32_t only, int32_t mode);
typedef void (*ClearHudFn)(void *hud);
typedef void (*HudMatricesFn)(uint32_t width, uint32_t height);
static BuildHudFn g_buildHud;
static DrawHudFn g_drawHud;
typedef void (*SaveSettingsFn)();
static SaveSettingsFn g_saveSettings;

static PointerList &Players() { return *At<PointerList *>(kPlayers); }

static bool Online() {
    void *network = At<void *>(kNetwork);
    return At<IsOnlineFn>(kIsOnlineB)(network) || At<IsOnlineFn>(kIsOnlineA)(network);
}

// The local co-op flag is set only at the run start teleporter; the co-op count is 2 as soon as co-op starts.
static bool LocalCoop() { return *At<uint8_t *>(kLocalCoop) || *At<int32_t *>(kCoopCount) >= 2; }

static int32_t WantedExtraPlayers() {
    if (!g_enabled || CheatsBlocked() || !LocalCoop() || Online()) return 0;
    return g_coopPlayers - 2;
}

static int32_t BaseCharacter(int32_t c) { return c == 2 ? 0 : c == 3 ? 1 : c == 9 ? 6 : c == 10 ? 7 : c; }

// Nina, Ace, Delta, Dally: the first one nobody plays yet, so that players can tell each other apart.
static int32_t ExtraCharacter() {
    bool used[11] = {};
    const PointerList &players = Players();
    for (uint8_t **p = players.begin; p != players.end; ++p) {
        const int32_t c = BaseCharacter(Field<int32_t>(*p, 0x32C));
        if (c >= 0 && c < 11) used[c] = true;
    }
    for (const int32_t c : { 0, 1, 6, 7 })
        if (!used[c] && (c != 6 || *At<uint8_t *>(kDeltaUnlocked)) && (c != 7 || OwnsDlc("dlc1"))) return c;
    return BaseCharacter(Field<int32_t>(players.begin[0], 0x32C));
}

template <class F> static F Virtual(void *object, size_t offset) { return (*(F **)object)[offset / 8]; }

static void PlaceAtFirstPlayer(uint8_t *player) {
    uint8_t *first = Players().begin[0];
    Vec2 place;
    const Vec2 at = *Virtual<Vec2 *(*)(void *, Vec2 *)>(first, 0x38)(first, &place);
    Virtual<void (*)(void *, Vec2)>(player, 0x50)(player, at);
}

// The players built here, in order: they always stay at the end of the players vector.
static uint8_t *g_extraPlayer[kExtraPlayers];

static bool InPlayers(const uint8_t *player) {
    const PointerList &players = Players();
    for (uint8_t **p = players.begin; p != players.end; ++p)
        if (*p == player) return true;
    return false;
}

static int32_t OwnPlayers() { // forgets the ones the game removed itself (it removes all but player 1 when co-op ends)
    int32_t count = 0;
    for (uint8_t *p : g_extraPlayer)
        if (p && InPlayers(p)) g_extraPlayer[count++] = p;
    for (int32_t i = count; i < kExtraPlayers; ++i) g_extraPlayer[i] = nullptr;
    return count;
}

static void PushPlayer(uint8_t *player) {
    PointerList &players = Players();
    if (players.end != players.capacity) *players.end++ = player;
    else At<PushPointerFn>(kPushPointer)(&players, players.end, &player);
}

// The players vector becomes `list`, in the game's own buffer (which may grow).
static void SetPlayers(const std::vector<uint8_t *> &list) {
    PointerList &players = Players();
    players.end = players.begin;
    for (uint8_t *p : list) PushPlayer(p);
}

static void AddExtraPlayer(int32_t character) { // the steps of the game's co-op start (0x14057A270) for player 2
    uint8_t *player = At<NewPlayerFn>(kNewPlayer)(At<NewFn>(kNew)(0x2BB8), *At<void **>(kWorld), 8, 12, 0, 0.1f, 1, -1, 0);
    PushPlayer(player);
    for (uint8_t *&slot : g_extraPlayer)
        if (!slot) {
            slot = player;
            break;
        }
    Virtual<PlayerFn>(player, 0x18)(player);
    Field<uint8_t>(player, 0x90) = 0;
    PlaceAtFirstPlayer(player);
    Field<int32_t>(player, 0x32C) = character;
    At<SetCharacterFn>(kSetCharacter)(player, character, *At<int32_t *>(kRunMode) == 5, 0, 0);
    At<PlayerFn>(kPlayerSetupA)(player);
    At<PlayerFn>(kPlayerSetupB)(player);
    At<PlayerFn>(kPlayerSetupC)(player);
    Virtual<PlayerFn>(player, 0x18)(player);
    At<PlayerFlagFn>(kPlayerSetupD)(player, 1);
    PlaceAtFirstPlayer(player);
}

// Players taken out during a run are not deleted: their shots, the objects of their items or enemies may still
// point at them, and deleting player 3 that way once corrupted the heap (user, 2026-12-22, 0xC0000374 after 4 -> 3 -> 2).
// They stay in memory, out of the players vector, so nothing updates or draws them (about 11 KB each).
static std::vector<uint8_t *> g_retiredPlayers;

static void RemoveExtraPlayer(int32_t extra) { // as the game removes player 2 when co-op ends (0x14057D670), without the delete
    uint8_t *player = g_extraPlayer[extra];
    PointerList &players = Players();
    for (uint8_t **p = players.begin; p != players.end; ++p)
        if (*p == player) {
            memmove(p, p + 1, (players.end - p - 1) * sizeof(*p));
            --players.end;
            break;
        }
    g_extraPlayer[extra] = nullptr;
    At<PlayerFn>(kRemovePlayer)(player); // the game's own references in its maps
    g_retiredPlayers.push_back(player);
}

static void RebuildHud() { // the end of the game's co-op start
    PointerList &hud = *At<PointerList *>(kHud);
    for (uint8_t **e = hud.begin; e != hud.end; ++e)
        if (*e) Virtual<void (*)(void *, uint32_t)>(*e, 0)(*e, 1);
    hud.end = hud.begin;
    uint8_t *state = At<uint8_t *>(kHudState); // 0x144B6860C..0x144B6865B
    memset(state, 0, 0x50);
    memset(state + 0x30, 0xFF, 0x10);
    state[0x144B687D8 - 0x144B6860C] = 0;
    state[0x144B685FC - 0x144B6860C] = 0;
    alignas(8) uint8_t copy[24]; // a std::vector passed by value: the callee frees it
    void *players = At<CopyPlayersFn>(kCopyPlayers)(copy, &Players());
    At<BuildHudFn>(kBuildHud)(At<void *>(kHud), *At<uint32_t *>(kScreenWidth), *At<uint32_t *>(kPictureHeight), players, 0, 0);
}

// Players 3 and 4 get a HUD object of their own, built by the game's HUD builder as if they were players 1 and 2,
// and drawn by the game's HUD draw right after the game's own HUD. Its elements bake their places into vertex buffers,
// so the whole HUD is moved to the top right while it is drawn: SetMatrixHook shifts the "Projection" matrices then.
alignas(16) static uint8_t g_extraHud[0x400];      // fields up to +0x2C8 are used; the element vector starts empty
static uint8_t *g_extraHudFor[kExtraPlayers];      // the players it was built for
static bool g_extraHudDirty = true;                // the game built its own HUD again since
static uint32_t g_extraHudSize[2];                 // width and height it was built for

struct HudBounds { float left, right, top, bottom; }; // pixels, y down

// Elements of a HUD object (id: only those of that player, element +0x54; -1: all) in the upper half of the screen.
static bool HudMetrics(const void *hud, HudBounds &bounds, uint32_t screenWidth, uint32_t screenHeight, int32_t id = -1) {
    const PointerList &elements = *(const PointerList *)hud;
    bool any = false;
    for (uint8_t **e = elements.begin; e != elements.end; ++e) {
        if (!*e || (id >= 0 && Field<int32_t>(*e, 0x54) != id)) continue;
        const Vec2 at = Field<Vec2>(*e, 0x64), size = Field<Vec2>(*e, 0x6C);
        if (!(at.x >= 0) || !(size.x >= 0) || size.x > screenWidth * 0.4f) continue; // whole-screen effects, not the bars
        if (!(at.y >= 0) || !(size.y >= 0) || size.y > screenHeight * 0.4f || at.y > screenHeight * 0.5f) continue;
        if (!any || at.x < bounds.left) bounds.left = at.x;
        if (!any || at.x + size.x > bounds.right) bounds.right = at.x + size.x;
        if (!any || at.y < bounds.top) bounds.top = at.y;
        if (!any || at.y + size.y > bounds.bottom) bounds.bottom = at.y + size.y;
        any = true;
    }
    return any;
}

// Buff icons under a player's bars (Autotank and others; the player's list +0x5E0..+0x5E8) are no HUD elements: the
// draw (0x1405F4960) places them itself through 0x1405F46F0(width, height, index, u8 first): World y offset 0.65 - 0.1*a
// for the first player, 0.19 - 0.1*a - 0.1*b for the second (a, b: ints 0x144A84320/4). An icon with its number is
// about 0.06 of the height (user's screenshot: 437 to 497 px at 1080p). Lowest pixel of those of players 1 and 2, or 0.
static float BuffRowBottom(uint32_t height) {
    const PointerList &players = Players();
    const int32_t a = *At<int32_t *>(0x144A84320), b = *At<int32_t *>(0x144A84324);
    float bottom = 0;
    for (int32_t i = 0; i < 2 && players.begin + i < players.end; ++i) {
        uint8_t *p = players.begin[i];
        if (!p || !Field<uint8_t>(p, 0xFC2) || Field<uint8_t *>(p, 0x5E0) == Field<uint8_t *>(p, 0x5E8)) continue;
        const float offset = i == 0 ? 0.65f - 0.1f * a : 0.19f - 0.1f * a - 0.1f * b; // clip space, y up
        const float below = (1 - offset) * height / 2 + height * 0.06f;
        if (below > bottom) bottom = below;
    }
    return bottom;
}

// Lowest pixel of players 3 and 4's HUD in this frame when it is drawn below players 1 and 2's, else 0. The cash
// display (Memoria, Titan Shards, nuts) comes right after the HUD in the same frame (0x140510D46) and reads it.
static float g_extraHudBottom;

static void BuildExtraHud(uint8_t *const *extras, int32_t count, uint32_t width, uint32_t height) {
    At<ClearHudFn>(kClearHud)(g_extraHud);
    for (int32_t i = 0; i < kExtraPlayers; ++i) g_extraHudFor[i] = i < count ? extras[i] : nullptr;
    g_extraHudDirty = false;
    g_extraHudSize[0] = width, g_extraHudSize[1] = height;
    if (!count) return;
    uint8_t *list[kExtraPlayers];
    memcpy(list, extras, count * sizeof *list);
    const PointerList players = { list, list + count, list + count };
    alignas(8) uint8_t copy[24];
    g_buildHud(g_extraHud, width, height, At<CopyPlayersFn>(kCopyPlayers)(copy, &players), 0, 0);
    // The game builds its HUD again whenever the values it was built with change (0x1405F43A0); it compares players 3
    // and 4 with places of its own HUD that its builder never fills, so those get the values of this build.
    uint8_t *hud = At<uint8_t *>(kHud);
    for (int32_t i = 0; i < count; ++i) {
        Field<int32_t>(hud, 0x4C + (2 + i) * 4) = (int32_t)((Field<int64_t>(extras[i], 0x1B8) + 900) / 1000);
        Field<int32_t>(hud, 0x5C + (2 + i) * 4) = (int32_t)(Field<int64_t>(extras[i], 0x1F8) / 1000);
        Field<int32_t>(hud, 0x8C + (2 + i) * 4) = (int32_t)((Field<int64_t>(extras[i], 0x1D0) + 900) / 1000);
    }
}

static void BuildHudHook(void *hud, uint32_t width, uint32_t height, void *players, uint8_t online, int32_t slot) {
    g_buildHud(hud, width, height, players, online, slot);
    if (hud == At<void *>(kHud)) g_extraHudDirty = true;
}

static bool g_inPass; // the players vector holds only some of the players (InputPass)

static void DrawHudHook(void *hud, uint32_t width, uint32_t height, double time, void *players, int32_t only, int32_t mode) {
    g_drawHud(hud, width, height, time, players, only, mode);
    if (hud != At<void *>(kHud) || only != -1 || !width || g_inPass) return;
    g_extraHudBottom = 0;
    const int32_t count = OwnPlayers();
    if (count != 0 && (*At<PointerList *>(kHud)).begin == (*At<PointerList *>(kHud)).end) return; // no HUD shown now
    if (g_extraHudDirty || memcmp(g_extraHudFor, g_extraPlayer, sizeof g_extraHudFor) || g_extraHudSize[0] != width ||
        g_extraHudSize[1] != height)
        BuildExtraHud(g_extraPlayer, count, width, height);
    HudBounds bounds = {};
    if (!count || !height || !HudMetrics(g_extraHud, bounds, width, height)) return;
    uint8_t *list[kExtraPlayers];
    memcpy(list, g_extraPlayer, count * sizeof *list);
    const PointerList extras = { list, list + count, list + count };
    alignas(8) uint8_t copy[24];
    void *byValue = At<CopyPlayersFn>(kCopyPlayers)(copy, &extras);
    if (g_extraHudLeft) {
        // Below everything of players 1 and 2 (also the item icons under their bars, which differ from player to player),
        // as far from it as their bars are from the top edge. A lone player 3 goes under player 2, as with four.
        HudBounds game = {}, second = {};
        float below = HudMetrics(At<void *>(kHud), game, width, height) && game.bottom > bounds.bottom ? game.bottom : bounds.bottom;
        const float buffs = BuffRowBottom(height);
        if (buffs > below) below = buffs;
        g_hudShiftY = -2 * below / height;
        g_extraHudBottom = below + bounds.bottom;
        PointerList &all = Players();
        if (count == 1 && all.end - all.begin >= 2 && HudMetrics(At<void *>(kHud), second, width, height, Field<int32_t>(all.begin[1], 0x80)))
            g_hudShift = 2 * (second.left - bounds.left) / width;
    } else // as far from the right edge as players 1 and 2 are from the left
        g_hudShift = 2 * (width - bounds.right - bounds.left) / width;
    g_drawHud(g_extraHud, width, height, time, byValue, -1, mode);
    g_hudShift = g_hudShiftY = 0;
    At<HudMatricesFn>(kHudMatrices)(width, height); // what the game's own draw leaves behind, unshifted
}

// The cash display (0x1400DC5D0: Memoria and Titan Shards in the hub, nuts, Scrapbits, and the run timer at the
// right) uses the HUD's matrices. Its layout (0x1400DB560) keeps text boxes of 24 bytes (double x, double y, int
// width, int height) at 0x144DA3F60; the stack is anchored at the bottom left, 30 px above the edge at most. When
// players 3 and 4's HUD is drawn below the others and reaches it, it moves down as far as the screen allows; P4's
// bars may still overlap it then (user: acceptable). Without that HUD, or when it ends higher, nothing moves.
typedef void (*CashDisplayFn)(void *layout, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static CashDisplayFn g_cashDisplay;

static float CashShift(const uint8_t *layout, float hudBottom, uint32_t height) {
    static const int32_t boxes[] = { 0, 1, 2, 5, 6, 7 }; // 3 is unused, 4 is the timer at the right
    float top = 0, bottom = 0;
    bool any = false;
    for (int32_t i : boxes) {
        const uint8_t *box = layout + i * 0x18;
        const float y = (float)*(const double *)(box + 8), h = (float)*(const int32_t *)(box + 0x14);
        if (!(y > 0) || h <= 0) continue;
        if (!any || y < top) top = y;
        if (!any || y + h > bottom) bottom = y + h;
        any = true;
    }
    if (!any) return 0;
    const float wanted = hudBottom + height * 8.0f / 1080 - top, room = height - bottom;
    return wanted <= 0 || room <= 0 ? 0 : wanted < room ? wanted : room;
}

static void CashDisplayHook(void *layout, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f) {
    const float hudBottom = g_extraHudBottom;
    g_extraHudBottom = 0;
    const uint32_t width = *At<uint32_t *>(kScreenWidth), height = *At<uint32_t *>(kPictureHeight);
    const float shift = hudBottom > 0 && width && height ? CashShift((const uint8_t *)layout, hudBottom, height) : 0;
    if (shift <= 0) return g_cashDisplay(layout, a, b, c, d, e, f);
    g_hudShiftY = -2 * shift / height;
    At<HudMatricesFn>(kHudMatrices)(width, height);
    g_cashDisplay(layout, a, b, c, d, e, f);
    g_hudShiftY = 0;
    At<HudMatricesFn>(kHudMatrices)(width, height);
}

// Once per frame before the players move: as many players as the setting asks for, while local co-op is on.
static void SyncExtraPlayers() {
    PointerList &players = Players();
    int32_t have = OwnPlayers();
    const ptrdiff_t gameOwn = players.end - players.begin - have; // the game's own players
    bool allLocal = true;
    for (uint8_t **p = players.begin; p != players.end; ++p) allLocal = allLocal && *p && Field<uint8_t>(*p, 0xFC2);
    const int32_t want = gameOwn == 2 && allLocal ? WantedExtraPlayers() : 0;
    // The game counts its two co-op players itself only now and then; the run start compares that count with all
    // players (each one built gets +0x91 set), so it has to include ours.
    int32_t &coopCount = *At<int32_t *>(kCoopCount);
    if (gameOwn == 2 && allLocal && coopCount >= 2) coopCount = 2 + want;
    if (have == want) return;
    for (; have > want; --have) RemoveExtraPlayer(have - 1);
    for (; have < want; ++have) AddExtraPlayer(ExtraCharacter());
    int32_t id = 0;
    for (uint8_t **p = players.begin; p != players.end; ++p) Field<int32_t>(*p, 0x80) = id++;
    RebuildHud();
}

// Bosses: the game gives them +50 % HP while it counts two players (kRunPlayers == 2, also with ours, see
// SetMaxHp 0x140594920); with players 3 and 4 it becomes +50 % for each player after the first. Other enemies get
// nothing for co-op in the game, so they get nothing here either.
typedef void (*SetMaxHpFn)(void *unit, int64_t hp, uint8_t boss, uint8_t exact);
static SetMaxHpFn g_setMaxHp;

static void SetMaxHpHook(void *unit, int64_t hp, uint8_t boss, uint8_t exact) {
    if (boss && !exact && *At<int32_t *>(kRunPlayers) == 2 && !Online()) {
        const int32_t extras = OwnPlayers();
        if (extras > 0 && Players().end - Players().begin == 2 + extras) hp = hp * (3 + extras) / 3; // x1.5 follows
    }
    g_setMaxHp(unit, hp, boss, exact);
}

// The rewards after a boss: the game makes a set for players[0] and one for players[1] (4 units higher, floating).
// For players 3 and 4 it runs once more with only them in the players vector, so their sets are made the same way
// (their characters, owners); the random numbers it uses are given back first, so they get the same choice as players
// 1 and 2. Their sets are then moved to the left of the others (to the right if a wall is in the way) and get groups
// of their own: taking one reward removes the others of the same group (0x14056E4C7).
typedef void (*EndShopFn)(void *, uint64_t, void *room);
typedef void (*SetOwnerFn)(void *pickup, int32_t player);
typedef void (*KillObjectFn)(void *object, double time);
static EndShopFn g_endShop;
enum { kPickupItem = 0x1B0, kPickupGroup = 0x1D8, kPickupOwner = 0x1E0, kPickupOwned = 0x1E4, kItemTitanShard = 0x354 };

static Vec2 ObjectPlace(void *object) {
    Vec2 place;
    return *Virtual<Vec2 *(*)(void *, Vec2 *)>(object, 0x38)(object, &place);
}

// SetOwner's marker (pickup +0x1E8, OverheadDisplay 0x1403ECF30) says "P1" for player 0 and "P2" for anyone else.
// Its floating text (+0x10, ctor 0x14058D9B0) keeps the text as a std::wstring at its start, "P2" inline.
static void NameOwner(void *pickup, int32_t owner) {
    uint8_t *marker = Field<uint8_t *>(pickup, 0x1E8);
    uint8_t *text = marker ? Field<uint8_t *>(marker, 0x10) : nullptr;
    if (!text || owner < 2 || owner > 9 || Field<uint64_t>(text, 0x10) != 2 || Field<uint64_t>(text, 0x18) >= 8) return;
    wchar_t *chars = (wchar_t *)text;
    if (chars[0] == L'P') chars[1] = (wchar_t)(L'1' + owner);
}

static void EndShopHook(void *a, uint64_t b, void *room) {
    const int32_t extras = OwnPlayers();
    PointerList &players = Players();
    if (extras == 0 || players.end - players.begin != 2 + extras || Online()) return g_endShop(a, b, room);
    static auto crtRand = (int(__cdecl *)())GetProcAddress(GetModuleHandleW(L"ucrtbase.dll"), "rand");
    static auto crtSrand = (void(__cdecl *)(unsigned))GetProcAddress(GetModuleHandleW(L"ucrtbase.dll"), "srand");
    int32_t *&rollsEnd = *At<int32_t **>(kRewardRolls + 8);
    int32_t *const rolls = rollsEnd;
    int32_t given[20];
    memcpy(given, At<int32_t *>(kRewardsGiven), sizeof given);
    const unsigned seed = crtRand && crtSrand ? (unsigned)crtRand() : 0;
    if (crtSrand) crtSrand(seed);
    PointerList &pickups = *At<PointerList *>(kPickups);
    const ptrdiff_t before = pickups.end - pickups.begin;
    g_endShop(a, b, room);
    const ptrdiff_t first = pickups.end - pickups.begin;
    if (first == before) return; // no rewards here
    float left = 0, right = 0, y = 0;
    for (ptrdiff_t i = before; i < first; ++i) {
        const Vec2 at = ObjectPlace(pickups.begin[i]);
        if (i == before || at.x < left) left = at.x, y = at.y;
        if (i == before || at.x > right) right = at.x;
    }
    if (crtSrand) crtSrand(seed);
    rollsEnd = rolls;
    memcpy(At<int32_t *>(kRewardsGiven), given, sizeof given);
    uint8_t *list[kExtraPlayers];
    memcpy(list, g_extraPlayer, extras * sizeof *list);
    const PointerList real = players;
    players = { list, list + extras, list + extras };
    g_endShop(a, b, room);
    players = real;
    // To the left of the others, a reward's width apart; to the right if a wall is in the way of the left side.
    float shift = -(right - left + 3);
    uint8_t *anyone = real.begin[0];
    if (!LineClear(anyone, { left, y + 0.5f }, { left + shift, y + 0.5f }) && LineClear(anyone, { right, y + 0.5f }, { right - shift, y + 0.5f }))
        shift = -shift;
    const double now = *At<double *>(kGameClock);
    for (ptrdiff_t i = first; i < pickups.end - pickups.begin; ++i) {
        uint8_t *pickup = (uint8_t *)pickups.begin[i];
        if (Field<int32_t>(pickup, kPickupItem) == kItemTitanShard) { // one for everybody, players 1 and 2 have it
            At<KillObjectFn>(kKillObject)(pickup, now);
            continue;
        }
        int32_t &group = Field<int32_t>(pickup, kPickupGroup);
        if (group >= 1 && group <= 4) group += 4;
        int32_t owner = Field<int32_t>(pickup, kPickupOwner);
        if (owner < 0) owner = Field<int32_t>(list[0], 0x80); // with only player 3 the game made rewards for anyone
        const Vec2 at = ObjectPlace(pickup);
        Virtual<void (*)(void *, Vec2)>(pickup, 0x50)(pickup, { at.x + shift, at.y });
        At<SetOwnerFn>(kSetOwner)(pickup, owner); // also moves its marker along
        Field<uint8_t>(pickup, kPickupOwned) = 1;
        NameOwner(pickup, owner);
    }
}

// Weapons of other characters (user, 2026-12-22: a three-choice crate offered Ace's Tonbokiri, all four players took
// it, and using it as Nina/Delta/Dally ended in a Box2D assertion, b2PolygonShape edge length, abort). The game's
// per-player weapon drops (0x1400EC8A0) give a weapon (pickup type +0x1C0 == 3) only to a player of its character,
// from the map item -> character at 0x144D89090 (std::map<int, int> head; Delta also takes Nina's and Ace's); shared
// rewards have no such check. While players 3 and 4 are in the game, touching (0x14056CAB0) such a weapon does nothing.
typedef void (*TouchPickupFn)(void *player, void *pickup);
static TouchPickupFn g_touchPickup;
enum { kPickupType = 0x1C0, kTypeWeapon = 3 };

static bool ItemCharacter(int32_t item, int32_t &character) {
    uint8_t *head = *At<uint8_t **>(kItemCharacters);
    if (!head) return false;
    uint8_t *node = Field<uint8_t *>(head, 8), *found = head; // root; nodes: +0 left, +0x10 right, +0x19 nil, +0x1C key, +0x20 value
    for (int32_t guard = 0; node && !Field<uint8_t>(node, 0x19) && guard < 64; ++guard)
        if (Field<int32_t>(node, 0x1C) < item) node = Field<uint8_t *>(node, 0x10);
        else found = node, node = Field<uint8_t *>(node, 0);
    if (found == head || Field<int32_t>(found, 0x1C) != item) return false;
    character = Field<int32_t>(found, 0x20);
    return true;
}

static bool OthersWeapon(uint8_t *player, uint8_t *pickup) {
    int32_t owner;
    if (Field<int32_t>(pickup, kPickupType) != kTypeWeapon || !ItemCharacter(Field<int32_t>(pickup, kPickupItem), owner)) return false;
    const int32_t mine = BaseCharacter(Field<int32_t>(player, 0x32C)), theirs = BaseCharacter(owner);
    return mine != theirs && !(mine == 6 && theirs < 2);
}

static void TouchPickupHook(void *player, void *pickup) {
    if (player && pickup && OwnPlayers() > 0 && !Online() && OthersWeapon((uint8_t *)player, (uint8_t *)pickup)) return;
    g_touchPickup(player, pickup);
}

static size_t ControllerCount() {
    uint8_t *input = (uint8_t *)Input();
    return (size_t)(Field<uint8_t *>(input, 0x230) - Field<uint8_t *>(input, 0x228)) / 0xA0;
}

// The game's in-game input only knows two local players (one device each, bindings of player 1 or 2). With more, it
// runs twice: for players 1 and 2, then for players 3 and 4 with their devices in the places of 1 and 2.
// The game's input does much more than input (menu actions start runs, start and end co-op...), and may add or remove
// players. So each pass gets a vector in a buffer of the game's own heap, and what the game leaves in it is kept.
static PointerList g_passBuffer;

static std::vector<uint8_t *> InputPass(const std::vector<uint8_t *> &pass) {
    PointerList &players = Players();
    const PointerList real = players;
    if (!g_passBuffer.begin) {
        g_passBuffer.begin = (uint8_t **)At<NewFn>(kNew)(16 * sizeof(uint8_t *));
        g_passBuffer.capacity = g_passBuffer.begin + 16;
    }
    memcpy(g_passBuffer.begin, pass.data(), pass.size() * sizeof(uint8_t *));
    players = { g_passBuffer.begin, g_passBuffer.begin + pass.size(), g_passBuffer.capacity };
    g_inPass = true;
    g_playerInput();
    g_inPass = false;
    std::vector<uint8_t *> after(players.begin, players.end);
    g_passBuffer = players; // the game may have moved it into a bigger buffer and freed ours
    players = real;
    return after;
}

static void RunPlayerInput(bool newFrame) {
    PointerList &players = Players();
    const int32_t extras = OwnPlayers();
    const ptrdiff_t count = players.end - players.begin;
    if (!newFrame || extras == 0 || count - extras != 2 || Online()) {
        g_playerInput();
        return;
    }
    const std::vector<uint8_t *> first(players.begin, players.end - extras), extra(players.end - extras, players.end);
    const std::vector<uint8_t *> firstAfter = InputPass(first);
    if (firstAfter != first) { // the game added or removed one of its players: keep that, ours stay behind them
        std::vector<uint8_t *> list = firstAfter;
        list.insert(list.end(), extra.begin(), extra.end());
        SetPlayers(list);
        return; // SyncExtraPlayers sorts it out next frame
    }
    void *menu = At<void *>(kMenu);
    if (MenuScreen(menu) != 0) return; // paused: the world stands still anyway

    int32_t *device = At<int32_t *>(kPlayerDevice), *chosen = At<int32_t *>(kChosenDevice);
    const int32_t savedDevice[2] = { device[0], device[1] }, savedChosen[2] = { chosen[0], chosen[1] };
    const size_t controllers = ControllerCount();
    for (int32_t i = 0; i < extras; ++i) {
        g_noDevice[i] = g_extraDevice[i] < 0 || (size_t)g_extraDevice[i] > controllers;
        device[i] = chosen[i] = g_noDevice[i] ? 0 : g_extraDevice[i];
        g_inputPass[i] = extra[i];
    }
    uint8_t &oneDeviceLimit = *At<uint8_t *>(kDeviceCheck + 3);
    void *&log = *At<void **>(kLogFile);
    void *const savedLog = log;
    float *mouse = At<float *>(kMouse);
    const float savedMouse[2] = { mouse[0], mouse[1] };
    oneDeviceLimit = 0; // a single player 3 must not take over whatever device was used last
    log = nullptr;      // the game logs a warning for every player number above 2
    *At<uint8_t *>(kInputDone) = 0;
    const std::vector<uint8_t *> extraAfter = InputPass(extra);
    oneDeviceLimit = 1;
    log = savedLog;
    mouse[0] = savedMouse[0], mouse[1] = savedMouse[1];
    device[0] = savedDevice[0], device[1] = savedDevice[1], chosen[0] = savedChosen[0], chosen[1] = savedChosen[1];
    for (uint8_t *&p : g_inputPass) p = nullptr;
    if (extraAfter != extra) { // the game added or removed players in this pass: keep that
        std::vector<uint8_t *> list = first;
        list.insert(list.end(), extraAfter.begin(), extraAfter.end());
        SetPlayers(list);
    }
    if (MenuScreen(menu) != 0) { // player 3 or 4 paused: the menus belong to player 1, as the game knows only two
        At<SetMenuPlayerFn>(kSetMenuPlayer)(menu, Field<int32_t>(first[0], 0x80));
        At<LoadMenuDataFn>(kLoadMenuData)(menu, &players);
    }
}

// The game writes its files with player 2's own bindings and device, also while the P2 page shows player 3 or 4.
static void SaveSettingsHook() { // called every frame; slot 1 = key file, 2 = options file, state 2 = written now
    const int32_t *slot = At<int32_t *>(kSaveSlots);
    const int32_t extra = slot[1] == 2 || slot[2] == 2 ? g_extraControls : -1;
    if (extra >= 0) GiveP2PageBack();
    g_saveSettings();
    if (extra >= 0) {
        ShowExtraOnP2Page(extra);
        SaveConfig();
    }
}

static void PlayerInputHook() {
    static bool crashChecked; // the reporter could not be kept from installing (RedirectCrInstall): remove it now
    if (!crashChecked) {
        crashChecked = true;
        if (!g_crashReporter && !g_crInstall) RemoveCrashReporter();
    }
    bool newFrame = !*At<uint8_t *>(kInputDone);
    if (newFrame && MenuScreen(At<void *>(kMenu)) == 0) SyncExtraPlayers();
    RunPlayerInput(newFrame);
    WatchTapeEnd();
    void *menu = At<void *>(kMenu);
    if (!newFrame || !g_enabled || MenuScreen(menu) != 0 || *At<uint8_t *>(kPauseBlocked)) return;

    void *input = Input();
    uint8_t *local[2] = {};
    const int32_t count = LocalPlayers(local);
    for (int32_t i = 0; i < count; ++i)
        if (PlayerKeyPressed(input, i, count == 1, OurKey(i, 0)) || PlayerButtonPressed(input, i, count == 1, OurKey(i, 1))) {
            if (CheatsBlocked() || g_tapePlaying) PlayMenuSound(kSoundDenied);
            else OpenCheatWindow(menu, local[i]);
            return;
        }
}

// Keys that only exist in our windows. True: one was pressed, the game must not handle this frame's input any more.
static bool CheatWindowInput(void *menu) {
    if (InputBlocked(menu)) return false;
    void *input = Input();
    uint8_t *local[2] = {};
    const int32_t count = LocalPlayers(local);
    int32_t slot = 0;
    while (slot < count && Field<int32_t>(local[slot], 0x80) != g_cheatPlayer) ++slot;
    if (slot >= count) return false;
    auto button = [&](int32_t code) { return PlayerButtonPressed(input, slot, count == 1, code); };

    // The key that opened the window also closes it, except while typing: then keys belong to the number.
    if (button(OurKey(slot, 1)) || (g_typing < 0 && PlayerKeyPressed(input, slot, count == 1, OurKey(slot, 0)))) {
        PlayMenuSound(kSoundResume);
        CloseCheatWindow(menu);
        return true;
    }
    const int32_t accept = *GameKey(slot, kGameAccept, 1), back = *GameKey(slot, kGameBack, 1);
    if (g_typing >= 0) { // the game ignores the controller while typing
        ShowSaveValues(); // blinking cursor
        const bool accepted = button(accept);
        if (!accepted && !button(back)) return false;
        EndTyping(accepted);
        PlayMenuSound(accepted ? kSoundConfirm : kSoundBack);
        return true;
    }
    static const int32_t tabButtons[] = { kButtonLB, kButtonLT, kButtonRB, kButtonRT };
    if (g_cheatWindow == kAugWindow || g_cheatWindow == kShadowWindow || g_cheatWindow == kEnemyWindow)
        for (const int32_t code : tabButtons)
            if (code != accept && code != back && button(code)) {
                const bool right = code == kButtonRB || code == kButtonRT;
                if (g_cheatWindow != kEnemyWindow) SwitchAugTab(menu, right);
                else if (code == kButtonLB || code == kButtonRB) SwitchEnemyTab(menu, right); // triggers: tier
                else SwitchTier(menu, right);
                return true;
            }
    return false;
}

static void MenuInputHook() {
    uint8_t *done = At<uint8_t *>(kInputDone), *menuDone = At<uint8_t *>(kMenuInputDone);
    void *menu = At<void *>(kMenu);
    if (g_cheatWindow == kDangerWindow && CheatWindowOpen(menu)) ShowDangerNotes(menu); // each frame: also mouse selections
    if (g_cheatWindow == kTweakWindow && CheatWindowOpen(menu)) ShowTweakNotes(menu);
    if (!*done && !*menuDone && !*At<uint8_t *>(kInputBlocked) && CheatWindowOpen(menu) && CheatWindowInput(menu))
        *done = *menuDone = 1; // what the game does when it has handled the input
    g_menuInput();
}
