// ---------------------------------------------------------------- "Spawn augs" and "Shadow Realm" windows
// Both show augs as tiles in sections. A click spawns the aug, or in the Shadow Realm marks it red or not.
enum { kAugColumns = 14, kAugRows = 6, kAugTiles = kAugColumns * kAugRows, kAugPageCount = ARRAYSIZE(kAugPages),
       kShadowRows = 5, kShadowPageCount = ARRAYSIZE(kShadowPages) }; // up to 70 augs per section in the Shadow Realm
static_assert(kIdAugTiles + kAugTiles <= 0x300 && kIdAugTabs + kAugPageCount <= kIdAugTiles, "widget IDs");
static_assert(kShadowPageCount <= kAugPageCount && kShadowRows <= kAugRows, "Shadow Realm layout");

static int32_t g_augPage, g_augTile;       // last used
static int32_t g_shadowPage, g_shadowTile; // the same in the Shadow Realm
static int32_t g_spawned;                  // since the cheat window was opened
static struct AugWidgets {                 // valid while the window is open
    void *heading, *tabColor[kAugPageCount], *tabs[kAugPageCount], *tiles[kAugTiles], *icons[kAugTiles], *smallIcons[kAugTiles];
    void *name, *count, *text[2];
} g_augs;

struct AugBrowser { const AugPage *pages; int32_t pageCount, rows; int32_t &page, &tile; };
static AugBrowser Browser() { // of the open window
    if (g_cheatWindow == kShadowWindow) return { kShadowPages, kShadowPageCount, kShadowRows, g_shadowPage, g_shadowTile };
    return { kAugPages, kAugPageCount, kAugRows, g_augPage, g_augTile };
}

struct ItemInfo { // entry of the game's std::map, texts in the current language
    ItemInfo *left, *parent, *right;
    uint8_t color, isEnd;
    int32_t id;
    wchar_t key[64], name[128], text[256];
};
static_assert(offsetof(ItemInfo, id) == 0x1C && offsetof(ItemInfo, name) == 0xA0 && offsetof(ItemInfo, text) == 0x1A0, "ItemInfo");

static const ItemInfo *FindItem(int32_t id) {
    const ItemInfo *end = *At<ItemInfo **>(kItemInfos);
    if (!end) return nullptr;
    for (const ItemInfo *item = end->parent; !item->isEnd; item = item->id < id ? item->right : item->left)
        if (item->id == id) return item;
    return nullptr;
}

static Vec2 ObjectPosition(void *object) {
    Vec2 position;
    return *(*(Vec2 *(***)(void *, Vec2 *))object)[0x38 / 8](object, &position);
}

static bool LineClear(void *object, Vec2 from, Vec2 to) { return At<LineClearFn>(kLineClear)(object, from, to); }

// Spawned augs fall down and come to rest on each other, so each one starts in the first free place above the player.
// Under a low ceiling the next pile starts beside the first one.
static Vec2 FreePlace(uint8_t *player, float up) {
    const Vec2 center = ObjectPosition(player);
    const PointerList &pickups = *At<PointerList *>(kPickups);
    for (int32_t pile = 0; pile < 7; ++pile) {
        const float x = center.x + (pile + 1) / 2 * (pile % 2 ? 1.1f : -1.1f); // 0, +1, -1, +2, ...
        if (pile && !LineClear(player, center, { x, center.y })) continue;
        for (float height = 0; height < 20; height += 0.25f) {
            const Vec2 place = { x, center.y + up * height };
            if (height > 0 && !LineClear(player, { x, center.y }, { x, place.y + up * 0.6f })) break;
            bool isFree = true;
            for (uint8_t **p = pickups.begin; p != pickups.end && isFree; ++p) {
                if (!*p) continue;
                const Vec2 other = ObjectPosition(*p);
                isFree = fabsf(other.x - place.x) >= 1 || fabsf(other.y - place.y) >= 1;
            }
            if (isFree) return place;
        }
    }
    return center;
}

