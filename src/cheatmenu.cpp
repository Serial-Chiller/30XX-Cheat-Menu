// 30XX Cheat Menu - loaded as dinput8.dll from the game folder.
// Forwards DirectInput to the system DLL and hooks the game's own menu code in memory.
// No game file is changed. All addresses belong to the 30XX.exe build checked in Install().
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <utility>
#include "augs.h"
#include "enemies.h"

// ---------------------------------------------------------------- game addresses
static const uint32_t kExeTimestamp = 0x69CC31FD;
static const uintptr_t kPreferredBase = 0x140000000;

static const uintptr_t kOpenScreen    = 0x1402E6BB0; // builds and shows a menu screen
static const uintptr_t kActivate      = 0x140390550; // the player confirmed/clicked a widget
static const uintptr_t kBack          = 0x14038F910; // the player pressed back/cancel
static const uintptr_t kBuildOptions  = 0x1403E3790; // fills the option lists (start, language change)
static const uintptr_t kGetText       = 0x1403CFD80; // text ID (std::string) -> localized text
static const uintptr_t kIsCheckbox    = 0x1402E50A0; // option ID -> is this row a checkbox?
static const uintptr_t kControlsDone  = 0x140287630; // called once, after the rows of the controls page
static const uintptr_t kRefreshValues = 0x1403A2C60; // updates values and key names on the open page
static const uintptr_t kRebind        = 0x1403952E0; // the player pressed a new key for a binding
static const uintptr_t kResetBindings = 0x1403EBD90; // default keys for one player
static const uintptr_t kDrawKey       = 0x1402873D0; // keybind row: keyboard key
static const uintptr_t kDrawButton    = 0x140287500; // keybind row: controller button
static const uintptr_t kPlayerInput   = 0x14053DF40; // in-game input, runs only while no menu is open

static const uintptr_t kMenuInput     = 0x140540F10; // menu input, runs only while a menu is open
static const uintptr_t kIsTyping      = 0x140506990; // is the player typing into a text field (seed, level code)?
static const uintptr_t kTypeKey       = 0x140395380; // a key pressed while typing

static const uintptr_t kInsertOption  = 0x1403EC760; // std::vector<Option>: insert at position
static const uintptr_t kPlaySound     = 0x14027D680; // plays a menu sound by ID
static const uintptr_t kPauseSounds   = 0x1400469E0;
static const uintptr_t kSetMenuPlayer = 0x1403AE540; // who opened the menu
static const uintptr_t kLoadMenuData  = 0x1403A5B00; // player data shown by the menus
static const uintptr_t kIsOnlineA     = 0x1405892E0;
static const uintptr_t kIsOnlineB     = 0x1405893C0;
static const uintptr_t kNew           = 0x140727254; // operator new
static const uintptr_t kAddWidget     = 0x1402E6B70;
static const uintptr_t kNewKeybind    = 0x140286220; // constructors
static const uintptr_t kNewPanel      = 0x1403BA940;
static const uintptr_t kLoadColor     = 0x14001B5E0;
static const uintptr_t kNewText       = 0x1403BBE00;
static const uintptr_t kNewCheckbox   = 0x140057950;
static const uintptr_t kNewHeading    = 0x1403BDED0;
static const uintptr_t kSelectState   = 0x1403BDA20; // draws a widget as selected or not
static const uintptr_t kMove          = 0x1403955F0; // the player moved the selection
static const uintptr_t kChangeMaxHp   = 0x1404CE960; // max and current HP/NRG, both x100
static const uintptr_t kChangeMaxNrg  = 0x1404CEA70;
static const uintptr_t kChangeAttack  = 0x1404CEAF0; // these two stop at -18
static const uintptr_t kChangePower   = 0x1404CEB30;

static const uintptr_t kPlayerUpdate  = 0x14048E9F0; // one frame of a player
static const uintptr_t kTakeDamage    = 0x1404D65C0; // all damage to a player, also instant kills
static const uintptr_t kUseEnergy     = 0x140595DE0; // every use (and gain) of NRG
static const uintptr_t kKeysToInput   = 0x1400F3100; // keyboard -> a player's input struct (player +0x1D10)
static const uintptr_t kPadToInput    = 0x1400F36A0; // controller -> the same struct
static const uintptr_t kSetMatrix     = 0x14025AD80; // RenderContext_DX9 vtable +0x68: a matrix of the shader, by name
static const uintptr_t kDrawText      = 0x1402623B0; // draws one text, in the world or on the screen (font vtable +0x18)
static const uintptr_t kDrawPrompt    = 0x1403ED130; // draws the panel with button pictures and text at machines and pickups
static const uintptr_t kNewPrompt     = 0x1403ECF30; // constructor of that panel
static const uintptr_t kPictureHeight = 0x140964B70; // uint32, in pixels
static const uintptr_t kProjection    = 0x144B6A0C0; // the world camera's projection (float[16]), built each frame by 0x1400C8EA0
static const uintptr_t kNewPickup     = 0x1403F20A0; // constructor of an item lying in the level
static const uintptr_t kPushPointer   = 0x14000FE30; // std::vector<void *>: append when it is full
static const uintptr_t kAssignTexture = 0x14001B550; // std::shared_ptr: copy assignment
static const uintptr_t kLineClear     = 0x140598340; // no wall between two points?
static const uintptr_t kNewCharsel    = 0x1400DF850; // constructor of a character portal ("CHARSEL" in the level files)
static const uintptr_t kNewMachine    = 0x1402D7B00; // constructor of a machine: mirror, shops, doors...
static const uintptr_t kFindRoom      = 0x140435680; // room at a cell of 30 x 24 world units
static const uintptr_t kAddToRoom     = 0x140435BB0; // puts an object into one of a room's lists
static const uintptr_t kNewEnemy      = 0x1402B0270; // the game's enemy spawner: builds an enemy by type and puts it into its room
static const uintptr_t kWarpIn        = 0x140596EA0; // hides a new enemy for a second, as for enemies spawned in online play
static const uintptr_t kWarp          = 0x14056C240; // moves players to a place, as the developers' debug menu does
static const uintptr_t kShrines       = 0x144B692F0; // vector of the level's fight shrine teleporters
static const uintptr_t kMachinePopup  = 0x1408891A8; // vtable of the popup shown at a machine
static const uintptr_t kRooms         = 0x144D89118; // std::vector of 0x20 bytes per room, the room's pointer at +0x10
static const uintptr_t kItemText      = 0x140418750; // description for the character, where it differs

static const uintptr_t kAddItem       = 0x1404B1440; // gives the player an item, with its effect
static const uintptr_t kRemoveItem    = 0x1404B82E0; // takes one away
static const uintptr_t kItemCount     = 0x1404C1990;
static const uintptr_t kGetMemoria    = 0x1401E3500; // these four use the values of the current mode: Mega Mode
static const uintptr_t kSetMemoria    = 0x1402CDAC0; // has its own ones
static const uintptr_t kGetShards     = 0x1400DAFF0;
static const uintptr_t kSetShards     = 0x1402CDB00;
static const uintptr_t kEntropyCleared = 0x140A7C424; // int32_t: highest entropy level cleared, same value for all modes
static const uintptr_t kRequestSave   = 0x14027D660; // writes a file at the end of the frame, 0 = the save file
static const uintptr_t kMoveSound     = 0x1403A7700; // sound ID for the newly selected widget

static const uintptr_t kStartScene    = 0x14021C030; // reads data/scripts/<name>.ssc and starts it as a scene
static const uintptr_t kLoadSceneRoom = 0x1402B8DC0; // a scene's LOAD line: builds its room far away from the level
static const uintptr_t kScene         = 0x144B6A220; // the scene object, begins with its std::vector<SceneLine>
static const uintptr_t kSceneActive   = 0x144B6A23C; // bool
static const uintptr_t kStage         = 0x140964B90; // int32_t: decides which tiles a new room gets
static const uintptr_t kLevel         = 0x140964B68; // int32_t: 0 = HQ
static const uintptr_t kFindInHeader  = 0x1405BBF79; // two calls that look for "reversaldevice" in a room's file name,
static const uintptr_t kFindInBuilder = 0x1405BE284; // while the header is read and while the tiles are built
static const uintptr_t kFindChars     = 0x14002ADE0; // the functions they call
static const uintptr_t kFindString    = 0x1400289B0;
static const uintptr_t kLevelFile     = 0x140965160; // std::string: file name of the current level, e.g. the HQ's
static const uintptr_t kLevelBounds   = 0x144A84304; // int32_t[4]: extent of the level, for the camera
static const uintptr_t kRespawn       = 0x144DB78E8; // Vec2, overwritten whenever a room is built in the HQ
static const uintptr_t kAssignChars   = 0x14000F9F0; // std::string: assign(characters, length)
static const uintptr_t kAssertImport  = 0x14078DB08; // the game's pointer to _wassert

static const uintptr_t kMenu          = 0x144B67700;
static const uintptr_t kMenuClock     = 0x140A7A220; // double
static const uintptr_t kOptions       = 0x144B6AD00; // options object
static const uintptr_t kPlayers       = 0x144B67540; // std::vector<Player *>
static const uintptr_t kPlayerDevice  = 0x144B6B078; // int[]: 0 keyboard, n = controller n
static const uintptr_t kBindings      = 0x140965220; // int[player][17][keyboard, controller]
static const uintptr_t kKeyNames      = 0x140A7C5F0; // wchar_t[17][256]
static const uintptr_t kEngine        = 0x140A7C4A8;
static const uintptr_t kInputDone     = 0x140A7C456; // input already handled this frame
static const uintptr_t kMenuInputDone = 0x144DB8615; // the same for the menu input
static const uintptr_t kInputBlocked  = 0x140A7C493;
static const uintptr_t kRunMode       = 0x140A7A214; // int32_t
static const uintptr_t kPauseBlocked  = 0x140A7A1EB;
static const uintptr_t kNetwork       = 0x144D9BA10;
static const uintptr_t kRowColor      = 0x144DADB70; // stripe behind every second row, also the Datalore's tiles
static const uintptr_t kSelectedColor = 0x144DADB90; // selected tile
static const uintptr_t kFieldImage    = 0x144DAEAE0; // frame of the game's seed field
static const uintptr_t kFieldSelected = 0x144DAEAF0;
static const uintptr_t kItemIcons     = 0x144DAF870; // shared_ptr<texture>[item ID], 16 bytes each
static const uintptr_t kItemInfos     = 0x144D890A0; // std::map<item ID, texts>
static const uintptr_t kPickups       = 0x144B67558; // std::vector<Pickup *>
static const uintptr_t kObjects       = 0x144B674F8; // std::vector<sObj *>: machines, portals and other objects of the level
static const uintptr_t kDeltaUnlocked = 0x140A7A34C; // bool
static const uintptr_t kSpawnerA      = 0x144DB79A0; // the first two arguments every caller passes to the enemy spawner
static const uintptr_t kSpawnerB      = 0x144D9B720;
static const uintptr_t kMinibossMade  = 0x140A80293; // bool: the level had its Giant Rolly or "???"; the spawner then refuses both
static const uintptr_t kEnemyIcons    = 0x144DAF340; // shared_ptr<texture>[Datalore number], 16 bytes each
static const uintptr_t kWorld         = 0x140A79BE8;
static const uintptr_t kZero          = 0x144DAA040; // Vec2 {0, 0}
static const uintptr_t kHeadingClass  = 0x1408A4048;
static const uintptr_t kTitleClass    = 0x1408A4130; // title of a settings window
static const uintptr_t kReproSpeed    = 0x140A7C544; // int32_t: attack speed of all Repros
static const uintptr_t kRerolls       = 0x140A7C530; // int32_t, shared by all players
// Nuts are stored twice, each time plus a random number: { number, sum }, shared by all players.
static const uintptr_t kNutCopies[2][2] = { { 0x144B6A2DC, 0x144B6A2E8 }, { 0x144B6A2EC, 0x144B6A2F0 } };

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
    kVisibilityPage = 0x1D, kControlsP1 = 0x24, kControlsP2 = 0x25, kTwoButtonDialog = 0x35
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
       kIdWarps = 0xFC, kIdWarpRows = 0x450 /* + row */ };
enum { kLeft, kRight, kUp, kDown };
enum { kAlignCenter = 0x02, kAlignLeft = 0x08, kAlignRight = 0x20 };
enum { kCodeFirstButton = 0x69, kCodeSecondButton = 0x6B };
enum { kActionCheat = 0x7B };
enum { kSoundDenied = 0x130, kSoundConfirm = 0x138, kSoundBack = 0x13B, kSoundPause = 0x241, kSoundResume = 0x242 };
enum { kItemScrapbits = 0x2B7 };
enum { kGameAccept = 12, kGameBack = 13 }; // indices of the game's bindings
enum { kButtonLB = 4, kButtonRB = 5, kButtonLT = 0x12, kButtonRT = 0x13 };
enum { kGameKeys = 17, kOurKeyIndex = 16 }; // the controls page does not show the game's index 16

// ---------------------------------------------------------------- mod state
static const int32_t kDefaultKeys[2] = { 0x2E, 6 }; // C, Select/Back (DirectInput codes)

static uintptr_t g_base;
static wchar_t g_configPath[MAX_PATH];
static bool g_enabled;                                // the checkbox
static int32_t g_keys[2][2] = { { 0x2E, 6 }, { 0x2E, 6 } }; // [player][keyboard, controller]
static int32_t g_returnScreen;       // settings page to go back to, 0 = our dialog is closed
static enum { kNoWindow, kMainWindow, kMoreWindow, kAugWindow, kSaveWindow, kObjectWindow, kEnemyWindow, kViewWindow, kTapeWindow, kWarpWindow } g_cheatWindow; // what the Visibility page shows instead of its own rows
static int32_t g_cheatPlayer;        // ID of the player who opened the cheat window
static int32_t g_typing = -1;        // number being typed: row of the "Save data" window, -1 = none
static bool g_saveChanged;           // Memoria or Titan Shards changed, but not yet written to the save file
static int32_t g_statColumn;         // last used column of the stat buttons: side * 2 + (0 minus, 1 plus)
static enum { kGameTexts, kDialogTexts, kCheatTexts, kMoreTexts, kAugTexts, kSaveTexts, kObjectTexts, kEnemyTexts, kViewTexts, kTapeTexts, kWarpTexts } g_texts; // texts for the screen being built

template <class T> static T At(uintptr_t address) {
    return reinterpret_cast<T>(address - kPreferredBase + g_base);
}

typedef void (*OpenScreenFn)(void *menu, int32_t screen, uint8_t fadeOld, uint8_t force);
typedef int32_t (*ActivateFn)(void *menu, void *widget, uint8_t alternate);
typedef void (*MenuFn)(void *menu);
typedef void (*BuildOptionsFn)(void *options, uint32_t width, uint32_t height);
typedef const wchar_t *(*GetTextFn)(GameString *key);
typedef void (*ControlsDoneFn)(uint32_t width, uint32_t height);
typedef bool (*RebindFn)(void *menu, uint8_t device, int32_t code);
typedef void (*ResetBindingsFn)(void *bindings, int32_t player);
typedef void (*PlayerInputFn)();
typedef void (*DrawKeyFn)(void *widget, double time, uint8_t selected);

