/* Z Warriors in the native Team/DP selector. Included only in the PC port. */
#include "menu/port_mods.h"
/* PC: the costume code of a side that picked a new fighter from the mod grid (square), 0 = it did not. */
static s32 sTeamSkin[2];

/* Z Warriors' custom characters in the reel, seven to a row, up and down for more; one with
   forms opens into them (its base first). Warriors that are only another's form are not listed apart. */
#define PORT_ST_ZW 0x40     /* (a side's state: in the custom characters' reel) */
#define PORT_ST_ZWFORM 0x41 /* (in one's forms) */
#include "../../port/include/zw_limits.h"
#define PORT_ZW_MAX PORT_ZW_ROSTER_LIMIT
extern s32 PortZw_ListWarriors(s32 *out, s32 max);
extern s32 Port_SkinIsWarrior(s32 skin);
extern s32 Port_SkinChara(s32 skin);
static s32 TeamSel_IsRealChara(s32 id);
extern s32 Port_SkinForms(s32 skin, s32 *out);
extern s32 Port_ZwCustomChip(void *out, s32 max);
extern s32 Port_ModChip(s32 i, void *out, s32 max);
extern s32 Port_ModChipReel(s32 i, void *out, s32 max);
extern s32 Port_SkinCostumes(s32 skin);
static s32 sZwSel[2] = {-1, -1}; /* the warrior chosen in the reel (its capsules and costume next), -1 none */
static s32 sZwFrom[2], sZwClip[2]; /* (the reel's state and clip to go back to)) */
static s32 sZwSkin[PORT_ZW_MAX];      /* each listed warrior's skin */
static s32 sZwForm[PORT_ZW_MAX][5];   /* its forms' skins, its own first */
static s32 sZwForms[PORT_ZW_MAX];
static s32 sZwCount;
static u8 *sZwChip[PORT_ZW_MAX + 1];  /* chips: each warrior's (by its place), the last the tile's */
static u8 sZwChipTried[PORT_ZW_MAX];
static s32 sZwRow[2], sZwCol[2], sZwPick[2];
#define TS_ZW 0x100 /* the CUSTOM tile's cell, as the duel's MCHR_ZW */
static s32 sZwFamily[PORT_ZW_MAX];  /* by skin: the lowest skin of its family of transformations */
static s32 sZwChipCode[2][2][7];    /* the costume code behind each of the reel's chips (0 one of the game's) */

/* (mi-version) The reel ends with two random entries (offline): one draws from the game's fighters and the custom ones,
   the next from the custom ones alone. */
static s32 sZwRandom[2]; /* the one the side chose, 1 or 2 (its capsules and costume next), 0 neither */
static u16 sZwRandomName[2][24];

static s32 PortZw_ReelCount(void) {
    extern int Port_NetSession(void), Port_TagNetwork(void);

    return sZwCount > 0 && !Port_NetSession() && !Port_TagNetwork() && !sTagSelectActive ? sZwCount + 2 : sZwCount;
}

static void PortZw_ChipCode(s32 side, s32 i, s32 code) {
    sZwChipCode[side][1][i] = sZwChipCode[side][0][i];
    sZwChipCode[side][0][i] = code;
}

static s32 PortZw_Family(s32 skin) {
    return skin >= 0 && skin < PORT_ZW_MAX ? sZwFamily[skin] : skin;
}

static void PortZw_SelFree(void) {
    s32 i;

    for (i = 0; i <= PORT_ZW_MAX; i++) {
        if (sZwChip[i] != NULL) Heap_Free(sZwChip[i]);
        sZwChip[i] = NULL;
    }
    memset(sZwChipTried, 0, sizeof(sZwChipTried));
}

static void PortZw_SelLoad(void) {
    s32 i;

    extern int Port_SkinFamily(int skin);

    PortZw_SelFree();
    sZwCount = PortZw_ListWarriors(sZwSkin, PORT_ZW_MAX);
    for (i = 0; i < PORT_ZW_MAX; i++) {
        sZwFamily[i] = i < Port_SkinCount() ? Port_SkinFamily(i) : i;
    }
    for (i = 0; i < sZwCount; i++) {
        sZwForm[i][0] = sZwSkin[i];
        sZwForms[i] = 1 + Port_SkinForms(sZwSkin[i], &sZwForm[i][1]);
    }
    {
        u8 *res = Heap_Alloc(0x1600, 0x40, 0, 2);

        if (res != NULL && Port_ZwCustomChip(res, 0x1600) > 0) {
            Res_RelocateOffsets((void *)&res, res, res);
            sZwChip[PORT_ZW_MAX] = res;
        } else if (res != NULL) {
            Heap_Free(res);
        }
    }
}


