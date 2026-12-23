// ---------------------------------------------------------------- "Spawn objects" window
// Objects of the HQ, built the way the level loader builds them: a box in world units (y points up, one tile = 1),
// then the object's own constructor, which makes its body and sprite from the box. Like in the HQ, the box's bottom
// edge is the floor the object stands on.
struct SpawnObject { const wchar_t *label; int32_t type, levelType, category; float width, height; bool portal; };
static const SpawnObject kSpawnObjects[] = { // types and sizes as in the level loader
    { L"Nina portal",         0x35, 0x271E, 0x2AC, 3, 2, true },
    { L"Ace portal",          0x36, 0x272B, 0x2AE, 3, 2, true },
    { L"Delta portal",        0x37, 0x2754, 0x2AF, 3, 2, true },
    { L"Dally portal",        0x38, 0x2755, 0x2B0, 3, 2, true },
    { L"Change Color mirror", 0x47, 0x27A5, 0x13,  1, 1, false },
};
enum { kObjectRows = ARRAYSIZE(kSpawnObjects), kDallyPortal = 3 };
static_assert(kIdObjectRows + kObjectRows <= 0x400, "widget IDs");
static const float kGround = 0; // bottom of the box above the floor (from the level loader's numbers, not yet seen in game)

static void *g_objectInfo; // text below the list, valid while the window is open

static bool OwnsDlc(const char *dlc) { // the question the level loader asks before it places the Dally portal ("dlc1") in the HQ
    GameString name = {};
    strcpy_s(name.local, dlc);
    name.size = strlen(dlc);
    name.capacity = 15;
    void *engine = *At<void **>(kEngine);
    return engine && (*(OwnsDlcFn **)engine)[0x100 / 8](engine, &name);
}

struct Box { float left, bottom, right, top; };

static bool ObjectBox(uint8_t *object, Box &box) { // machines keep a copy of the box they were made from
    if (!object || Field<int32_t>(object, 0x4C) != 0x100) return false;
    const Vec2 *corner = Field<Vec2 *>(object, 0x1B8), *end = Field<Vec2 *>(object, 0x1C0);
    if (!corner || end - corner < 2 || end - corner > 16) return false;
    box = { corner->x, corner->y, corner->x, corner->y };
    for (; corner != end; ++corner) {
        box.left = min(box.left, corner->x), box.right = max(box.right, corner->x);
        box.bottom = min(box.bottom, corner->y), box.top = max(box.top, corner->y);
    }
    return true;
}

// The first floor below a point, to 1/256 of a tile. False if there is none within 12 tiles.
static bool FloorBelow(uint8_t *player, Vec2 from, float &floor) {
    float clear = 0, blocked = 12;
    if (LineClear(player, from, { from.x, from.y - blocked })) return false;
    while (blocked - clear > 1.0f / 256) {
        const float middle = (clear + blocked) / 2;
        (LineClear(player, from, { from.x, from.y - middle }) ? clear : blocked) = middle;
    }
    floor = from.y - blocked;
    if (fabsf(floor - roundf(floor)) < 0.1f) floor = roundf(floor); // floors are on whole tiles
    return true;
}

// A few steps in front of the player, then farther away, and only if nothing fits in front, behind: the first place
// with a floor, no wall in between, room for the whole box and, if spaced, a tile's gap to other objects (as in the HQ).
enum { kPlacesPerSide = 24 };
static bool FindPlace(uint8_t *player, float width, float height, float distanceAhead, bool spaced, Box &box, bool &behind,
                      const Box *avoid = nullptr, int32_t avoidCount = 0) { // avoid: boxes to keep a tile away from
    const Vec2 center = ObjectPosition(player);
    // Facing: the game sets +0x1B0 to 0 for left and to pi for right; the drawing mirrors the sprite when it is 0.
    const float ahead = Field<float>(player, 0x1B0) == 0 ? -1.0f : 1.0f;
    const PointerList &objects = *At<PointerList *>(kObjects);
    for (int32_t i = 0; i < 2 * kPlacesPerSide; ++i) {
        behind = i >= kPlacesPerSide;
        const float side = behind ? -ahead : ahead, distance = distanceAhead + width / 2 + i % kPlacesPerSide; // center to center
        const float left = roundf(center.x + side * distance - width / 2), x = left + width / 2;
        float floor;
        if (!LineClear(player, center, { x, center.y }) || !FloorBelow(player, { x, center.y }, floor)) continue;
        box = { left, floor + kGround, left + width, floor + kGround + height };
        bool free = LineClear(player, { x, floor + 0.5f }, { x, box.top });
        const float heights[2] = { floor + 0.5f, box.top - 0.25f };
        for (const float y : heights)
            free = free && LineClear(player, { x, y }, { box.left + 0.05f, y }) && LineClear(player, { x, y }, { box.right - 0.05f, y });
        for (uint8_t **o = objects.begin; o != objects.end && free && spaced; ++o) {
            Box other;
            free = !ObjectBox(*o, other) || box.right + 1 <= other.left || other.right + 1 <= box.left ||
                   box.top <= other.bottom || other.top <= box.bottom;
        }
        for (int32_t k = 0; k < avoidCount && free; ++k)
            free = box.right + 1 <= avoid[k].left || avoid[k].right + 1 <= box.left || box.top <= avoid[k].bottom || avoid[k].top <= box.bottom;
        if (free) return true;
    }
    return false;
}