typedef Option *(*InsertOptionFn)(OptionList *list, Option *where, const Option *value);
typedef void (*PlaySoundFn)(int32_t id);
typedef void (*PauseSoundsFn)(bool pause);
typedef void (*SetMenuPlayerFn)(void *menu, int32_t playerId);
typedef void (*LoadMenuDataFn)(void *menu, void *players);
typedef bool (*IsOnlineFn)(void *network);
typedef void *(*NewFn)(size_t size);
typedef void (*AddWidgetFn)(void *menu, void *widget);
typedef void *(*NewKeybindFn)(void *self, Vec2 position, Vec2 size, int32_t one, int32_t type, int32_t index,
                              int32_t key, int32_t button, int32_t, int32_t, int32_t character);
typedef void *(*NewPanelFn)(void *self, Vec2 position, Vec2 size, int32_t one, int32_t type, int32_t id,
                            void *color1, void *color2, void *color3, int32_t, int32_t, uint8_t);
typedef void *(*LoadColorFn)(void *out, const void *color);
typedef void *(*NewTextFn)(void *self, Vec2 position, Vec2 size, int32_t one, int32_t type, int32_t id, const char *style,
                           const wchar_t *text, const wchar_t *prefix, int32_t code, int32_t, uint8_t, uint8_t);
typedef void *(*NewHeadingFn)(void *self, const wchar_t *text, Vec2 position, uint32_t height, uint8_t large, Vec2 size);
typedef void (*SelectStateFn)(void *widget, uint8_t selected, uint8_t instant);
typedef bool (*MoveFn)(void *menu, uint32_t direction);
typedef void (*ChangeFn)(void *player, int64_t amount);
typedef uint64_t (*PlayerUpdateFn)(uint8_t *player, double time);
typedef void *(*TakeDamageFn)(uint8_t *player, void *result, int64_t damage, uint8_t apply, uint8_t, uint8_t, uint8_t);
typedef int32_t (*UseEnergyFn)(uint8_t *player, int64_t amount);
typedef void (*FillInputFn)(uint8_t *input, const void *now, const void *before, const void *bindings, int32_t player);
typedef bool (*SetMatrixFn)(void *context, GameString *name, const float *matrix);
struct TextBox { double x, y; int32_t width, height; };
typedef uint64_t (*DrawTextFn)(void *font, const wchar_t *text, uint64_t length, const TextBox *box, uint8_t align, const void *color, uint32_t count, uint8_t inWorld);
typedef uint64_t (*DrawPromptFn)(void *prompt, Vec2 place, float size, uint32_t kind, float a, int32_t b, int32_t c, int32_t d);
typedef void *(*NewPromptFn)(void *prompt, float buttonY, float unknown, uint8_t a, Vec2 textPlace, const wchar_t *text, uint8_t b);
typedef int16_t (*GlyphWidthFn)(void *font, wchar_t c);
typedef uint8_t *(*NewPickupFn)(void *self, void *world, float x, float y, float, int32_t item, uint8_t upsideDown, int32_t character);
typedef void (*PushPointerFn)(PointerList *list, uint8_t **where, uint8_t **value);
typedef void *(*AssignTextureFn)(void *to, const void *from);
typedef bool (*LineClearFn)(void *object, Vec2 from, Vec2 to);
typedef uint8_t *(*NewCharselFn)(void *self, void *world, void *quad, int32_t flags, int32_t type); // both destroy the quad
typedef uint8_t *(*NewMachineFn)(void *self, void *world, void *quad, int32_t flags, int32_t type, uint8_t noNumber, uint8_t);
typedef bool (*OwnsDlcFn)(void *engine, const GameString *name);
typedef void *(*FindRoomFn)(int32_t cellX, int32_t cellY, int32_t kind);
typedef void (*AddToRoomFn)(void *room, void *object, int32_t list);
typedef uint8_t *(*NewEnemyFn)(void *a, void *b, int32_t type, float x, float y, float, float, float, int32_t, int32_t, int32_t,
                               int16_t tier, int32_t, uint8_t, void *byValue, uint8_t, int32_t roomKind, uint8_t noSwap);
typedef void (*WarpInFn)(uint8_t *unit);
typedef void (*WarpFn)(float x, float y, uint8_t everyone, int32_t playerId, uint8_t upsideDown, uint8_t silent);
typedef Vec2 *(*GetPlaceFn)(void *object, Vec2 *out);
typedef void (*StartSceneFn)(void *scene, GameString *name); // both free the string
typedef void (*LoadSceneRoomFn)(void *a, void *b, GameString *file);
typedef size_t (*FindCharsFn)(const char *text, size_t size, size_t from, const char *what, size_t length);
typedef size_t (*FindStringFn)(const GameString *text, const char *what, size_t from);
typedef void *(*AssignCharsFn)(GameString *to, const char *text, size_t size);
typedef void (*AssertFn)(const wchar_t *expression, const wchar_t *file, unsigned line);
typedef bool (*IsTypingFn)(void *menu);
typedef bool (*TypeKeyFn)(void *menu, uint8_t device, int32_t key, uint8_t shift);
typedef void (*AddItemFn)(uint8_t *player, int32_t item, uint8_t);
typedef void (*RemoveItemFn)(uint8_t *player, int32_t item, uint8_t fromLists, uint8_t);
typedef uint32_t (*ItemCountFn)(uint8_t *player, int32_t item);
typedef int32_t (*GetValueFn)();
typedef void (*SetValueFn)(int32_t value);
typedef int32_t (*MoveSoundFn)(void *menu);
typedef void *(*NewCheckboxFn)(void *self, Vec2 position, Vec2 size, int32_t, int32_t option, const wchar_t *label);
typedef const wchar_t *(*ItemTextFn)(const wchar_t *text, int32_t character, int32_t item);

static OpenScreenFn g_openScreen;
static ActivateFn g_activate;
static MenuFn g_back, g_refreshValues;
static BuildOptionsFn g_buildOptions;
static GetTextFn g_getText;
static ControlsDoneFn g_controlsDone;
static RebindFn g_rebind;
static ResetBindingsFn g_resetBindings;
static PlayerInputFn g_playerInput, g_menuInput;
static IsTypingFn g_isTyping;
static TypeKeyFn g_typeKey;
static DrawKeyFn g_drawKey, g_drawButton;
static MoveFn g_move;
static PlayerUpdateFn g_playerUpdate;
static TakeDamageFn g_takeDamage;
static UseEnergyFn g_useEnergy;
static SetMatrixFn g_setMatrix;
static DrawTextFn g_drawText;
static DrawPromptFn g_drawPrompt;
static NewPromptFn g_newPrompt;
static LoadSceneRoomFn g_loadSceneRoom;
static FillInputFn g_keysToInput, g_padToInput;

static OptionList *MainOptions()       { return At<OptionList *>(kOptions + 0x20); }
static OptionList *VisibilityOptions() { return At<OptionList *>(kOptions + 0xB0); }
static void PlayMenuSound(int32_t id)  { At<PlaySoundFn>(kPlaySound)(id); }
static void SetClickSound(void *menu, int32_t id) { Field<int32_t>(menu, 0x88C) = id; }

static Option *FindOption(int32_t id) {
    OptionList *list = MainOptions();
    for (Option *o = list->begin; o != list->end; ++o)
        if (o->id == id) return o;
    return nullptr;
}

// ---------------------------------------------------------------- settings file
static const wchar_t *const kKeyEntries[2][2] = { { L"KeyP1", L"ButtonP1" }, { L"KeyP2", L"ButtonP2" } };

static int32_t MaxCode(int32_t device) { return device ? 0x1F : 0xFF; }

static void LoadConfig() {
    g_enabled = GetPrivateProfileIntW(L"CheatMenu", L"Enabled", 0, g_configPath) == 1;
    for (int p = 0; p < 2; ++p)
        for (int d = 0; d < 2; ++d) {
            int32_t code = (int32_t)GetPrivateProfileIntW(L"CheatMenu", kKeyEntries[p][d], kDefaultKeys[d], g_configPath);
            g_keys[p][d] = code >= 0 && code <= MaxCode(d) ? code : kDefaultKeys[d];
        }
}

static void SaveValue(const wchar_t *name, int32_t value) {
    wchar_t text[16];
    swprintf_s(text, L"%d", value);
    WritePrivateProfileStringW(L"CheatMenu", name, text, g_configPath);
}

static void SaveConfig() {
    SaveValue(L"Enabled", g_enabled);
    for (int p = 0; p < 2; ++p)
        for (int d = 0; d < 2; ++d) SaveValue(kKeyEntries[p][d], g_keys[p][d]);
}

// ---------------------------------------------------------------- our key
static int32_t *GameKey(int32_t player, int32_t index, int32_t device) {
    return At<int32_t *>(kBindings) + player * 34 + index * 2 + device;
}

static bool UsedByGame(int32_t player, int32_t device, int32_t code) {
    for (int32_t i = 0; i < kGameKeys; ++i)
        if (*GameKey(player, i, device) == code) return true;
    return false;
}

// The game's own bindings always win: ours counts as unassigned (-1) while the game uses the same key.
static int32_t OurKey(int32_t player, int32_t device) {
    int32_t code = g_keys[player][device];
    return UsedByGame(player, device, code) ? -1 : code;
}

// ---------------------------------------------------------------- settings page: the "Enable Cheat Menu" row
static void BuildOptionsHook(void *options, uint32_t width, uint32_t height) {
    g_buildOptions(options, width, height);
    Option *stuck = FindOption(kIdStuck);
    if (!stuck || FindOption(kIdCheatMenu)) return;
    Option entry = *stuck;
    memset(entry.label, 0, sizeof(entry.label));
    wcscpy_s(entry.label, L"Enable Cheat Menu");
    entry.id = kIdCheatMenu;
    entry.action = 0; // a row with a value: our checkbox
    entry.row = 1;
    At<InsertOptionFn>(kInsertOption)(MainOptions(), stuck, &entry);
}

static bool IsCheckboxHook(int32_t optionId) { // replaces the game's function, which only reads this table
    return optionId == kIdCheatMenu || optionId == kIdFreezeHealth || optionId == kIdFreezeEnergy ||
           At<const uint8_t *>(0x14097F490)[optionId] != 0;
}

static void OpenScreenHook(void *menu, int32_t screen, uint8_t fadeOld, uint8_t force) {
    g_typing = -1;
    if (g_saveChanged) At<SetValueFn>(kRequestSave)(0); // whenever the player leaves the "Save data" window
    g_saveChanged = false;
    if (g_texts == kGameTexts) { // the game opens a screen of its own
        g_returnScreen = 0;
        g_cheatWindow = kNoWindow;
    }
    if (IsSettings(screen)) {
        // Row 1 belongs to "Delete Save Data", which the game only shows from the main menu.
        Option *cheat = FindOption(kIdCheatMenu), *stuck = FindOption(kIdStuck);
        if (cheat && stuck) {
            cheat->row = (IsFromMainMenu(screen) || DeleteSaveShown(menu)) ? 2 : 1;
            stuck->row = cheat->row + 1;
        }
    }
    g_openScreen(menu, screen, fadeOld, force);
    if (IsSettings(MenuScreen(menu))) {
        PointerList &widgets = Field<PointerList>(menu, 0);
        for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
            if (*w && WidgetType(*w) == kCheckbox && WidgetOption(*w) == kIdCheatMenu) CheckboxState(*w) = g_enabled;
    }
}

// ---------------------------------------------------------------- "Cheat responsibly!" dialog
static bool DialogOpen(void *menu) {
    return g_returnScreen != 0 && MenuScreen(menu) == kTwoButtonDialog;
}

static void OpenDialog(void *menu) {
    g_returnScreen = IsFromMainMenu(MenuScreen(menu)) ? kSettingsMainMenu : kSettingsInRun;
    g_texts = kDialogTexts;
    OpenScreenHook(menu, kTwoButtonDialog, 1, 0);
    g_texts = kGameTexts;
}

static void CloseDialog(void *menu) {
    OpenScreenHook(menu, g_returnScreen, 1, 0);
}

static void SetEnabled(bool enabled) {
    if (g_enabled == enabled) return;
    g_enabled = enabled;
    SaveConfig();
}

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

// Character stats. The game keeps permanent gains a second time, as "bonus": a saved run stores only those.
// Stats without a bonus come from the items of the run.
enum StatType { kInt64, kInt32, kSwitch, kGravity, kNuts, kScrapbits, kItemRerolls }; // the last three are no fields of the player
struct Stat {
    const wchar_t *label;
    size_t value, bonus;  // fields of the player; bonus is an int64_t, 0 = none
    int32_t step, unit;   // one click; unit = 100 for values stored x100
    int64_t minimum;
    uintptr_t change = 0; // the game's function, 0 = the game just adds
    StatType type = kInt32;
    int32_t shown = 1;    // what one unit means for the player, e.g. 20 %
    const wchar_t *format = L"%lld";
    int64_t maximum = INT32_MAX;
};
static const wchar_t kPercent[] = L"%lld%%", kPlusPercent[] = L"%+lld%%", kPlus[] = L"%+lld";
enum { kGravityInverted = 0x495 /* uint8_t */, kGravityTouched = 0x955, kSetGravity = 0x208 /* vtable */ };
enum { kCorePoints = 0x8C8, kUsedCorePoints = 0x208 /* int64_t */, kReproSpeedCounter = 0x894 };

