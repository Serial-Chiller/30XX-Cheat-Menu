// ---------------------------------------------------------------- "Spawn enemies" window
// Tabs by level, one row of Datalore icons, the tier below. Enemies are made by the game's own spawner, the function
// that also places a level's enemies and the waves of challenge rooms; it puts the enemy into its room itself.
enum { kEnemyColumns = 13, kEnemyTabCount = ARRAYSIZE(kEnemyTabs), kTierCount = 3 };
static_assert(kIdEnemyTabs + kEnemyTabCount <= kIdEnemyTiles && kIdEnemyTiles + kEnemyColumns <= kIdEnemyTiers &&
              kIdEnemyTiers + kTierCount <= 0x430, "widget IDs");
static const wchar_t *const kTierNames[kTierCount] = { L"Alpha", L"Beta", L"Gamma" }; // the spawner's tier 0, 1, 2

static int32_t g_enemyTab, g_enemyTile, g_enemyTier; // last used
static int32_t g_enemiesSpawned;                     // since the cheat window was opened
static Box g_enemyBoxes[64];                         // where they were put since then: the world stands still meanwhile
static wchar_t g_enemyStatus[160];                   // result of the last click, until the selection moves
static struct EnemyWidgets {                         // valid while the window is open
    void *heading, *tabColor[kEnemyTabCount], *tabs[kEnemyTabCount], *tiles[kEnemyColumns], *icons[kEnemyColumns], *wideIcons[kEnemyColumns];
    void *tierColor[kTierCount], *tiers[kTierCount], *name, *count, *status;
} g_enemies;

enum SpawnResult { kSpawnDone, kSpawnDead, kSpawnNoRoom, kSpawnRefused };

// On the floor a few steps in front of the player. The box is only for finding room; the spawner refuses a place
// outside every room.
static SpawnResult SpawnEnemyNear(const SpawnEnemy &enemy, int32_t tier, bool &behind) {
    uint8_t *player = LivingCheatPlayer();
    if (!player) return kSpawnDead;
    Box box;
    const int32_t placed = min(g_enemiesSpawned, (int32_t)ARRAYSIZE(g_enemyBoxes));
    // Apart from the enemies spawned before, as long as there is room; then where they stand.
    if (!FindPlace(player, enemy.size, enemy.size, 3, false, box, behind, g_enemyBoxes, placed) &&
        !FindPlace(player, enemy.size, enemy.size, 3, false, box, behind)) return kSpawnNoRoom;
    uint8_t &minibossMade = *At<uint8_t *>(kMinibossMade);
    const uint8_t before = minibossMade;
    minibossMade = 0;                     // only one Giant Rolly or "???" per level, and only for the level builder
    alignas(16) uint64_t byValue[2] = {}; // an empty shared_ptr passed by value: the spawner destroys it
    // The last 1: no random swap of the type in the mode that does that, as for the waves of challenge rooms.
    // As the level loader (0x1405CE050) passes a one-tile marker standing on the floor: most types get the bottom of
    // the marker, Lethal Tempo and Megavoid its middle (Megavoid also half a tile to the left).
    const bool middle = enemy.type == 0xD7 || enemy.type == 0x7E;
    const float x = (box.left + box.right) / 2 - (enemy.type == 0x7E ? 0.5f : 0), y = box.bottom + (middle ? 0.5f : 0);
    uint8_t *unit = At<NewEnemyFn>(kNewEnemy)(At<void *>(kSpawnerA), At<void *>(kSpawnerB), enemy.type, x, y, 0, 0, 0, 0, 0, 0,
                                             (int16_t)tier, 0, 0, byValue, 0, 0, 1);
    minibossMade = before;
    if (!unit) return kSpawnRefused;
    if (Field<void *>(unit, 0x188)) At<WarpInFn>(kWarpIn)(unit); // needs the body
    g_enemyBoxes[g_enemiesSpawned % ARRAYSIZE(g_enemyBoxes)] = box;
    return kSpawnDone;
}