static bool SpawnAug(int32_t id) { // the same steps as the game's slot machine
    uint8_t *player = LivingCheatPlayer();
    void *world = *At<void **>(kWorld);
    if (!player || !world) return false;
    const uint8_t upsideDown = Field<uint8_t>(player, 0x495);
    const Vec2 place = FreePlace(player, upsideDown ? -1.0f : 1.0f);
    uint8_t *pickup = At<NewPickupFn>(kNewPickup)(At<NewFn>(kNew)(0x2B0), world, place.x, place.y, 0, id, upsideDown, 12);
    // In levels, pickups have a part that collides with other pickups. Elsewhere they don't: let the main part do it.
    if (uint8_t *body = Field<uint8_t *>(pickup, 0x188)) {
        uint8_t *fixture = Field<uint8_t *>(body, 0x70);
        while (fixture && Field<uint8_t *>(fixture, 8)) fixture = Field<uint8_t *>(fixture, 8);
        if (fixture && Field<uint32_t>(fixture, 0x34) == 0x20) Field<uint32_t>(fixture, 0x38) |= 0x20;
    }
    PointerList *pickups = At<PointerList *>(kPickups);
    if (pickups->end == pickups->capacity) At<PushPointerFn>(kPushPointer)(pickups, pickups->end, &pickup);
    else *pickups->end++ = pickup;
    return true;
}

static void *AddImage(void *menu, Vec2 position, Vec2 size, int32_t scaling, int32_t type, int32_t id,
                      const void *selected, const void *normal) {
    alignas(16) uint8_t images[3][16];
    for (int32_t i = 0; i < 3; ++i) At<LoadColorFn>(kLoadColor)(images[i], i ? normal : selected);
    void *panel = At<NewFn>(kNew)(0x1B8); // the constructor releases our three references
    At<NewPanelFn>(kNewPanel)(panel, position, size, scaling, type, id, images[0], images[1], images[2], 0, 0, 0);
    At<AddWidgetFn>(kAddWidget)(menu, panel);
    return panel;
}

static void SetImage(void *widget, const void *selected, const void *normal) {
    for (int32_t i = 0; i < 3; ++i)
        At<AssignTextureFn>(kAssignTexture)(static_cast<uint8_t *>(widget) + 0x20 + i * 16, i ? normal : selected);
}

static void ShowAugPage() {
    static const uint64_t nothing[2] = {}; // the game does not draw a widget without an image
    const AugBrowser b = Browser();
    const AugPage &page = b.pages[b.page];
    const void *normal = At<void *>(kRowColor), *selected = At<void *>(kSelectedColor);
    const bool hasRed = *At<void **>(kRedBox) && *At<void **>(kRedBoxGlow); // loaded with the game's other menu images
    if (wchar_t *text = WidgetText(g_augs.heading)) wcscpy_s(text, 32, page.heading);
    for (int32_t i = 0; i < b.pageCount; ++i) {
        const void *color = i == b.page ? normal : nothing;
        SetImage(g_augs.tabColor[i], color, color);
    }
    for (int32_t i = 0; i < b.rows * kAugColumns; ++i) {
        const bool used = i < page.count;
        const bool red = used && hasRed && g_cheatWindow == kShadowWindow && g_shadowRed[page.ids[i]];
        const void *icon = used ? At<uint8_t *>(kItemIcons) + page.ids[i] * 16 : (const void *)nothing;
        SetImage(g_augs.tiles[i], !used ? nothing : red ? At<void *>(kRedBoxGlow) : selected,
                 !used ? nothing : red ? At<void *>(kRedBox) : normal);
        // red: the icon smaller, so that the red tile shows around it (Prototype icons are opaque squares, user)
        const void *big = red && g_augs.smallIcons[i] ? (const void *)nothing : icon;
        SetImage(g_augs.icons[i], big, big);
        if (g_augs.smallIcons[i]) {
            const void *little = big == icon ? (const void *)nothing : icon;
            SetImage(g_augs.smallIcons[i], little, little);
        }
        Selectable(g_augs.tiles[i]) = used;
    }
}

static int32_t RedCount() {
    int32_t count = 0;
    for (const AugPage &page : kShadowPages)
        for (int32_t i = 0; i < page.count; ++i) count += g_shadowRed[page.ids[i]];
    return count;
}

static int32_t SelectedId(void *menu) {
    void *selected = Field<void *>(menu, 0x228);
    return selected && WidgetType(selected) == kClickable && WidgetTarget(selected) != kTargetBack ? WidgetId(selected) : -1;
}