#define PORT_ZW_GRID_MAX (((TS_CELL_MAX + 6) / 7 + (PORT_ZW_MAX + 6) / 7) * 7)
static TsCell sZwGrid[2][PORT_ZW_GRID_MAX];
static s32 sZwGridPick[2][PORT_ZW_GRID_MAX];

/* Fill only the X cells in/after the existing password row, never a native
   fighter or the password button. Extra rows use the same seven-slot reel. */
static void PortZw_GridLoad(s32 side) {
    s32 c, first=-1, n=gTeamSel->cellCount[side], pick=0;
    memset(sZwGrid[side],0,sizeof(sZwGrid[side]));
    for(c=0;c<PORT_ZW_GRID_MAX;c++) { sZwGridPick[side][c]=-1;sZwGrid[side][c].id=TS_EMPTY; }
    if (sZwCount == 0 || n < 1 || n > TS_CELL_MAX) return;
    memcpy(sZwGrid[side],gTeamSel->cells[side],n*sizeof(TsCell));
    if(!sTagSelectActive) { /* (mi-version) one CUSTOM tile that opens the reel, where the duel has it */
        for(c=0;c<n && sZwGrid[side][c].id!=TS_EMPTY;c++);
        if(c>=PORT_ZW_GRID_MAX)return;
        sZwGrid[side][c].id=TS_ZW;
        sZwGrid[side][c].formCount=0;
        gTeamSel->cells[side]=sZwGrid[side];
        gTeamSel->cellCount[side]=c>=n?(c/7+1)*7:n;
        return;
    }
    for(c=0;c<n;c++)if(sZwGrid[side][c].id==TS_CUSTOM)first=c+1;
    if(first<0)first=n;
    for(c=first;pick<sZwCount && c<PORT_ZW_GRID_MAX;c++) {
        if(sZwGrid[side][c].id!=TS_EMPTY)continue;
        sZwGrid[side][c].id=Port_SkinChara(sZwSkin[pick]);
        sZwGrid[side][c].formCount=0;
        sZwGridPick[side][c]=pick++;
        if(c>=n)n=(c/7+1)*7;
    }
    gTeamSel->cells[side]=sZwGrid[side];
    gTeamSel->cellCount[side]=n;
}
static s32 PortZw_GridAt(s32 side,s32 cell) {
    return cell>=0 && cell<gTeamSel->cellCount[side]?sZwGridPick[side][cell]:-1;
}
static s32 PortZw_GridPick(s32 side) {
    return PortZw_GridAt(side,gTeamSel->side[side]->member[gTeamSel->side[side]->cur].row*7+gTeamSel->side[side]->member[gTeamSel->side[side]->cur].col);
}

/* A skin's chip in the reel (NULL: its fighter's). */
static u8 *PortZw_ChipTex(s32 skin) {
    u8 *res;

    if (skin < 0 || skin >= PORT_ZW_MAX) return NULL;
    if (!sZwChipTried[skin]) {
        sZwChipTried[skin] = 1;
        res = Heap_Alloc(0x1600, 0x40, 0, 2);
        if (res != NULL && Port_ModChipReel(Port_SkinMod(skin), res, 0x1600) > 0) {
            Res_RelocateOffsets((void *)&res, res, res);
            sZwChip[skin] = res;
        } else if (res != NULL) {
            Heap_Free(res);
        }
    }
    return sZwChip[skin] != NULL ? ((MTexRes *)sZwChip[skin])->tex : NULL;
}

/* The reel's seven chips: a row of the custom characters (forms 0), or the forms of the one under the cursor (1). */
static void PortZw_SetChips(s32 side, s32 forms) {
    s32 slot[7] = { 8, 11, 12, 13, 14, 15, 16 };
    s32 i, at = sZwRow[side] * 7 + sZwCol[side];

    for (i = 0; i < 7; i++) {
        s32 skin = -1, id = TS_EMPTY;
        MTexRes *res;
        u8 *t;

        if (forms) {
            if (at < sZwCount && i < sZwForms[at]) {
                skin = sZwForm[at][i];
            }
        } else if (sZwRow[side] * 7 + i < sZwCount) {
            skin = sZwSkin[sZwRow[side] * 7 + i];
        } else if (sZwRow[side] * 7 + i < PortZw_ReelCount()) {
            id = TS_RANDOM;
        }
        if (skin >= 0) {
            id = Port_SkinChara(skin);
            id = TeamSel_IsRealChara(id) && id < 250 ? id : 0;
        }
        gTeamSel->side[side]->chip[1][i] = gTeamSel->side[side]->chip[0][i];
        gTeamSel->side[side]->chip[0][i] = id;
        PortZw_ChipCode(side, i, skin >= 0 ? PORT_SKIN_CODE(skin, 0) : 0);
        res = (MTexRes *)MPACK_AT(gTeamSel->chipPack, id + 1);
        t = skin >= 0 ? PortZw_ChipTex(skin) : NULL;
        gTeamSel->sideTex[side][18 + i] = gTeamSel->sideTex[side][slot[i]];
        if (skin < 0 && !forms && sZwRow[side] * 7 + i == sZwCount + 1 && id == TS_RANDOM && sZwChip[PORT_ZW_MAX] != NULL) {
            t = ((MTexRes *)sZwChip[PORT_ZW_MAX])->tex; /* (the custom ones' random: the CUSTOM tile's picture) */
        }
        if (skin >= 0 && t == NULL) {
            res = (MTexRes *)MPACK_AT(gTeamSel->chipPack, TS_CUSTOM + 1);
        }
        gTeamSel->sideTex[side][slot[i]] = t != NULL ? t : res->tex;
    }
}

