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

static const uintptr_t kInsertOption  = 0x1403EC760; // std::vector<Option>: insert into a NEW buffer (frees the old one)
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
static const uintptr_t kRenderGetInt  = 0x14025B650; // RenderContext_DX9 vtable +0xB8: (context, name, int *out), a shader value
static const uintptr_t kSideWipeCheck = 0x14050DEF5; // return address of the render's "SideWipeIn?": nonzero = scene into a texture, then "PostRender"
static const uintptr_t kDrawDistortCall = 0x140510A76; // the render's call of the next one, only with GFX quality 2
static const uintptr_t kDrawDistortions = 0x1404883B0; // queued distortions (lava's heat haze) into the distortion texture
static const uintptr_t kPostProcessCall = 0x140510AAC; // the render's call of the next one
static const uintptr_t kPostProcess   = 0x1403D33A0; // distortion (if the "Distort" option is on), bloom, final picture
static const uintptr_t kEffectQuad    = 0x14018D450; // a quad through a shader pass: (half size, middle, half size, pass, texture, its name)
static const uintptr_t kLoadTexture   = 0x140258050; // (manager, out shared_ptr, path, -1, 0), loads once and shares
static const uintptr_t kTextures      = 0x140A7C4B0; // the texture manager
static const uintptr_t kCameraEye     = 0x144DAA050; // float x, y of the world camera
static const uintptr_t kGfxQuality    = 0x144B6B038; // int32 option "GFX Quality"; only 2 draws distortions (inferred: the highest)
static const uintptr_t kDistortOption = 0x144B6B0AC; // uint8 option "Distort"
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

// Local co-op with 3 or 4 players: the game itself only ever builds a second player.
static const uintptr_t kNewPlayer     = 0x14048ABA0; // constructor of a player
static const uintptr_t kSetCharacter  = 0x1404A37A0; // these five: what the game does to player 2 when co-op starts
static const uintptr_t kPlayerSetupA  = 0x1404AC530;
static const uintptr_t kPlayerSetupB  = 0x1404C1070;
static const uintptr_t kPlayerSetupC  = 0x1404A6D00;
static const uintptr_t kPlayerSetupD  = 0x1404BF080;
static const uintptr_t kRemovePlayer  = 0x140579D00; // what the game does to player 2 before deleting it when co-op ends
static const uintptr_t kCopyPlayers   = 0x14014E5F0; // copies a std::vector<Player *>
static const uintptr_t kBuildHud      = 0x1405ED610; // builds the HUD; it has places for players[0] and players[1] only
static const uintptr_t kHud           = 0x144B685C0; // the HUD, beginning with its std::vector of elements
static const uintptr_t kDrawHud       = 0x1405F4960; // (hud, width, height, double time, players by value, int -1, int mode)
static const uintptr_t kClearHud      = 0x1405F4320; // deletes a HUD's elements and resets its values
static const uintptr_t kTouchPickup   = 0x14056CAB0; // (player, pickup): a player touches a pickup and maybe takes it
static const uintptr_t kItemCharacters = 0x144D89090; // std::map<int item, int character>*: character-specific items
static const uintptr_t kCashDisplay   = 0x1400DC5D0; // (layout 0x144DA3F60, Memoria, mode, ..., timer shown, seconds, ?)
static const uintptr_t kHudMatrices   = 0x1405F44E0; // (width, height): View, Projection and World for the HUD's pixels
static const uintptr_t kCoopCount     = 0x140964B88; // int32_t: players in local co-op; the run start compares it with
                                                     // the players whose +0x91 is set ("LB player count check failed")
static const uintptr_t kSaveSlots = 0x140A7C3C0; // int32_t[8]: 1 = requested, 2 = written in the next call
static const uintptr_t kSaveSettings  = 0x14057A0B0; // writes the files asked for with RequestSave, once per frame
static const uintptr_t kDeviceCheck   = 0x14053E2AB; // in-game input: "cmp r9d, 1": one local player follows any device
static const uintptr_t kLogFile       = 0x144B690C8; // the log's file; null: nothing is written to log.txt
static const uintptr_t kMouse         = 0x144D9B88C; // float[2], the in-game input adds the mouse's movement
static const uintptr_t kLocalCoop     = 0x140A7A210; // bool: local co-op is on
static const uintptr_t kScreenWidth   = 0x140964B6C; // uint32_t, in pixels
static const uintptr_t kHudState      = 0x144B6860C; // values the game resets before it builds the HUD again
static const uintptr_t kSetMaxHp      = 0x140594920; // (unit, int64_t hp, u8 boss, u8 exact): bosses get +50 % HP while
static const uintptr_t kRunPlayers    = 0x140964BA4; // this int32_t (players of the run, the game keeps it at 1 or 2) is 2
static const uintptr_t kEndShop       = 0x1402AD360; // places the rewards after a boss: a set for players[0], with two or
                                                     // more players a second one for players[1], 4 units higher
static const uintptr_t kRewardRolls   = 0x144B6D9C8; // std::vector<int32_t>: random numbers for rewards, used from the end
static const uintptr_t kRewardsGiven  = 0x140A7A2A0; // int32_t[20]: how often each kind of reward was offered
static const uintptr_t kSetOwner      = 0x140416820; // (pickup, player id): only that player may take it
static const uintptr_t kKillObject    = 0x1404877E0; // (object, double time): marks it dead, the game removes it later
static const uintptr_t kGameClock     = 0x140A7A0F8; // double
static const uintptr_t kPickAttack    = 0x140134420; // (boss): FakeNina (class 0xEA) picks its next attack. Nina in level 10;
                                                     // Devotion's End is the same class, built as tier 1 (+0x985 set)