static void ShowEnemyTab() {
    static const uint64_t nothing[2] = {}; // the game does not draw a widget without an image
    const EnemyTab &tab = kEnemyTabs[g_enemyTab];
    const void *normal = At<void *>(kRowColor), *selected = At<void *>(kSelectedColor);
    if (wchar_t *text = WidgetText(g_enemies.heading)) wcscpy_s(text, 32, tab.heading);
    for (int32_t i = 0; i < kEnemyTabCount; ++i) {
        const void *color = i == g_enemyTab ? normal : nothing;
        SetImage(g_enemies.tabColor[i], color, color);
    }
    for (int32_t i = 0; i < kEnemyColumns; ++i) {
        const bool used = i < tab.count;
        const uintptr_t other = used ? tab.enemies[i].icon : 0;
        const void *icon = used && !other ? At<uint8_t *>(kEnemyIcons) + tab.enemies[i].datalore * 16 : (const void *)nothing;
        const void *wide = other ? At<void *>(other) : (const void *)nothing;
        SetImage(g_enemies.tiles[i], used ? selected : nothing, used ? normal : nothing);
        SetImage(g_enemies.icons[i], icon, icon);
        SetImage(g_enemies.wideIcons[i], wide, wide);
        Selectable(g_enemies.tiles[i]) = used;
    }
    for (int32_t i = 0; i < kTierCount; ++i) {
        const void *color = i == g_enemyTier ? normal : nothing;
        SetImage(g_enemies.tierColor[i], color, color);
    }
}

static void ShowEnemyInfo(void *menu) {
    wchar_t *name = WidgetText(g_enemies.name), *count = WidgetText(g_enemies.count), *status = WidgetText(g_enemies.status);
    if (!name || !count || !status) return;
    *name = *count = 0;
    if (g_enemiesSpawned) swprintf_s(count, 32, L"Spawned: %d", g_enemiesSpawned);
    const int32_t id = SelectedId(menu), tile = id - kIdEnemyTiles;
    const EnemyTab &tab = kEnemyTabs[g_enemyTab];
    if (tile >= 0 && tile < tab.count) swprintf_s(name, 64, L"%ls (%ls)", tab.enemies[tile].name, kTierNames[g_enemyTier]);
    if (*g_enemyStatus) wcscpy_s(status, 160, g_enemyStatus);
    else if (id >= kIdEnemyTabs && id < kIdEnemyTabs + kEnemyTabCount) wcscpy_s(status, 160, L"Left/right: other levels. Down: choose an enemy.");
    else if (id >= kIdEnemyTiers && id < kIdEnemyTiers + kTierCount) wcscpy_s(status, 160, L"Choose the tier for the enemies you spawn.");
    else *status = 0;
}