/* The cursor's warrior (or form) on the portrait and the names. */
static void PortZw_Hover(s32 side, s32 forms) {
    s32 at = sZwRow[side] * 7 + sZwCol[side];
    s32 skin;

    sZwRandom[side] = 0;
    if (at >= PortZw_ReelCount()) {
        return;
    }
    if (at >= sZwCount) { /* (a random entry) */
        sTeamSkin[side] = 0;
        gTeamSel->side[side]->chara = TS_RANDOM;
        TeamSel_RequestFace(side);
        return;
    }
    skin = forms ? sZwForm[at][sZwPick[side] < sZwForms[at] ? sZwPick[side] : 0] : sZwSkin[at];
    sTeamSkin[side] = PORT_SKIN_CODE(skin, 0);
    gTeamSel->side[side]->chara = gTeamSel->side[side]->chip[0][forms ? sZwPick[side] : sZwCol[side]];
    TeamSel_RequestFace(side);
}

extern s32 TeamSel_FitsDp(s32,s32);
extern s32 TeamSel_FitsDpCode(s32,s32,s32);
extern s32 TeamSel_IsCharaFree(s32,s32);
extern s32 TeamSel_IsSkinFree(s32,s32,s32);
static s32 TeamSel_RandomEligible(s32 side, s32 chara);

/* A custom character's costume picked: its portrait is loaded again only if that costume's file is another one. */
static void PortZw_CostumeFace(s32 side, s32 color) {
    s32 before = Port_SkinFile(gTeamSel->side[side]->chara, sTeamSkin[side], 10, 0);

    sTeamSkin[side] = PORT_SKIN_CODE(sZwSel[side], color);
    if (Port_SkinFile(gTeamSel->side[side]->chara, sTeamSkin[side], 10, 0) != before) {
        TeamSel_RequestFace(side);
    }
}

/* Whether the side can still take this custom character (its team, and its points in a DP battle). */
static s32 PortZw_Eligible(s32 side, s32 skin) {
    s32 chara = Port_SkinChara(skin);

    return TeamSel_IsSkinFree(side, PORT_SKIN_CODE(skin, 0), chara) && TeamSel_FitsDpCode(side, PORT_SKIN_CODE(skin, 0), chara);
}

/* The random entry confirmed: draws one of all the fighters the team can take. A custom one goes to sZwSel, as if
   chosen in the reel; one of the game's is left for its own random cell's code. 0 there is none. */
static s32 PortZw_RollRandom(s32 side) {
    extern s32 ChrGrid_RandomCount(const void *, s32, s32, s32 (*)(s32, s32));
    extern int Port_RosterRoll(int count);
    TsMember *m = &gTeamSel->side[side]->member[gTeamSel->side[side]->cur];
    s32 i, k, pick, mods = 0;
    s32 stock = sZwRandom[side] == 2 ? 0 : ChrGrid_RandomCount(gTeamSel->cells[side], gTeamSel->masterCount[side], side, TeamSel_RandomEligible);

    for (i = 0; i < sZwCount; i++) {
        for (k = 0; k < sZwForms[i]; k++) {
            mods += PortZw_Eligible(side, sZwForm[i][k]);
        }
    }
    if (mods + stock <= 0) {
        return 0;
    }
    pick = Port_RosterRoll(mods + stock);
    for (i = 0; i < sZwCount; i++) {
        for (k = 0; k < sZwForms[i]; k++) {
            if (PortZw_Eligible(side, sZwForm[i][k]) && pick-- == 0) {
                sZwSel[side] = sZwForm[i][k];
                if (m->color >= Port_SkinCostumes(sZwSel[side])) {
                    m->color = 0;
                }
                return 1;
            }
        }
    }
    return 1;
}