static void ShowAugInfo(void *menu) { // name and description of the selected aug
    wchar_t *name = WidgetText(g_augs.name), *count = WidgetText(g_augs.count);
    wchar_t *lines[2] = { WidgetText(g_augs.text[0]), WidgetText(g_augs.text[1]) };
    if (!name || !count || !lines[0] || !lines[1]) return;
    *name = *count = *lines[0] = *lines[1] = 0;
    const AugBrowser b = Browser();
    if (g_cheatWindow == kShadowWindow) swprintf_s(count, 32, L"Red: %d", RedCount());
    else if (g_spawned) swprintf_s(count, 32, L"Spawned: %d", g_spawned);
    const int32_t id = SelectedId(menu), tile = id - kIdAugTiles;
    if (id >= kIdAugTabs && id < kIdAugTabs + b.pageCount)
        wcscpy_s(lines[0], 128, L"Left/right: other sections. Down: choose an aug.");
    if (tile < 0 || tile >= b.pages[b.page].count) return;
    const int32_t item = b.pages[b.page].ids[tile];
    const ItemInfo *info = FindItem(item);
    if (!info) {
        swprintf_s(name, 32, L"ID %d", item);
        return;
    }
    swprintf_s(name, 160, L"%.127ls (ID %d)", info->name, item);
    uint8_t *player = CheatPlayer();
    const wchar_t *text = info->text;
    if (player) text = At<ItemTextFn>(kItemText)(text, Field<int32_t>(player, 0x32C), item);
    const size_t limit = 90, length = wcsnlen(text, 255);
    size_t split = length;
    if (length > limit) {
        split = limit;
        while (split > limit / 2 && text[split] != L' ') --split;
        if (text[split] != L' ') split = limit; // a language without spaces
    }
    wcsncpy_s(lines[0], 256, text, split);
    if (split >= length) return;
    const wchar_t *rest = text + split + (text[split] == L' ');
    if (wcslen(rest) <= limit) wcscpy_s(lines[1], 256, rest);
    else swprintf_s(lines[1], 256, L"%.*ls...", (int)(limit - 3), rest); // a longer one wrapped into the line below
}

static void AddAugs(void *menu) {
    const AugBrowser b = Browser();
    const bool shadow = g_cheatWindow == kShadowWindow;
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, left = w / 2 - 670 * u, top = h * 0.18f, row = h * 0.03f, tab = 1340 * u / b.pageCount;
    const float pitch = 90 * u, grid = w / 2 - pitch * kAugColumns / 2, tiles = top + 80 * u, info = tiles + pitch * b.rows + 2 * u;
    const void *normal = At<void *>(kRowColor), *selected = At<void *>(kSelectedColor);
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, shadow ? L"Shadow Realm" : L"Spawn augs");
    g_augs = {};
    g_augs.heading = FindClass(menu, kHeadingClass);
    for (int32_t i = 0; i < b.pageCount; ++i) {
        const Vec2 position = { left + i * tab, top + 42 * u }, size = { tab - 2 * u, row };
        g_augs.tabColor[i] = AddImage(menu, position, size, 1, kPanel, 0, normal, normal);
        g_augs.tabs[i] = AddText(menu, position, size, kClickable, kIdAugTabs + i, b.pages[i].tab, kAlignCenter);
    }
    for (int32_t i = 0; i < b.rows * kAugColumns; ++i) { // like in the Datalore: a colored tile and an unfiltered image (3) on it
        const Vec2 tile = { grid + i % kAugColumns * pitch, tiles + i / kAugColumns * pitch };
        g_augs.tiles[i] = AddImage(menu, tile, { 88 * u, 88 * u }, 1, kClickable, kIdAugTiles + i, selected, normal);
        g_augs.icons[i] = AddImage(menu, { tile.x + 4 * u, tile.y + 4 * u }, { 80 * u, 80 * u }, 3, kPanel, 0, normal, normal);
        if (shadow) // 32-pixel icons at twice their size, a 12-pixel red frame around them
            g_augs.smallIcons[i] = AddImage(menu, { tile.x + 12 * u, tile.y + 12 * u }, { 64 * u, 64 * u }, 3, kPanel, 0, normal, normal);
    }
    g_augs.name = AddText(menu, { left, info }, { 1100 * u, row }, kPanel, 0, L" ", kAlignLeft);
    g_augs.count = AddText(menu, { left + 1100 * u, info }, { 240 * u, row }, kPanel, 0, L" ", kAlignRight);
    const float line = shadow ? row * 1.2f : row; // the Shadow Realm's lines overlapped a bit (user)
    for (int32_t i = 0; i < 2; ++i)
        g_augs.text[i] = AddText(menu, { left, info + (i + 1) * line }, { 1340 * u, row }, kPanel, 0, L" ", kAlignLeft);
    if (shadow) {
        static const wchar_t *const notes[] = {
            L"Accept: mark red or not. Red augs never come from shops, chests or rewards.", // two lines: more fit only
            L"Not in Daily, Weekly or Seed Racer runs. A fully red group may give \"Nothing\".", // without spacing
        };
        for (int32_t i = 0; i < ARRAYSIZE(notes); ++i)
            AddText(menu, { left, info + (i + 3) * line }, { 1340 * u, row }, kPanel, 0, notes[i], kAlignCenter);
        // headline between the title (ends at 154 of 1080) and the section heading (194; user's wish, 2026-12-22)
        AddText(menu, { left, top - row - 6 * u }, { 1340 * u, row }, kPanel, 0, L"Banish the following augs to the Shadow Realm:", kAlignCenter);
    }
    ShowAugPage();
}