static const Stat kStats[] = {
    // Cheat window. SPD and JMP: the game treats everything below -5 like -5.
    { L"Attack (ATK)",      0x628,   0x1B80,    1,   1,  -18, kChangeAttack, kInt64 },
    { L"Power (PWR)",       0x658,   0x1B88,    1,   1,  -18, kChangePower,  kInt64 },
    { L"Speed (SPD)",       0x610,   0x1B90,    1,   1,   -5, 0,             kInt64 },
    { L"Jump height (JMP)", 0x620,   0x1B98,    1,   1,   -5, 0,             kInt64 },
    { L"Max HP",            kMaxHp,  0x1B70, 1000, 100, 1000, kChangeMaxHp,  kInt64 },
    { L"Max NRG",           kMaxNrg, 0x1B78, 1000, 100,    0, kChangeMaxNrg, kInt64 },
    { L"Armor",             kArmor,  0,      1000, 100,    0, 0,             kInt64 },
    { L"Core Points",   kCorePoints, 0x1BA0,    1,   1,    0 },
    { L"Nuts",              0,       0,        10,   1,    0, 0,             kNuts, 1, L"%lld", 99999 },
    { L"Scrapbits",         0,       0,         1,   1,    0, 0,             kScrapbits, 1, L"%lld", 999 },
    { L"Rerolls",           0,       0,         1,   1,    0, 0,             kItemRerolls, 1, L"%lld", 999 },
    // "More stats" window, left side
    { L"Attack speed",             0x670, 0,  1, 1,  -4, 0, kInt32, 20, kPlusPercent }, // at -5 the game divides by zero
    { L"Max shots on screen",      0x59C, 0,  1, 1,   1 },
    { L"Shot speed",               0x668, 0,  1, 1,  -1, 0, kInt32, 50, kPlusPercent }, // at -2 shots stand still
    { L"Charged attack damage",    0x788, 0,  1, 1,   0, 0, kInt32, 20, kPlusPercent },
    { L"Melee damage (Ace)",       0x7E8, 0,  1, 1,   0, 0, kInt32, 5, kPlus },
    { L"Attack damage",            0x708, 0, 10, 1, -90, 0, kInt32, 1, kPlusPercent },  // the game's own limit
    { L"Power damage",             0x70C, 0, 10, 1, -90, 0, kInt32, 1, kPlusPercent },
    { L"Chance of a free power",   0x66C, 0,  5, 1,   0, 0, kInt32, 1, kPercent, 100 },
    { L"Attacks go through walls", 0x772, 0,  1, 1,   0, 0, kSwitch, 1, nullptr, 1 },
    { L"Extra air jumps",          0x660, 0,  1, 1,   0 },
    { L"Extra air dashes",         0x664, 0,  1, 1,   0 },
    { L"Wall cling",               0x776, 0,  1, 1,   0, 0, kSwitch, 1, nullptr, 1 },
    { L"Double invulnerability",   0x771, 0,  1, 1,   0, 0, kSwitch, 1, nullptr, 1 },
    { L"Gravity",                  kGravityInverted, 0, 1, 1, 0, 0, kGravity, 1, nullptr, 1 },
    { L"Repro damage",             0x67C, 0,  1, 1,   0, 0, kInt32, 25, kPlusPercent },
    { L"Repro attack speed", kReproSpeedCounter, 0, 1, 1, 0, 0, kInt32, 30, kPlusPercent },
    // right side
    { L"Luck",                     0x6E8, 0,  1, 1,   0 },
    { L"Nut drops",                0x6E0, 0,  1, 1,   0 },
    { L"Health drops",             0x6D8, 0,  1, 1,   0 },
    { L"Energy drops",             0x6DC, 0,  1, 1,   0 },
    { L"Armor drops",              0x6E4, 0,  1, 1,   0 },
    { L"Shop items on sale",       0x8BC, 0,  1, 1,   0 },
    { L"Interest on unspent nuts", 0x724, 0,  1, 1,   0, 0, kInt32, 20, kPlusPercent },
    { L"Attack (ATK)",             0x630, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Power (PWR)",              0x638, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Speed (SPD)",              0x648, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Jump height (JMP)",        0x650, 0,  1, 1,   0, 0, kInt64, 1, kPlus },
    { L"Max HP",                   0x8A4, 0, 10, 1,   0, 0, kInt32, 1, kPlus },
    { L"Max NRG",                  0x640, 0,  1, 1,   0, 0, kInt64, 10, kPlus },
    { L"HP refill",                0x8A0, 0,  1, 1,   0, 0, kInt32, 10, kPlus },
    { L"Energy refill",            0x8A8, 0,  1, 1,   0, 0, kInt32, 10, kPlus },
    { L"Armor",                    0x8AC, 0,  1, 1,   0, 0, kInt32, 10, kPlus },
    { L"Core Points",              0x8B0, 0,  1, 1,   0, 0, kInt32, 1, kPlus },
    { L"Item rerolls",             0x8B4, 0,  1, 1,   0, 0, kInt32, 1, kPlus },
};
enum { kStatCount = ARRAYSIZE(kStats), kMainStatCount = 11, kMainLeftCount = 6 /* stats in the left column of the main window */ };
static_assert(kIdStatButtons + kStatCount * 2 <= kIdStatValues, "widget IDs overlap");

struct StatGroup { const wchar_t *heading; int32_t side, count; };
static const StatGroup kMoreGroups[] = {
    { L"Attack", 0, 9 }, { L"Movement and defense", 0, 5 }, { L"Repros", 0, 2 },
    { L"Luck and resources", 1, 7 }, { L"Gained with each level", 1, 11 },
};

static int32_t StatSide(int32_t stat) { // column of the window
    if (stat < kMainStatCount) return stat >= kMainLeftCount;
    int32_t next = kMainStatCount;
    for (const StatGroup &group : kMoreGroups)
        if (stat >= next && stat < (next += group.count)) return group.side;
    return 0;
}

static int64_t GetStat(uint8_t *player, const Stat &stat) {
    if (stat.type == kNuts) return *At<int32_t *>(kNutCopies[0][1]) - *At<int32_t *>(kNutCopies[0][0]);
    if (stat.type == kScrapbits) return At<ItemCountFn>(kItemCount)(player, kItemScrapbits);
    if (stat.type == kItemRerolls) return *At<int32_t *>(kRerolls);
    if (stat.type == kInt64) return Field<int64_t>(player, stat.value);
    return stat.type == kInt32 ? Field<int32_t>(player, stat.value) : Field<uint8_t>(player, stat.value);
}

static void AddToStat(uint8_t *player, const Stat &stat, int64_t amount) {
    if (stat.type == kNuts) { // not the game's own function: that one doubles gains with some augs
        const int32_t nuts = (int32_t)(GetStat(player, stat) + amount);
        for (const auto &copy : kNutCopies) *At<int32_t *>(copy[1]) = *At<int32_t *>(copy[0]) + nuts;
        return;
    }
    if (stat.type == kScrapbits) { // an item like the augs
        for (; amount > 0; --amount) At<AddItemFn>(kAddItem)(player, kItemScrapbits, 0);
        for (; amount < 0; ++amount) At<RemoveItemFn>(kRemoveItem)(player, kItemScrapbits, 1, 0);
        return;
    }
    if (stat.type == kItemRerolls) {
        *At<int32_t *>(kRerolls) += (int32_t)amount;
        return;
    }
    if (stat.type == kGravity) {
        // As a gravity field does: the game's own setter flips the player and plays the sound. It refuses a second
        // flip while the player still touches a field (+0x955, cleared by the game) and in some states.
        uint8_t &touched = Field<uint8_t>(player, kGravityTouched);
        const uint8_t before = touched;
        touched = 0;
        (*(void (***)(uint8_t *, uint8_t, uint8_t))player)[kSetGravity / 8](player, amount > 0, 1);
        touched = before;
        return;
    }
    if (stat.change) At<ChangeFn>(stat.change)(player, amount);
    else if (stat.type == kInt64) Field<int64_t>(player, stat.value) += amount;
    else if (stat.type == kInt32) Field<int32_t>(player, stat.value) += (int32_t)amount;
    else Field<uint8_t>(player, stat.value) = amount > 0;
    if (stat.value == kReproSpeedCounter) *At<int32_t *>(kReproSpeed) += (int32_t)amount; // this one has the effect
}

static bool ChangeStat(const Stat &stat, bool plus) {
    uint8_t *player = LivingCheatPlayer();
    if (!player) return false;
    int64_t before = GetStat(player, stat), minimum = stat.minimum;
    if (stat.value == kCorePoints && minimum < Field<int64_t>(player, kUsedCorePoints))
        minimum = Field<int64_t>(player, kUsedCorePoints); // equipped cores keep their points
    if (plus ? before >= stat.maximum : before <= minimum) return false;
    int64_t target = before + (plus ? stat.step : -stat.step);
    if (plus && target > stat.maximum) target = stat.maximum;
    if (!plus && target < minimum) target = minimum;
    AddToStat(player, stat, target - before);
    int64_t &hp = Field<int64_t>(player, kHp), maxHp = Field<int64_t>(player, kMaxHp);
    if (hp > maxHp) hp = maxHp;
    int64_t change = GetStat(player, stat) - before;
    if (stat.bonus) Field<int64_t>(player, stat.bonus) += change;
    PlayerFreeze(g_cheatPlayer).known = nullptr; // the new values are the ones to keep
    return change != 0;
}

// ---------------------------------------------------------------- cheat window
static void CloseCheatWindow(void *menu);
static bool CheatWindowOpen(void *menu) {
    return g_cheatWindow != kNoWindow && MenuScreen(menu) == kVisibilityPage;
}

static void AddPanel(void *menu, Vec2 position, Vec2 size) {
    alignas(16) uint8_t colors[3][64];
    for (auto &color : colors) At<LoadColorFn>(kLoadColor)(color, At<void *>(kRowColor));
    void *panel = At<NewFn>(kNew)(0x1B8);
    At<NewPanelFn>(kNewPanel)(panel, position, size, 1, kPanel, 0, colors[0], colors[1], colors[2], 3, 0, 0);
    At<AddWidgetFn>(kAddWidget)(menu, panel);
}

static void *AddText(void *menu, Vec2 position, Vec2 size, int32_t type, int32_t id, const wchar_t *text, uint32_t align) {
    void *widget = At<NewFn>(kNew)(0x1B8);
    At<NewTextFn>(kNewText)(widget, position, size, 1, type, id, "", text, nullptr, 0, 0, 0, 0);
    At<AddWidgetFn>(kAddWidget)(menu, widget);
    if (void *object = Field<void *>(widget, 0x90)) {
        uint32_t &flags = Field<uint32_t>(object, 0x4038);
        flags = (flags & ~0x2Au) | align;
    }
    (*(void (***)(void *))widget)[0x38 / 8](widget); // vertically centered
    return widget;
}

static wchar_t *WidgetText(void *widget) { // may be changed at any time
    void *object = widget ? Field<void *>(widget, 0x90) : nullptr;
    return object ? &Field<wchar_t>(object, 0x2020) : nullptr;
}

static void UpdateStatValues(void *menu) {
    uint8_t *player = CheatPlayer();
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w) {
        int32_t i = WidgetId(*w) - kIdStatValues;
        if (WidgetType(*w) != kPanel || i < 0 || i >= kStatCount) continue;
        void *object = Field<void *>(*w, 0x90);
        if (!object || !player) continue;
        const Stat &stat = kStats[i];
        int64_t value = GetStat(player, stat);
        wchar_t *text = &Field<wchar_t>(object, 0x2020);
        if (stat.type == kSwitch) wcscpy_s(text, 32, value ? L"On" : L"Off");
        else if (stat.type == kGravity) wcscpy_s(text, 32, value ? L"Inverted" : L"Normal");
        else swprintf_s(text, 32, stat.format, value * stat.shown / stat.unit);
    }
}

static void AddHeading(void *menu, const wchar_t *text, Vec2 position) {
    void *widget = At<NewFn>(kNew)(0x1C0);
    At<NewHeadingFn>(kNewHeading)(widget, text, position, Field<uint32_t>(menu, 0x90), 0, *At<Vec2 *>(kZero));
    At<AddWidgetFn>(kAddWidget)(menu, widget);
}

static uint8_t *FindClass(void *menu, uintptr_t widgetClass) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (*(void **)*w == At<void *>(widgetClass)) return *w;
    return nullptr;
}

// Horizontal layout of a stat row: label, minus button, value, plus button; x and width each.
struct StatColumns { Vec2 stripe, label, minus, value, plus; };

// The window frame is 1380 x 860 at 1080p and scales with the height of the screen. Two columns fit into it.
static float ColumnLeft(void *menu, int32_t side) {
    const float w = (float)Field<uint32_t>(menu, 0x94), u = (float)Field<uint32_t>(menu, 0x90) / 1080;
    return w / 2 + (side ? 10 : -670) * u;
}

static StatColumns ColumnsOf(void *menu, int32_t side) {
    const float left = ColumnLeft(menu, side), u = (float)Field<uint32_t>(menu, 0x90) / 1080;
    return { { left, 660 * u }, { left, 420 * u }, { left + 430 * u, 60 * u }, { left + 490 * u, 100 * u }, { left + 590 * u, 60 * u } };
}

static void AddStatRow(void *menu, const StatColumns &x, float y, float height, int32_t stat, bool stripe) {
    if (stripe) AddPanel(menu, { x.stripe.x, y }, { x.stripe.y, height });
    AddText(menu, { x.label.x, y }, { x.label.y, height }, kPanel, 0, kStats[stat].label, kAlignRight);
    AddText(menu, { x.minus.x, y }, { x.minus.y, height }, kClickable, kIdStatButtons + stat * 2, L"-", kAlignCenter);
    AddText(menu, { x.value.x, y }, { x.value.y, height }, kPanel, kIdStatValues + stat, L"0", kAlignCenter);
    AddText(menu, { x.plus.x, y }, { x.plus.y, height }, kClickable, kIdStatButtons + stat * 2 + 1, L"+", kAlignCenter);
}

// The game draws the label right-aligned in the first 40 % of the width and the box at 48.5 %.
static void AddCheckbox(void *menu, const StatColumns &x, float y, float height, const Cheat &cheat) {
    const float width = x.label.y * 800 / 420; // less would break the label into two lines
    void *widget = At<NewFn>(kNew)(0x1C0);
    At<NewCheckboxFn>(kNewCheckbox)(widget, { x.label.x + x.label.y - width * 0.4f, y }, { width, height }, 1, cheat.id, cheat.label);
    At<AddWidgetFn>(kAddWidget)(menu, widget);
    (*(void (***)(void *))widget)[0x38 / 8](widget); // vertically centered
    Field<Vec2>(widget, 0x6C).x = x.stripe.x + x.stripe.y - WidgetPosition(widget).x; // for the mouse: end with the column
    CheckboxState(widget) = PlayerFreeze(g_cheatPlayer).*cheat.freeze;
}

