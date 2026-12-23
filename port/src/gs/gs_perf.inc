/* BT4_PERF_LOG=1 (gs_perf.h). Included by gs_draw.c. Counters are only added up while drawing; the line is written
   once a second by the game's thread. Two sets: the game's thread's own, and the render thread's, closed when the
   next list starts and handed over under sPerfLock. */
enum {
    PR_WALK, PR_VU, PR_IMG, PR_TEX, PR_DECODE, PR_PIPE,
    PR_VU0,                                              /* by PERF_VU_*: time */
    PR_SIGN = PR_VU0 + PERF_VU_GROUPS, PR_BUILD, PR_VERTS, PR_KEEP,
    PR_END0,                                             /* in-between pictures: total, before, uploads, draws, buffer, show, submit */
    PR_END1 = PR_END0 + 7,                               /* the real one: the same */
    PR_BUSY = PR_END1 + 7, PR_FREE, PR_SELF,
    PR_VIEWNS,                                           /* by view */
    PR_NS_END = PR_VIEWNS + 5,
    PR_DRAWS = PR_NS_END, PR_VTX, PR_GIF, PR_IMGKB, PR_BLOCKS, PR_CALLS, PR_NEWTEX,
    PR_CALL0,
    PR_VDRAWS = PR_CALL0 + PERF_VU_GROUPS, PR_VVTX = PR_VDRAWS + 5, PR_VGIF = PR_VVTX + 5, PR_VCALLS = PR_VGIF + 5,
    PR_KDRAWS = PR_VCALLS + 5, PR_KVTX = PR_KDRAWS + 8,
    PR_COUNT = PR_KVTX + 8
};
static const char *const kPerfName[PR_COUNT] = {
    "rec", "rec_vu", "rec_img", "rec_tex", "rec_decod", "rec_pipe",
    "vu_nada", "vu_pj", "vu_som", "vu_esc", "vu_efe",
    "itp_firma", "itp_calc", "itp_vert", "itp_copia",
    "int", "int_prep", "int_sub", "int_emi", "int_esp", "int_comp", "int_env",
    "real", "real_prep", "real_sub", "real_emi", "real_esp", "real_comp", "real_env",
    "dib_ocup", "dib_libre", "medidor",
    "v1_ms", "v2_ms", "una_ms", "hud_ms", "otros_ms",
    "lotes", "vert", "gif", "img_kb", "bloques", "llam", "tex_nuevas",
    "llam_nada", "llam_pj", "llam_som", "llam_esc", "llam_efe",
    "v1_lotes", "v2_lotes", "una_lotes", "hud_lotes", "otros_lotes",
    "v1_vert", "v2_vert", "una_vert", "hud_vert", "otros_vert",
    "v1_gif", "v2_gif", "una_gif", "hud_gif", "otros_gif",
    "v1_llam", "v2_llam", "una_llam", "hud_llam", "otros_llam",
    "l_pj", "l_toon", "l_metal", "l_som", "l_esc", "l_efe", "l_hud", "l_pant",
    "t_pj", "t_toon", "t_metal", "t_som", "t_esc", "t_efe", "t_hud", "t_pant",
};
static const char *const kPerfGameName[PG_COUNT] = {
    "jue_tick", "jue_calc", "jue_copia", "jue_lista", "jue_esp_dib", "jue_esp_mando", "jue_esp_blank"
};
static const char *const kPerfKind[8] = { "pj", "toon", "metal", "som", "esc", "efe", "hud", "pant" };
static const char *const kPerfView[5] = { "v1", "v2", "una", "hud", "otros" };
enum { PV_ONE, PV_TWO, PV_FULL, PV_HUD, PV_OTHER };

typedef struct PerfBlock { uint32_t index, gif, calls, draws, vtx, qwc, at, ref, tbp; int view; uint64_t ns; } PerfBlock;

int gPerfOn, gPerfEmit, gPerfVuGroup;
uint64_t gPerfVuNs[PERF_VU_GROUPS], gPerfGame[PG_COUNT];
unsigned gPerfVuCalls[PERF_VU_GROUPS], gPerfVuTotal;
uint32_t gPerfBlockAt;

static const unsigned *sPerfStat;             /* gs_core.c's counters of the list: 3 = GIF tags, 6 = image quadwords */
static uint64_t sPerfCur[PR_COUNT];           /* the render thread's tick being added up */
static uint64_t sPerfT0, sPerfListT0;         /* start of the tick / of the walk */
static int sPerfInWalk;
static PerfBlock sPerfTop[3], sPerfBlk;       /* the tick's three blocks with the most GIF tags; where the current one began */
static uint32_t sPerfBlkCount;

