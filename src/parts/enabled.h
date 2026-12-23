// ---------------------------------------------------------------- switched on or off on the loader's "Mods" page
static void ApplyShadowRealm();
static void SetEnabled(bool enabled) { // the loader saves it
    if (g_enabled == enabled) return;
    g_enabled = enabled;
    ApplyShadowRealm();
}
