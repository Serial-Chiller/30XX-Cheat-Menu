// The enemies of the "Spawn enemies" page, in the Datalore's order and grouped by its levels.
// type: the code the game's enemy spawner takes (the level loader's code for the enemy's name in the level files).
// datalore: the enemy's number in the Datalore, which is also the index of its icon.
// size: tiles kept free for it, a guess from the Datalore pictures (minibosses 2, bosses 3).
// dlc: the DLC an enemy belongs to, asked the same way as for the Dally portal; null = base game.
// icon: another texture (shared_ptr) for an enemy without a Datalore entry; it is drawn at the size of a dialogue portrait.
// Each type was checked in the exe: its branch in the spawner builds the class named in the comment, and that
// class's constructor writes the Datalore number (except where the comment says otherwise).
#pragma once
#include <stdint.h>

struct SpawnEnemy { const wchar_t *name; int32_t type, datalore; float size; const char *dlc = nullptr; uintptr_t icon = 0; };

static const SpawnEnemy kEnemiesBt[] = {
    { L"Flapp",         0x08, 1, 1 },  // Bat
    { L"Snomp",         0x06, 2, 1 },  // Ophidian ("SNAKE")
    { L"Rolly",         0x05, 3, 1 },  // Rolly
    { L"Turret",        0x0D, 4, 1 },  // Turret (class with no Datalore number of its own)
    { L"Bzzomb",        0x0C, 5, 1 },  // Bee
    { L"Zen Disciple",  0x66, 6, 1 },  // ZenDisciple
    { L"Shield Statue", 0x64, 7, 1 },  // ShieldStatue
    { L"Giant Rolly",   0x0F, 8, 2 },  // RollyGiant, miniboss
};
static const SpawnEnemy kEnemiesEc[] = {
    { L"Sound Alarm",       0x6C, 9,  1 }, // Sonicrab
    { L"Crystal Elemental", 0x68, 10, 1 }, // EarthElemental
    { L"Drill Face",        0x6D, 11, 1 }, // ShieldFace
    { L"Trap Mole",         0x67, 12, 1 }, // TrapMole
    { L"Crystal Spawner",   0x6B, 13, 1 }, // CrystalShooterSpawner
    { L"Crystal Shooter",   0x69, 14, 2 }, // CrystalShooter, miniboss
};
static const SpawnEnemy kEnemiesCz[] = {
    { L"Gear Elemental", 0x78, 15, 1 }, // GearElemental
    { L"Clock Turret",   0x77, 16, 1 }, // GearTurret
    { L"Gear Rolly",     0x79, 17, 1 }, // PillGear
    { L"Spring Knight",  0x7A, 18, 1 }, // JumpKnight
    { L"TickTock",       0x7B, 19, 1 }, // SwingSpider
    { L"???",            0x76, 20, 2 }, // Lakitu, miniboss (the Datalore calls it "???")
};
static const SpawnEnemy kEnemiesHv[] = {
    { L"Bolt Patrol", 0x6F, 21, 1 }, // BoltThrower
    { L"Whirlbot",    0x6E, 22, 1 }, // TornadoMachine (by class name only)
    { L"Stinger",     0x70, 23, 1 }, // Stinger
    { L"Storm Demon", 0x71, 24, 1 }, // StormDemon
    { L"Weatherman",  0x72, 25, 2 }, // LilHoot, miniboss
};
static const SpawnEnemy kEnemiesPn[] = {
    { L"Void Orb",        0x7D, 26, 1 }, // VoidOrb (by class name only)
    { L"Mega Void Orb",   0x7E, 27, 1 }, // Megavoid (by class name only)
    { L"Sunburst Sphere", 0x80, 28, 1 }, // a Turret with a flag set ("SUNBURST")
    { L"Acolyte",         0x82, 29, 1 }, // Acolyte
    { L"Glass Twins",     0x83, 30, 2 }, // MiniChurch, miniboss
};
static const SpawnEnemy kEnemiesDv[] = {
    { L"Bouncy",        0x88, 31, 1 }, // Bouncy
    { L"Patroller",     0x87, 32, 1 }, // DVPatroller
    { L"Patrol Turret", 0x89, 33, 1 }, // PatrolTurret
    { L"Laser Snake",   0x8A, 34, 1 }, // LaserSnake
    { L"Laser Serpent", 0x8C, 35, 2 }, // LaserSnakeGiant, miniboss
};
static const SpawnEnemy kEnemiesDu[] = {
    { L"Angle Bolter",      0x8D, 36, 1 }, // AngleBolter
    { L"Twin Sparker",      0x8F, 37, 1 }, // TwinSparker
    { L"Worker",            0x8E, 38, 1 }, // Worker
    { L"Intractablor 3000", 0x90, 39, 2 }, // Tractor, miniboss
};
static const SpawnEnemy kEnemiesWg[] = {
    { L"Chaser Fish",  0x91, 40, 1 }, // ChaserFish (by class name only)
    { L"FRO-6",        0x94, 41, 1 }, // Frog (by class name only)
    { L"Shield Turtle",0x96, 42, 1 }, // TurtleShield (by class name only)
    { L"Water Bomb",   0x92, 43, 1 }, // WaterBomb
    { L"Anchor Mine",  0x93, 44, 1 }, // AnchorMine
    { L"BEEG FRO-6",   0x95, 45, 2 }, // FrogGiant, miniboss
};
static const SpawnEnemy kEnemiesBosses[] = {
    { L"Zen Primus",         0xD0, 46, 3 }, // BossZen
    { L"Echobeast",          0xD1, 47, 3 }, // BossEcho
    { L"Lethal Tempo",       0xD7, 48, 3 }, // BossClock
    { L"Hoot Omega",         0xD3, 49, 3 }, // BossHoot
    { L"Absolution",         0xD8, 50, 3 }, // BossChurch
    { L"Legacy",             0xDA, 51, 3 }, // BossCyber
    { L"Capital Punishment", 0xDD, 52, 3 }, // BossDustria
    { L"Experiment 9",       0xDF, 53, 3 }, // BossWater
    { L"Guardian Alexia",    0xB5, 0,  3, nullptr, 0x144B696A0 }, // SerpentGuardianRed: level 10's miniboss ("serpent_midboss",
                                                                 // "GUARDIANALEXIA"); icon: her dialogue portrait
    { L"Kur",                0xCC, 54, 3 }, // Kur (by class name only)
    { L"Dr. Eleanor Flat",   0xE2, 55, 3 }, // BossEllie (by class name only)
    { L"Project Midgard",    0xEB, 56, 3 }, // BossWirehead, uses the "acehead" sprites like the Datalore picture
    { L"Devotion's End",     0xEF, 57, 3, "dlc2" }, // CosmicHead; DLC: a guess, character 4 (Cosmic Ace?) needs "dlc2"
};