static void AddEnemies(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, left = w / 2 - 670 * u, top = h * 0.18f, row = h * 0.03f;
    const float pitch = 103 * u, grid = w / 2 - pitch * kEnemyColumns / 2, tiles = top + 90 * u, info = tiles + pitch + 14 * u;
    const float tiers = info + 2 * row + 24 * u, notes = tiers + row + 30 * u;
    const void *normal = At<void *>(kRowColor), *selected = At<void *>(kSelectedColor);
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Spawn enemies");
    g_enemies = {};
    g_enemies.heading = FindClass(menu, kHeadingClass);
    // The game breaks a text with a space at about 70 % of its width, so a two-word tab gets more room.
    int32_t twoWords = 0;
    for (const EnemyTab &t : kEnemyTabs) twoWords += wcschr(t.tab, L' ') != nullptr;
    const float wide = 220 * u, narrow = (1340 * u - twoWords * wide) / (kEnemyTabCount - twoWords);
    float x = left;
    for (int32_t i = 0; i < kEnemyTabCount; ++i) {
        const float tab = wcschr(kEnemyTabs[i].tab, L' ') ? wide : narrow;
        const Vec2 position = { x, top + 42 * u }, size = { tab - 2 * u, row };
        x += tab;
        g_enemies.tabColor[i] = AddImage(menu, position, size, 1, kPanel, 0, normal, normal);
        g_enemies.tabs[i] = AddText(menu, position, size, kClickable, kIdEnemyTabs + i, kEnemyTabs[i].tab, kAlignCenter);
    }
    for (int32_t i = 0; i < kEnemyColumns; ++i) { // as on the aug page: a colored tile and an unfiltered image (3) on it
        const Vec2 tile = { grid + i * pitch, tiles };
        g_enemies.tiles[i] = AddImage(menu, tile, { 100 * u, 100 * u }, 1, kClickable, kIdEnemyTiles + i, selected, normal);
        g_enemies.icons[i] = AddImage(menu, { tile.x + 5 * u, tile.y + 5 * u }, { 90 * u, 90 * u }, 3, kPanel, 0, normal, normal);
        const float portrait = 90 * u * 170 / 312; // a dialogue portrait, 312 x 170 pixels
        g_enemies.wideIcons[i] = AddImage(menu, { tile.x + 5 * u, tile.y + 50 * u - portrait / 2 }, { 90 * u, portrait }, 3, kPanel, 0,
                                          normal, normal);
    }
    g_enemies.name = AddText(menu, { left, info }, { 1000 * u, row }, kPanel, 0, L" ", kAlignLeft);
    g_enemies.count = AddText(menu, { left + 1000 * u, info }, { 340 * u, row }, kPanel, 0, L" ", kAlignRight);
    g_enemies.status = AddText(menu, { left, info + row }, { 1340 * u, row }, kPanel, 0, L" ", kAlignLeft);
    AddText(menu, { w / 2 - 540 * u, tiers }, { 220 * u, row }, kPanel, 0, L"Tier", kAlignRight);
    for (int32_t i = 0; i < kTierCount; ++i) {
        const Vec2 position = { w / 2 - 300 * u + i * 210 * u, tiers }, size = { 200 * u, row };
        g_enemies.tierColor[i] = AddImage(menu, position, size, 1, kPanel, 0, normal, normal);
        g_enemies.tiers[i] = AddText(menu, position, size, kClickable, kIdEnemyTiers + i, kTierNames[i], kAlignCenter);
    }
    AddText(menu, { left, notes }, { 1340 * u, row }, kPanel, 0,
            L"Enemies appear on the floor a few steps in front of you.", kAlignCenter);
    AddText(menu, { left, notes + row }, { 1340 * u, row }, kPanel, 0,
            L"Bosses are made outside their arenas, so they may not move or fight.", kAlignCenter);
    ShowEnemyTab();
}

static void ShowNextEnemyTab(bool right) {
    g_enemyTab = (g_enemyTab + (right ? 1 : kEnemyTabCount - 1)) % kEnemyTabCount;
    g_enemyTile = 0;
    ShowEnemyTab();
}

static bool IsIn(int32_t id, int32_t first, int32_t count) { return id >= first && id < first + count; }

static void SwitchEnemyTab(void *menu, bool right) { // with LB/RB, from anywhere in the window
    const int32_t id = SelectedId(menu);
    ShowNextEnemyTab(right);
    *g_enemyStatus = 0;
    if (IsIn(id, kIdEnemyTiles, kEnemyColumns)) Select(menu, g_enemies.tiles[0]);
    else if (IsIn(id, kIdEnemyTabs, kEnemyTabCount)) Select(menu, g_enemies.tabs[g_enemyTab]);
    ShowEnemyInfo(menu);
    PlayMenuSound(At<MoveSoundFn>(kMoveSound)(menu));
}

static void SwitchTier(void *menu, bool up) { // with LT/RT, from anywhere in the window
    g_enemyTier = (g_enemyTier + (up ? 1 : kTierCount - 1)) % kTierCount;
    ShowEnemyTab();
    if (IsIn(SelectedId(menu), kIdEnemyTiers, kTierCount)) Select(menu, g_enemies.tiers[g_enemyTier]);
    ShowEnemyInfo(menu);
    PlayMenuSound(At<MoveSoundFn>(kMoveSound)(menu));
}

