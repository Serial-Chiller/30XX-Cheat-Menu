// ---------------------------------------------------------------- Gameplay tweak "Upright view"
// While the only local player's gravity is inverted, the picture is flipped vertically, so the character never shows
// upside down. With "Flip vertically" from the View page on as well, the two cancel out: the character always shows
// upside down. SetMatrixHook applies it to the projection; texts in the world stay readable there (g_flippedNow).
// Local co-op (two or more local players): nothing. Up/down follow the screen as with "Flip vertically" (FlipDirections):
// the game reads them in world terms, also with inverted gravity (user: drop-through needed Up, the stick panned wrong).
static bool UprightViewFlip() {
    if (!g_enabled || !g_tweaks[kTweakUpright] || CheatsBlocked()) return false;
    const PointerList &players = *At<PointerList *>(kPlayers);
    uint8_t *local = nullptr;
    int32_t count = 0;
    for (uint8_t **p = players.begin; p != players.end; ++p)
        if (*p && Field<uint8_t>(*p, 0xFC2)) local = *p, ++count;
    return count == 1 && Field<uint8_t>(local, kGravityInverted) != 0;
}
