// ---------------------------------------------------------------- redirecting code of 30XX.exe, shared by all mods
// In the exe only a 5-byte jump or call to a relay near it. The relay jumps to the last detour; each detour gets the
// one before it as its original, the first one the moved instructions (trampoline) or what the call used to call.
struct Site {
    uintptr_t address;
    uint8_t length;
    uint8_t bytes[15];            // the game's own
    uint8_t *target;              // the relay's 8-byte destination
    void *original;
    std::vector<void *> detours;  // in the order of loading
};
static std::vector<Site> g_sites;
static uint8_t *g_code, *g_codeEnd; // free space for relays and trampolines
enum { kCodeSize = 0x10000, kSiteSize = 64 };

static bool IsVirtualCall(const ModHook &h) { // mov rcx, reg; call [rax+x]
    return h.length == 6 && (h.bytes[0] == 0x48 || h.bytes[0] == 0x49) && h.bytes[1] == 0x8B && (h.bytes[2] & 0xF8) == 0xC8 &&
           h.bytes[3] == 0xFF && h.bytes[4] == 0x50;
}
static bool IsImportCall(const ModHook &h) { return h.length == 6 && h.bytes[0] == 0xFF && h.bytes[1] == 0x15; }
static bool IsCall(const ModHook &h) { return h.bytes[0] == 0xE8 || IsImportCall(h) || IsVirtualCall(h); }

static Site *FindSite(uintptr_t address) {
    for (Site &s : g_sites)
        if (s.address == address) return &s;
    return nullptr;
}

static uint8_t *AllocateNear(uintptr_t base) { // within reach of a 32-bit relative jump
    for (uintptr_t distance = 0x10000; distance < 0x70000000; distance += 0x10000)
        if (base > distance)
            if (void *p = VirtualAlloc((void *)(base - distance), kCodeSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READ))
                return (uint8_t *)p;
    return nullptr;
}

static uint8_t *WriteAbsoluteJump(uint8_t *p, const void *target) { // jmp qword ptr [rip+0]
    static const uint8_t opcode[6] = { 0xFF, 0x25, 0, 0, 0, 0 };
    memcpy(p, opcode, 6);
    memcpy(p + 6, &target, 8);
    return p + 14;
}

static const char *HookError(uintptr_t address, const char *text) {
    static char message[200];
    sprintf_s(message, "%s (at %llX)", text, (unsigned long long)address);
    return message;
}

static const char *CheckHook(const ModHook *hooks, uint32_t i, size_t imageSize) {
    const ModHook &h = hooks[i];
    if (!h.detour || h.length < 5 || h.length > sizeof h.bytes || (h.bytes[0] == 0xE8 && h.length != 5) ||
        h.address < kPreferredBase || h.address + h.length > kPreferredBase + imageSize)
        return HookError(h.address, "Invalid hook");
    auto overlaps = [&](uintptr_t address, uint32_t length) { return h.address < address + length && address < h.address + h.length; };
    for (uint32_t k = 0; k < i; ++k)
        if (overlaps(hooks[k].address, hooks[k].length)) return HookError(h.address, "The mod hooks the same place twice");
    if (const Site *s = FindSite(h.address)) {
        if (memcmp(s->bytes, h.bytes, min(s->length, h.length))) return HookError(h.address, "30XX.exe has different code there");
        for (void *detour : s->detours)
            if (detour == h.detour) return HookError(h.address, "The mod hooks the same place twice");
        return nullptr;
    }
    for (const Site &s : g_sites)
        if (overlaps(s.address, s.length)) return HookError(h.address, "Another mod already changed code right next to it");
    if (memcmp(At<void *>(h.address), h.bytes, h.length)) return HookError(h.address, "30XX.exe has different code there");
    return nullptr;
}