static pthread_mutex_t sPerfLock = PTHREAD_MUTEX_INITIALIZER;
static struct {
    uint64_t sum[PR_COUNT], max[PR_COUNT];
    unsigned ticks, scans, skipped, plain, shown[2];
    PerfBlock top[3];
    uint64_t emit[8], emitAll;
    int emitReal;
} sPerfAcc;                                   /* under sPerfLock */
static unsigned sPerfSkipped, sPerfPlain, sPerfShown[2], sPerfScanned;

void Perf_Init(const unsigned *stat) {
    const char *e = getenv("BT4_PERF_LOG");
    sPerfStat = stat;
    gPerfOn = e != NULL && atoi(e) != 0;
}

/* -- views: whose part of the screen a scissor rectangle is */
static int perf_view_of(int x, int y, int w, int h, uint32_t fbp, int hud) {
    if (hud) { return PV_HUD; }
    if (!(gGsMainFbp >= 0 && fbp == (uint32_t)gGsMainFbp) && fbp != 0 && fbp != 0x70) { return PV_OTHER; }
    if (w * 4 >= 512 * 3 && h * 4 >= 448 * 3) { return PV_FULL; }
    if (h * 4 >= 448 * 3 && w * 3 >= 512) { return x * 2 + w < 512 ? PV_ONE : PV_TWO; }   /* side by side */
    if (w * 4 >= 512 * 3 && h * 3 >= 448) { return y * 2 + h < 448 ? PV_ONE : PV_TWO; }   /* one above the other */
    if (h * 3 >= 448 && w * 4 >= 512) { return x * 2 + w < 512 ? PV_ONE : PV_TWO; }
    return PV_OTHER;
}

static int sPerfView = PV_OTHER, sPerfCtx, sPerfDirty;
static struct { uint64_t t; unsigned gif, calls; } sPerfSeg, sPerfMark;

static void perf_mark(void) {
    sPerfMark.t = gpu_now();
    sPerfMark.gif = sPerfStat[3];
    sPerfMark.calls = gPerfVuTotal;
}

static void perf_charge(void) { /* what ran from the last change to the mark belongs to the view it had */
    sPerfCur[PR_VIEWNS + sPerfView] += sPerfMark.t - sPerfSeg.t;
    sPerfCur[PR_VGIF + sPerfView] += sPerfMark.gif - sPerfSeg.gif;
    sPerfCur[PR_VCALLS + sPerfView] += sPerfMark.calls - sPerfSeg.calls;
    sPerfSeg = sPerfMark;
}

void Perf_StateDirty(void) {
    if (sPerfInWalk && !sPerfDirty) {
        sPerfDirty = 1;
        perf_mark();
    }
}

static void perf_view_change(int ctx) {
    uint64_t sc = gGs.scissor[ctx];
    int x = (int)(sc & 0x7FF), y = (int)((sc >> 32) & 0x7FF), v;

    if (!sPerfInWalk) {
        return;
    }
    v = perf_view_of(x, y, (int)((sc >> 16) & 0x7FF) + 1 - x, (int)((sc >> 48) & 0x7FF) + 1 - y,
                     (uint32_t)(gGs.frame[ctx] & 0x1FF), presentation_hud());
    if (v != sPerfView) {
        if (!sPerfDirty) {
            perf_mark();
        }
        perf_charge();
        sPerfView = v;
    }
    sPerfDirty = 0;
    sPerfCtx = ctx;
}
/* before a primitive is recorded */
#define PERF_VIEW(ctx) do { if (gPerfOn && (sPerfDirty || (ctx) != sPerfCtx)) { perf_view_change(ctx); } } while (0)

