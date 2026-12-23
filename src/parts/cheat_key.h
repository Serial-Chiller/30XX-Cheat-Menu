// ---------------------------------------------------------------- the key that opens the cheat window
static bool KeyPressed(void *input, int32_t code) {
    if (code < 0) return false;
    const uint8_t *now = (uint8_t *)input + 0x28, *before = (uint8_t *)input + 0x128;
    return (now[code] & 0x80) && !(before[code] & 0x80);
}

static bool ButtonPressed(void *input, size_t controller, int32_t code) {
    uint8_t *first = Field<uint8_t *>(input, 0x228), *end = Field<uint8_t *>(input, 0x230);
    if (code < 0 || controller >= (size_t)(end - first) / 0xA0) return false;
    const uint8_t *now = first + controller * 0xA0 + 0x30, *before = now + 0x50;
    return now[code] && !before[code];
}

// If there is only one player, they may use every device, like in the game.
static bool PlayerKeyPressed(void *input, int32_t slot, bool onlyPlayer, int32_t code) {
    return (onlyPlayer || At<int32_t *>(kPlayerDevice)[slot] == 0) && KeyPressed(input, code);
}

static bool PlayerButtonPressed(void *input, int32_t slot, bool onlyPlayer, int32_t code) {
    if (!onlyPlayer) {
        const int32_t device = At<int32_t *>(kPlayerDevice)[slot];
        return device > 0 && ButtonPressed(input, (size_t)device - 1, code);
    }
    const size_t controllers = (size_t)(Field<uint8_t *>(input, 0x230) - Field<uint8_t *>(input, 0x228)) / 0xA0;
    for (size_t i = 0; i < controllers; ++i)
        if (ButtonPressed(input, i, code)) return true;
    return false;
}

static void *Input() {
    void *engine = *At<void **>(kEngine);
    return (*(void *(***)(void *))engine)[0x60 / 8](engine);
}

static int32_t LocalPlayers(uint8_t *(&local)[2]) {
    PointerList *players = At<PointerList *>(kPlayers);
    int32_t count = 0;
    for (uint8_t **p = players->begin; p != players->end && count < 2; ++p)
        if (*p && Field<uint8_t>(*p, 0xFC2)) local[count++] = *p;
    return count;
}