static void AddMainWindow(void *menu) {
    const float h = (float)Field<uint32_t>(menu, 0x90), row = h * 0.03f, gap = row, left = ColumnLeft(menu, 0) - h * 10 / 1080;
    const StatColumns x[2] = { ColumnsOf(menu, 0), ColumnsOf(menu, 1) };
    const float cheats = h * 0.18f + row; // below the page's own heading
    int32_t count[2] = {};
    for (const Cheat &cheat : kCheats) { // buttons on the left, checkboxes on the right
        const int32_t side = cheat.freeze != nullptr, line = count[side]++;
        const float y = cheats + line * row;
        if (line % 2 == 0) AddPanel(menu, { x[side].stripe.x, y }, { x[side].stripe.y, row });
        if (cheat.freeze) AddCheckbox(menu, x[side], y, row, cheat);
        else AddText(menu, { x[side].label.x, y }, { x[side].label.y, row }, kClickable, cheat.id, cheat.label, kAlignRight);
    }
    const float stats = cheats + max(count[0], count[1]) * row + gap;
    AddHeading(menu, L"Stats", { left, stats });
    for (int32_t i = 0; i < kMainStatCount; ++i) {
        const int32_t side = StatSide(i), line = side ? i - kMainLeftCount : i;
        AddStatRow(menu, x[side], stats + (line + 1) * row, row, i, line % 2 == 0);
    }
    const float more = stats + (kMainLeftCount + 1) * row, spawn = more + row + gap, save = spawn + 4 * row + gap;
    const Vec2 label = x[0].label;
    AddText(menu, { label.x, more }, { label.y, row }, kClickable, kIdMoreStats, L"More stats", kAlignRight);
    AddHeading(menu, L"Spawn", { left, spawn });
    AddText(menu, { label.x, spawn + row }, { label.y, row }, kClickable, kIdSpawnAugs, L"Spawn augs", kAlignRight);
    AddText(menu, { label.x, spawn + 2 * row }, { label.y, row }, kClickable, kIdSpawnObjects, L"Spawn objects", kAlignRight);
    AddText(menu, { label.x, spawn + 3 * row }, { label.y, row }, kClickable, kIdSpawnEnemies, L"Spawn enemies", kAlignRight);
    AddHeading(menu, L"View", { ColumnLeft(menu, 1) - h * 10 / 1080, spawn });
    AddText(menu, { x[1].label.x, spawn + row }, { x[1].label.y, row }, kClickable, kIdViewport, L"Zoom and flip", kAlignRight);
    AddHeading(menu, L"Save data", { left, save });
    AddText(menu, { label.x, save + row }, { label.y, row }, kClickable, kIdSaveData, L"Memoria, Shards, Entropy", kAlignRight);
    AddHeading(menu, L"Miscellaneous", { ColumnLeft(menu, 1) - h * 10 / 1080, save });
    AddText(menu, { x[1].label.x, save + row }, { x[1].label.y, row }, kClickable, kIdTapes, L"VHS tapes", kAlignRight);
    AddText(menu, { x[1].label.x, save + 2 * row }, { x[1].label.y, row }, kClickable, kIdWarps, L"Warps", kAlignRight);
}

static void AddMoreStats(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float row = h * 0.03f, top = h * 0.18f, u = h / 1080;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"More stats");
    float y[2] = { top, top }, bottom = top;
    int32_t stat = kMainStatCount;
    for (const StatGroup &group : kMoreGroups) {
        const float left = ColumnLeft(menu, group.side);
        const StatColumns x = ColumnsOf(menu, group.side);
        float &line = y[group.side];
        if (&group != kMoreGroups) AddHeading(menu, group.heading, { left - 10 * u, line }); // the page has the first one
        line += row;
        for (int32_t i = 0; i < group.count; ++i, line += row) AddStatRow(menu, x, line, row, stat++, i % 2 == 0);
        if (line > bottom) bottom = line;
    }
    AddText(menu, { w / 2 - 670 * u, bottom + 10 * u }, { 1340 * u, row }, kPanel, 0,
            L"Note: These stats won't be saved when you use \"Save and quit\".", kAlignCenter);
}

static int32_t StatButton(void *widget) { // stat * 2 + (0 minus, 1 plus), -1 = something else
    int32_t button = widget && WidgetType(widget) == kClickable ? WidgetId(widget) - kIdStatButtons : -1;
    return button >= 0 && button < kStatCount * 2 ? button : -1;
}

static int32_t StatColumn(void *widget) { // side * 2 + (0 minus, 1 plus), -1 = something else
    int32_t button = StatButton(widget);
    return button < 0 ? -1 : StatSide(button / 2) * 2 + (button & 1);
}

static int32_t CheatSide(void *widget) { // column of a cheat in the main window, -1 = something else
    if (!widget || g_cheatWindow != kMainWindow) return -1;
    for (const Cheat &cheat : kCheats)
        if (cheat.freeze ? WidgetType(widget) == kCheckbox && WidgetOption(widget) == cheat.id
                         : WidgetType(widget) == kClickable && WidgetId(widget) == cheat.id) return cheat.freeze != nullptr;
    return -1;
}

static void Select(void *menu, void *widget) {
    void *&selected = Field<void *>(menu, 0x228);
    if (selected) At<SelectStateFn>(kSelectState)(selected, 0, 0);
    selected = widget;
    At<SelectStateFn>(kSelectState)(selected, 1, 0);
}

// ---------------------------------------------------------------- "Spawn augs" window
enum { kAugColumns = 14, kAugRows = 6, kAugTiles = kAugColumns * kAugRows, kAugPageCount = ARRAYSIZE(kAugPages) };
static_assert(kIdAugTiles + kAugTiles <= 0x300 && kIdAugTabs + kAugPageCount <= kIdAugTiles, "widget IDs");

static int32_t g_augPage, g_augTile; // last used
static int32_t g_spawned;            // since the cheat window was opened
static struct AugWidgets {           // valid while the window is open
    void *heading, *tabColor[kAugPageCount], *tabs[kAugPageCount], *tiles[kAugTiles], *icons[kAugTiles];
    void *name, *count, *text[2];
} g_augs;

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
    const AugPage &page = kAugPages[g_augPage];
    const void *normal = At<void *>(kRowColor), *selected = At<void *>(kSelectedColor);
    if (wchar_t *text = WidgetText(g_augs.heading)) wcscpy_s(text, 32, page.heading);
    for (int32_t i = 0; i < kAugPageCount; ++i) {
        const void *color = i == g_augPage ? normal : nothing;
        SetImage(g_augs.tabColor[i], color, color);
    }
    for (int32_t i = 0; i < kAugTiles; ++i) {
        const bool used = i < page.count;
        const void *icon = used ? At<uint8_t *>(kItemIcons) + page.ids[i] * 16 : (const void *)nothing;
        SetImage(g_augs.tiles[i], used ? selected : nothing, used ? normal : nothing);
        SetImage(g_augs.icons[i], icon, icon);
        Selectable(g_augs.tiles[i]) = used;
    }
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
    if (g_spawned) swprintf_s(count, 32, L"Spawned: %d", g_spawned);
    const int32_t id = SelectedId(menu), tile = id - kIdAugTiles;
    if (id >= kIdAugTabs && id < kIdAugTabs + kAugPageCount)
        wcscpy_s(lines[0], 128, L"Left/right: other sections. Down: choose an aug.");
    if (tile < 0 || tile >= kAugPages[g_augPage].count) return;
    const int32_t item = kAugPages[g_augPage].ids[tile];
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
    if (split < length) wcsncpy_s(lines[1], 256, text + split + (text[split] == L' '), _TRUNCATE);
}

static void AddAugs(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, left = w / 2 - 670 * u, top = h * 0.18f, row = h * 0.03f, tab = 1340 * u / kAugPageCount;
    const float pitch = 90 * u, grid = w / 2 - pitch * kAugColumns / 2, tiles = top + 80 * u, info = tiles + pitch * kAugRows + 2 * u;
    const void *normal = At<void *>(kRowColor), *selected = At<void *>(kSelectedColor);
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Spawn augs");
    g_augs = {};
    g_augs.heading = FindClass(menu, kHeadingClass);
    for (int32_t i = 0; i < kAugPageCount; ++i) {
        const Vec2 position = { left + i * tab, top + 42 * u }, size = { tab - 2 * u, row };
        g_augs.tabColor[i] = AddImage(menu, position, size, 1, kPanel, 0, normal, normal);
        g_augs.tabs[i] = AddText(menu, position, size, kClickable, kIdAugTabs + i, kAugPages[i].tab, kAlignCenter);
    }
    for (int32_t i = 0; i < kAugTiles; ++i) { // like in the Datalore: a colored tile and an unfiltered image (3) on it
        const Vec2 tile = { grid + i % kAugColumns * pitch, tiles + i / kAugColumns * pitch };
        g_augs.tiles[i] = AddImage(menu, tile, { 88 * u, 88 * u }, 1, kClickable, kIdAugTiles + i, selected, normal);
        g_augs.icons[i] = AddImage(menu, { tile.x + 4 * u, tile.y + 4 * u }, { 80 * u, 80 * u }, 3, kPanel, 0, normal, normal);
    }
    g_augs.name = AddText(menu, { left, info }, { 1100 * u, row }, kPanel, 0, L" ", kAlignLeft);
    g_augs.count = AddText(menu, { left + 1100 * u, info }, { 240 * u, row }, kPanel, 0, L" ", kAlignRight);
    for (int32_t i = 0; i < 2; ++i)
        g_augs.text[i] = AddText(menu, { left, info + (i + 1) * row }, { 1340 * u, row }, kPanel, 0, L" ", kAlignLeft);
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
    g_augPage = (g_augPage + (right ? 1 : kAugPageCount - 1)) % kAugPageCount;
    g_augTile = 0;
    ShowAugPage();
}

static void SwitchAugTab(void *menu, bool right) { // with the shoulder buttons, from anywhere in the window
    const int32_t id = SelectedId(menu);
    ShowNextAugPage(right);
    if (id >= kIdAugTiles && id < kIdAugTiles + kAugTiles) Select(menu, g_augs.tiles[0]);
    else if (id >= kIdAugTabs && id < kIdAugTabs + kAugPageCount) Select(menu, g_augs.tabs[g_augPage]);
    ShowAugInfo(menu);
    PlayMenuSound(At<MoveSoundFn>(kMoveSound)(menu));
}

// From top to bottom: sections, tiles, BACK, and from there on to the sections again.
static bool MoveInAugWindow(void *menu, uint32_t direction) {
    if (InputBlocked(menu)) return false;
    const int32_t id = SelectedId(menu), last = kAugPages[g_augPage].count - 1;
    void *target = nullptr;
    if (id >= kIdAugTiles && id <= kIdAugTiles + last) {
        const int32_t tile = id - kIdAugTiles, first = tile - tile % kAugColumns;
        const int32_t end = first + kAugColumns - 1 < last ? first + kAugColumns - 1 : last;
        int32_t next = -1; // leave the tiles
        if (direction == kLeft) next = tile > first ? tile - 1 : end;
        else if (direction == kRight) next = tile < end ? tile + 1 : first;
        else if (direction == kUp) next = tile - kAugColumns;
        else if (end < last) next = tile + kAugColumns < last ? tile + kAugColumns : last;
        if (next >= 0) target = g_augs.tiles[g_augTile = next];
        else target = direction == kUp ? g_augs.tabs[g_augPage] : FindBackButton(menu);
    } else if (id >= kIdAugTabs && id < kIdAugTabs + kAugPageCount) {
        if (direction <= kRight) {
            ShowNextAugPage(direction == kRight);
            target = g_augs.tabs[g_augPage];
        } else target = direction == kUp ? FindBackButton(menu) : g_augs.tiles[g_augTile = 0];
    } else if (direction == kUp) {
        target = g_augs.tiles[g_augTile = last - last % kAugColumns];
    } else if (direction == kDown) target = g_augs.tabs[g_augPage];
    if (!target) return false;
    Select(menu, target);
    ShowAugInfo(menu);
    return true;
}

static bool ClickAugWindow(void *menu, int32_t id) {
    bool done = true;
    if (id >= kIdAugTiles && id < kIdAugTiles + kAugPages[g_augPage].count) {
        done = SpawnAug(kAugPages[g_augPage].ids[id - kIdAugTiles]);
        g_spawned += done;
    } else if (id >= kIdAugTabs && id < kIdAugTabs + kAugPageCount) {
        g_augPage = id - kIdAugTabs;
        ShowAugPage();
        Select(menu, g_augs.tiles[g_augTile = 0]);
    }
    ShowAugInfo(menu);
    return done;
}

// ---------------------------------------------------------------- "Save data" window
// Values of the whole save file. Each row: minus button, number (opens for typing), plus button.
struct SaveField { const wchar_t *label, *minus, *plus; int32_t step, digits, maximum; uintptr_t get, set; }; // set = 0: get is a variable
static const SaveField kSaveValues[] = {
    { L"Memoria",                 L"-100", L"+100", 100, 7, 9999999, kGetMemoria, kSetMemoria },
    { L"Titan Shards",            L"-10",  L"+10",   10, 7, 9999999, kGetShards,  kSetShards },
    { L"Highest entropy cleared", L"-1",   L"+1",     1, 2, 49,      kEntropyCleared, 0 }, // 49: all conditions at their maximum
};
enum { kSaveRows = ARRAYSIZE(kSaveValues) };

static void *g_numbers[kSaveRows]; // texts, valid while the window is open
static wchar_t g_typed[12];        // starts with the current number

static int32_t GetSaveValue(int32_t row) {
    const SaveField &field = kSaveValues[row];
    return field.set ? At<GetValueFn>(field.get)() : *At<int32_t *>(field.get);
}

static void ShowSaveValues() {
    for (int32_t i = 0; i < kSaveRows; ++i) {
        wchar_t *text = WidgetText(g_numbers[i]);
        if (!text) continue;
        if (i == g_typing) swprintf_s(text, 32, L"%ls%ls", g_typed, GetTickCount64() / 400 % 2 ? L"" : L"_");
        else swprintf_s(text, 32, L"%d", GetSaveValue(i));
    }
}

static bool SetSaveValue(int32_t row, int64_t value) {
    const SaveField &field = kSaveValues[row];
    const int32_t before = GetSaveValue(row);
    if (value < 0) value = 0;
    if (value > field.maximum && value > before) value = max(before, field.maximum);
    if (value == before) return false;
    if (field.set) At<SetValueFn>(field.set)((int32_t)value);
    else *At<int32_t *>(field.get) = (int32_t)value;
    g_saveChanged = true;
    return true;
}

static void StartTyping(int32_t row) {
    g_typing = row;
    swprintf_s(g_typed, L"%d", GetSaveValue(row));
    ShowSaveValues();
}

static void EndTyping(bool accept) {
    const int32_t row = g_typing;
    g_typing = -1;
    if (accept && *g_typed) SetSaveValue(row, _wtoi(g_typed)); // left empty: unchanged
    ShowSaveValues();
}

static int32_t DigitOf(int32_t key) { // DirectInput codes, main keys and number pad
    if (key >= 0x02 && key <= 0x0B) return (key - 1) % 10;
    static const int8_t pad[12] = { 7, 8, 9, -1, 4, 5, 6, -1, 1, 2, 3, 0 }; // 0x47..0x52
    return key >= 0x47 && key <= 0x52 ? pad[key - 0x47] : -1;
}

static bool IsTypingHook(void *menu) {
    return CheatWindowOpen(menu) ? g_typing >= 0 : g_isTyping(menu);
}

static bool TypeKeyHook(void *menu, uint8_t device, int32_t key, uint8_t shift) { // false: the game plays "denied"
    if (!CheatWindowOpen(menu) || g_typing < 0) return g_typeKey(menu, device, key, shift);
    const int32_t digit = DigitOf(key);
    size_t length = wcslen(g_typed);
    if (key == 0x1C || key == 0x9C || key == 0x39) EndTyping(true); // Enter (twice), space
    else if (key == 0x01) EndTyping(false);                         // Esc
    else if (key == 0x0E) {                                         // Backspace
        if (!length) return false;
        g_typed[length - 1] = 0;
    } else if (digit >= 0) {
        if (!wcscmp(g_typed, L"0")) length = 0; // no leading zeros
        if (length >= (size_t)kSaveValues[g_typing].digits) return false;
        g_typed[length] = (wchar_t)(L'0' + digit);
        g_typed[length + 1] = 0;
    } else return false;
    ShowSaveValues();
    return true;
}