static bool SpawnLevelObject(const SpawnObject &object, bool &behind) {
    uint8_t *player = LivingCheatPlayer();
    void *world = *At<void **>(kWorld);
    Box box;
    if (!player || !world || !FindPlace(player, object.width, object.height, 2, true, box, behind)) return false;
    // The game draws only the objects in list 1 of the rooms on screen, and updates portals from list 5. Like the
    // game's own machines spawned during a level, the object belongs to the room around the middle of its box.
    const float middleX = (box.left + box.right) / 2, middleY = (box.bottom + box.top) / 2;
    void *room = At<FindRoomFn>(kFindRoom)((int32_t)floorf(middleX / 30), (int32_t)floorf(middleY / 24), 0);
    if (!room) return false;
    alignas(16) uint8_t quad[0x98] = {}; // the level loader's box, destroyed by the constructor
    Vec2 *corners = static_cast<Vec2 *>(At<NewFn>(kNew)(4 * sizeof(Vec2)));
    corners[0] = { box.left, box.top }, corners[1] = { box.left, box.bottom };
    corners[2] = { box.right, box.bottom }, corners[3] = { box.right, box.top };
    Field<Vec2 *>(quad, 0x08) = corners;
    Field<Vec2 *>(quad, 0x10) = Field<Vec2 *>(quad, 0x18) = corners + 4;
    Field<int32_t>(quad, 0x20) = object.levelType;
    Field<int32_t>(quad, 0x24) = object.category;
    Field<uint8_t>(quad, 0x28) = 1; // solid: the machine gets a body
    Field<float>(quad, 0x80) = 9999;
    uint8_t *made = object.portal
        ? At<NewCharselFn>(kNewCharsel)(At<NewFn>(kNew)(0x440), world, quad, 0, object.type)
        : At<NewMachineFn>(kNewMachine)(At<NewFn>(kNew)(0x390), world, quad, 0, object.type, 0, 0);
    At<AddToRoomFn>(kAddToRoom)(room, made, 1);
    if (object.portal) At<AddToRoomFn>(kAddToRoom)(room, made, 5); // as the level builder does
    PointerList *objects = At<PointerList *>(kObjects); // the game updates and draws them from this list
    if (objects->end == objects->capacity) At<PushPointerFn>(kPushPointer)(objects, objects->end, &made);
    else *objects->end++ = made;
    return true;
}

static void AddObjects(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, row = h * 0.03f, top = h * 0.18f + row, x = w / 2 - 330 * u;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Spawn objects");
    for (int32_t i = 0; i < kObjectRows; ++i) {
        const float y = top + i * row;
        if (i % 2 == 0) AddPanel(menu, { x, y }, { 660 * u, row });
        AddText(menu, { x, y }, { 660 * u, row }, kClickable, kIdObjectRows + i, kSpawnObjects[i].label, kAlignCenter);
    }
    const float below = top + (kObjectRows + 1) * row;
    g_objectInfo = AddText(menu, { w / 2 - 670 * u, below }, { 1340 * u, row }, kPanel, 0, L" ", kAlignCenter);
    AddText(menu, { w / 2 - 670 * u, below + 2 * row }, { 1340 * u, row }, kPanel, 0,
            L"Objects appear on the floor a few steps in front of you.", kAlignCenter);
}

static bool ClickObjectWindow(int32_t id) {
    const int32_t i = id - kIdObjectRows;
    if (i < 0 || i >= kObjectRows) return true;
    wchar_t *info = WidgetText(g_objectInfo);
    bool done = false;
    if (i == kDallyPortal && !OwnsDlc("dlc1")) {
        if (info) wcscpy_s(info, 128, L"The Dally portal needs the DLC with Dally.");
    } else if (bool behind = false; (done = SpawnLevelObject(kSpawnObjects[i], behind)) != false) {
        if (info) swprintf_s(info, 128, behind ? L"Spawned behind you (no room in front): %ls" : L"Spawned: %ls", kSpawnObjects[i].label);
    } else if (info) wcscpy_s(info, 128, LivingCheatPlayer() ? L"No room for it here." : L"Only while you are alive.");
    return done;
}
