// ---------------------------------------------------------------- hook installation
static const ModHook g_hooks[] = { // the moved instructions do not depend on their position
    { kOpenScreen,    5, { 0x44, 0x88, 0x4C, 0x24, 0x20 }, (void *)OpenScreenHook,    (void **)&g_openScreen },
    { kActivate,      5, { 0x48, 0x89, 0x5C, 0x24, 0x18 }, (void *)ActivateHook,      (void **)&g_activate },
    { kBack,          5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)BackHook,          (void **)&g_back },
    { kGetText,       5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)GetTextHook,       (void **)&g_getText },
    { kIsCheckbox,    5, { 0x48, 0x63, 0xC1, 0x48, 0x8D }, (void *)IsCheckboxHook,    (void **)&g_isCheckbox, kModHookReplace },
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
    { kDrawDistortCall, 5, { 0xE8, 0x35, 0x79, 0xF7, 0xFF }, (void *)DrawDistortionsHook, (void **)&g_drawDistortions },
    { kPostProcessCall, 5, { 0xE8, 0xEF, 0x28, 0xEC, 0xFF }, (void *)PostProcessHook,     (void **)&g_postProcess },
    { kDrawText,      7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)DrawTextHook,   (void **)&g_drawText },
    { kNewPrompt,     7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)NewPromptHook, (void **)&g_newPrompt },
    { kDrawPrompt,    7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x20 }, (void *)DrawPromptHook, (void **)&g_drawPrompt },
    { kLoadSceneRoom, 5, { 0x48, 0x89, 0x5C, 0x24, 0x20 }, (void *)LoadSceneRoomHook, (void **)&g_loadSceneRoom },
    { kFindInHeader,  5, { 0xE8, 0x62, 0xEE, 0xA6, 0xFF }, (void *)FindInHeaderHook,  (void **)&g_findChars },
    { kFindInBuilder, 5, { 0xE8, 0x27, 0xA7, 0xA6, 0xFF }, (void *)FindInBuilderHook, (void **)&g_findString },
    { kSaveSettings,  5, { 0x48, 0x89, 0x5C, 0x24, 0x08 }, (void *)SaveSettingsHook, (void **)&g_saveSettings },
    { kBuildHud,      7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10 }, (void *)BuildHudHook, (void **)&g_buildHud },
    { kDrawHud,       7, { 0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57 }, (void *)DrawHudHook, (void **)&g_drawHud },
    { kCashDisplay,   7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08 }, (void *)CashDisplayHook, (void **)&g_cashDisplay },
    { kTouchPickup,   7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18 }, (void *)TouchPickupHook, (void **)&g_touchPickup },
    { kSetMaxHp,      5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)SetMaxHpHook, (void **)&g_setMaxHp },
    { kEndShop,       7, { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x50, 0x10 }, (void *)EndShopHook, (void **)&g_endShop },
    { kPickAttack,    8, { 0x40, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x48 }, (void *)PickAttackHook, (void **)&g_pickAttack },
    { kScytheAerial,  5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)ScytheAerialHook, (void **)&g_scytheAerial },
    { kScytheGround,  6, { 0x49, 0x8B, 0xCF, 0xFF, 0x50, kOnGround }, (void *)ScytheGroundHook, (void **)&g_onGround },
    { kSpinEnd,       7, { 0x40, 0x55, 0x56, 0x57, 0x48, 0x8B, 0xEC }, (void *)SpinEndHook, (void **)&g_spinEnd },
    { kBladeAnimation, 7, { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54 }, (void *)BladeAnimationHook, (void **)&g_bladeAnimation },
    { kPickRandCall,  6, { 0xFF, 0x15, 0x82, 0x98, 0x65, 0x00 }, (void *)PickRandHook, (void **)&g_rand },
    { kPickItem,      5, { 0x48, 0x89, 0x5C, 0x24, 0x08 }, (void *)PickItemHook, (void **)&g_pickItem },
    { kLoadLevel,     5, { 0x48, 0x8B, 0xC4, 0x55, 0x53 }, (void *)LoadLevelHook, (void **)&g_loadLevel },
    { kRollReward,    5, { 0x48, 0x89, 0x5C, 0x24, 0x10 }, (void *)RollRewardHook, (void **)&g_rollReward },
    { kAddOffer,      5, { 0x40, 0x55, 0x53, 0x56, 0x57 }, (void *)AddOfferHook, (void **)&g_addOffer },
};
static const uint8_t kDeviceCheckBytes[4] = { 0x41, 0x83, 0xF9, 0x01 }; // changed in place by RunPlayerInput

static const char *Install() {
    g_base = g_host->gameBase;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(g_base + ((const IMAGE_DOS_HEADER *)g_base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != kExeTimestamp) return "This version of 30XX.exe is not supported";
    if (memcmp(At<void *>(kDeviceCheck), kDeviceCheckBytes, sizeof kDeviceCheckBytes))
        return "30XX.exe is already modified at a place the cheat menu needs";
    DWORD old; // RunPlayerInput writes there
    if (!VirtualProtect(At<void *>(kDeviceCheck), sizeof kDeviceCheckBytes, PAGE_EXECUTE_READWRITE, &old))
        return "The game code could not be changed in memory";
    if (const char *error = g_host->hook(g_mod, g_hooks, ARRAYSIZE(g_hooks))) return error;
    RedirectCrInstall();
    return nullptr;
}