static void AddSaveValues(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, left = w / 2 - 670 * u, row = h * 0.03f, top = h * 0.18f + 2 * row, height = 52 * u;
    const void *normal = At<void *>(kFieldImage), *selected = At<void *>(kFieldSelected);
    if (!*(void *const *)normal || !*(void *const *)selected) normal = At<void *>(kRowColor), selected = At<void *>(kSelectedColor);
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Save data");
    for (int32_t i = 0; i < kSaveRows; ++i) {
        const float y = top + i * 70 * u;
        const int32_t id = kIdSaveRows + i * 3;
        AddText(menu, { left, y }, { 460 * u, height }, kPanel, 0, kSaveValues[i].label, kAlignRight);
        AddText(menu, { left + 480 * u, y }, { 110 * u, height }, kClickable, id, kSaveValues[i].minus, kAlignCenter);
        AddImage(menu, { left + 600 * u, y }, { 220 * u, height }, 1, kClickable, id + 1, selected, normal);
        g_numbers[i] = AddText(menu, { left + 620 * u, y }, { 190 * u, height }, kPanel, 0, L"0", kAlignLeft);
        AddText(menu, { left + 830 * u, y }, { 110 * u, height }, kClickable, id + 2, kSaveValues[i].plus, kAlignCenter);
    }
    static const wchar_t *const notes[] = {
        L"Select a number and press OK to edit it with the keyboard.",
        L"Backspace removes digits, Enter confirms, Esc cancels.",
        // in pairs; about 85 characters fit, longer lines wrap and run into the one above
        L"These values belong to your save file and stay after the run.",
        L"Highest entropy cleared goes up to 49 and counts for both modes.",
        L"Standard and Mega Mode have separate Memoria and Titan Shards.",
        L"You see those of the current mode.",
        L"If you raise the entropy level, the game may pay out",
        L"the Titan Shards for these levels the next time it starts.",
    };
    const float below = top + (kSaveRows * 70 + 30) * u;
    for (int32_t i = 0; i < (int32_t)ARRAYSIZE(notes); ++i)
        AddText(menu, { left, below + (i * 1.1f + i / 2 * 0.6f) * row }, { 1340 * u, row }, kPanel, 0, notes[i], kAlignCenter);
    ShowSaveValues();
}

static uint8_t *FindClickable(void *menu, int32_t id) {
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (WidgetType(*w) == kClickable && WidgetId(*w) == id && WidgetTarget(*w) != kTargetBack) return *w;
    return nullptr;
}

static bool MoveInSaveWindow(void *menu, uint32_t direction) { // rows, then BACK, and from there on to the rows again
    if (InputBlocked(menu) || g_typing >= 0) return false;
    static int32_t column = 1;
    const int32_t place = SelectedId(menu) - kIdSaveRows;
    const bool inRows = place >= 0 && place < kSaveRows * 3;
    int32_t row = inRows ? place / 3 : direction == kUp ? kSaveRows : -1;
    if (inRows) column = place % 3;
    if (direction <= kRight) {
        if (!inRows) return false;
        column = (column + (direction == kRight ? 1 : 2)) % 3;
    } else row += direction == kUp ? -1 : 1;
    void *target = row >= 0 && row < kSaveRows ? FindClickable(menu, kIdSaveRows + row * 3 + column) : FindBackButton(menu);
    if (!target) return false;
    Select(menu, target);
    return true;
}

static bool ClickSaveWindow(int32_t id) {
    const int32_t place = id - kIdSaveRows;
    if (place < 0 || place >= kSaveRows * 3) return true;
    const SaveField &value = kSaveValues[place / 3];
    bool done = true;
    if (place % 3 == 1) StartTyping(place / 3);
    else done = SetSaveValue(place / 3, (int64_t)GetSaveValue(place / 3) + (place % 3 ? value.step : -value.step));
    ShowSaveValues();
    return done;
}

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

// ---------------------------------------------------------------- "Viewport" window
// Zoom and mirror the game world. The game builds its camera's projection each frame and hands it to the shaders
// through SetMatrix; SetMatrixHook passes a changed copy instead, so the game's own matrix and everything that
// uses it for calculations stay as they are. The HUD and menus are drawn with matrices of their own.
static const int32_t kZoomLevels[] = { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300 }; // percent
enum { kZoomLevelCount = ARRAYSIZE(kZoomLevels), kNormalZoom = 5, kViewRows = 3 };
static_assert(kIdViewRows + kViewRows * 3 <= 0x440, "widget IDs");
static int32_t g_zoom = kNormalZoom;  // index into kZoomLevels; for the whole session, not saved
static bool g_flip[2];                // horizontally, vertically
static void *g_viewValues[kViewRows]; // texts, valid while the window is open
static const wchar_t *const kViewLabels[kViewRows] = { L"Zoom", L"Flip horizontally", L"Flip vertically" };

static bool ViewChanged() { return g_zoom != kNormalZoom || g_flip[0] || g_flip[1]; }

// Texts in the world (pickups, damage, prices, machines) would be mirrored with the map. While the projection in use is
// flipped, their world matrix is mirrored once more, around the middle of the text, so they stay where they are.
static bool g_flippedNow[2];           // the projection the shaders have now is flipped
static struct { bool on; float x, y; } g_mirror; // world matrices are mirrored around this point
static bool g_inPrompt, g_inText, g_textPlaced;
static float g_lastWorld[16];          // the game's own matrix behind the last mirrored one
static void *g_lastContext;

static bool IsMatrix(const GameString *name, const char *wanted) {
    const size_t size = strlen(wanted);
    return name->size == size && !memcmp(name->capacity > 15 ? name->heap : name->local, wanted, size);
}

static bool SetMatrixHook(void *context, GameString *name, const float *matrix) {
    float changed[16];
    if (g_mirror.on && IsMatrix(name, "World")) {
        if (g_inText && g_textPlaced) return g_setMatrix(context, name, matrix); // puts back the matrix from before the text
        g_textPlaced = g_inText;
        if (!g_inText) {
            memcpy(g_lastWorld, matrix, sizeof g_lastWorld);
            g_lastContext = context;
        }
        memcpy(changed, matrix, sizeof changed);
        for (int32_t axis = 0; axis < 2; ++axis) {
            if (!g_flippedNow[axis]) continue;
            for (int32_t i = axis; i < 16; i += 4) changed[i] = -changed[i];
            changed[12 + axis] += 2 * (axis ? g_mirror.y : g_mirror.x);
        }
        return g_setMatrix(context, name, changed);
    }
    if (matrix == At<const float *>(kProjection) && g_enabled && ViewChanged() && !CheatsBlocked()) {
        memcpy(changed, matrix, sizeof changed);
        const float zoom = kZoomLevels[g_zoom] / 100.0f;
        changed[0] *= g_flip[0] ? -zoom : zoom; // x and y of the picture; the game's shaders draw both sides of everything
        changed[5] *= g_flip[1] ? -zoom : zoom;
        matrix = changed;
    }
    if (IsMatrix(name, "Projection")) { // the HUD's own ones have no perspective ([15] = 1); some callers put back a copy of ours
        const bool perspective = matrix[15] == 0;
        g_flippedNow[0] = perspective && matrix[0] < 0;
        g_flippedNow[1] = perspective && matrix[5] < 0;
    }
    return g_setMatrix(context, name, matrix);
}

static uint64_t DrawTextHook(void *font, const wchar_t *text, uint64_t length, const TextBox *box, uint8_t align, const void *color,
                             uint32_t count, uint8_t inWorld) {
    enum { kCenterX = 2, kRight = 0x20, kCenterY = 4, kBottom = 0x10 };
    uint8_t *atlas = Field<uint8_t *>(font, 0x60);
    if (!inWorld || !atlas || (!g_flippedNow[0] && !g_flippedNow[1])) return g_drawText(font, text, length, box, align, color, count, inWorld);
    if (!g_inPrompt) {
        // The text's middle, first in the font's pixels from the top left of the box. A text that isn't centered in its
        // box has to be measured.
        const float scale = *At<uint32_t *>(kPictureHeight) / 720.0f, unit = 0.03125f / scale; // world units per pixel
        const float w = box->width * scale / 2, h = box->height * scale / 2;
        float x = w / 2, y = h / 2;
        if (!(align & kCenterX)) {
            float widest = 0, line = 0;
            bool tag = false;
            for (uint64_t i = 0; i < length && text[i]; ++i) {
                if (text[i] == L'<') tag = true;
                if (text[i] == L'\n') line = 0;
                else if (!tag) line += (*(GlyphWidthFn **)font)[0x58 / 8](font, text[i]);
                if (text[i] == L'>') tag = false;
                if (line > widest) widest = line;
            }
            x = align & kRight ? w - widest / 2 : widest / 2;
        }
        if (!(align & kCenterY)) {
            int32_t lines = 1;
            for (uint64_t i = 0; i < length && text[i]; ++i) lines += text[i] == L'\n';
            const float high = (float)lines * Field<int16_t>(atlas, 0x32);
            y = align & kBottom ? h - high / 2 : high / 2;
        }
        const float up = align & kCenterY ? h : align & kBottom ? 2 * h : 0; // how far the game puts the box's top above y
        g_mirror = { true, (float)box->x + x * unit, (float)box->y + (up - y) * unit };
    }
    g_inText = true;
    g_textPlaced = false;
    const uint64_t result = g_drawText(font, text, length, box, align, color, count, inWorld);
    g_inText = g_textPlaced = false;
    if (!g_inPrompt) g_mirror.on = false;
    return result;
}

// The panel with button pictures: mirrored back as a whole, so that its parts keep their order. Upside down, the room
// that the game leaves for the character between a machine and its panel would be on the wrong side of the machine, so
// there the button goes right above the machine's base on the screen.
enum { kButtonY = 0x1D }; // unused byte of the panel: the button's lower edge above the panel's place, in half units
static void *NewPromptHook(void *prompt, float buttonY, float unknown, uint8_t a, Vec2 textPlace, const wchar_t *text, uint8_t b) {
    void *result = g_newPrompt(prompt, buttonY, unknown, a, textPlace, text, b);
    Field<uint8_t>(prompt, kButtonY) = buttonY > 0 && buttonY < 100 ? (uint8_t)(buttonY * 2 + 0.5f) : 0;
    return result;
}

static float PromptMirrorY(void *prompt, float placeY) {
    const PointerList &objects = *At<PointerList *>(kObjects);
    for (uint8_t **o = objects.begin; o != objects.end; ++o) {
        if (!*o || Field<int32_t>(*o, 0x4C) != 0x100 || Field<void *>(*o, 0x168) != prompt) continue; // its machine
        const float button = placeY + Field<uint8_t>(prompt, kButtonY) / 2.0f + 1; // middle of the picture
        const float wanted = Field<float>(*o, 0x2AC) - 1.25f;                      // the machine's base
        return (button + wanted) / 2;
    }
    return placeY;
}

static uint64_t DrawPromptHook(void *prompt, Vec2 place, float size, uint32_t kind, float a, int32_t b, int32_t c, int32_t d) {
    if (!g_flippedNow[0] && !g_flippedNow[1]) return g_drawPrompt(prompt, place, size, kind, a, b, c, d);
    g_mirror = { true, place.x, g_flippedNow[1] ? PromptMirrorY(prompt, place.y) : place.y };
    g_inPrompt = true;
    g_lastContext = nullptr;
    const uint64_t result = g_drawPrompt(prompt, place, size, kind, a, b, c, d);
    g_inPrompt = g_mirror.on = false;
    if (g_lastContext) { // leave the matrix the game expects
        GameString name = {};
        strcpy_s(name.local, "World");
        name.size = 5;
        name.capacity = 15;
        g_setMatrix(g_lastContext, &name, g_lastWorld);
    }
    return result;
}

// With a flipped picture the character's directions follow the screen: the game's input struct of a local player
// gets left/right and/or up/down swapped right after the game fills it from the keyboard or controller. Menus read
// the devices through other functions and stay as they are.
enum { kInputOfPlayer = 0x1D10 };
static void FlipDirections(uint8_t *in) {
    if (!g_enabled || (!g_flip[0] && !g_flip[1]) || CheatsBlocked()) return;
    const PointerList &players = *At<PointerList *>(kPlayers);
    bool local = false;
    for (uint8_t **p = players.begin; p != players.end; ++p)
        local = local || (*p && *p + kInputOfPlayer == in && Field<uint8_t>(*p, 0xFC2));
    if (!local) return;
    // [0]/[1] left now/before, [2]/[3] right, [6]/[4] up, [8]/[5] down, [7]/[9] up/down with the stick's other
    // thresholds, [10..13] the diagonals; floats +0x60/+0x64 the right stick (x, y up).
    if (g_flip[0]) {
        std::swap(in[0], in[2]), std::swap(in[1], in[3]);
        Field<float>(in, 0x60) = -Field<float>(in, 0x60);
    }
    if (g_flip[1]) {
        std::swap(in[6], in[8]), std::swap(in[4], in[5]), std::swap(in[7], in[9]);
        Field<float>(in, 0x64) = -Field<float>(in, 0x64);
    }
    in[10] = in[0] && in[8], in[11] = in[2] && in[8], in[12] = in[0] && in[6], in[13] = in[2] && in[6];
}

static void KeysToInputHook(uint8_t *in, const void *now, const void *before, const void *bindings, int32_t player) {
    g_keysToInput(in, now, before, bindings, player);
    FlipDirections(in);
}

static void PadToInputHook(uint8_t *in, const void *now, const void *before, const void *bindings, int32_t player) {
    g_padToInput(in, now, before, bindings, player);
    FlipDirections(in);
}

static void ShowViewValues() {
    for (int32_t i = 0; i < kViewRows; ++i)
        if (wchar_t *text = WidgetText(g_viewValues[i])) {
            if (i == 0) swprintf_s(text, 32, L"%d%%", kZoomLevels[g_zoom]);
            else wcscpy_s(text, 32, g_flip[i - 1] ? L"On" : L"Off");
        }
}