static uint8_t *FindBackButton(void *menu) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (WidgetType(*w) == kClickable && WidgetTarget(*w) == kTargetBack) return *w;
    return nullptr;
}

static bool InputBlocked(void *menu) { // for example while the page fades in
    return Field<uint8_t>(menu, 0xE09) || Field<uint8_t>(menu, 0xD34) || Field<uint8_t>(menu, 0xD35);
}

static void ShowNextAugPage(bool right) {
    const AugBrowser b = Browser();
    b.page = (b.page + (right ? 1 : b.pageCount - 1)) % b.pageCount;
    b.tile = 0;
    ShowAugPage();
}

static void SwitchAugTab(void *menu, bool right) { // with the shoulder buttons, from anywhere in the window
    const AugBrowser b = Browser();
    const int32_t id = SelectedId(menu);
    ShowNextAugPage(right);
    if (id >= kIdAugTiles && id < kIdAugTiles + b.rows * kAugColumns) Select(menu, g_augs.tiles[0]);
    else if (id >= kIdAugTabs && id < kIdAugTabs + b.pageCount) Select(menu, g_augs.tabs[b.page]);
    ShowAugInfo(menu);
    PlayMenuSound(At<MoveSoundFn>(kMoveSound)(menu));
}

// From top to bottom: sections, tiles, BACK, and from there on to the sections again.
static bool MoveInAugWindow(void *menu, uint32_t direction) {
    if (InputBlocked(menu)) return false;
    const AugBrowser b = Browser();
    const int32_t id = SelectedId(menu), last = b.pages[b.page].count - 1;
    void *target = nullptr;
    if (id >= kIdAugTiles && id <= kIdAugTiles + last) {
        const int32_t tile = id - kIdAugTiles, first = tile - tile % kAugColumns;
        const int32_t end = first + kAugColumns - 1 < last ? first + kAugColumns - 1 : last;
        int32_t next = -1; // leave the tiles
        if (direction == kLeft) next = tile > first ? tile - 1 : end;
        else if (direction == kRight) next = tile < end ? tile + 1 : first;
        else if (direction == kUp) next = tile - kAugColumns;
        else if (end < last) next = tile + kAugColumns < last ? tile + kAugColumns : last;
        if (next >= 0) target = g_augs.tiles[b.tile = next];
        else target = direction == kUp ? g_augs.tabs[b.page] : FindBackButton(menu);
    } else if (id >= kIdAugTabs && id < kIdAugTabs + b.pageCount) {
        if (direction <= kRight) {
            ShowNextAugPage(direction == kRight);
            target = g_augs.tabs[b.page];
        } else target = direction == kUp ? FindBackButton(menu) : g_augs.tiles[b.tile = 0];
    } else if (direction == kUp) {
        target = g_augs.tiles[b.tile = last - last % kAugColumns];
    } else if (direction == kDown) target = g_augs.tabs[b.page];
    if (!target) return false;
    Select(menu, target);
    ShowAugInfo(menu);
    return true;
}

static bool ClickAugWindow(void *menu, int32_t id) {
    const AugBrowser b = Browser();
    bool done = true;
    if (id >= kIdAugTiles && id < kIdAugTiles + b.pages[b.page].count) {
        const int32_t item = b.pages[b.page].ids[b.tile = id - kIdAugTiles];
        if (g_cheatWindow == kShadowWindow) { // red or not: kept at once and used from the next roll on
            g_shadowRed[item] = !g_shadowRed[item];
            SaveShadowRealm();
            ApplyShadowRealm();
            ShowAugPage();
        } else {
            done = SpawnAug(item);
            g_spawned += done;
        }
    } else if (id >= kIdAugTabs && id < kIdAugTabs + b.pageCount) {
        b.page = id - kIdAugTabs;
        ShowAugPage();
        Select(menu, g_augs.tiles[b.tile = 0]);
    }
    ShowAugInfo(menu);
    return done;
}
