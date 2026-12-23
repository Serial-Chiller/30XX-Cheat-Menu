// ---------------------------------------------------------------- "Viewport" window
// Zoom and mirror the game world. The game builds its camera's projection each frame and hands it to the shaders
// through SetMatrix; SetMatrixHook passes a changed copy instead, so the game's own matrix and everything that
// uses it for calculations stay as they are. The HUD and menus are drawn with matrices of their own.
static const int32_t kZoomLevels[] = { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300 }; // percent
enum { kZoomLevelCount = ARRAYSIZE(kZoomLevels), kNormalZoom = 5, kViewRows = 5, kGrayRow = 3, kHazeRow = 4, kGraySteps = 4 };
static_assert(kIdViewRows + kViewRows * 3 <= 0x440, "widget IDs");
static int32_t g_zoom = kNormalZoom;  // index into kZoomLevels; for the whole session, not saved
static bool g_flip[2];                // horizontally, vertically
static int32_t g_gray;                // black and white: 0 off, else in quarters (25 %); session only
static bool g_haze;                   // heat haze over the whole screen; session only
static void *g_viewValues[kViewRows]; // texts, valid while the window is open
static const wchar_t *const kViewLabels[kViewRows] = { L"Zoom", L"Flip horizontally", L"Flip vertically", L"Black and white", L"Heat haze" };

static bool ViewChanged() { return g_zoom != kNormalZoom || g_flip[0] || g_flip[1]; }

// Two effects the game has but never shows like this. Black and white: the shader of the pass "PostRender", which
// draws the scene during screen wipes, can make it gray (BlackAndWhiteMode, BlackAndWhitePerc), but the game never sets
// those values. The render asks the shader once per frame whether a wipe is coming in ("SideWipeIn"); told yes, it
// draws the scene into a texture and then through "PostRender". The shader itself still has SideWipeIn off, so nothing
// is wiped. The HUD is drawn afterwards and keeps its colors.
// Heat haze: the lava's own distortion ("Distort_Noise" with img/perlin.dds), drawn each frame as one quad much larger
// than the screen around the camera. Its pattern follows world positions, so it stays put while the camera moves.
// Distortions exist only at the highest GFX quality; the "Distort" option, which shows them, is on while the haze is.
struct SharedPtr { void *object; uint8_t *control; }; // std::shared_ptr; control +8 = uses
typedef void *(*RenderContextFn)(void *engine);
typedef void (*ShaderBoolFn)(void *context, GameString *name, uint8_t value);
typedef void (*ShaderFloatFn)(void *context, GameString *name, float value);
typedef bool (*ShaderGetIntFn)(void *context, GameString *name, int32_t *out);
typedef void (*VoidFn)();
typedef void (*EffectQuadFn)(Vec2 half, Vec2 middle, Vec2 half2, GameString *pass, SharedPtr *texture, const char *textureName);
typedef SharedPtr *(*LoadTextureFn)(void *manager, SharedPtr *out, GameString *path, int32_t unknown, uint8_t unknown2);
enum { kHazeReach = 300 };  // half the quad's width in world units: far more than the screen shows, also at 50 % zoom
static ShaderGetIntFn g_renderGetInt;
static bool g_grayShown;    // the shader has BlackAndWhiteMode on
static SharedPtr g_noise;   // the lava's noise picture, loaded when the haze is first switched on

static bool GrayOn() { return g_enabled && g_gray > 0 && !CheatsBlocked(); }
static bool HazeOn() { return g_enabled && g_haze && !CheatsBlocked(); }

static GameString ShaderName(const char *s) { // only read by the game, never freed
    GameString n = {};
    n.size = strlen(s);
    if (n.size < 16) strcpy_s(n.local, s), n.capacity = 15;
    else n.heap = const_cast<char *>(s), n.capacity = n.size;
    return n;
}

static void *RenderContext() {
    void *engine = *At<void **>(kEngine);
    return engine ? (*(RenderContextFn **)engine)[0x68 / 8](engine) : nullptr;
}