static void AddViewport(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, left = w / 2 - 670 * u, row = h * 0.03f, top = h * 0.18f + 2 * row, height = 52 * u;
    const void *normal = At<void *>(kFieldImage), *selected = At<void *>(kFieldSelected);
    if (!*(void *const *)normal || !*(void *const *)selected) normal = At<void *>(kRowColor), selected = At<void *>(kSelectedColor);
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"Viewport");
    for (int32_t i = 0; i < kViewRows; ++i) {
        const float y = top + i * 70 * u;
        const int32_t id = kIdViewRows + i * 3;
        AddText(menu, { left, y }, { 460 * u, height }, kPanel, 0, kViewLabels[i], kAlignRight);
        AddText(menu, { left + 480 * u, y }, { 110 * u, height }, kClickable, id, L"-", kAlignCenter);
        AddImage(menu, { left + 600 * u, y }, { 220 * u, height }, 1, kClickable, id + 1, selected, normal);
        g_viewValues[i] = AddText(menu, { left + 600 * u, y }, { 220 * u, height }, kPanel, 0, L"", kAlignCenter);
        AddText(menu, { left + 830 * u, y }, { 110 * u, height }, kClickable, id + 2, L"+", kAlignCenter);
    }
    static const wchar_t *const notes[] = {
        L"Press OK on a value to switch it, or to reset the zoom.",
        L"With a flip, your character's directions follow the screen.",
        L"Zooming out can show the edges of a room, where nothing is drawn.",
        L"These settings last until you quit the game.",
    };
    const float below = top + (kViewRows * 70 + 30) * u;
    for (int32_t i = 0; i < (int32_t)ARRAYSIZE(notes); ++i)
        AddText(menu, { left, below + i * 1.1f * row }, { 1340 * u, row }, kPanel, 0, notes[i], kAlignCenter);
    ShowViewValues();
}

static bool ClickViewWindow(int32_t id) { // false: nothing changed
    const int32_t place = id - kIdViewRows, row = place / 3, column = place % 3;
    if (place < 0 || place >= kViewRows * 3) return true;
    bool done;
    if (row == 0) {
        const int32_t zoom = column == 1 ? kNormalZoom : column == 0 ? max(g_zoom - 1, 0) : min(g_zoom + 1, kZoomLevelCount - 1);
        done = zoom != g_zoom;
        g_zoom = zoom;
    } else {
        bool &flip = g_flip[row - 1];
        const bool on = column == 1 ? !flip : column == 2;
        done = on != flip;
        flip = on;
    }
    ShowViewValues();
    return done;
}

static bool MoveInViewWindow(void *menu, uint32_t direction) { // as in the "Save data" window
    if (InputBlocked(menu)) return false;
    static int32_t column = 1;
    const int32_t place = SelectedId(menu) - kIdViewRows;
    const bool inRows = place >= 0 && place < kViewRows * 3;
    int32_t row = inRows ? place / 3 : direction == kUp ? kViewRows : -1;
    if (inRows) column = place % 3;
    if (direction <= kRight) {
        if (!inRows) return false;
        column = (column + (direction == kRight ? 1 : 2)) % 3;
    } else row += direction == kUp ? -1 : 1;
    void *target = row >= 0 && row < kViewRows ? FindClickable(menu, kIdViewRows + row * 3 + column) : FindBackButton(menu);
    if (!target) return false;
    Select(menu, target);
    return true;
}

// ---------------------------------------------------------------- "VHS tapes" window
// Cut content: the HQ once had a VCR for tapes found in the levels. The scripts of three tapes, their texts, the lab
// they take place in and the scene player are still in the game; only the VCR and the tapes are gone.
struct Tape { const char *script; const wchar_t *title, *text; };
static const Tape kTapes[] = {
    { "mcwork1",       L"The Communicator",     L"Eleanor tinkers into the night on some kind of communicator." },
    { "beautycreator", L"The Beauty Projector", L"Alexia shows off her latest, greatest invention." },
    { "dally1",        L"Shaped Like a Friend", L"The gang gets a new friend." },
};
enum { kTapeCount = ARRAYSIZE(kTapes) };
enum { kSceneCreate = 7, kStageHighvault = 7, kSceneShift = -1500, kSoundTape = 0x4EE };
static void *g_tapeInfo; // valid while the window is open
static bool g_tapePlaying, g_tapeAlexiaTurned;

static const char *Chars(const GameString &s) { return s.capacity > 15 ? s.heap : s.local; }

// A CREATE line takes an object that already has the character's name, e.g. the Eleanor of the HQ, away from its place
// instead of making a new one. While a tape plays, such objects are called "#ELEANOR" etc.
static void HideNames(bool hide) {
    static const char *const names[] = { "ELEANOR", "ALEXIASCENE", "DALLYSCENE", "RAMEN", "COMMUNICATOR", "BEAUTY" };
    const PointerList &objects = *At<PointerList *>(kObjects);
    for (uint8_t **o = objects.begin; o != objects.end; ++o) {
        if (!*o) continue;
        GameString &name = Field<GameString>(*o, 0xA0);
        const char *current = Chars(name);
        if (name.capacity < 15 || (!hide && *current != '#')) continue;
        for (const char *n : names)
            if (!strcmp(hide ? current : current + 1, n)) {
                name.size = strlen(n) + hide;
                sprintf_s(const_cast<char *>(Chars(name)), 16, hide ? "#%s" : "%s", n);
                break;
            }
    }
}

static const wchar_t *WhyNoTape() { // null: a tape can be played
    void *network = At<void *>(kNetwork);
    if (*At<uint8_t *>(kSceneActive)) return L"Another scene is still running.";
    if (*At<int32_t *>(kLevel) != 0) return L"Tapes can only be watched in the HQ.";
    if (At<IsOnlineFn>(kIsOnlineB)(network) || At<IsOnlineFn>(kIsOnlineA)(network)) return L"Tapes can't be watched in an online game.";
    return LivingCheatPlayer() ? nullptr : L"Only while you are alive.";
}

// ---- if a tape crashes the game: where it happened, in CheatMenu_tape_error.txt
static AssertFn g_assert;
static int32_t g_tapeErrors;

static void LogTapeError(const wchar_t *what, const uint64_t *stack, size_t count) {
    if (!g_tapePlaying || ++g_tapeErrors > 5) return;
    FILE *f;
    if (_wfopen_s(&f, L"CheatMenu_tape_error.txt", g_tapeErrors == 1 ? L"w" : L"a")) return;
    fprintf(f, "%ls\n", what);
    int32_t shown = 0; // whatever looks like a return address into the game's code
    for (size_t i = 0; i < count && shown < 40; ++i)
        if (stack[i] > g_base + 0x1000 && stack[i] < g_base + 0x78D000)
            fprintf(f, "  %llx\n", (unsigned long long)(stack[i] - g_base + kPreferredBase)), ++shown;
    fclose(f);
}