struct EnemyTab { const wchar_t *tab, *heading; const SpawnEnemy *enemies; int32_t count; };
template <int32_t n> constexpr EnemyTab MakeEnemyTab(const wchar_t *tab, const wchar_t *heading, const SpawnEnemy (&enemies)[n]) {
    static_assert(n <= 13, "one row of tiles");
    return { tab, heading, enemies, n };
}
static const EnemyTab kEnemyTabs[] = { // tab names: the game's short level names
    MakeEnemyTab(L"B. Temple", L"Burning Temple", kEnemiesBt),
    MakeEnemyTab(L"Echocave",  L"Echocave",       kEnemiesEc),
    MakeEnemyTab(L"Clockzone", L"Clockzone",      kEnemiesCz),
    MakeEnemyTab(L"Highvault", L"Highvault",      kEnemiesHv),
    MakeEnemyTab(L"Penumbra",  L"Penumbra",       kEnemiesPn),
    MakeEnemyTab(L"Deepverse", L"Deepverse",      kEnemiesDv),
    MakeEnemyTab(L"Dustria",   L"Dustria",        kEnemiesDu),
    MakeEnemyTab(L"Watergrav", L"Watergrav",      kEnemiesWg),
    MakeEnemyTab(L"Bosses",    L"Bosses",         kEnemiesBosses),
};
