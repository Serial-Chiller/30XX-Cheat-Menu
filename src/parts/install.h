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
    { kRenderGetInt,  6, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20 }, (void *)RenderGetIntHook, (void **)&g_renderGetInt },
    { kDrawDistortCall, 5, { 0xE8, 0x35, 0x79, 0xF7, 0xFF }, (void *)DrawDistortionsHook, nullptr },
    { kPostProcessCall, 5, { 0xE8, 0xEF, 0x28, 0xEC, 0xFF }, (void *)PostProcessHook,     nullptr },
    { kDrawText,      7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)DrawTextHook,   (void **)&g_drawText },
    { kNewPrompt,     7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)NewPromptHook, (void **)&g_newPrompt },
    { kDrawPrompt,    7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)DrawPromptHook, (void **)&g_drawPrompt },
    { kLoadSceneRoom, 5, { 0x48, 0x89, 0x5C, 0x24, 0x20 }, (void *)LoadSceneRoomHook, (void **)&g_loadSceneRoom },
    { kFindInHeader,  5, { 0xE8, 0x62, 0xEE, 0xA6, 0xFF }, (void *)FindInHeaderHook,  nullptr },
    { kFindInBuilder, 5, { 0xE8, 0x27, 0xA7, 0xA6, 0xFF }, (void *)FindInBuilderHook, nullptr },
    { kSaveSettings,  5, { 0x48, 0x89, 0x5C, 0x24, 0x08 }, (void *)SaveSettingsHook, (void **)&g_saveSettings },
    { kBuildHud,      7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10 }, (void *)BuildHudHook, (void **)&g_buildHud },
    { kDrawHud,       7, { 0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57 }, (void *)DrawHudHook, (void **)&g_drawHud },
    { kCashDisplay,   7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)CashDisplayHook, (void **)&g_cashDisplay },
    { kTouchPickup,   7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18 }, (void *)TouchPickupHook, (void **)&g_touchPickup },
    { kSetMaxHp,      5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)SetMaxHpHook, (void **)&g_setMaxHp },
    { kEndShop,       7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x50, 0x10 }, (void *)EndShopHook, (void **)&g_endShop },
    { kPickAttack,    8, { 0x40, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x48 }, (void *)PickAttackHook, (void **)&g_pickAttack },
    { kScytheAerial,  5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)ScytheAerialHook, (void **)&g_scytheAerial },
    { kScytheGround,  6, { 0x49, 0x8B, 0xCF, 0xFF, 0x50, kOnGround }, (void *)ScytheGroundHook, nullptr }, // "call rel32; nop"
    { kSpinEnd,       7, { 0x40, 0x55, 0x56, 0x57, 0x48, 0x8B, 0xEC }, (void *)SpinEndHook, (void **)&g_spinEnd },
    { kBladeAnimation, 7, { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54 }, (void *)BladeAnimationHook, (void **)&g_bladeAnimation },
    { kPickRandCall,  6, { 0xFF, 0x15, 0x82, 0x98, 0x65, 0x00 }, (void *)PickRandHook, nullptr }, // becomes "call rel32; nop"
    { kPickItem,      5, { 0x48, 0x89, 0x5C, 0x24, 0x08 }, (void *)PickItemHook, (void **)&g_pickItem },
    { kLoadLevel,     5, { 0x48, 0x8B, 0xC4, 0x55, 0x53 }, (void *)LoadLevelHook, (void **)&g_loadLevel },
    { kRollReward,    5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)RollRewardHook, (void **)&g_rollReward },
    { kAddOffer,      5, { 0x40, 0x55, 0x53, 0x56, 0x57 }, (void *)AddOfferHook, (void **)&g_addOffer },
};
// A replaced call: E8 rel32, or FF 15 (call through an import slot), which becomes E8 rel32 and a NOP, or a virtual call
// on the player "mov rcx, r15; call [rax+xx]" (6 bytes), whose relay puts r15 into rcx before jumping to the detour.
static bool IsPlayerCall(const Hook &h) { return !memcmp(h.original, "\x49\x8B\xCF\xFF\x50", 5) && h.length == 6; }
static bool IsCallHook(const Hook &h) {
    return h.original[0] == 0xE8 || (h.original[0] == 0xFF && h.original[1] == 0x15) || IsPlayerCall(h);
}
static const uint8_t kDeviceCheckBytes[4] = { 0x41, 0x83, 0xF9, 0x01 }; // changed in place by RunPlayerInput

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
    if (memcmp(At<void *>(kDeviceCheck), kDeviceCheckBytes, sizeof kDeviceCheckBytes))
        return "30XX.exe is already modified at a place the cheat menu needs.";

    uint8_t *page = AllocateNear(base), *p = page;
    if (!page) return "No memory available near the game code.";
    uint8_t *relay[ARRAYSIZE(g_hooks)];
    for (size_t i = 0; i < ARRAYSIZE(g_hooks); ++i) {
        const Hook &h = g_hooks[i];
        relay[i] = p;
        if (IsPlayerCall(h)) p = (uint8_t *)memcpy(p, h.original, 3) + 3; // mov rcx, r15
        p = WriteAbsoluteJump(p, h.detour);
        if (!h.trampoline) continue;
        *h.trampoline = p;
        memcpy(p, h.original, h.length);
        p = WriteAbsoluteJump(p + h.length, At<uint8_t *>(h.address) + h.length);
    }
    DWORD old;
    if (!VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old))
        return "The hook code could not be made executable.";
    if (!VirtualProtect(At<void *>(kDeviceCheck), sizeof kDeviceCheckBytes, PAGE_EXECUTE_READWRITE, &old))
        return "The game code could not be changed in memory.";
    for (size_t i = 0; i < ARRAYSIZE(g_hooks); ++i) {
        uint8_t *target = At<uint8_t *>(g_hooks[i].address);
        const bool call = IsCallHook(g_hooks[i]);
        if (!VirtualProtect(target, g_hooks[i].length, PAGE_EXECUTE_READWRITE, &old))
            return "The game code could not be changed in memory.";
        int32_t offset = (int32_t)(relay[i] - (target + 5));
        target[0] = call ? 0xE8 : 0xE9; // a call stays a call
        memcpy(target + 1, &offset, 4);
        if (call) memset(target + 5, 0x90, g_hooks[i].length - 5); // the rest of a longer call; jumps keep their moved bytes
        VirtualProtect(target, g_hooks[i].length, old, &old);
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    RedirectCrInstall();
    return nullptr;
}