static void ApplyGray(void *context) {
    const bool on = GrayOn();
    if (!context || (!on && !g_grayShown)) return;
    GameString mode = ShaderName("BlackAndWhiteMode"), share = ShaderName("BlackAndWhitePerc");
    (*(ShaderFloatFn **)context)[0x78 / 8](context, &share, on ? g_gray / (float)kGraySteps : 0.0f);
    (*(ShaderBoolFn **)context)[0x70 / 8](context, &mode, on);
    g_grayShown = on;
}

static bool SideWipeAsked(void *context, int32_t *out, const void *caller) { // false: another question
    if (caller != At<void *>(kSideWipeCheck)) return false;
    ApplyGray(context);
    if (GrayOn()) *out = 1;
    return true;
}

static bool RenderGetIntHook(void *context, GameString *name, int32_t *out) {
    const bool found = g_renderGetInt(context, name, out);
    SideWipeAsked(context, out, _ReturnAddress());
    return found;
}

static void LoadNoise() {
    void *manager = *At<void **>(kTextures);
    if (g_noise.object || !manager) return;
    GameString path = ShaderName("img/perlin.dds");
    At<LoadTextureFn>(kLoadTexture)(manager, &g_noise, &path, -1, 0);
}

static void DrawDistortionsHook() { // replaces the render's call
    At<VoidFn>(kDrawDistortions)();
    if (!HazeOn() || !g_noise.object) return;
    if (g_noise.control) _InterlockedIncrement((volatile long *)(g_noise.control + 8)); // the quad gives one use back
    SharedPtr noise = g_noise;
    GameString pass = ShaderName("Distort_Noise");
    const Vec2 half = { kHazeReach, kHazeReach }, middle = *At<Vec2 *>(kCameraEye);
    At<EffectQuadFn>(kEffectQuad)(half, middle, half, &pass, &noise, "noiseTexture");
}

static void PostProcessHook() { // replaces the render's call
    uint8_t &distort = *At<uint8_t *>(kDistortOption);
    const uint8_t own = distort;
    if (HazeOn()) distort = 1;
    At<VoidFn>(kPostProcess)();
    distort = own;
}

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

// While players 3 and 4's HUD is drawn: x and y offset in clip space (-1..1 = the screen's width or height, y up),
// added after every projection. Copies of matrices already shifted come back when callers put back what was set before them.
static float g_hudShift, g_hudShiftY;
static float g_hudShifted[8][16];
static uint32_t g_hudShiftedCount;

static const float *ShiftHud(const float *matrix, float *out) {
    for (const auto &m : g_hudShifted)
        if (!memcmp(m, matrix, sizeof m)) return matrix;
    memcpy(out, matrix, 16 * sizeof *out);
    for (int32_t row = 0; row < 4; ++row) {
        out[row * 4] += out[row * 4 + 3] * g_hudShift;
        out[row * 4 + 1] += out[row * 4 + 3] * g_hudShiftY;
    }
    memcpy(g_hudShifted[g_hudShiftedCount++ % 8], out, sizeof g_hudShifted[0]);
    return out;
}