static LONG CALLBACK TapeException(EXCEPTION_POINTERS *e) {
    const DWORD code = e->ExceptionRecord->ExceptionCode;
    if (g_tapePlaying && code >= 0xC0000000) {
        wchar_t text[128];
        swprintf_s(text, L"exception %08lx at %llx", code,
                   (unsigned long long)((uintptr_t)e->ExceptionRecord->ExceptionAddress - g_base + kPreferredBase));
        const uint64_t *stack = (const uint64_t *)e->ContextRecord->Rsp;
        MEMORY_BASIC_INFORMATION area;
        size_t count = 0;
        if (code != STATUS_STACK_OVERFLOW && VirtualQuery(stack, &area, sizeof(area)))
            count = min(((const uint8_t *)area.BaseAddress + area.RegionSize - (const uint8_t *)stack) / sizeof(uint64_t), (size_t)4096);
        LogTapeError(text, stack, count);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void TapeAssert(const wchar_t *expression, const wchar_t *file, unsigned line) {
    wchar_t text[512];
    _snwprintf_s(text, _TRUNCATE, L"assertion \"%ls\", %ls:%u", expression, file, line);
    void *stack[40];
    LogTapeError(text, (const uint64_t *)stack, RtlCaptureStackBackTrace(0, 40, stack, nullptr));
    g_assert(expression, file, line);
}

static void WatchForErrors() { // once, when the first tape is started
    if (g_assert) return;
    AssertFn *import = At<AssertFn *>(kAssertImport);
    DWORD old;
    g_assert = *import;
    if (VirtualProtect(import, sizeof(*import), PAGE_READWRITE, &old)) {
        *import = TapeAssert;
        VirtualProtect(import, sizeof(*import), old, &old);
    }
    AddVectoredExceptionHandler(1, TapeException);
}

static void PlayTape(const Tape &tape) { // what the old play button did
    WatchForErrors();
    HideNames(true);
    g_tapePlaying = true;
    g_tapeAlexiaTurned = false;
    g_tapeErrors = 0;
    GameString name = {};
    strcpy_s(name.local, tape.script);
    name.size = strlen(tape.script), name.capacity = 15;
    At<StartSceneFn>(kStartScene)(At<void *>(kScene), &name);
    // The scripts are older than the current scene room, which lies 1500 units farther left than the lab once did.
    struct { SceneLine *begin, *end; } &lines = *At<decltype(&lines)>(kScene);
    for (SceneLine *l = lines.begin; l != lines.end; ++l)
        if (l->command == kSceneCreate) {
            if (!strcmp(Chars(l->text), "nil")) l->x += kSceneShift;
            // Places relative to a character no longer fit the pictures: the projector covers Alexia, who should work on it to
            // her left, and Eleanor welds the air beside the communicator. Farther left, the projector
            // touches Alexia's hands, and the communicator covers Eleanor's, as if she worked behind it.
            if (!strcmp(Chars(l->actor), "BEAUTY")) l->x -= 2;
            if (!strcmp(Chars(l->actor), "COMMUNICATOR")) l->x -= 3;
        }
    PlayMenuSound(kSoundTape);
}

// What loading the lab changes in the HQ and the game never puts back
static struct { bool saved; char file[260]; int32_t bounds[4]; Vec2 respawn; } g_hq;

static void SaveHq() {
    const char *file = Chars(*At<GameString *>(kLevelFile));
    g_hq.saved = strlen(file) < sizeof(g_hq.file);
    if (!g_hq.saved) return;
    strcpy_s(g_hq.file, file);
    memcpy(g_hq.bounds, At<void *>(kLevelBounds), sizeof(g_hq.bounds));
    g_hq.respawn = *At<Vec2 *>(kRespawn);
}

static void RestoreHq() {
    GameString &file = *At<GameString *>(kLevelFile);
    if (g_hq.saved && *At<int32_t *>(kLevel) == 0 && file.size == 0) { // otherwise another level was loaded meanwhile
        At<AssignCharsFn>(kAssignChars)(&file, g_hq.file, strlen(g_hq.file));
        memcpy(At<void *>(kLevelBounds), g_hq.bounds, sizeof(g_hq.bounds));
        *At<Vec2 *>(kRespawn) = g_hq.respawn;
    }
    g_hq.saved = false;
}

// A new Alexia is mirrored in the HQ, but the scripts want her as drawn: working to the left, reaching to the right.
static void TurnAlexia() {
    const PointerList &objects = *At<PointerList *>(kObjects);
    for (uint8_t **o = objects.begin; o != objects.end && !g_tapeAlexiaTurned; ++o)
        if (*o && !strcmp(Chars(Field<GameString>(*o, 0xA0)), "ALEXIASCENE")) {
            Field<uint8_t>(*o, 0x158) = 0; // mirrored; later the game sets it when she walks
            g_tapeAlexiaTurned = true;
        }
}

static void WatchTapeEnd() { // every frame without a menu
    if (!g_tapePlaying) return;
    if (*At<uint8_t *>(kSceneActive)) return TurnAlexia();
    g_tapePlaying = false;
    HideNames(false);
    RestoreHq();
}

// The HQ is a file with many rooms ("chunks"). While the player is there, the game also expects chunks in the file of a
// scene and crashes without them, except for "reversaldevice", the only scene room still in use: it gets a place in
// the code that reads the header (or a second load of the same file fails) and one in the code that builds the tiles.
// The lab is a file of the same kind, so it gets the same treatment.
static const char kLabFile[] = "lab_scene";

static size_t FindInHeaderHook(const char *text, size_t size, size_t from, const char *what, size_t length) {
    const size_t found = At<FindCharsFn>(kFindChars)(text, size, from, what, length);
    return found != SIZE_MAX ? found : At<FindCharsFn>(kFindChars)(text, size, 0, kLabFile, sizeof(kLabFile) - 1);
}

static size_t FindInBuilderHook(const GameString *text, const char *what, size_t from) {
    const size_t found = At<FindStringFn>(kFindString)(text, what, from);
    return found != SIZE_MAX ? found : At<FindStringFn>(kFindString)(text, kLabFile, 0);
}

// The room gets the tiles of the current level, but the lab's tiles are part of Highvault's.
static void LoadSceneRoomHook(void *a, void *b, GameString *file) {
    int32_t &stage = *At<int32_t *>(kStage);
    const int32_t before = stage;
    if (strstr(Chars(*file), kLabFile)) {
        stage = kStageHighvault;
        SaveHq();
    }
    g_loadSceneRoom(a, b, file); // frees the string
    stage = before;
}

static void AddTapes(void *menu) {
    const float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
    const float u = h / 1080, row = h * 0.03f, top = h * 0.18f + row, left = w / 2 - 670 * u;
    if (wchar_t *title = WidgetText(FindClass(menu, kTitleClass))) wcscpy_s(title, 32, L"VHS tapes");
    for (int32_t i = 0; i < kTapeCount; ++i) {
        const float y = top + i * 2.5f * row;
        AddPanel(menu, { w / 2 - 330 * u, y }, { 660 * u, row });
        AddText(menu, { w / 2 - 330 * u, y }, { 660 * u, row }, kClickable, kIdTapeRows + i, kTapes[i].title, kAlignCenter);
        AddText(menu, { left, y + row }, { 1340 * u, row }, kPanel, 0, kTapes[i].text, kAlignCenter);
    }
    static const wchar_t *const notes[] = {
        L"This is cut content: the game once had a VCR for tapes found in the levels.",
        L"The scenes were never finished and may not play correctly.",
        L"They can only be watched in the HQ.",
    };
    const float below = top + kTapeCount * 2.5f * row + row;
    g_tapeInfo = AddText(menu, { left, below }, { 1340 * u, row }, kPanel, 0, L" ", kAlignCenter);
    for (int32_t i = 0; i < (int32_t)ARRAYSIZE(notes); ++i)
        AddText(menu, { left, below + (i + 2) * row }, { 1340 * u, row }, kPanel, 0, notes[i], kAlignCenter);
}

// ---------------------------------------------------------------- "Warps" window
// The warps of the developers' debug menu, which searches the objects of all rooms in the same way. Glory Zones and
// fight shrines can appear several times in a level, so used ones are skipped (the debug menu doesn't do that).
enum { kBossGate = 0xFC, kMachine = 0x100 }; // class of an object
struct Warp { const wchar_t *label, *missing; int32_t types[2]; }; // machine types, none = the boss gate
static const Warp kWarps[] = {
    { L"Warp to next level",     L"There is no exit in this level.",               { 0x3D, 0x3D } },
    { L"Warp to boss",           L"There is no boss door in this level.",          {} },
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

static bool ClickWarpWindow(void *menu, int32_t id) { // false: no warp, the window stays open
    const int32_t i = id - kIdWarpRows;
    if (i < 0 || i >= kWarpCount) return true;
    Vec2 place = {};
    const wchar_t *reason = !LivingCheatPlayer() ? L"Only while you are alive." :
                            *At<uint8_t *>(kSceneActive) ? L"Not while a scene is running." :
                            !FindWarp(kWarps[i], place) ? kWarps[i].missing : nullptr;
    if (reason) {
        if (wchar_t *info = WidgetText(g_warpInfo)) wcscpy_s(info, 128, reason);
        return false;
    }
    CloseCheatWindow(menu);
    At<WarpFn>(kWarp)(place.x, place.y, 1, g_cheatPlayer, 0, 1); // the debug menu's arguments
    return true;
}

// ---------------------------------------------------------------- moving, opening and closing
// The game only moves up and down on this page and ignores columns. Up/down: stay in the column by hiding the
// others for a moment. Left/right: go to the nearest button of the next column, among the cheats or among the stats.
static bool MoveHook(void *menu, uint32_t direction) {
    if (!CheatWindowOpen(menu)) return g_move(menu, direction);
    if (g_cheatWindow == kAugWindow) return MoveInAugWindow(menu, direction);
    if (g_cheatWindow == kSaveWindow) return MoveInSaveWindow(menu, direction);
    if (g_cheatWindow == kEnemyWindow) return MoveInEnemyWindow(menu, direction);
    if (g_cheatWindow == kViewWindow) return MoveInViewWindow(menu, direction);
    PointerList &widgets = Field<PointerList>(menu, 0);
    void *selected = Field<void *>(menu, 0x228);
    const int32_t column = StatColumn(selected), side = CheatSide(selected);
    if (column >= 0) g_statColumn = column;
    if (side >= 0 && g_statColumn / 2 != side) g_statColumn = side * 2 + 1;
    if (direction <= kRight && g_cheatWindow == kMainWindow && !InputBlocked(menu)) { // buttons side by side below the stats
        const int32_t id = SelectedId(menu);
        const int32_t other = id == kIdSaveData ? kIdTapes : id == kIdTapes || id == kIdWarps ? kIdSaveData : id == kIdViewport ? kIdSpawnAugs :
                              id >= kIdSpawnAugs && id <= kIdSpawnEnemies ? kIdViewport : 0; // kIdSaveData is handled before
        if (void *button = other ? FindClickable(menu, other) : nullptr) {
            Select(menu, button);
            return true;
        }
    }
    if (direction <= kRight) {
        if ((column < 0 && side < 0) || InputBlocked(menu)) return false;
        const int32_t target = side >= 0 ? 1 - side : (column + (direction == kRight ? 1 : 3)) % 4;
        uint8_t *nearest = nullptr;
        float best = 0;
        for (uint8_t **w = widgets.begin; w != widgets.end; ++w) {
            if ((side >= 0 ? CheatSide(*w) : StatColumn(*w)) != target) continue;
            float distance = WidgetPosition(*w).y - WidgetPosition(selected).y;
            if (distance < 0) distance = -distance;
            if (!nearest || distance < best) nearest = *w, best = distance;
        }
        if (!nearest) return false;
        g_statColumn = side >= 0 ? target * 2 + 1 : target;
        Select(menu, nearest);
        return true;
    }
    auto inColumns = [](void *w) { return StatButton(w) >= 0 || CheatSide(w) >= 0; };
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (inColumns(*w)) Selectable(*w) = StatButton(*w) >= 0 ? StatColumn(*w) == g_statColumn : CheatSide(*w) == g_statColumn / 2;
    bool moved = g_move(menu, direction);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (inColumns(*w)) Selectable(*w) = true;
    return moved;
}

// Builds the game's Visibility page without any of its rows; RefreshValuesHook adds ours.
static void ShowPage(void *menu, decltype(g_cheatWindow) window, decltype(g_texts) texts) {
    OptionList *list = VisibilityOptions(), original = *list;
    list->end = list->begin;
    g_statColumn = 1;
    g_texts = texts;
    g_cheatWindow = window;
    OpenScreenHook(menu, kVisibilityPage, 1, 1); // 1: even if the page is already open
    g_texts = kGameTexts;
    *list = original;
}

static void ShowMainWindow(void *menu) {
    ShowPage(menu, kMainWindow, kCheatTexts);
    if (void *first = FindClickable(menu, kCheats[0].id)) Select(menu, first);
}

struct SubWindow { int32_t id; decltype(g_cheatWindow) window; decltype(g_texts) texts; };
static const SubWindow kSubWindows[] = { // the button in the main window and what it opens
    { kIdMoreStats, kMoreWindow, kMoreTexts }, { kIdSpawnAugs, kAugWindow, kAugTexts }, { kIdSaveData, kSaveWindow, kSaveTexts },
    { kIdSpawnObjects, kObjectWindow, kObjectTexts }, { kIdSpawnEnemies, kEnemyWindow, kEnemyTexts },
    { kIdViewport, kViewWindow, kViewTexts }, { kIdTapes, kTapeWindow, kTapeTexts },
    { kIdWarps, kWarpWindow, kWarpTexts },
};

static void ShowSubWindow(void *menu, const SubWindow &sub) {
    ShowPage(menu, sub.window, sub.texts);
    if (sub.window == kAugWindow) {
        Select(menu, g_augs.tiles[g_augTile]);
        ShowAugInfo(menu);
    } else if (sub.window == kSaveWindow) {
        if (void *first = FindClickable(menu, kIdSaveRows + 1)) Select(menu, first);
    } else if (sub.window == kObjectWindow) {
        if (void *first = FindClickable(menu, kIdObjectRows)) Select(menu, first);
    } else if (sub.window == kTapeWindow) {
        if (void *first = FindClickable(menu, kIdTapeRows)) Select(menu, first);
    } else if (sub.window == kWarpWindow) {
        if (void *first = FindClickable(menu, kIdWarpRows)) Select(menu, first);
    } else if (sub.window == kViewWindow) {
        if (void *first = FindClickable(menu, kIdViewRows + 1)) Select(menu, first);
    } else if (sub.window == kEnemyWindow) {
        if (g_enemyTile >= kEnemyTabs[g_enemyTab].count) g_enemyTile = 0;
        *g_enemyStatus = 0;
        Select(menu, g_enemies.tiles[g_enemyTile]);
        ShowEnemyInfo(menu);
    }
}

static void CloseSubWindow(void *menu) {
    int32_t from = 0;
    for (const SubWindow &sub : kSubWindows)
        if (sub.window == g_cheatWindow) from = sub.id;
    ShowMainWindow(menu);
    if (void *button = FindClickable(menu, from)) Select(menu, button); // where the player came from
}

static void OpenCheatWindow(void *menu, uint8_t *player) { // the same steps as opening the pause menu
    if (!FindOption(kIdCheatMenu)) return;
    g_cheatPlayer = Field<int32_t>(player, 0x80);
    g_spawned = g_enemiesSpawned = 0; // also forgets where enemies were put: they may have moved
    At<SetMenuPlayerFn>(kSetMenuPlayer)(menu, g_cheatPlayer);
    At<LoadMenuDataFn>(kLoadMenuData)(menu, At<void *>(kPlayers));
    ShowMainWindow(menu);

    PlayMenuSound(kSoundPause);
    *At<uint64_t *>(0x144DAA060) = *At<uint64_t *>(0x144DAA040); // camera position
    At<PauseSoundsFn>(kPauseSounds)(true);
    *At<double *>(0x144B68388) = *At<double *>(kMenuClock);
    void *network = At<void *>(kNetwork);
    Field<uint8_t>(menu, 0xC80) = At<IsOnlineFn>(kIsOnlineB)(network) || At<IsOnlineFn>(kIsOnlineA)(network);
}

static void CloseCheatWindow(void *menu) {
    Field<uint8_t>(menu, 0xCC8) = 1;
    OpenScreenHook(menu, 0, 1, 0);
}

static void ClickCheatWindow(void *menu, void *widget) {
    if (g_typing >= 0) { // clicked with the mouse while typing
        const bool sameNumber = WidgetType(widget) == kClickable && WidgetId(widget) == kIdSaveRows + g_typing * 3 + 1;
        EndTyping(true);
        if (sameNumber) return;
    }
    if (WidgetType(widget) == kCheckbox) {
        Freeze &freeze = PlayerFreeze(g_cheatPlayer);
        for (const Cheat &cheat : kCheats)
            if (cheat.freeze && cheat.id == WidgetOption(widget))
                CheckboxState(widget) = freeze.*cheat.freeze = !(freeze.*cheat.freeze);
        freeze.known = nullptr;
        return;
    }
    if (WidgetType(widget) != kClickable) return;
    const bool subWindow = g_cheatWindow != kMainWindow;
    const int32_t id = WidgetId(widget);
    if (WidgetTarget(widget) == kTargetBack) {
        SetClickSound(menu, subWindow ? kSoundBack : kSoundResume);
        if (subWindow) CloseSubWindow(menu);
        else CloseCheatWindow(menu);
        return;
    }
    if (g_cheatWindow == kAugWindow) {
        if (!ClickAugWindow(menu, id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kSaveWindow) {
        if (!ClickSaveWindow(id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kObjectWindow) {
        if (!ClickObjectWindow(id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kEnemyWindow) {
        if (!ClickEnemyWindow(menu, id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kViewWindow) {
        if (!ClickViewWindow(id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kWarpWindow) {
        if (!ClickWarpWindow(menu, id)) SetClickSound(menu, kSoundDenied);
        return;
    }
    if (g_cheatWindow == kTapeWindow) {
        const int32_t tape = id - kIdTapeRows;
        if (tape < 0 || tape >= kTapeCount) return;
        if (const wchar_t *reason = WhyNoTape()) {
            if (wchar_t *info = WidgetText(g_tapeInfo)) wcscpy_s(info, 128, reason);
            SetClickSound(menu, kSoundDenied);
            return;
        }
        CloseCheatWindow(menu);
        PlayTape(kTapes[tape]);
        return;
    }
    for (const SubWindow &sub : kSubWindows)
        if (sub.id == id) {
            ShowSubWindow(menu, sub);
            return;
        }
    int32_t button = StatButton(widget);
    bool done = button < 0 || ChangeStat(kStats[button / 2], button & 1);
    for (const Cheat &cheat : kCheats)
        if (cheat.run && cheat.id == id) done = cheat.run();
    if (!done) SetClickSound(menu, kSoundDenied);
    UpdateStatValues(menu);
}

// ---------------------------------------------------------------- the key that opens the cheat window
static bool KeyPressed(void *input, int32_t code) {
    if (code < 0) return false;
    const uint8_t *now = (uint8_t *)input + 0x28, *before = (uint8_t *)input + 0x128;
    return (now[code] & 0x80) && !(before[code] & 0x80);
}

static bool ButtonPressed(void *input, size_t controller, int32_t code) {
    uint8_t *first = Field<uint8_t *>(input, 0x228), *end = Field<uint8_t *>(input, 0x230);
    if (code < 0 || controller >= (size_t)(end - first) / 0xA0) return false;
    const uint8_t *now = first + controller * 0xA0 + 0x30, *before = now + 0x50;
    return now[code] && !before[code];
}

// If there is only one player, they may use every device, like in the game.
static bool PlayerKeyPressed(void *input, int32_t slot, bool onlyPlayer, int32_t code) {
    return (onlyPlayer || At<int32_t *>(kPlayerDevice)[slot] == 0) && KeyPressed(input, code);
}

static bool PlayerButtonPressed(void *input, int32_t slot, bool onlyPlayer, int32_t code) {
    if (!onlyPlayer) {
        const int32_t device = At<int32_t *>(kPlayerDevice)[slot];
        return device > 0 && ButtonPressed(input, (size_t)device - 1, code);
    }
    const size_t controllers = (size_t)(Field<uint8_t *>(input, 0x230) - Field<uint8_t *>(input, 0x228)) / 0xA0;
    for (size_t i = 0; i < controllers; ++i)
        if (ButtonPressed(input, i, code)) return true;
    return false;
}

static void *Input() {
    void *engine = *At<void **>(kEngine);
    return (*(void *(***)(void *))engine)[0x60 / 8](engine);
}

static int32_t LocalPlayers(uint8_t *(&local)[2]) {
    PointerList *players = At<PointerList *>(kPlayers);
    int32_t count = 0;
    for (uint8_t **p = players->begin; p != players->end && count < 2; ++p)
        if (*p && Field<uint8_t>(*p, 0xFC2)) local[count++] = *p;
    return count;
}

static void PlayerInputHook() {
    bool newFrame = !*At<uint8_t *>(kInputDone);
    g_playerInput();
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
    if (g_cheatWindow == kAugWindow || g_cheatWindow == kEnemyWindow)
        for (const int32_t code : tabButtons)
            if (code != accept && code != back && button(code)) {
                const bool right = code == kButtonRB || code == kButtonRT;
                if (g_cheatWindow == kAugWindow) SwitchAugTab(menu, right);
                else if (code == kButtonLB || code == kButtonRB) SwitchEnemyTab(menu, right); // triggers: tier
                else SwitchTier(menu, right);
                return true;
            }
    return false;
}

static void MenuInputHook() {
    uint8_t *done = At<uint8_t *>(kInputDone), *menuDone = At<uint8_t *>(kMenuInputDone);
    void *menu = At<void *>(kMenu);
    if (!*done && !*menuDone && !*At<uint8_t *>(kInputBlocked) && CheatWindowOpen(menu) && CheatWindowInput(menu))
        *done = *menuDone = 1; // what the game does when it has handled the input
    g_menuInput();
}

// ---------------------------------------------------------------- controls page: the "Cheat Menu" binding
static bool IsOurKeybind(void *widget) {
    return widget && WidgetType(widget) == kKeybind && KeybindIndex(widget) == kOurKeyIndex;
}

static void ControlsDoneHook(uint32_t width, uint32_t height) {
    void *menu = At<void *>(kMenu);
    if (g_enabled) { // same size and layout as the game's rows; row 7 is the row of "Accept"
        float w = (float)Field<uint32_t>(menu, 0x94), h = (float)Field<uint32_t>(menu, 0x90);
        Vec2 position = { w * 0.2f, h * 0.28f + 7 * h * 0.03f }, size = { w * 0.3f, h * 0.03f };
        AddPanel(menu, { position.x - 4, position.y }, { size.x - 4, size.y });

        // The widget and the "press a key" prompt read the name from this table; the game leaves our entry empty.
        wcscpy_s(At<wchar_t *>(kKeyNames) + kOurKeyIndex * 256, 256, L"Cheat Menu");
        const int32_t *keys = g_keys[MenuPlayer(menu)];
        void *widget = At<NewFn>(kNew)(0x1E8);
        At<NewKeybindFn>(kNewKeybind)(widget, position, size, 1, kKeybind, kOurKeyIndex, keys[0], keys[1], 0, 0,
                                      Field<int32_t>(menu, 0x838));
        At<AddWidgetFn>(kAddWidget)(menu, widget);
        (*(void (***)(void *))widget)[0x38 / 8](widget);
    }
    g_controlsDone(width, height);
}

static void RefreshValuesHook(void *menu) {
    g_refreshValues(menu);
    PointerList &widgets = Field<PointerList>(menu, 0);
    for (uint8_t **w = widgets.begin; w != widgets.end; ++w)
        if (IsOurKeybind(*w)) {
            Field<int32_t>(*w, 0x1E0) = g_keys[MenuPlayer(menu)][0];
            Field<int32_t>(*w, 0x1E4) = g_keys[MenuPlayer(menu)][1];
        }
    // Called once while one of our pages is built, after its last row.
    if (g_texts == kAugTexts) AddAugs(menu);
    if (g_texts == kSaveTexts) AddSaveValues(menu);
    if (g_texts == kObjectTexts) AddObjects(menu);
    if (g_texts == kEnemyTexts) AddEnemies(menu);
    if (g_texts == kViewTexts) AddViewport(menu);
    if (g_texts == kTapeTexts) AddTapes(menu);
    if (g_texts == kWarpTexts) AddWarps(menu);
    if (g_texts != kCheatTexts && g_texts != kMoreTexts) return;
    if (g_texts == kCheatTexts) AddMainWindow(menu);
    else AddMoreStats(menu);
    UpdateStatValues(menu);
}

static void DrawKeyHook(void *widget, double time, uint8_t selected) {
    if (!IsOurKeybind(widget) || OurKey(MenuPlayer(At<void *>(kMenu)), 0) >= 0) g_drawKey(widget, time, selected);
}

static void DrawButtonHook(void *widget, double time, uint8_t selected) {
    if (!IsOurKeybind(widget) || OurKey(MenuPlayer(At<void *>(kMenu)), 1) >= 0) g_drawButton(widget, time, selected);
}

static bool RebindHook(void *menu, uint8_t device, int32_t code) {
    void *widget = Field<void *>(menu, 0x228);
    if (!IsOurKeybind(widget) || Field<uint8_t>(menu, 0xC90)) return g_rebind(menu, device, code);
    int32_t player = MenuPlayer(menu), slot = device != 0;
    if (slot) // the game's numbers for the directional pad
        code = code == 10 ? 0x14 : code == 11 ? 0x16 : code == 12 ? 0x15 : code == 13 ? 0x17 : code;
    bool done = code >= 0 && code <= MaxCode(slot) && !UsedByGame(player, slot, code);
    if (done && g_keys[player][slot] != code) {
        g_keys[player][slot] = code;
        SaveConfig();
    }
    RefreshValuesHook(menu);
    Field<uint16_t>(menu, 0xB1) = 0; // no longer waiting for a key
    Field<uint8_t>(menu, 0xC90) = 1;
    if (done) {
        Field<double>(menu, 0x178) = *At<double *>(kMenuClock);
        Field<uint8_t>(menu, 0x220) = 1;
    }
    return done;
}

static void ResetBindingsHook(void *bindings, int32_t player) {
    g_resetBindings(bindings, player);
    int32_t screen = MenuScreen(At<void *>(kMenu));
    if (!IsControls(screen) && !IsSettings(screen)) return; // at game start: keep our saved keys
    memcpy(g_keys[player == 1], kDefaultKeys, sizeof(kDefaultKeys));
    SaveConfig();
}

// ---------------------------------------------------------------- clicks, back, texts
// The same conditions under which the game itself ignores a click.
static bool ClickIgnored(void *menu, void *widget) {
    int32_t type = WidgetType(widget);
    return (type >= 0x10 && type <= 0x13) ||
           *At<double *>(kMenuClock) < Field<double>(menu, 0x180) ||
           Field<uint8_t>(menu, 0xD34) || Field<uint8_t>(menu, 0xD35);
}

static int32_t ActivateHook(void *menu, void *widget, uint8_t alternate) {
    if (widget && !ClickIgnored(menu, widget)) {
        if (DialogOpen(menu)) {
            int32_t code = WidgetCode(widget);
            if (code == kCodeFirstButton || code == kCodeSecondButton) {
                SetEnabled(code == kCodeFirstButton);
                CloseDialog(menu);
            }
            return 0;
        }
        if (CheatWindowOpen(menu)) {
            ClickCheatWindow(menu, widget);
            return 0;
        }
        if (IsSettings(MenuScreen(menu)) && WidgetType(widget) == kCheckbox && WidgetOption(widget) == kIdCheatMenu) {
            OpenDialog(menu);
            return 0;
        }
    }
    return g_activate(menu, widget, alternate);
}

static void BackHook(void *menu) {
    bool dialog = DialogOpen(menu);
    if (g_typing >= 0 && CheatWindowOpen(menu)) {
        EndTyping(false);
        PlayMenuSound(kSoundBack);
        return;
    }
    if ((dialog || CheatWindowOpen(menu)) && !Field<uint8_t>(menu, 0xE09) && !Field<uint8_t>(menu, 0xD35)) {
        bool subWindow = !dialog && g_cheatWindow != kMainWindow;
        PlayMenuSound(dialog || subWindow ? kSoundBack : kSoundResume);
        Field<uint8_t>(menu, 0xB0) = 0;
        if (dialog) CloseDialog(menu);
        else if (subWindow) CloseSubWindow(menu);
        else CloseCheatWindow(menu);
        return;
    }
    g_back(menu);
}

static const wchar_t *GetTextHook(GameString *key) {
    static const struct { int32_t texts; const char *key; const wchar_t *text; } kTexts[] = {
        { kDialogTexts, "menu_entropycluster", L"Cheat Menu" },
        { kDialogTexts, "warning_entropy_last_session", L"Cheat responsibly!" },
        { kDialogTexts, "warning_entropy_last_session_keep", L"Okay" },
        { kDialogTexts, "warning_entropy_last_session_remove", L"No" },
        { kCheatTexts, "menu_visibility", L"Cheat Menu" },
        { kMoreTexts, "menu_visibility", kMoreGroups[0].heading },
        { kSaveTexts, "menu_visibility", L"Permanent values" },
        { kAugTexts, "menu_visibility", L"Augs" }, // replaced by the name of the section
        { kObjectTexts, "menu_visibility", L"From the HQ" },
        { kEnemyTexts, "menu_visibility", L"Enemies" }, // replaced by the name of the level
        { kViewTexts, "menu_visibility", L"Camera" },
        { kTapeTexts, "menu_visibility", L"Cut content" },
        { kWarpTexts, "menu_visibility", L"Current level" },
    };
    const wchar_t *replacement = nullptr;
    if (g_texts != kGameTexts) {
        const char *name = key->capacity > 15 ? key->heap : key->local;
        for (const auto &t : kTexts)
            if (t.texts == g_texts && !strcmp(name, t.key)) replacement = t.text;
    }
    const wchar_t *text = g_getText(key); // always call it: it also frees the key
    return replacement ? replacement : text;
}

// ---------------------------------------------------------------- hook installation
struct Hook {
    uintptr_t address;
    uint8_t length;       // whole instructions to move, 5 bytes or more
    uint8_t original[9];
    void *detour;
    void **trampoline;    // null: the function is replaced and its code never runs; for a call (E8): only this call
};

static Hook g_hooks[] = { // the moved instructions do not depend on their position
    { kOpenScreen,    5, { 0x44, 0x88, 0x4C, 0x24, 0x20 }, (void *)OpenScreenHook,    (void **)&g_openScreen },
    { kActivate,      5, { 0x48, 0x89, 0x5C, 0x24, 0x18 }, (void *)ActivateHook,      (void **)&g_activate },
    { kBack,          5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)BackHook,          (void **)&g_back },
    { kBuildOptions,  5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)BuildOptionsHook,  (void **)&g_buildOptions },
    { kGetText,       5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)GetTextHook,       (void **)&g_getText },
    { kIsCheckbox,    5, { 0x48, 0x63, 0xC1, 0x48, 0x8D }, (void *)IsCheckboxHook,    nullptr },
    { kControlsDone,  5, { 0x8B, 0xC2, 0x0F, 0x57, 0xED }, (void *)ControlsDoneHook,  (void **)&g_controlsDone },
    { kRefreshValues, 5, { 0x40, 0x55, 0x53, 0x41, 0x54 }, (void *)RefreshValuesHook, (void **)&g_refreshValues },
    { kRebind,        6, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x30 }, (void *)RebindHook,  (void **)&g_rebind },
    { kResetBindings, 6, { 0x45, 0x33, 0xC0, 0x83, 0xFA, 0x01 }, (void *)ResetBindingsHook, (void **)&g_resetBindings },
    { kDrawKey,       6, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x60 }, (void *)DrawKeyHook,    (void **)&g_drawKey },
    { kDrawButton,    6, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x60 }, (void *)DrawButtonHook, (void **)&g_drawButton },
    { kPlayerInput,   7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)PlayerInputHook, (void **)&g_playerInput },
    { kMenuInput,     7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)MenuInputHook, (void **)&g_menuInput },
    { kIsTyping,      6, { 0x8B, 0x91, 0x9C, 0x00, 0x00, 0x00 }, (void *)IsTypingHook,   (void **)&g_isTyping },
    { kTypeKey,       9, { 0x40, 0x57, 0x48, 0x81, 0xEC, 0xC0, 0x00, 0x00, 0x00 }, (void *)TypeKeyHook, (void **)&g_typeKey },
    { kMove,          7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18 }, (void *)MoveHook, (void **)&g_move },
    { kPlayerUpdate,  7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18 }, (void *)PlayerUpdateHook, (void **)&g_playerUpdate },
    { kTakeDamage,    7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)TakeDamageHook,   (void **)&g_takeDamage },
    { kUseEnergy,     7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18 }, (void *)UseEnergyHook,    (void **)&g_useEnergy },
    { kKeysToInput,   5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)KeysToInputHook,  (void **)&g_keysToInput },
    { kPadToInput,    5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)PadToInputHook,   (void **)&g_padToInput },
    { kSetMatrix,     6, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x70 }, (void *)SetMatrixHook,    (void **)&g_setMatrix },
    { kDrawText,      7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)DrawTextHook,   (void **)&g_drawText },
    { kNewPrompt,     7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)NewPromptHook, (void **)&g_newPrompt },
    { kDrawPrompt,    7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)DrawPromptHook, (void **)&g_drawPrompt },
    { kLoadSceneRoom, 5, { 0x48, 0x89, 0x5C, 0x24, 0x20 }, (void *)LoadSceneRoomHook, (void **)&g_loadSceneRoom },
    { kFindInHeader,  5, { 0xE8, 0x62, 0xEE, 0xA6, 0xFF }, (void *)FindInHeaderHook,  nullptr },
    { kFindInBuilder, 5, { 0xE8, 0x27, 0xA7, 0xA6, 0xFF }, (void *)FindInBuilderHook, nullptr },
};