static void AddSite(const ModHook &h) { // the memory is writable
    uint8_t *const code = At<uint8_t *>(h.address), *const relay = g_code;
    uint8_t *p = relay;
    Site s = {};
    s.address = h.address;
    s.length = h.length;
    memcpy(s.bytes, h.bytes, h.length);
    if (IsVirtualCall(h)) p = (uint8_t *)memcpy(p, h.bytes, 3) + 3; // the mov, displaced by the call
    s.target = p + 6;
    p = WriteAbsoluteJump(p, h.detour);
    if (IsVirtualCall(h)) { // mov rax, [rcx]; jmp [rax+x]
        const uint8_t thunk[6] = { 0x48, 0x8B, 0x01, 0xFF, 0x60, h.bytes[5] };
        s.original = memcpy(p, thunk, sizeof thunk);
    } else if (IsImportCall(h)) { // jmp [the same import]
        int32_t offset;
        memcpy(&offset, h.bytes + 2, 4);
        offset = (int32_t)(code + 6 + offset - (p + 6));
        p[0] = 0xFF, p[1] = 0x25;
        memcpy(p + 2, &offset, 4);
        s.original = p;
    } else if (h.bytes[0] == 0xE8) {
        int32_t offset;
        memcpy(&offset, h.bytes + 1, 4);
        s.original = code + 5 + offset;
    } else if (!(h.flags & kModHookReplace)) {
        s.original = p;
        memcpy(p, h.bytes, h.length);
        WriteAbsoluteJump(p + h.length, code + h.length);
    }
    g_code += kSiteSize;
    if (h.original) *h.original = s.original;
    s.detours.push_back(h.detour);
    g_sites.push_back(s);

    const int32_t offset = (int32_t)(relay - (code + 5));
    code[0] = IsCall(h) ? 0xE8 : 0xE9; // a call stays a call
    memcpy(code + 1, &offset, 4);
    if (IsCall(h)) memset(code + 5, 0x90, h.length - 5);
}

static const char *HookAll(Mod *, const ModHook *hooks, uint32_t count) {
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(g_base + ((const IMAGE_DOS_HEADER *)g_base)->e_lfanew);
    for (uint32_t i = 0; i < count; ++i)
        if (const char *error = CheckHook(hooks, i, nt->OptionalHeader.SizeOfImage)) return error;
    if (count > kCodeSize / kSiteSize) return "Too many hooks at once";
    if (!g_code || (size_t)(g_codeEnd - g_code) < (size_t)count * kSiteSize) {
        uint8_t *region = AllocateNear(g_base);
        if (!region) return "No memory available near the game code";
        g_code = region, g_codeEnd = region + kCodeSize;
    }
    // Everything writable first, so that nothing is left half done.
    struct Range { void *start; size_t size; DWORD old; };
    std::vector<Range> ranges = { { g_code, count * (size_t)kSiteSize, 0 } };
    for (uint32_t i = 0; i < count; ++i) {
        if (const Site *s = FindSite(hooks[i].address)) ranges.push_back({ s->target, 8, 0 });
        else ranges.push_back({ At<void *>(hooks[i].address), hooks[i].length, 0 });
    }
    size_t open = 0;
    while (open < ranges.size() && VirtualProtect(ranges[open].start, ranges[open].size, PAGE_EXECUTE_READWRITE, &ranges[open].old)) ++open;
    const bool writable = open == ranges.size();
    if (writable)
        for (uint32_t i = 0; i < count; ++i) {
            const ModHook &h = hooks[i];
            Site *s = FindSite(h.address);
            if (!s) {
                AddSite(h);
                continue;
            }
            if (h.original) *h.original = s->detours.back();
            memcpy(s->target, &h.detour, 8);
            s->detours.push_back(h.detour);
        }
    while (open) { // backwards: several may lie in the same page
        --open;
        DWORD ignored;
        VirtualProtect(ranges[open].start, ranges[open].size, ranges[open].old, &ignored);
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    return writable ? nullptr : "The game code could not be changed in memory";
}
