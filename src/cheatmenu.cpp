// 30XX Cheat Menu - "Mod Cheat Menu.dll", loaded by the 30XX mod loader (dinput8.dll).
// Hooks the game's own menu code in memory through the loader (30xx_mod.h).
// No game file is changed. All addresses belong to the 30XX.exe build checked in Install().
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <utility>
#include <vector>
#include <intrin.h>
#include "../ModLoader/src/30xx_mod.h"
#include "augs.h"
#include "shadowrealm.h"
#include "enemies.h"

// The code is split by feature into src/parts; they form one translation unit, in this order.
#include "parts/addresses.h"
#include "parts/structures.h"
#include "parts/state.h"
#include "parts/settings_file.h"
#include "parts/settings_page.h"
#include "parts/enabled.h"
#include "parts/cheats.h"
#include "parts/shadow_realm.h"
#include "parts/freeze.h"
#include "parts/crash_reporter.h"
#include "parts/stats.h"
#include "parts/cheat_window.h"
#include "parts/aug_windows.h"
#include "parts/save_window.h"
#include "parts/object_window.h"
#include "parts/enemy_window.h"
#include "parts/upright_view.h"
#include "parts/viewport_window.h"
#include "parts/tape_window.h"
#include "parts/warp_window.h"
#include "parts/danger_window.h"
#include "parts/tweak_window.h"
#include "parts/navigation.h"
#include "parts/cheat_key.h"
#include "parts/coop.h"
#include "parts/controls_page.h"
#include "parts/clicks_and_texts.h"
#include "parts/install.h"
#include "parts/mod_entry.h"