static bool SetMatrixHook(void *context, GameString *name, const float *matrix) {
    float changed[16], shifted[16];
    if ((g_hudShift != 0 || g_hudShiftY != 0) && IsMatrix(name, "Projection")) matrix = ShiftHud(matrix, shifted);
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
    const bool upright = matrix == At<const float *>(kProjection) && UprightViewFlip();
    if (matrix == At<const float *>(kProjection) && g_enabled && (ViewChanged() || upright) && !CheatsBlocked()) {
        memcpy(changed, matrix, sizeof changed);
        const float zoom = kZoomLevels[g_zoom] / 100.0f;
        changed[0] *= g_flip[0] ? -zoom : zoom; // x and y of the picture; the game's shaders draw both sides of everything
        changed[5] *= g_flip[1] != upright ? -zoom : zoom; // "Upright view" flips it (back) while gravity is inverted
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
    const bool flipY = g_flip[1] != UprightViewFlip(); // "Upright view" flips (back) while gravity is inverted
    if (!g_enabled || (!g_flip[0] && !flipY) || CheatsBlocked()) return;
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
    if (flipY) {
        std::swap(in[6], in[8]), std::swap(in[4], in[5]), std::swap(in[7], in[9]);
        Field<float>(in, 0x64) = -Field<float>(in, 0x64);
    }
    in[10] = in[0] && in[8], in[11] = in[2] && in[8], in[12] = in[0] && in[6], in[13] = in[2] && in[6];
}

// While the game's input runs for players 3 and 4 (RunPlayerInput), its tables still hold players 1 and 2: it hands
// them the bindings of player 2 (it limits the number to 1). Their own go into its copy of the table here.
static uint8_t *g_inputPass[kExtraPlayers]; // the players of the second pass, null = none
static bool g_noDevice[kExtraPlayers];      // their controller is not connected: no input at all

static void UseExtraBindings(const uint8_t *in, const void *bindings, int32_t player, const void *&now, const void *&before) {
    for (int32_t i = 0; i < kExtraPlayers; ++i) {
        if (!g_inputPass[i] || g_inputPass[i] + kInputOfPlayer != in) continue;
        // bindings: a std::string, then int[2][17][2]; slot i holds player 3 + i
        memcpy((uint8_t *)bindings + 0x20 + (player == 1) * 17 * 8, g_extraKeys[i], sizeof g_extraKeys[i]);
        static const uint8_t released[0x100] = {};
        if (g_noDevice[i]) now = before = released; // the keyboard with no key pressed
    }
}

// VVVVVV Mode: every press of the jump button flips the player's gravity, also in mid-air (user's wish); the game sees
// no jump at all. The other readers of the jump byte only check that it is not held, or trigger an aug on a jump.
// That also disables everything used through jumps: extra air jumps (+0x660, Dracopent's legs), the refill of the wing
// panels (CloudAura, class 0x9B), fly (+0x75B, Owlhawk's) and hover (+0x755, Armatort's; both read only by the jump
// code 0x1404E3880 and its landing refill), jump height (Zookeeper's: JMP +10).
enum { kInputJump = 0x10, kInputJumpBefore = 0x11, kPlayerState = 0x3A0, kPlayerHeight = 0x918, kSetPosition = 0x50 };
static void GravityInsteadOfJump(uint8_t *in) {
    if (!g_enabled || !g_tweaks[kTweakVvvvvv] || CheatsBlocked()) return;
    uint8_t *player = nullptr; // also called for the menus' temporary structs: only a local player's own
    const PointerList &players = *At<PointerList *>(kPlayers);
    for (uint8_t **p = players.begin; p != players.end; ++p)
        if (*p && *p + kInputOfPlayer == in && Field<uint8_t>(*p, 0xFC2)) player = *p;
    if (!player) return;
    const bool pressed = in[kInputJump] && !in[kInputJumpBefore];
    in[kInputJump] = in[kInputJumpBefore] = 0;
    if (!pressed || Field<uint8_t>(player, 0x84) || *At<uint8_t *>(kSceneActive)) return;
    if ((uint32_t)(Field<int32_t>(player, kPlayerState) - 0xD) < 4) return; // the game refuses gravity fields there too
    // fromField 0: the value, sound and animation flag of a gravity field, without its push through the field
    const uint8_t inverted = !Field<uint8_t>(player, kGravityInverted);
    (*(void (***)(uint8_t *, uint8_t, uint8_t))player)[kSetGravity / 8](player, inverted, 0);
    if (Field<uint8_t>(player, kGravityInverted) != inverted) return; // refused
    // The body's shapes are built from the feet (the position) towards "up" and are mirrored with the gravity
    // (0x1404AC530), so without a shift the head points into the floor and Box2D pushes the body out of it, through
    // a thin block if need be. Moved by the height (+0x918; y points up), the feet go where the head was and the body
    // keeps its place. A gravity field moves it by height + 1 (0x1404EF610).
    Vec2 position = ObjectPosition(player);
    position.y += (inverted ? 1 : -1) * Field<float>(player, kPlayerHeight);
    (*(void (***)(uint8_t *, Vec2))player)[kSetPosition / 8](player, position);
}

// No aerial scythe intro: right after the game starts the aerial scythe, both animation names become "scytheaerial",
// which the game itself switches to after the intro. +0x1BE8 is the current attack animation that some gameplay
// checks read by name; the only one naming these (attack speed, 0x140498E2C) treats both alike. The sprite sheets
// (Ace, Jest = an Ace sprite set, Delta) hold plain frames without events.
enum { kAnimation = 0x1BC8, kAttackAnimation = 0x1BE8 };
typedef void (*PlayerFn)(uint8_t *player);
static PlayerFn g_scytheAerial;
static bool ScytheIntroSkipped() { return g_enabled && g_tweaks[kTweakScytheIntro] && !CheatsBlocked(); }

static void ScytheAerialHook(uint8_t *player) {
    g_scytheAerial(player);
    if (!ScytheIntroSkipped()) return;
    static const char kAerial[] = "scytheaerial";
    for (const size_t name : { (size_t)kAnimation, (size_t)kAttackAnimation })
        At<AssignCharsFn>(kAssignChars)(&Field<GameString>(player, name), kAerial, sizeof kAerial - 1);
}

// Scythe spin on the ground: the chooser asks OnGround only to pick between the two ground swings and the spin
// (0x1404F49D0 to start, 0x1404F4AB0 to extend: both only set times, nothing lifts the player). The spin ends by its
// timer (+0x1938 + +0x1948), not by landing, and its animation outranks the ground ones.
typedef bool (*PlayerTestFn)(uint8_t *player);
enum { kOnGround = 0x70 };
static bool ScytheGroundHook(uint8_t *player) { // called with rcx = r15 by its relay
    const bool ground = (*(PlayerTestFn **)player)[kOnGround / 8](player);
    const bool spin = ground && g_enabled && g_tweaks[kTweakGroundSpin] && !CheatsBlocked();
    return ground && !spin;
}

// A spin is cancelled (cancel = 1, start time zeroed) by 0x14053610D's caller 0x140536108, a step that runs every
// frame the player stands on the ground and also on the frame of a jump and of a landing (logged in game, 2026-12-22),
// and by 0x14047BB3B when an action/power begins. While the tweak is on: cancels from that ground step are always
// refused (spin goes on through jumps and landings), other cancels only on the ground. The timer's end stays.
typedef void (*SpinEndFn)(uint8_t *player, uint8_t cancel);
static SpinEndFn g_spinEnd;
static void SpinEndHook(uint8_t *player, uint8_t cancel) {
    const bool keep = cancel && Field<uint8_t>(player, 0x1931) && g_enabled && g_tweaks[kTweakGroundSpin] && !CheatsBlocked() &&
                      ((uintptr_t)_ReturnAddress() == kSpinGroundStepReturn - kPreferredBase + g_base ||
                       (*(PlayerTestFn **)player)[kOnGround / 8](player));
    if (!keep) g_spinEnd(player, cancel);
}

// The blade itself (ace2_blade.xml) has its own intro: "scytheweaponaerialintro", charged (+0x16D0 >= 2)
// "scytheweaponaerialchargedintro". The game picks it whenever the player's animation changes, also for "scytheaerial".
typedef GameString *(*BladeAnimationFn)(uint8_t *player, GameString *out, GameString *animation);
static BladeAnimationFn g_bladeAnimation;
static GameString *BladeAnimationHook(uint8_t *player, GameString *out, GameString *animation) {
    g_bladeAnimation(player, out, animation);
    if (!ScytheIntroSkipped()) return out;
    static const struct { const char *intro, *loop; } kBlade[] = {
        { "scytheweaponaerialintro", "scytheweaponaerial" }, { "scytheweaponaerialchargedintro", "scytheweaponaerialcharged" } };
    const char *name = out->capacity > 15 ? out->heap : out->local;
    for (const auto &b : kBlade)
        if (out->size == strlen(b.intro) && !memcmp(name, b.intro, out->size)) {
            At<AssignCharsFn>(kAssignChars)(out, b.loop, strlen(b.loop));
            break;
        }
    return out;
}

static void KeysToInputHook(uint8_t *in, const void *now, const void *before, const void *bindings, int32_t player) {
    UseExtraBindings(in, bindings, player, now, before);
    g_keysToInput(in, now, before, bindings, player);
    FlipDirections(in);
    GravityInsteadOfJump(in);
}

static void PadToInputHook(uint8_t *in, const void *now, const void *before, const void *bindings, int32_t player) {
    UseExtraBindings(in, bindings, player, now, before);
    g_padToInput(in, now, before, bindings, player);
    FlipDirections(in);
    GravityInsteadOfJump(in);
}

static void ShowViewValues() {
    for (int32_t i = 0; i < kViewRows; ++i)
        if (wchar_t *text = WidgetText(g_viewValues[i])) {
            if (i == 0) swprintf_s(text, 32, L"%d%%", kZoomLevels[g_zoom]);
            else if (i == kGrayRow && g_gray) swprintf_s(text, 32, L"%d%%", g_gray * 100 / kGraySteps);
            else wcscpy_s(text, 32, (i == kGrayRow ? false : i == kHazeRow ? g_haze : g_flip[i - 1]) ? L"On" : L"Off");
        }
}

static bool IsViewToggle(int32_t row) { return row != 0 && row != kGrayRow; } // the flips and heat haze: On/Off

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
        if (IsViewToggle(i)) { // only two values: no - and +, the value switches (user's wish)
            AddImage(menu, { left + 480 * u, y }, { 460 * u, height }, 1, kClickable, id + 1, selected, normal);
            g_viewValues[i] = AddText(menu, { left + 480 * u, y }, { 460 * u, height }, kPanel, 0, L"", kAlignCenter);
            continue;
        }
        AddText(menu, { left + 480 * u, y }, { 110 * u, height }, kClickable, id, L"-", kAlignCenter);
        AddImage(menu, { left + 600 * u, y }, { 220 * u, height }, 1, kClickable, id + 1, selected, normal);
        g_viewValues[i] = AddText(menu, { left + 600 * u, y }, { 220 * u, height }, kPanel, 0, L"", kAlignCenter);
        AddText(menu, { left + 830 * u, y }, { 110 * u, height }, kClickable, id + 2, L"+", kAlignCenter);
    }
    static const wchar_t *const notes[] = {
        L"Press OK on a value to switch it, or to reset the zoom.",
        L"With a flip, your character's directions follow the screen.",
        L"Zooming out can show the edges of a room, where nothing is drawn.",
        L"Heat haze needs the highest GFX Quality and also turns on Distort.",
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
    } else if (row == kGrayRow) { // OK: off or full
        const int32_t gray = column == 1 ? (g_gray ? 0 : kGraySteps) : column == 0 ? max(g_gray - 1, 0) : min(g_gray + 1, (int32_t)kGraySteps);
        done = gray != g_gray;
        g_gray = gray;
        ApplyGray(RenderContext());
    } else if (row == kHazeRow) {
        const bool on = column == 1 ? !g_haze : column == 2;
        done = on != g_haze;
        g_haze = on;
        if (on) LoadNoise();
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
    if (inRows && !IsViewToggle(row)) column = place % 3; // the toggles have only the middle; the column is kept
    if (direction <= kRight) {
        if (!inRows || IsViewToggle(row)) return false;
        column = (column + (direction == kRight ? 1 : 2)) % 3;
    } else row += direction == kUp ? -1 : 1;
    const int32_t at = row >= 0 && row < kViewRows && IsViewToggle(row) ? 1 : column;
    void *target = row >= 0 && row < kViewRows ? FindClickable(menu, kIdViewRows + row * 3 + at) : FindBackButton(menu);
    if (!target) return false;
    Select(menu, target);
    return true;
}