/* -- the render thread's tick */
static void perf_list_start(void) { /* the tick before ends here, its pictures included; a new list */
    uint64_t now;
    int i;

    if (!gPerfOn) {
        return;
    }
    now = gpu_now();
    if (sPerfT0 != 0) {
        uint64_t all = now - sPerfT0;
        sPerfCur[PR_FREE] = all > sPerfCur[PR_BUSY] ? all - sPerfCur[PR_BUSY] : 0;
        pthread_mutex_lock(&sPerfLock);
        for (i = 0; i < PR_COUNT; i++) {
            sPerfAcc.sum[i] += sPerfCur[i];
            if (sPerfCur[i] > sPerfAcc.max[i]) { sPerfAcc.max[i] = sPerfCur[i]; }
        }
        sPerfAcc.ticks++;
        sPerfAcc.scans += sPerfScanned;
        sPerfAcc.skipped += sPerfSkipped;
        sPerfAcc.plain += sPerfPlain;
        sPerfAcc.shown[0] += sPerfShown[0];
        sPerfAcc.shown[1] += sPerfShown[1];
        if (sPerfTop[0].gif != 0) { memcpy(sPerfAcc.top, sPerfTop, sizeof(sPerfTop)); }
        pthread_mutex_unlock(&sPerfLock);
    }
    memset(sPerfCur, 0, sizeof(sPerfCur));
    memset(sPerfTop, 0, sizeof(sPerfTop));
    memset(gPerfVuNs, 0, sizeof(gPerfVuNs));
    memset(gPerfVuCalls, 0, sizeof(gPerfVuCalls));
    gPerfVuTotal = 0;
    sPerfScanned = 0;
    sPerfSkipped = sPerfPlain = sPerfShown[0] = sPerfShown[1] = 0;
    sPerfT0 = sPerfListT0 = now;
    sPerfInWalk = 1;
    sPerfView = PV_OTHER;
    sPerfDirty = 1;
    sPerfMark.t = now;
    sPerfMark.gif = sPerfStat[3];
    sPerfMark.calls = 0;
    sPerfSeg = sPerfMark;
    sPerfBlkCount = 0;
    memset(&sPerfBlk, 0, sizeof(sPerfBlk));
    sPerfBlk.ns = now;
    sPerfBlk.gif = sPerfStat[3];
}

void Perf_BlockEnd(const uint32_t *tag, uint32_t qwc) {
    PerfBlock b;
    uint64_t now;
    uint32_t vtx = gsVertCount + gsVuVertCount;
    int i, k;

    if (!sPerfInWalk) {
        return;
    }
    now = gpu_now();
    b.index = sPerfBlkCount++;
    b.gif = sPerfStat[3] - sPerfBlk.gif;
    if (b.gif > sPerfTop[2].gif) {
        b.calls = gPerfVuTotal - sPerfBlk.calls;
        b.draws = gsDrawCount - sPerfBlk.draws;
        b.vtx = vtx - sPerfBlk.vtx;
        b.qwc = qwc;
        b.at = gPerfBlockAt;
        b.ref = tag[1];
        b.tbp = (uint32_t)(gGs.tex0[sPerfCtx] & 0x3FFF);
        b.view = sPerfView;
        b.ns = now - sPerfBlk.ns;
        for (i = 0; i < 2 && b.gif <= sPerfTop[i].gif; i++) {
        }
        for (k = 2; k > i; k--) {
            sPerfTop[k] = sPerfTop[k - 1];
        }
        sPerfTop[i] = b;
    }
    sPerfBlk.ns = now;
    sPerfBlk.gif = sPerfStat[3];
    sPerfBlk.calls = gPerfVuTotal;
    sPerfBlk.draws = gsDrawCount;
    sPerfBlk.vtx = vtx;
}

static int perf_kind(const GsDraw *d) {
    if (d->hud) { return 6; }
    if (d->native) { return 7; } /* a full-screen effect */
    if (d->vu == 1) {
        switch (d->uniform >= 0 ? (int)gsVuUni[d->uniform].misc[3] : 0) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 3;
        case 5: return 2;
        default: return 5; /* debris, rim light */
        }
    }
    return d->vu == 2 ? 4 : d->vu == 3 ? 3 : 5;
}

