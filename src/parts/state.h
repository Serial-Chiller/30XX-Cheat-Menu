// ---------------------------------------------------------------- mod state
static const int32_t kDefaultKeys[2] = { 0x2E, 6 }; // C, Select/Back (DirectInput codes)

static uintptr_t g_base;
static wchar_t g_configPath[MAX_PATH];
static const ModHost *g_host;                         // the mod loader
static Mod *g_mod;                                    // its handle of this mod
static bool g_enabled;                                // "Enable Cheat Menu" on the "Mods" page
static int32_t g_keys[2][2] = { { 0x2E, 6 }, { 0x2E, 6 } }; // [player][keyboard, controller]
// Local co-op with more players. Players 3 and 4 ("extra" players 0 and 1) have their own bindings and devices here,
// the game's tables have room for two players only.
enum { kExtraPlayers = 2, kMaxCoopPlayers = 2 + kExtraPlayers };
static int32_t g_coopPlayers = 2;
static int32_t g_crashReporter = 1; // 0: the game's CrashRpt is not installed (from the next start) or removed now
static int32_t g_extraHudLeft;   // 1: players 3 and 4's HUD below players 1 and 2's instead of at the top right
// "Gameplay Tweaks" window: switches that change the game's rules (0 = the game's own behavior), kept in the ini
enum { kTweakFlamewheel, kTweakVvvvvv, kTweakScytheIntro, kTweakGroundSpin, kTweakUpright, kTweakCount };
static int32_t g_tweaks[kTweakCount];
static const wchar_t *const kTweakKeys[kTweakCount] = { L"TweakFlamewheel", L"TweakVvvvvv", L"TweakNoScytheIntro", L"TweakGroundSpin", L"TweakUprightView" };
static int32_t g_extraKeys[kExtraPlayers][17][2];  // [extra player][game binding][keyboard, controller]
static int32_t g_extraDevice[kExtraPlayers] = { 3, 4 }; // 0 keyboard, n = controller n
static const int32_t kDefaultBindings[17][2] = { // the game's defaults (0x1403EBD90), the same for both of its players
    { 0xC8, 0x14 }, { 0xD0, 0x16 }, { 0xCB, 0x15 }, { 0xCD, 0x17 }, { 0x20, 2 }, { 0x39, 0 }, { 0x10, 3 }, { 0x11, 1 },
    { 0x12, 0x12 }, { 0x21, 5 }, { 0x1E, 4 }, { 0x0F, 4 }, { 0x39, 0 }, { 0x2C, 1 }, { 0x01, 7 }, { 0x13, 0x13 }, { 0x14, 9 } };
static enum { kNoWindow, kMainWindow, kMoreWindow, kAugWindow, kSaveWindow, kObjectWindow, kEnemyWindow, kViewWindow, kTapeWindow, kWarpWindow, kDangerWindow, kTweakWindow, kShadowWindow } g_cheatWindow; // what the Visibility page shows instead of its own rows
static int32_t g_cheatPlayer;        // ID of the player who opened the cheat window
static int32_t g_typing = -1;        // number being typed: row of the "Save data" window, -1 = none
static bool g_saveChanged;           // Memoria or Titan Shards changed, but not yet written to the save file
static int32_t g_statColumn;         // last used column of the stat buttons: side * 2 + (0 minus, 1 plus)
static enum { kGameTexts, kCheatTexts, kMoreTexts, kAugTexts, kSaveTexts, kObjectTexts, kEnemyTexts, kViewTexts, kTapeTexts, kWarpTexts, kDangerTexts, kTweakTexts, kShadowTexts } g_texts; // texts for the screen being built
// "Shadow Realm": augs marked red on its page are never rolled. Meganut is red by default: the game never rolls it.
enum { kItemSlots = 0x400, kMeganut = 0x1C5 };
static bool g_shadowRed[kItemSlots]; // [item ID], kept in the ini; only IDs of kShadowPages count

template <class T> static T At(uintptr_t address) {
    return reinterpret_cast<T>(address - kPreferredBase + g_base);
}

typedef void (*OpenScreenFn)(void *menu, int32_t screen, uint8_t fadeOld, uint8_t force);
typedef int32_t (*ActivateFn)(void *menu, void *widget, uint8_t alternate);
typedef void (*MenuFn)(void *menu);
typedef const wchar_t *(*GetTextFn)(GameString *key);
typedef void (*ControlsDoneFn)(uint32_t width, uint32_t height);
typedef bool (*RebindFn)(void *menu, uint8_t device, int32_t code);
typedef void (*ResetBindingsFn)(void *bindings, int32_t player);
typedef void (*PlayerInputFn)();
typedef void (*DrawKeyFn)(void *widget, double time, uint8_t selected);

typedef bool (*IsCheckboxFn)(int32_t option);
typedef void (*VoidFn)();
typedef int (*RandFn)();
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
static IsCheckboxFn g_isCheckbox;
static VoidFn g_drawDistortions, g_postProcess;
static RandFn g_rand;
static FindCharsFn g_findChars;
static FindStringFn g_findString;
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