static const uintptr_t kPickRandCall  = 0x1401344F0; // in it: "call [rand]" (6 bytes), rolls the attack: % 8, tier 1 % 6
static const uintptr_t kRandSlot      = 0x14078DD78; // the game's import slot of the C runtime's rand
static const uintptr_t kScytheAerial  = 0x1404F49D0; // (player): scythe used in mid-air (all characters); sets both
                                                     // animation names (+0x1BC8, +0x1BE8) to "scytheaerialintro"
static const uintptr_t kScytheGround  = 0x1404991BC; // in the attack chooser, scythe pressed: "mov rcx, r15;
                                                     // call [rax+0x70]" (OnGround); false -> start or extend the spin
static const uintptr_t kSpinEnd       = 0x1404F4AD0; // (player, cancel): ends the spin (outro). cancel = 1 also zeroes the
                                                     // start time: from 0x14047BB3B (an action/power starts) and 0x140536108
static const uintptr_t kSpinGroundStepReturn = 0x14053610D; // return address of that 0x140536108 call (ground step,
                                                     // in 0x14052BD00: every frame on the ground, jump and landing)
static const uintptr_t kBladeAnimation = 0x1404D8350; // (player, std::string *out, std::string *animation) -> out: the
                                                     // animation of the separate weapon sprite (+0xA98) for one of the
                                                     // player's; any "scythe...aerial..." gives the blade's intro
// The random items ("Shadow Realm" page). 0x1405FB190 sets up the item tables when the save file is loaded and ends
// with the list builder, which fills the lists the game rolls items from (shops, chests, rewards...).
static const uintptr_t kItemBlocked   = 0x144A8CAB0; // u8[item]: never rolled. Checked by every item picker and by the list
                                                     // builder; the game only writes it in 0x1405FB190 and the save loader
static const uintptr_t kItemAvailable = 0x144A8D2B0; // u8[item]: unlocked (in the save file). Meganut is always 0
static const uintptr_t kBuildItemLists = 0x1405FD6E0; // (): fills the lists below from the two tables
static const uintptr_t kItemLists     = 0x144DA9AE8; // std::vector<int32_t>[51], 0x18 bytes each, up to 0x144DA9F98;
static const uintptr_t kUnusedLists[2] = { 0x144DA9F50, 0x144DA9F68 }; // two of them that the builder never fills
static const uintptr_t kGeneralItems  = 0x144DA9B78; // one of them: the augs of normal runs
static const uintptr_t kPickItem      = 0x1405FEAA0; // (skip list, fixed roll?, roll, kind, ...): the common item picker
// Rewards (boss reward, Glory Zone, Fight Zone, Dally's Blessing): 0x1400E9310 (reward, category, roll, players,
// character 1, character 2) rolls the offer; 0x1400E74B0 (reward, item, slot, type) adds one item to the offer's list at
// reward +0x410 (entries 0x98 bytes, item id at +0) and leaves out item 0, so an empty pool gives an empty slot. For an
// item that may be offered only once it rolls a replacement: skip = Fatal Fury, Meganut, every item of the offer; it
// rolls again for as long as the result is already offered, with no limit. kRerollReturns: its two picker calls (kind 0x10).
static const uintptr_t kRollReward    = 0x1400E9310;
static const uintptr_t kAddOffer      = 0x1400E74B0;
// Power slots of a reward (placeholder 0xB5 in 0x1400E9310): one of Nina's eight powers at random, rolled again while
// 0x1400EC390(power) (its stage, 1-8) equals the stage at 0x140964B90; for Ace mapped by 0x1400EC180 (0xB8-0xBF), for
// Dally by 0x1400EC230 (0x265-0x26C). Then added with 0x1400E74B0 like any other item.
static const uintptr_t kPowerStage    = 0x1400EC390;
static const uintptr_t kCurrentStage  = 0x140964B90;
static const uintptr_t kRerollReturns[2] = { 0x1400E8814, 0x1400E8AF9 };
static const uintptr_t kOfferedCount  = 0x144A95AD0; // u32[item]: times offered in this run (the pickers prefer the least)
static const uintptr_t kOfferUnique   = 0x144A91AD0; // u8[item]: offered at most once
static const uintptr_t kOfferMax      = 0x144A90AD0; // s16[item]: offered at most this often (0 = no limit)
static const uintptr_t kLoadLevel     = 0x140292330; // builds a level (also the HQ): rolls its rooms, shop and rewards
static const uintptr_t kRedBox        = 0x144DAE7D0; // Entropy page's red condition box (img/UI/menu_e/conditionBox_red.png)
static const uintptr_t kRedBoxGlow    = 0x144DAE7E0; // the same, selected (glowConditionBox_red.png)

static const uintptr_t kMenu          = 0x144B67700;
static const uintptr_t kMenuClock     = 0x140A7A220; // double
static const uintptr_t kOptions       = 0x144B6AD00; // options object
static const uintptr_t kPlayers       = 0x144B67540; // std::vector<Player *>
static const uintptr_t kPlayerDevice  = 0x144B6B078; // int[2]: 0 keyboard, n = controller n (options object +0x378)
static const uintptr_t kChosenDevice  = 0x144B6B160; // int[2]: the same as shown on the controls pages (options +0x460)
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