void Perf_WalkEnd(void) { /* the list has been walked: before gs_core.c clears its counters */
    uint64_t t0;
    uint32_t n;
    int i;

    if (!sPerfInWalk) {
        return;
    }
    t0 = gpu_now();
    sPerfMark.t = t0;
    sPerfMark.gif = sPerfStat[3];
    sPerfMark.calls = gPerfVuTotal;
    perf_charge();
    sPerfInWalk = 0;
    sPerfDirty = 0;
    sPerfCur[PR_WALK] = t0 - sPerfListT0;
    sPerfCur[PR_VU] = gDrawVuNs;
    sPerfCur[PR_IMG] = gDrawXferNs;
    sPerfCur[PR_TEX] = gDrawLookNs;
    sPerfCur[PR_DECODE] = gDrawTexNs;
    sPerfCur[PR_PIPE] = gDrawPipeNs;
    sPerfCur[PR_NEWTEX] = gDrawNewTex;
    sPerfCur[PR_GIF] = sPerfStat[3];
    sPerfCur[PR_IMGKB] = sPerfStat[6] / 64;
    sPerfCur[PR_BLOCKS] = sPerfBlkCount;
    sPerfCur[PR_CALLS] = gPerfVuTotal;
    sPerfCur[PR_DRAWS] = gsDrawCount;
    for (i = 0; i < PERF_VU_GROUPS; i++) {
        sPerfCur[PR_VU0 + i] = gPerfVuNs[i];
        sPerfCur[PR_CALL0 + i] = gPerfVuCalls[i];
    }
    sPerfCur[PR_VTX] = gsVuIdxCount + gsVertCount;
    {   /* which view and kind each draw is: 0.2 ms with 8000 of them, so one tick in four */
        static unsigned turn;
        sPerfScanned = turn++ % 4 == 0;
    }
    for (n = 0; sPerfScanned && n < gsDrawCount; n++) {
        const GsDraw *d = &gsDraws[n];
        int k = perf_kind(d);
        int v = perf_view_of((int)((float)d->scissor[0] / SCALE), (int)((float)d->scissor[1] / SCALE), (int)((float)d->scissor[2] / SCALE + 0.5f),
                             (int)((float)d->scissor[3] / SCALE + 0.5f),
                             d->target >= 0 && d->target < gsTargetCount ? gsTargets[d->target].fbp : 0, d->hud != 0);
        sPerfCur[PR_KDRAWS + k]++;
        sPerfCur[PR_KVTX + k] += d->count;
        sPerfCur[PR_VDRAWS + v]++;
        sPerfCur[PR_VVTX + v] += d->count;
    }
    t0 = gpu_now() - t0;
    sPerfCur[PR_SELF] = t0;
    sPerfCur[PR_BUSY] += sPerfCur[PR_WALK] + t0;
}

/* -- ending a picture: 0 = an in-between one, 1 = the tick's real one */
static int sPerfPic = -1;
static uint64_t sPerfPicT0, sPerfEmitLast, sPerfEmitT, sPerfEmitNs[8];
static int sPerfEmitKind;

static void perf_picture_begin(int real) {
    if (gPerfOn) {
        sPerfPic = real;
        sPerfPicT0 = gpu_now();
        sPerfShown[real]++;
        if (sPerfPicT0 - sPerfEmitLast >= 1000000000ull && gsDrawCount != 0) {
            sPerfEmitLast = sPerfPicT0;
            memset(sPerfEmitNs, 0, sizeof(sPerfEmitNs));
            sPerfEmitKind = -1;
            gPerfEmit = 1;
        }
    }
}

static void perf_picture_end(void) {
    if (gPerfOn && sPerfPic >= 0) {
        sPerfCur[(sPerfPic ? PR_END1 : PR_END0)] += gpu_now() - sPerfPicT0;
        sPerfPic = -1;
        gPerfEmit = 0;
    }
}

void Perf_EndParts(const uint64_t *t, uint64_t now) {
    uint64_t *o;
    int i;
    if (sPerfPic < 0) { /* (a held picture, not a tick's) */
        return;
    }
    o = &sPerfCur[(sPerfPic ? PR_END1 : PR_END0) + 1];
    o[0] += t[0] - sPerfPicT0;
    for (i = 0; i < 4; i++) {
        o[1 + i] += t[i + 1] - t[i];
    }
    o[5] += now - t[4];
}

void Perf_Emit(const GsDraw *d) {
    uint64_t now = gpu_now();
    if (sPerfEmitKind >= 0) {
        sPerfEmitNs[sPerfEmitKind] += now - sPerfEmitT;
    }
    sPerfEmitT = now;
    sPerfEmitKind = d != NULL ? perf_kind(d) : -1;
    if (d == NULL) {
        int i;
        gPerfEmit = 0;
        pthread_mutex_lock(&sPerfLock);
        sPerfAcc.emitAll = 0;
        for (i = 0; i < 8; i++) {
            sPerfAcc.emit[i] = sPerfEmitNs[i];
            sPerfAcc.emitAll += sPerfEmitNs[i];
        }
        sPerfAcc.emitReal = sPerfPic == 1;
        pthread_mutex_unlock(&sPerfLock);
    }
}

#define PERF_T0(v) uint64_t v = gPerfOn ? gpu_now() : 0
#define PERF_ADD(m, v) do { if (gPerfOn) { sPerfCur[m] += gpu_now() - (v); } } while (0)
#define PERF_COUNT(c) do { if (gPerfOn) { (c)++; } } while (0)