static void PortZw_GridChoose(s32 side,s32 at) {
    s32 skin=sZwSkin[at];
    sZwRow[side]=at/7;
    sZwCol[side]=at%7;
    sZwPick[side]=0;
    if(sZwForms[at]>1) {
        Flash_GotoLabel(&gTeamSel->flash[side+3],"fl_form",1);
        gTeamSel->side[side]->mask=1;
        gTeamSel->side[side]->member[gTeamSel->side[side]->cur].form=0;
        TeamSel_ClipGoto(side+3,side,TEAMSEL_CLIP_CHIP,"fl_off_start");
        TeamSel_ClipGoto(side+3,side,TEAMSEL_CLIP_FORM_CHIP,"fl_on_start");
        PortZw_SetChips(side,1);PortZw_Hover(side,1);
        gTeamSel->side[side]->state=PORT_ST_ZWFORM;
        Snd_PlaySe(2,0x29);
    } else {
        if(!TeamSel_FitsDp(side,gTeamSel->side[side]->chara) || !TeamSel_IsCharaFree(side,gTeamSel->side[side]->chara)){Snd_PlaySe(1,7);return;}
        sZwSel[side]=skin;sZwFrom[side]=TEAMSEL_ST_GRID;sZwClip[side]=TEAMSEL_CLIP_CHIP;
        gTeamSel->side[side]->flags &= ~(TEAMSEL_SIDE_FORM|TEAMSEL_SIDE_CUSTOM);
        Flash_GotoLabel(&gTeamSel->flash[side+5],"fl_custom_in",1);
        TeamSel_ClipGoto(side+3,side,TEAMSEL_CLIP_CHIP,"fl_ok");
        gTeamSel->plateCount[side]=gTeamSel->battleType==2?1:4;
        if(gTeamSel->side[side]->member[gTeamSel->side[side]->cur].plate>=gTeamSel->plateCount[side])gTeamSel->side[side]->member[gTeamSel->side[side]->cur].plate=0;
        TeamSel_ClipGoto(side+5,side,TEAMSEL_CLIP_CUSTOM_PLATE,"fl_on_start");
        gTeamSel->colorCount[side]=Port_SkinCostumes(skin);gTeamSel->side[side]->member[gTeamSel->side[side]->cur].color=0;
        gTeamSel->side[side]->state=TEAMSEL_ST_PLATE;Snd_PlaySe(1,1);
    }
}

#define ZWM_COUNT(side) sZwCount
#define ZWM_REEL(side) PortZw_ReelCount()
#define ZWM_FORMS(side, i) sZwForms[i]
#define ZWM_FORM(side, i, k) sZwForm[i][k]
#include "port_zw_memory.inc"
/* Each slot's last custom character: as chosen in this visit, and as the last battle left them (gTsProgress's twin). */
static ZwMemory sZwMem[2][TS_MEMBER_MAX], sZwMemSaved[2][TS_MEMBER_MAX];

/* Whether what a side looks at (or chose) is the random entry of the custom characters, and its name lines. */
static s32 PortZw_OnModsRandom(s32 side) {
    return sZwRandom[side] == 2 || (gTeamSel->side[side]->state == PORT_ST_ZW && PortZw_ReelCount() > sZwCount + 1 &&
                                    sZwRow[side] * 7 + sZwCol[side] == sZwCount + 1);
}

static u16 *PortZw_ModsRandomName(s32 which) {
    static char *say[2] = {"Random", "Custom Characters"};
    u16 *dst = sZwRandomName[which & 1];
    char *src = say[which & 1];
    s32 n = 0;

    if (gTeamSel->nameText != NULL && *(u16 *)MPACK_AT(gTeamSel->nameText, 1) == 0xFEFF) {
        dst[n++] = 0xFEFF;
    }
    for (; *src != 0 && n < 23; src++) {
        dst[n++] = (u8)*src;
    }
    dst[n] = 0;
    return dst;
}

/* The number of custom characters in a row of the reel. */
static s32 PortZw_RowLen(s32 row) {
    s32 n = PortZw_ReelCount() - row * 7;

    return n < 0 ? 0 : n > 7 ? 7 : n;
}

static s32 PortZw_TeamCode(s32 side) {
    TeamSelSide *sd=gTeamSel->side[side];
    if(sd->state==TEAMSEL_ST_TEAM || sd->state==TEAMSEL_ST_DONE || (gTeamSel->flags & TEAMSEL_STAGE)) {
        s32 member=sd->cur==TS_CUR_MENU?0:sd->cur;
        return member<sd->memberCount?sd->member[member].color:0;
    }
    return sTeamSkin[side];
}
/* Equipment belongs to the native donor's saved cell, never to the added tile
   (which may lie beyond the save's 97 custom-preset entries). */
static s32 PortZw_TeamPreset(s32 side) {
    s32 i, chara=gTeamSel->side[side]->chara;
    for(i=0;i<gTeamSel->cellCount[side] && i<97;i++) {
        TsCell *cell=&gTeamSel->cells[side][i];
        if(TeamSel_IsRealChara(cell->id) && cell->id < 250 && ChrTbl_IsRelated(cell->id,chara))return i;
    }
    return 0;
}
