/* (mi-version) The custom character last chosen in a selector's slot: the reel opens on it, with its form and its
   costume, as the game does with its own fighters. It lives as long as the program, like the game's own cursors.
   Kept by the mod's name: a skin's number changes when mods are switched on or off. Included by both selectors,
   after their reel's tables and their ZWM_* (the duel's reel has one list per side, the team's one for both). */
extern int strcmp(const char *a, const char *b);
typedef struct ZwMemory {
    char mod[64];  /* "" none */
    s32 random;    /* 1 or 2: the reel's random entry was the one chosen */
    s32 costume;
} ZwMemory;
static s32 sZwMemAt[2] = {-1, -1}; /* the place in the reel the memory put the cursor on, -1 none */
static s32 sZwMemPick[2];          /* the form remembered of the warrior there */

static void PortZw_MemName(s32 skin, char *out) {
    static PortModInfo m;

    out[0] = 0;
    if (skin < 0 || skin >= Port_SkinCount()) {
        return;
    }
    Port_ModGetInfo(Port_SkinMod(skin), &m);
    memcpy(out, m.name, 64);
    out[63] = 0;
}

static void PortZw_MemStore(ZwMemory *mem, s32 skin, s32 random, s32 costume) {
    memset(mem, 0, sizeof(*mem));
    if (random) {
        mem->random = random;
    } else {
        PortZw_MemName(skin, mem->mod);
    }
    mem->costume = costume >= 0 && costume < 4 ? costume : 0;
}

/* The reel's cursor where the slot's memory says; at its start if there is none, or its mod is not there now. */
static void PortZw_MemOpen(s32 side, const ZwMemory *mem) {
    char name[64];
    s32 i, k;

    sZwRow[side] = 0;
    sZwCol[side] = 0;
    sZwPick[side] = 0;
    sZwMemAt[side] = -1;
    sZwMemPick[side] = 0;
    if (mem->random) {
        i = ZWM_COUNT(side) + mem->random - 1;
        if (i < ZWM_REEL(side)) {
            sZwMemAt[side] = i;
        }
    } else if (mem->mod[0] != 0) {
        for (i = 0; i < ZWM_COUNT(side) && sZwMemAt[side] < 0; i++) {
            for (k = 0; k < ZWM_FORMS(side, i) && k < 5; k++) {
                PortZw_MemName(ZWM_FORM(side, i, k), name);
                if (strcmp(name, mem->mod) == 0) {
                    sZwMemAt[side] = i;
                    sZwMemPick[side] = k;
                    break;
                }
            }
        }
    }
    if (sZwMemAt[side] >= 0) {
        sZwRow[side] = sZwMemAt[side] / 7;
        sZwCol[side] = sZwMemAt[side] % 7;
    }
}

/* The form the cursor starts on in the forms of the warrior at `at`. */
static s32 PortZw_MemForm(s32 side, s32 at) {
    return at == sZwMemAt[side] && at < ZWM_COUNT(side) && sZwMemPick[side] < ZWM_FORMS(side, at) ? sZwMemPick[side] : 0;
}

/* The costume the cursor starts on for what was chosen (skin -1: a random entry): the remembered one's, else 0. */
static s32 PortZw_MemCostume(const ZwMemory *mem, s32 skin, s32 random, s32 count) {
    char name[64];

    if (random) {
        return mem->random == random && mem->costume < count ? mem->costume : 0;
    }
    PortZw_MemName(skin, name);
    return name[0] != 0 && strcmp(name, mem->mod) == 0 && mem->costume < count ? mem->costume : 0;
}
