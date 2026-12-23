// ---------------------------------------------------------------- game structures
#pragma pack(push, 4)
struct Option {              // one row of a settings page
    wchar_t label[256];
    int32_t id;              // copied to the widget
    int32_t type;
    int32_t action;          // non-zero: clickable row without a value
    uint8_t unknown[0x200];
    int32_t group;           // block on the page, 0..3
    int32_t row;             // row inside the block
};
#pragma pack(pop)
static_assert(sizeof(Option) == 0x414, "Option size");
static_assert(offsetof(Option, group) == 0x40C, "Option layout");

struct OptionList { Option *begin, *end, *capacity; };
struct PointerList { uint8_t **begin, **end, **capacity; };
struct GameString { union { char local[16]; char *heap; }; size_t size, capacity; };
struct Vec2 { float x, y; };
struct SceneLine { GameString actor; int32_t command, unknown; double time; GameString text; int32_t x, y, z, unknown2; };
static_assert(sizeof(SceneLine) == 0x60 && offsetof(SceneLine, text) == 0x30 && offsetof(SceneLine, x) == 0x50, "SceneLine");

template <class T> static T &Field(void *object, size_t offset) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(object) + offset);
}

enum Screen {
    kSettingsInRun = 0x15, kSettingsInRunLanguage, // "Language": reopened after a language change
    kSettingsMainMenu, kSettingsMainMenuLanguage,
    kVisibilityPage = 0x1D, kControlsP1 = 0x24, kControlsP2 = 0x25, kTwoButtonDialog = 0x35,
    kDeviceMismatch = 0x3B // opened from a controls page when a key is set with a device the player doesn't use (inferred)
};
static int32_t &MenuScreen(void *menu)   { return Field<int32_t>(menu, 0x9C); }
static bool DeleteSaveShown(void *menu)  { return Field<uint8_t>(menu, 0xB3) != 0; }
static int32_t MenuPlayer(void *menu)    { return Field<int32_t>(menu, 0xC84) == 1; }
static bool IsSettings(int32_t screen)   { return screen >= kSettingsInRun && screen <= kSettingsMainMenuLanguage; }
static bool IsFromMainMenu(int32_t s)    { return s == kSettingsMainMenu || s == kSettingsMainMenuLanguage; }
static bool IsControls(int32_t screen)   { return screen == kControlsP1 || screen == kControlsP2; }

enum WidgetType { kClickable = 0x0E, kPanel = 0x10, kCheckbox = 0x4A, kKeybind = 0x4C };
static int32_t &WidgetType(void *w)      { return Field<int32_t>(w, 0x10); }
static int32_t &WidgetId(void *w)        { return Field<int32_t>(w, 0x50); }
static Vec2    &WidgetPosition(void *w)  { return Field<Vec2>(w, 0x64); }
static int32_t &WidgetCode(void *w)      { return Field<int32_t>(w, 0x78); }
static int32_t &WidgetOption(void *w)    { return Field<int32_t>(w, 0x88); }
static int32_t &WidgetTarget(void *w)    { return Field<int32_t>(w, 0x1B0); } // screen it leads to
static bool    &Selectable(void *w)      { return Field<bool>(w, 0x1B4); }
static bool    &CheckboxState(void *w)   { return Field<bool>(w, 0x1B8); }
static int32_t &KeybindIndex(void *w)    { return Field<int32_t>(w, 0x1B8); }

enum { kTargetBack = 0x43 }; // not a screen: means "go back"
enum { kIdStuck = 0x44, kIdCheatMenu = 0xF0, kIdRefillHealth = 0xF1, kIdRefillEnergy = 0xF2,
       kIdMoreStats = 0xF3, kIdFreezeHealth = 0xF4, kIdFreezeEnergy = 0xF5, kIdSpawnAugs = 0xF6, kIdSaveData = 0xF7,
       kIdSpawnObjects = 0xF8, kIdSpawnEnemies = 0xF9,
       kIdStatButtons = 0x100 /* + stat * 2 + (0 minus, 1 plus) */, kIdStatValues = 0x180 /* + stat */,
       kIdAugTabs = 0x200 /* + page */, kIdAugTiles = 0x280 /* + tile */,
       kIdSaveRows = 0x300 /* + row * 3 + (0 minus, 1 number, 2 plus) */, kIdObjectRows = 0x380 /* + row */,
       kIdEnemyTabs = 0x400 /* + tab */, kIdEnemyTiles = 0x410 /* + tile */, kIdEnemyTiers = 0x420 /* + tier */,
       kIdViewport = 0xFA, kIdViewRows = 0x430 /* + row * 3 + (0 minus, 1 value, 2 plus) */,
       kIdTapes = 0xFB, kIdTapeRows = 0x440 /* + row */,
       kIdWarps = 0xFC, kIdWarpRows = 0x450 /* + row */, kIdDanger = 0xFF, kIdTweaks = 0x470, kIdShadow = 0x471,
       kIdControlsP1 = 0xC8, kIdControlsP2 = 0xC9, kIdControlsP3 = 0xFD, kIdControlsP4 = 0xFE /* settings rows "Change Controls (P2..4)" */ };
enum { kLeft, kRight, kUp, kDown };
enum { kAlignCenter = 0x02, kAlignLeft = 0x08, kAlignRight = 0x20 };
enum { kCodeFirstButton = 0x69, kCodeSecondButton = 0x6B };
enum { kActionCheat = 0x7B };
enum { kSoundDenied = 0x130, kSoundConfirm = 0x138, kSoundBack = 0x13B, kSoundPause = 0x241, kSoundResume = 0x242 };
enum { kItemScrapbits = 0x2B7 };
enum { kGameAccept = 12, kGameBack = 13 }; // indices of the game's bindings
enum { kButtonLB = 4, kButtonRB = 5, kButtonLT = 0x12, kButtonRT = 0x13 };
enum { kGameKeys = 17, kOurKeyIndex = 16 }; // the controls page does not show the game's index 16
