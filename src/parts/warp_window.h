// ---------------------------------------------------------------- "Warps" window
// The warps of the developers' debug menu, which searches the objects of all rooms in the same way. Glory Zones and
// fight shrines can appear several times in a level, so used ones are skipped (the debug menu doesn't do that).
enum { kBossGate = 0xFC, kMachine = 0x100 }; // class of an object
struct Warp { const wchar_t *label, *missing; int32_t types[2]; }; // machine types, none = the boss gate
static const Warp kWarps[] = {
    { L"Warp to next level",     L"There is no exit in this level.",               { 0x3D, 0x3D } },
    { L"Warp to boss door",      L"There is no boss door in this level.",          {} },
    { L"Warp to trader",         L"There is no trader in this level.",             { 0x24, 0x24 } },
    { L"Warp to prototype room", L"There is no prototype room in this level.",     { 0x30, 0x30 } },
    { L"Warp to Delta",          L"Delta is not in this level.",                   { 0x22, 0x23 } },
    { L"Warp to fight shrine",   L"There is no unused fight shrine in this level.", { 0x3A, 0x3A } },
    { L"Warp to Glory Zone",     L"There is no unused Glory Zone in this level.",   { 0x2F, 0x31 } },
    { L"Warp to shop",           L"There is no shop in this level.",               { 0x2D, 0x2D } },
};
enum { kWarpCount = ARRAYSIZE(kWarps), kStageSerpent = 13 };
static_assert(kIdTapeRows + kTapeCount <= kIdWarpRows, "widget IDs");
static void *g_warpInfo; // valid while the window is open

// Shops, prototype rooms, Glory Zones and fight shrines also have teleporters inside their side rooms.
static bool IsEntrance(uint8_t *machine, int32_t type) {
    if (type == 0x2D || type == 0x30 || type == 0x2F || type == 0x31) return Field<int32_t>(machine, 0x204) == 0; // part number
    if (type != 0x3A) return true;
    const PointerList &shrines = *At<PointerList *>(kShrines); // as 0x1401A9B00: a level with more than three has two entrances
    return shrines.begin == shrines.end || Field<uint32_t>(machine, 0x400) <= (shrines.end - shrines.begin > 3 ? 1u : 0u);
}

static bool IsUsed(uint8_t *machine, int32_t type) {
    if (type == 0x3A) return Field<uint8_t>(machine, 0x248) || Field<uint8_t>(machine, 0x91); // finished, or activated
    if (type != 0x2F && type != 0x31) return false;
    uint8_t *popup = Field<uint8_t *>(machine, 0x168); // the game keeps "used" in the entrance's popup
    return popup && *(void **)popup == At<void *>(kMachinePopup) && Field<uint8_t>(popup, 0x58);
}

static bool FindWarp(const Warp &warp, Vec2 &place) {
    struct Room { uint64_t unknown[2]; uint8_t *room; uint64_t unknown2; };
    struct RoomList { Room *begin, *end; };
    const RoomList &rooms = *At<RoomList *>(kRooms);
    // The Serpent's level runs from right to left: there the first gate is the rightmost one. (The debug menu wants that
    // too, but starts its search at the wrong end and never finds a gate there.)
    const bool leftwards = *At<int32_t *>(kStage) == kStageSerpent;
    bool found = false;
    for (const Room *r = rooms.begin; r != rooms.end; ++r) {
        if (!r->room) continue;
        const PointerList &objects = Field<PointerList>(r->room, 0x418);
        for (uint8_t **o = objects.begin; o != objects.end; ++o) {
            if (!*o) continue;
            const int32_t kind = Field<int32_t>(*o, 0x4C);
            if (warp.types[0] && kind == kMachine) {
                const int32_t type = Field<int32_t>(*o, 0x254);
                if ((type != warp.types[0] && type != warp.types[1]) || !IsEntrance(*o, type) || IsUsed(*o, type)) continue;
                (*(GetPlaceFn **)*o)[0xE0 / 8](*o, &place);
                found = true;
            } else if (!warp.types[0] && kind == kBossGate) {
                const Vec2 *corners = Field<Vec2 *>(*o, 0x1B8);
                if (!corners || Field<int32_t>(*o, 0x1D4) >= 0x26) continue; // a challenge gate
                const Vec2 before = { (corners[0].x + corners[2].x) / 2 + (leftwards ? 1 : -3), (corners[0].y + corners[2].y) / 2 };
                if (found && (leftwards ? before.x <= place.x : before.x >= place.x)) continue;
                place = before;
                found = true;
            }
        }
    }
    return found;
}

static void AddWarps(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, row = h * 0.03f, top = h * 0.18f + row, x = w / 2 - 330 * u;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Warps");
    for (int32_t i = 0; i < kWarpCount; ++i) {
        const float y = top + i * row;
        if (i % 2 == 0) AddPanel(menu, { x, y }, { 660 * u, row });
        AddText(menu, { x, y }, { 660 * u, row }, kClickable, kIdWarpRows + i, kWarps[i].label, kAlignCenter);
    }
    const float below = top + (kWarpCount + 1) * row;
    g_warpInfo = AddText(menu, { w / 2 - 670 * u, below }, { 1340 * u, row }, kPanel, 0, L" ", kAlignCenter);
    AddText(menu, { w / 2 - 670 * u, below + 2 * row }, { 1340 * u, row }, kPanel, 0,
            L"Moves you to that place in the current level. In co-op, all players are moved.", kAlignCenter);
}
