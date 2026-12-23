// ---------------------------------------------------------------- the few parts of 30XX.exe the "Mods" page uses
static const uint32_t kExeTimestamp = 0x69CC31FD; // version 1.4.1
static const uintptr_t kPreferredBase = 0x140000000;

static const uintptr_t kOpenScreen    = 0x1402E6BB0; // builds and shows a menu screen
static const uintptr_t kActivate      = 0x140390550; // the player confirmed/clicked a widget
static const uintptr_t kBack          = 0x14038F910; // the player pressed back/cancel
static const uintptr_t kBuildOptions  = 0x1403E3790; // fills the option lists (start, language change)
static const uintptr_t kGetText       = 0x1403CFD80; // text ID (std::string) -> localized text
static const uintptr_t kIsCheckbox    = 0x1402E50A0; // option ID -> is this row a checkbox?
static const uintptr_t kCheckboxTable = 0x14097F490; // the byte table it reads
static const uintptr_t kRefreshValues = 0x1403A2C60; // updates the values on the open page, also once while it is built
static const uintptr_t kInsertOption  = 0x1403EC760; // std::vector<Option>: insert into a NEW buffer (frees the old one)
static const uintptr_t kPlaySound     = 0x14027D680;
static const uintptr_t kNew           = 0x140727254; // operator new
static const uintptr_t kAddWidget     = 0x1402E6B70;
static const uintptr_t kNewText       = 0x1403BBE00; // constructor
static const uintptr_t kSelectState   = 0x1403BDA20; // draws a widget as selected or not
static const uintptr_t kMenuClock     = 0x140A7A220; // double
static const uintptr_t kOptions       = 0x144B6AD00; // options object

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

struct OptionList { Option *begin, *end, *capacity; };
struct PointerList { uint8_t **begin, **end, **capacity; };
struct GameString { union { char local[16]; char *heap; }; size_t size, capacity; };
struct Vec2 { float x, y; };

static uintptr_t g_base;
template <class T> static T At(uintptr_t address) { return reinterpret_cast<T>(address - kPreferredBase + g_base); }
template <class T> static T &Field(void *object, size_t offset) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(object) + offset);
}

enum Screen {
    kSettingsInRun = 0x15, kSettingsInRunLanguage, // "Language": reopened after a language change
    kSettingsMainMenu, kSettingsMainMenuLanguage, kVisibilityPage = 0x1D, kTwoButtonDialog = 0x35
};
static int32_t &MenuScreen(void *menu)   { return Field<int32_t>(menu, 0x9C); }
static bool DeleteSaveShown(void *menu)  { return Field<uint8_t>(menu, 0xB3) != 0; }
static bool IsSettings(int32_t screen)   { return screen >= kSettingsInRun && screen <= kSettingsMainMenuLanguage; }
static bool IsFromMainMenu(int32_t s)    { return s == kSettingsMainMenu || s == kSettingsMainMenuLanguage; }

enum { kPanel = 0x10, kCheckbox = 0x4A }; // widget types
static int32_t &WidgetType(void *w)      { return Field<int32_t>(w, 0x10); }
static int32_t &WidgetId(void *w)        { return Field<int32_t>(w, 0x50); }
static int32_t &WidgetCode(void *w)      { return Field<int32_t>(w, 0x78); }
static int32_t &WidgetOption(void *w)    { return Field<int32_t>(w, 0x88); }
static int32_t &WidgetTarget(void *w)    { return Field<int32_t>(w, 0x1B0); }
static bool    &CheckboxState(void *w)   { return Field<bool>(w, 0x1B8); }

enum { kTargetBack = 0x43, kCodeFirstButton = 0x69, kCodeSecondButton = 0x6B, kSoundBack = 0x13B };
enum { kIdStuck = 0x44 }; // the game's row "I'm stuck"
// Our rows. The game looks option IDs up in byte tables of 0x5E0 entries, so they stay below that.
enum { kIdMods = 0x5B0, kIdNextPage = 0x5B1, kIdModRows = 0x5C0 /* + row on the page */, kRowsPerPage = 15 };
enum { kPlainAction = 0x7F }; // clickable, and none of the actions the game gives a meaning

typedef void (*OpenScreenFn)(void *menu, int32_t screen, uint8_t fadeOld, uint8_t force);
typedef int32_t (*ActivateFn)(void *menu, void *widget, uint8_t alternate);
typedef void (*MenuFn)(void *menu);
typedef void (*BuildOptionsFn)(void *options, uint32_t width, uint32_t height);
typedef const wchar_t *(*GetTextFn)(GameString *key);
typedef Option *(*InsertOptionFn)(OptionList *list, Option *where, const Option *value);
typedef void (*PlaySoundFn)(int32_t id);
typedef void *(*NewFn)(size_t size);
typedef void (*AddWidgetFn)(void *menu, void *widget);
typedef void *(*NewTextFn)(void *self, Vec2 position, Vec2 size, int32_t one, int32_t type, int32_t id, const char *style,
                           const wchar_t *text, const wchar_t *prefix, int32_t code, int32_t, uint8_t, uint8_t);
typedef void (*SelectStateFn)(void *widget, uint8_t selected, uint8_t instant);

static OptionList *MainOptions()       { return At<OptionList *>(kOptions + 0x20); }
static OptionList *VisibilityOptions() { return At<OptionList *>(kOptions + 0xB0); }