static uint8_t *AllocateNear(uintptr_t base) { // within reach of a 32-bit relative jump
    for (uintptr_t distance = 0x10000; distance < 0x70000000; distance += 0x10000)
        if (base > distance)
            if (void *p = VirtualAlloc((void *)(base - distance), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))
                return (uint8_t *)p;
    return nullptr;
}

static uint8_t *WriteAbsoluteJump(uint8_t *p, const void *target) { // jmp qword ptr [rip+0]
    static const uint8_t opcode[6] = { 0xFF, 0x25, 0, 0, 0, 0 };
    memcpy(p, opcode, 6);
    memcpy(p + 6, &target, 8);
    return p + 14;
}

static const char *Install(uintptr_t base) {
    g_base = base;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != kExeTimestamp)
        return "This version of 30XX.exe is not supported.";
    for (const Hook &h : g_hooks)
        if (memcmp(At<void *>(h.address), h.original, h.length))
            return "30XX.exe is already modified at a place the cheat menu needs.";

    uint8_t *page = AllocateNear(base), *p = page;
    if (!page) return "No memory available near the game code.";
    uint8_t *relay[ARRAYSIZE(g_hooks)];
    for (size_t i = 0; i < ARRAYSIZE(g_hooks); ++i) {
        const Hook &h = g_hooks[i];
        relay[i] = p;
        p = WriteAbsoluteJump(p, h.detour);
        if (!h.trampoline) continue;
        *h.trampoline = p;
        memcpy(p, h.original, h.length);
        p = WriteAbsoluteJump(p + h.length, At<uint8_t *>(h.address) + h.length);
    }
    DWORD old;
    if (!VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old))
        return "The hook code could not be made executable.";
    for (size_t i = 0; i < ARRAYSIZE(g_hooks); ++i) {
        uint8_t *target = At<uint8_t *>(g_hooks[i].address);
        if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old))
            return "The game code could not be changed in memory.";
        int32_t offset = (int32_t)(relay[i] - (target + 5));
        target[0] = g_hooks[i].original[0] == 0xE8 ? 0xE8 : 0xE9; // a call stays a call
        memcpy(target + 1, &offset, 4);
        VirtualProtect(target, 5, old, &old);
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    return nullptr;
}

// ---------------------------------------------------------------- dinput8 forwarding
static FARPROC SystemFunction(const char *name) {
    static HMODULE dll;
    if (!dll) {
        wchar_t path[MAX_PATH];
        UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (!n || n + 13 > MAX_PATH) return nullptr;
        wcscat_s(path, L"\\dinput8.dll");
        dll = LoadLibraryW(path);
    }
    return dll ? GetProcAddress(dll, name) : nullptr;
}

extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE a, DWORD b, REFIID c, LPVOID *d, LPUNKNOWN e) {
    auto f = (HRESULT(WINAPI *)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN))SystemFunction("DirectInput8Create");
    return f ? f(a, b, c, d, e) : E_FAIL;
}
extern "C" HRESULT WINAPI Proxy_DllCanUnloadNow() { return S_FALSE; }
extern "C" HRESULT WINAPI Proxy_DllGetClassObject(REFCLSID a, REFIID b, LPVOID *c) {
    auto f = (HRESULT(WINAPI *)(REFCLSID, REFIID, LPVOID *))SystemFunction("DllGetClassObject");
    return f ? f(a, b, c) : CLASS_E_CLASSNOTAVAILABLE;
}
extern "C" const void *WINAPI Proxy_GetdfDIJoystick() {
    auto f = (const void *(WINAPI *)())SystemFunction("GetdfDIJoystick");
    return f ? f() : nullptr;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    HMODULE exe = GetModuleHandleW(nullptr);
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(exe, path, MAX_PATH);
    const wchar_t *name = n && n < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
    if (!name || _wcsicmp(name + 1, L"30XX.exe")) return TRUE; // not the game: only forward DirectInput
    wcscpy_s(g_configPath, path);
    wcscpy_s(g_configPath + (name + 1 - path), MAX_PATH - (name + 1 - path), L"CheatMenu.ini");
    LoadConfig();
    if (const char *error = Install((uintptr_t)exe)) {
        FILE *f;
        if (!_wfopen_s(&f, L"CheatMenu_error.txt", L"w")) {
            fprintf(f, "Cheat menu not loaded: %s\nThe game runs without it.\n", error);
            fclose(f);
        }
    }
    return TRUE;
}