/* -- the game's thread: once a tick, after its list is handed over; writes the line. Perf_line_state: gs_draw.c */
static void perf_line_state(uint64_t *cost, int *cap);
void Perf_GameTick(uint64_t slept, int threaded) {
    static uint64_t prev, first, lineT0, sum[PG_COUNT], max[PG_COUNT];
    static unsigned ticks;
    static char line[8192];
    uint64_t now = gpu_now(), waits, cost;
    int i, n, cap;

    if (prev == 0) {
        prev = first = lineT0 = now;
        memset(gPerfGame, 0, sizeof(gPerfGame));
        return;
    }
    gPerfGame[PG_TICK] = now - prev;
    gPerfGame[PG_WAIT_BLANK] = slept;
    prev = now;
    waits = slept + gPerfGame[PG_WAIT_DRAW] + gPerfGame[PG_WAIT_PAD] + gPerfGame[PG_COPY] + gPerfGame[PG_LIST];
    gPerfGame[PG_CALC] = gPerfGame[PG_TICK] > waits ? gPerfGame[PG_TICK] - waits : 0;
    for (i = 0; i < PG_COUNT; i++) {
        sum[i] += gPerfGame[i];
        if (gPerfGame[i] > max[i]) { max[i] = gPerfGame[i]; }
        gPerfGame[i] = 0;
    }
    ticks++;
    if (now - lineT0 < 1000000000ull) {
        return;
    }
    perf_line_state(&cost, &cap);
#define PERF_OUT(...) do { if (n < (int)sizeof(line) - 1) { n += snprintf(line + n, sizeof(line) - (size_t)n, __VA_ARGS__); } } while (0)
    n = 0;
    pthread_mutex_lock(&sPerfLock);
    {
        unsigned rt = sPerfAcc.ticks ? sPerfAcc.ticks : 1;
        PERF_OUT("PERF|ver=1 t=%.1f cuadro=%u seg=%.3f hilo=%d api=%s interp=%d ticks=%u ticks_dib=%u saltados=%u sin_inter=%u img_int=%u img_real=%u itp_coste=%.2f itp_tope=%d",
                 (double)(now - first) / 1e9, gGsFrame, (double)(now - lineT0) / 1e9, threaded, sBackend != NULL ? sBackend->name : "-", gsInterp,
                 ticks, sPerfAcc.ticks, sPerfAcc.skipped, sPerfAcc.plain, sPerfAcc.shown[0], sPerfAcc.shown[1], (double)cost / 1e6, cap);
        for (i = 0; i < PG_COUNT; i++) {
            PERF_OUT(" %s=%.2f/%.2f", kPerfGameName[i], (double)sum[i] / ticks / 1e6, (double)max[i] / 1e6);
        }
        for (i = 0; i < PR_NS_END; i++) {
            PERF_OUT(" %s=%.2f/%.2f", kPerfName[i], (double)sPerfAcc.sum[i] / rt / 1e6, (double)sPerfAcc.max[i] / 1e6);
        }
        for (; i < PR_COUNT; i++) {
            int scan = (i >= PR_VDRAWS && i < PR_VGIF) || i >= PR_KDRAWS; /* (counted one tick in four) */
            unsigned of = !scan ? rt : sPerfAcc.scans ? sPerfAcc.scans : 1;
            PERF_OUT(" %s=%.0f/%.0f", kPerfName[i], (double)sPerfAcc.sum[i] / of, (double)sPerfAcc.max[i]);
        }
        PERF_OUT(" emi_muestra=%.2f emi_real=%d", (double)sPerfAcc.emitAll / 1e6, sPerfAcc.emitReal);
        for (i = 0; i < 8; i++) {
            PERF_OUT(" emi_%s=%.2f", kPerfKind[i], (double)sPerfAcc.emit[i] / 1e6);
        }
        for (i = 0; i < 3 && sPerfAcc.top[i].gif != 0; i++) {
            const PerfBlock *b = &sPerfAcc.top[i];
            PERF_OUT(" b%d=%u:%u:%u:%u:%u:%s:%.2f:%u:%08x:%08x:%04x", i + 1, b->index, b->gif, b->calls, b->draws, b->vtx, kPerfView[b->view],
                     (double)b->ns / 1e6, b->qwc, b->at, b->ref, b->tbp);
        }
    }
    memset(&sPerfAcc, 0, sizeof(sPerfAcc));
    pthread_mutex_unlock(&sPerfLock);
#undef PERF_OUT
    fprintf(stderr, "%s\n", line);
    memset(sum, 0, sizeof(sum));
    memset(max, 0, sizeof(max));
    ticks = 0;
    lineT0 = now;
}