// From top to bottom: levels, enemies, tiers, BACK, and from there on to the levels again.
static bool MoveInEnemyWindow(void *menu, uint32_t direction) {
    if (InputBlocked(menu)) return false;
    const int32_t id = SelectedId(menu), last = kEnemyTabs[g_enemyTab].count - 1;
    if (g_enemyTile > last) g_enemyTile = last;
    void *target = nullptr;
    if (IsIn(id, kIdEnemyTiles, last + 1)) {
        const int32_t tile = id - kIdEnemyTiles;
        if (direction == kLeft) target = g_enemies.tiles[g_enemyTile = tile > 0 ? tile - 1 : last];
        else if (direction == kRight) target = g_enemies.tiles[g_enemyTile = tile < last ? tile + 1 : 0];
        else target = direction == kUp ? g_enemies.tabs[g_enemyTab] : g_enemies.tiers[g_enemyTier];
    } else if (IsIn(id, kIdEnemyTabs, kEnemyTabCount)) {
        if (direction <= kRight) {
            ShowNextEnemyTab(direction == kRight);
            target = g_enemies.tabs[g_enemyTab];
        } else target = direction == kUp ? FindBackButton(menu) : g_enemies.tiles[g_enemyTile];
    } else if (IsIn(id, kIdEnemyTiers, kTierCount)) {
        const int32_t tier = id - kIdEnemyTiers;
        if (direction <= kRight) target = g_enemies.tiers[(tier + (direction == kRight ? 1 : kTierCount - 1)) % kTierCount];
        else target = direction == kUp ? g_enemies.tiles[g_enemyTile] : FindBackButton(menu);
    } else if (direction == kUp) target = g_enemies.tiers[g_enemyTier];
    else if (direction == kDown) target = g_enemies.tabs[g_enemyTab];
    if (!target) return false;
    *g_enemyStatus = 0;
    Select(menu, target);
    ShowEnemyInfo(menu);
    return true;
}

static bool ClickEnemyWindow(void *menu, int32_t id) {
    const EnemyTab &tab = kEnemyTabs[g_enemyTab];
    bool done = true;
    if (IsIn(id, kIdEnemyTiles, tab.count)) {
        const SpawnEnemy &enemy = tab.enemies[g_enemyTile = id - kIdEnemyTiles];
        const wchar_t *tier = kTierNames[g_enemyTier];
        bool behind = false;
        const bool missingDlc = enemy.dlc && !OwnsDlc(enemy.dlc);
        const SpawnResult result = missingDlc ? kSpawnRefused : SpawnEnemyNear(enemy, g_enemyTier, behind);
        done = result == kSpawnDone;
        g_enemiesSpawned += done;
        if (missingDlc) swprintf_s(g_enemyStatus, L"%ls belongs to a DLC you don't have.", enemy.name);
        else if (done) swprintf_s(g_enemyStatus, behind ? L"Spawned behind you (no room in front): %ls (%ls)" : L"Spawned: %ls (%ls)", enemy.name, tier);
        else wcscpy_s(g_enemyStatus, result == kSpawnDead ? L"Only while you are alive." : result == kSpawnNoRoom
                                     ? L"No room for it here." : L"The game refused to spawn it here.");
    } else if (IsIn(id, kIdEnemyTabs, kEnemyTabCount)) {
        g_enemyTab = id - kIdEnemyTabs;
        ShowEnemyTab();
        Select(menu, g_enemies.tiles[g_enemyTile = 0]);
        *g_enemyStatus = 0;
    } else if (IsIn(id, kIdEnemyTiers, kTierCount)) {
        g_enemyTier = id - kIdEnemyTiers;
        ShowEnemyTab();
        *g_enemyStatus = 0;
    }
    ShowEnemyInfo(menu);
    return done;
}
