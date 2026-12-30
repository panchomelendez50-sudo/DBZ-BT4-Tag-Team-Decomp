#ifndef BATTLE_VANISH_FX_H
#define BATTLE_VANISH_FX_H
/*
 * mi-version: the drawings of a new fighter's own teleport, in flat quads without a texture.
 *   VanishLog_Build    the log of a substitution (vanish_log=1), as a plain drawing that faces the camera
 *   VanishGlow_Build   the fighter turned into a glow (vanish_flash=RRGGBB)
 *   VanishTrail_Build  the thick trail it leaves in the air
 * The colour of the last two is 0xRRGGBB, with the bolts in them (vanish_bolts=) above: bits 24..27 how many, 28..30 how thick.
 * Points are x (to the right) and y (up) in game units; for the trail x runs along the way and y across it.
 * Corners in triangle strip order; colours with their alpha (0x80 = opaque); `add` adds light.
 */
typedef struct VanishQuad {
    f32 p[4][2];
    u8 c[4][4];
    u8 add;
} VanishQuad;

#define VANISH_LOG_TICKS 26
#define VANISH_GLOW_TICKS 8
#define VANISH_TRAIL_TICKS 18
#define VANISH_QUADS 1000 /* the most any of them makes */

static f32 vfSin(f32 a) {
    return Mathf_SinFast(EftMath_WrapAngle(a));
}
static f32 vfCos(f32 a) {
    return Mathf_CosFast(EftMath_WrapAngle(a));
}
static f32 vfClamp(f32 v) {
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}
static f32 vfRand(u32 *seed) {
    *seed = *seed * 1103515245u + 12345u;
    return (f32)((*seed >> 16) & 0xFF) / 255.0f;
}
static void vfColor(VanishQuad *q, s32 i, s32 rgb, f32 alpha) {
    q->c[i][0] = (rgb >> 16) & 0xFF;
    q->c[i][1] = (rgb >> 8) & 0xFF;
    q->c[i][2] = rgb & 0xFF;
    q->c[i][3] = (u8)(128.0f * vfClamp(alpha));
}
static void vfPoint(VanishQuad *q, s32 i, f32 x, f32 y) {
    q->p[i][0] = x;
    q->p[i][1] = y;
}

/* ---- the log ---- */
typedef struct VfLog {
    VanishQuad *q;
    s32 n;
    f32 cs, sn, scale, alpha;
} VfLog;

static void vfLogQuad(VfLog *l, f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 x3, f32 y3, s32 left, s32 right) {
    VanishQuad *q = &l->q[l->n++];
    f32 x[4], y[4];
    s32 i;

    x[0] = x0; x[1] = x1; x[2] = x2; x[3] = x3;
    y[0] = y0; y[1] = y1; y[2] = y2; y[3] = y3;
    q->add = 0;
    for (i = 0; i < 4; i++) {
        vfPoint(q, i, (x[i] * l->cs + y[i] * l->sn) * l->scale, (y[i] * l->cs - x[i] * l->sn) * l->scale);
        vfColor(q, i, i & 1 ? right : left, l->alpha);
    }
}
/* The log leans as in the anime, with its cut end towards the eye. Its points are in a drawing 960 wide and 1350 high,
   y down; the middle is at 480, 680. */
#define VF_LOG_X(v) (((f32)(v) - 480.0f) * 0.0096f)
#define VF_LOG_Y(v) ((680.0f - (f32)(v)) * 0.0096f)
static void vfLogPart(VfLog *l, f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 x3, f32 y3, s32 rgb) {
    vfLogQuad(l, VF_LOG_X(x0), VF_LOG_Y(y0), VF_LOG_X(x1), VF_LOG_Y(y1), VF_LOG_X(x2), VF_LOG_Y(y2), VF_LOG_X(x3), VF_LOG_Y(y3), rgb, rgb);
}
/* a band between two edges: each row is x, y on the left and x, y on the right; `grow` widens it */
static void vfLogBand(VfLog *l, const short (*row)[4], s32 rows, f32 grow, s32 rgb) {
    s32 i;

    for (i = 0; i + 1 < rows; i++) {
        f32 top = i == 0 ? grow : grow * 0.4f, low = grow * 0.4f;

        vfLogPart(l, row[i][0] - grow, row[i][1] - top, row[i][2] + grow, row[i][3] - top, row[i + 1][0] - grow,
                  row[i + 1][1] - low, row[i + 1][2] + grow, row[i + 1][3] - low, rgb);
    }
}
/* an oval (wide = 0) or a ring of one, a bit uneven: middle, half length and half width, and the way the length runs */
static void vfLogOval(VfLog *l, f32 cx, f32 cy, f32 a, f32 b, f32 cs, f32 sn, f32 wide, s32 n, s32 rgb) {
    f32 p[4][2];
    s32 i, k;

    for (i = 0; i < n; i++) {
        for (k = 0; k < 4; k++) {
            s32 at = wide > 0.0f ? i + (k >> 1) : i * 2 + (k == 0 ? 0 : k - 1);
            f32 w = 6.2831853f * (f32)at / (f32)(wide > 0.0f ? n : n * 2);
            f32 in = wide > 0.0f && (k & 1) ? wide : 0.0f, r = 1.0f + 0.018f * vfSin(3.0f * w + a * 0.05f);
            f32 u = (a * r - in) * vfCos(w), v = (b * r - in) * vfSin(w);

            if (wide <= 0.0f && k == 1) { /* (two slices in a quad: its second corner is the middle) */
                u = v = 0.0f;
            }
            p[k][0] = cx + u * cs - v * sn;
            p[k][1] = cy + u * sn + v * cs;
        }
        vfLogPart(l, p[0][0], p[0][1], p[1][0], p[1][1], p[2][0], p[2][1], p[3][0], p[3][1], rgb);
    }
}
/* t: ticks since it appeared; tall: the fighter's height. Its middle is at 0, 0. */
static s32 VanishLog_Build(VanishQuad *q, f32 t, f32 tall) {
    static const short body[13][4] = { { 300, 38, 400, 30 }, { 215, 75, 470, 45 }, { 120, 145, 540, 80 }, { 65, 230, 575, 150 },
        { 30, 310, 605, 235 }, { 35, 400, 650, 345 }, { 55, 450, 690, 450 }, { 110, 560, 722, 550 }, { 170, 655, 748, 620 },
        { 215, 780, 795, 745 }, { 275, 930, 830, 830 }, { 330, 1100, 880, 920 }, { 396, 1315, 915, 1025 } };
    static const short shadeLow[9][4] = { { 110, 590, 175, 575 }, { 170, 655, 262, 628 }, { 192, 720, 345, 705 }, { 215, 780, 385, 810 },
        { 243, 850, 440, 855 }, { 275, 930, 505, 922 }, { 305, 1015, 545, 1000 }, { 330, 1100, 590, 1085 }, { 390, 1300, 560, 1190 } };
    static const short shadeTop[5][4] = { { 118, 147, 122, 150 }, { 65, 230, 132, 235 }, { 30, 310, 160, 330 }, { 35, 400, 168, 395 },
        { 55, 450, 150, 432 } };
    static const short wedge[4][4] = { { 543, 680, 547, 680 }, { 560, 780, 600, 800 }, { 612, 890, 640, 890 }, { 666, 995, 670, 995 } };
    static const short nook[3][4] = { { 676, 790, 690, 788 }, { 725, 920, 806, 915 }, { 765, 1010, 850, 1000 } };
    static const short cleft[3][4] = { { 560, 285, 566, 285 }, { 583, 415, 628, 440 }, { 652, 575, 656, 575 } };
    static const short line[42][5] = { /* the grain: from, to, width */
        { 110, 150, 125, 212, 8 }, { 212, 95, 250, 250, 9 }, { 235, 225, 327, 385, 10 }, { 298, 90, 325, 192, 8 },
        { 325, 72, 395, 245, 11 }, { 262, 300, 290, 412, 8 }, { 60, 260, 98, 418, 9 }, { 478, 50, 505, 150, 8 },
        { 515, 95, 545, 155, 7 }, { 428, 328, 488, 482, 9 }, { 480, 310, 580, 578, 13 }, { 595, 330, 660, 535, 10 },
        { 585, 410, 655, 575, 13 }, { 355, 405, 412, 550, 10 }, { 412, 550, 482, 740, 10 }, { 360, 612, 425, 790, 12 },
        { 430, 795, 512, 1055, 14 }, { 455, 870, 500, 1050, 9 }, { 240, 665, 312, 802, 10 }, { 312, 822, 378, 962, 10 },
        { 205, 740, 290, 915, 9 }, { 295, 952, 335, 1082, 10 }, { 402, 1018, 428, 1085, 9 }, { 435, 1095, 450, 1190, 10 },
        { 545, 685, 668, 992, 14 }, { 580, 640, 628, 752, 9 }, { 735, 845, 798, 968, 12 }, { 742, 825, 840, 985, 13 },
        { 845, 910, 905, 1000, 10 }, { 330, 1090, 355, 1170, 8 }, { 145, 350, 165, 388, 8 }, { 190, 440, 250, 398, 10 },
        { 245, 438, 270, 412, 9 }, { 405, 550, 450, 520, 10 }, { 440, 562, 454, 542, 8 }, { 462, 875, 492, 838, 11 },
        { 456, 822, 484, 814, 10 }, { 172, 572, 246, 608, 9 }, { 505, 210, 528, 290, 8 }, { 640, 640, 690, 770, 9 },
        { 690, 520, 726, 620, 8 }, { 150, 520, 158, 560, 7 } };
    const s32 dark = 0x1C2014, light = 0x877F5D, shade = 0x5F573C, wood = 0x94876A, ring = 0x3E382A;
    f32 fall = vfClamp((t - 3.0f) / 13.0f), a;
    VfLog l;
    s32 i;

    l.q = q;
    l.n = 0;
    a = 1.45f * fall * fall;
    l.cs = vfCos(a);
    l.sn = vfSin(a);
    l.scale = tall / 18.0f * (t < 2.0f ? 0.6f + 0.26f * t : t < 3.0f ? 1.12f - 0.12f * (t - 2.0f) : 1.0f);
    l.alpha = vfClamp(((f32)VANISH_LOG_TICKS - t) / 5.0f);
    /* its edge and the bark, in two flat tones */
    vfLogPart(&l, 55, 436, 160, 416, 88, 634, 180, 672, dark);
    vfLogBand(&l, body, 13, 11.0f, dark);
    vfLogBand(&l, body, 13, 0.0f, light);
    vfLogPart(&l, 60, 449, 160, 430, 80, 560, 175, 577, light);
    vfLogPart(&l, 80, 558, 175, 575, 100, 620, 185, 655, shade);
    vfLogBand(&l, shadeLow, 9, 0.0f, shade);
    vfLogBand(&l, shadeTop, 5, 0.0f, shade);
    vfLogBand(&l, wedge, 4, 0.0f, shade);
    vfLogBand(&l, nook, 3, 0.0f, shade);
    vfLogBand(&l, cleft, 3, 0.0f, shade);
    vfLogPart(&l, 55, 443, 60, 455, 150, 424, 156, 436, dark);
    for (i = 0; i < 42; i++) {
        f32 x0 = line[i][0], y0 = line[i][1], x1 = line[i][2], y1 = line[i][3], w = (f32)line[i][4] * 0.5f;
        f32 up = y1 > y0 ? y1 - y0 : y0 - y1, side = x1 - x0;
        s32 flat = up < side;

        vfLogPart(&l, x0, y0, (x0 + x1) * 0.5f - (flat ? 0.0f : w), (y0 + y1) * 0.5f - (flat ? w : 0.0f),
                  (x0 + x1) * 0.5f + (flat ? 0.0f : w), (y0 + y1) * 0.5f + (flat ? w : 0.0f), x1, y1, dark);
    }
    /* the stub of a branch */
    vfLogOval(&l, 77.0f, 535.0f, 95.0f, 51.0f, 0.18f, 0.984f, 0.0f, 7, dark);
    vfLogOval(&l, 77.0f, 535.0f, 84.0f, 40.0f, 0.18f, 0.984f, 0.0f, 7, wood);
    vfLogOval(&l, 77.0f, 535.0f, 64.0f, 27.0f, 0.18f, 0.984f, 7.0f, 10, ring);
    vfLogOval(&l, 79.0f, 535.0f, 42.0f, 11.0f, 0.18f, 0.984f, 0.0f, 4, ring);
    /* the cut end and its close rings */
    vfLogOval(&l, 656.0f, 1170.0f, 308.0f, 124.0f, 0.868f, -0.496f, 0.0f, 12, dark);
    vfLogOval(&l, 656.0f, 1170.0f, 295.0f, 111.0f, 0.868f, -0.496f, 0.0f, 12, wood);
    for (i = 0; i < 5; i++) {
        f32 s = 0.87f - 0.155f * (f32)i;

        vfLogOval(&l, 656.0f + 5.0f * (f32)i, 1170.0f - 2.0f * (f32)i, 295.0f * s, 111.0f * s, 0.868f, -0.496f, 6.0f, i < 2 ? 16 : 12, ring);
    }
    vfLogOval(&l, 682.0f, 1158.0f, 48.0f, 9.0f, 0.868f, -0.496f, 0.0f, 4, ring);
    return l.n;
}

/* ---- the glow and its trail: three layers, from the dark edge of a flame to its light middle ---- */
#define vfBlue(rgb) (((rgb) & 0xFF) > (((rgb) >> 16) & 0xFF) && ((rgb) & 0xFF) > (((rgb) >> 8) & 0xFF))
static s32 vfFlame(s32 rgb, s32 layer) {
    static const f32 part[3][3] = { { 1.0f, 0.30f, 0.05f }, { 1.0f, 0.55f, 0.25f }, { 1.0f, 1.0f, 2.6f } };
    f32 r = (f32)((rgb >> 16) & 0xFF) * part[layer][0], g = (f32)((rgb >> 8) & 0xFF) * part[layer][1];
    f32 b = (f32)(rgb & 0xFF) * part[layer][2];

    if (vfBlue(rgb)) { /* a blue one: a deep edge that covers what is behind (light alone is never dark), a light blue middle */
        static const f32 own[3] = { 0.42f, 0.85f, 0.10f }, sky[3] = { 0.0f, 16.0f, 120.0f }, deep[3] = { 0.55f, 0.95f, 0.75f };

        r = (f32)((rgb >> 16) & 0xFF) * own[layer];
        g = (f32)((rgb >> 8) & 0xFF) * own[layer] + sky[layer] * (f32)(rgb & 0xFF) / 255.0f;
        g = g > 255.0f ? 255.0f : g;
        b = (f32)(rgb & 0xFF) * deep[layer];
        return ((s32)r << 16) | ((s32)g << 8) | (s32)b;
    }
    return ((s32)r << 16) | ((s32)(g > 255.0f ? 255.0f : g) << 8) | (s32)(b > 255.0f ? 255.0f : b);
}
/* a soft patch: `up` stretches it upwards into a flame */
static s32 vfPuff(VanishQuad *q, f32 x, f32 y, f32 r, f32 up, s32 rgb, f32 alpha) {
    s32 i, k;

    for (i = 0; i < 4; i++) {
        for (k = 0; k < 3; k++) {
            f32 a = 6.2831853f * (f32)(i * 2 + k) / 8.0f;
            s32 at = k == 2 ? 3 : k;
            f32 s = vfSin(a);

            vfPoint(&q[i], at, x + r * vfCos(a), y + r * s * (s > 0.0f ? up : 1.0f));
            vfColor(&q[i], at, rgb, 0.0f);
        }
        vfPoint(&q[i], 2, x, y);
        vfColor(&q[i], 2, rgb, alpha);
        q[i].add = !vfBlue(rgb);
    }
    return 4;
}
/* One bolt, as the arcs of the body lightning in the power up skills (effect pack part kind 18, EftChain_*): a thin
   curved ribbon of six nodes that starts at any distance from the middle, opens in two ticks, then crawls on and fades.
   Along each part its light middle has a spike to either side, as their texture has. */
#define VANISH_BOLT_LIFE 5
#define VANISH_BOLT_NODES 6
static s32 vfBolt(VanishQuad *q, f32 x, f32 y, f32 rx, f32 ry, s32 age, f32 wide, s32 rgb, f32 alpha, u32 seed) {
    static const f32 col[6][3] = { { 0.0f, 0.40f, 0.50f }, { 0.12f, 0.20f, 0.47f }, { 0.27f, 0.42f, 0.49f },
        { 0.64f, 0.45f, 0.53f }, { 0.78f, 0.46f, 0.68f }, { 1.0f, 0.40f, 0.50f } };
    static const f32 light[VANISH_BOLT_LIFE] = { 0.8f, 1.0f, 1.0f, 0.75f, 0.45f };
    f32 px[VANISH_BOLT_NODES], py[VANISH_BOLT_NODES], a[VANISH_BOLT_NODES], b[VANISH_BOLT_NODES];
    f32 turn = 6.2831853f * vfRand(&seed), r0 = 0.71f * vfRand(&seed), r1 = 0.29f + 0.71f * vfRand(&seed);
    f32 way = vfRand(&seed) < 0.5f ? -1.0f : 1.0f, bend = way * (0.05f + 0.22f * vfRand(&seed)), on = way * (0.20f + 0.30f * vfRand(&seed));
    s32 rim = vfBlue(rgb) ? (((((rgb >> 16) & 0xFF) * 5 / 4) & 0xFF) << 16) | (rgb & 0xFF) : rgb, core = vfBlue(rgb) ? 0x78F0FF : 0xFFFFFF;
    s32 parts = age == 0 ? 3 : VANISH_BOLT_NODES - 1, n = 0, i, k, j, m;

    alpha *= light[age];
    wide *= age == 1 ? 1.57f : 1.0f;
    for (i = 0; i < VANISH_BOLT_NODES; i++) {
        f32 at = (f32)(i + (age > 1 ? age - 1 : 0)), past = at > 5.0f ? at - 5.0f : 0.0f;
        f32 r = r0 + (r1 - r0) * (at - past) / 5.0f, w = turn + bend * (at - past) + on * past;
        f32 end = i == 0 || i == VANISH_BOLT_NODES - 1 ? 0.2f : 1.0f;

        px[i] = x + rx * r * vfCos(w);
        py[i] = y + ry * r * vfSin(w);
        a[i] = wide * (0.125f + 0.875f * vfRand(&seed)) * end;
        b[i] = wide * (0.125f + 0.875f * vfRand(&seed)) * end;
    }
    for (i = 0; i < parts; i++) {
        f32 nx[2], ny[2];

        for (k = 0; k < 2; k++) { /* across it, at both of its nodes: the first as the part before left it */
            s32 from = k == 0 && i > 0 ? i - 1 : i;
            f32 ex = px[from + 1] - px[from], ey = py[from + 1] - py[from], el = sqrtf(ex * ex + ey * ey) + 0.0001f;

            nx[k] = -ey / el;
            ny[k] = ex / el;
        }
        for (m = 0; m < 5; m++) {
            f32 ed[2][4][2];

            for (k = 0; k < 2; k++) {
                f32 u = col[m + k][0], v[4];

                v[0] = 0.0f;
                v[1] = col[m + k][1];
                v[2] = col[m + k][2];
                v[3] = 1.0f;
                for (j = 0; j < 4; j++) {
                    f32 o0 = a[i] - (a[i] + b[i]) * v[j], o1 = a[i + 1] - (a[i + 1] + b[i + 1]) * v[j];

                    ed[k][j][0] = (px[i] + nx[0] * o0) * (1.0f - u) + (px[i + 1] + nx[1] * o1) * u;
                    ed[k][j][1] = (py[i] + ny[0] * o0) * (1.0f - u) + (py[i + 1] + ny[1] * o1) * u;
                }
            }
            for (j = 0; j < 3; j++, n++) {
                for (k = 0; k < 4; k++) {
                    s32 e = j + (k & 1);

                    vfPoint(&q[n], k, ed[k >> 1][e][0], ed[k >> 1][e][1]);
                    vfColor(&q[n], k, j == 1 ? core : rim, e == 0 || e == 3 ? 0.0f : alpha);
                }
                q[n].add = 1;
            }
        }
    }
    return n;
}
#define vfBolts(rgb) (((rgb) >> 24) & 15)
#define vfBoltWide(rgb) ((f32)(((rgb) >> 28) & 7) * 0.0069f)

/* t: ticks since it began; arrives: 0 it closes at the end, 1 it is open at once. The fighter's middle is at 0, 0. */
static s32 VanishGlow_Build(VanishQuad *q, f32 t, s32 arrives, f32 tall, s32 rgb, u32 seed) {
    static const f32 wide[3] = { 0.36f, 0.25f, 0.13f }, high[3] = { 0.74f, 0.64f, 0.52f }, light[3] = { 0.95f, 0.9f, 1.0f };
    f32 open = arrives ? 1.0f : vfClamp((t + 1.0f) / 3.0f), out = vfClamp(((f32)VANISH_GLOW_TICKS - t) / (arrives ? 6.0f : 3.0f));
    s32 n = 0, i, k, j;

    for (i = 0; i < 3; i++) {
        f32 W = tall * wide[i] * open * (0.35f + 0.65f * out) * (1.0f + 0.12f * vfSin(t * 2.3f + (f32)i * 2.0f));
        f32 H = tall * high[i] * (0.7f + 0.3f * open);

        for (k = 0; k < 6; k++) {
            for (j = 0; j < 2; j++, n++) {
                s32 e;

                for (e = 0; e < 2; e++) {
                    f32 v = (f32)(k + e) / 6.0f, s = vfSin(3.14159265f * v);
                    f32 w = W * (0.25f * s + 0.75f * s * s) * (1.0f + 0.16f * vfSin(v * 9.0f + t * 1.9f + (f32)i));
                    f32 lean = tall * 0.02f * vfSin(v * 5.0f - t * 1.7f + (f32)i);

                    vfPoint(&q[n], e * 2, lean, H * (2.0f * v - 1.0f));
                    vfPoint(&q[n], e * 2 + 1, lean + (j ? w : -w), H * (2.0f * v - 1.0f));
                    vfColor(&q[n], e * 2, vfFlame(rgb, i), light[i] * out * vfClamp(s * 2.5f));
                    vfColor(&q[n], e * 2 + 1, vfFlame(rgb, i), 0.0f);
                }
                q[n].add = i == 2 || !vfBlue(rgb);
            }
        }
    }
    for (i = 0; i < 6; i++) {
        f32 a = vfRand(&seed), b = vfRand(&seed), c = vfRand(&seed), u = vfClamp(t / (f32)VANISH_GLOW_TICKS);

        n += vfPuff(q + n, tall * (a - 0.5f) * (0.5f + 0.5f * u), tall * (0.9f * b - 0.45f + 0.3f * u),
                    tall * (0.10f + 0.07f * c) * (1.0f - 0.6f * u), 1.9f, vfFlame(rgb, 1), 0.85f * out * open);
    }
    for (i = 0; i < vfBolts(rgb); i++) { /* out of the body */
        s32 at = (s32)t + i * 2;

        n += vfBolt(q + n, 0.0f, 0.0f, tall * 0.50f, tall * 0.72f, at % VANISH_BOLT_LIFE, tall * vfBoltWide(rgb), rgb,
                    vfClamp(out * 1.6f) * open, seed * 31u + (u32)i * 7919u + (u32)(at / VANISH_BOLT_LIFE) * 104729u);
    }
    return n;
}
/* t: ticks since the fighter appeared again; len: the way. */
static s32 VanishTrail_Build(VanishQuad *q, f32 t, f32 len, f32 tall, s32 rgb, u32 seed) {
    static const f32 wide[3] = { 0.235f, 0.15f, 0.075f }, light[3] = { 0.95f, 0.9f, 1.0f }, stay[3] = { 1.0f, 0.9f, 0.7f };
    f32 head = vfClamp((t + 1.0f) / 3.0f);
    s32 n = 0, i, k, j;

    for (i = 0; i < 3; i++) {
        f32 u = vfClamp(t / ((f32)VANISH_TRAIL_TICKS * stay[i]));
        f32 W = tall * wide[i] * (1.0f - u) * (1.0f - 0.35f * u), A = light[i] * vfClamp((1.0f - u) * 2.2f);

        if (u >= 1.0f) {
            continue;
        }
        for (k = 0; k < 10; k++) {
            for (j = 0; j < 2; j++, n++) {
                s32 e;

                for (e = 0; e < 2; e++) {
                    f32 v = (f32)(k + e) / 10.0f, x = len * head * v;
                    f32 s = vfClamp(v * 3.2f) * vfClamp((1.0f - v) * 7.0f + 0.25f);
                    f32 w = W * s * (1.0f + 0.18f * vfSin(v * 17.0f - t * 1.3f + (f32)i * 1.7f));
                    f32 y = tall * 0.030f * (0.4f + u * 1.6f) * vfSin(v * 8.0f + t * 0.5f);

                    vfPoint(&q[n], e * 2, x, y);
                    vfPoint(&q[n], e * 2 + 1, x, y + (j ? w : -w));
                    vfColor(&q[n], e * 2, vfFlame(rgb, i), A * vfClamp(v * 5.0f));
                    vfColor(&q[n], e * 2 + 1, vfFlame(rgb, i), 0.0f);
                }
                q[n].add = i == 2 || !vfBlue(rgb);
            }
        }
    }
    for (i = 0; i < 9; i++) {
        f32 a = vfRand(&seed), b = vfRand(&seed), c = vfRand(&seed);
        f32 v = 0.08f + 0.86f * ((f32)i + a) / 9.0f, age = t - 3.0f * v, u = vfClamp(age / (10.0f + 5.0f * c));

        if (age < 0.0f || u >= 1.0f) {
            continue;
        }
        n += vfPuff(q + n, len * v, tall * (b - 0.5f) * (0.22f + 0.45f * u), tall * (0.11f + 0.08f * c) * (1.0f - 0.7f * u),
                    1.0f, vfFlame(rgb, 1), 0.8f * vfClamp((1.0f - u) * 1.8f));
    }
    for (i = 0; i < vfBolts(rgb); i++) { /* along the way, spread over it */
        s32 at = (s32)t + i * 2;
        u32 own = seed * 31u + (u32)i * 7919u + (u32)(at / VANISH_BOLT_LIFE) * 104729u;
        f32 u = vfClamp(t / (f32)VANISH_TRAIL_TICKS), x = len * head * (0.12f + 0.76f * ((f32)i + vfRand(&own)) / (f32)vfBolts(rgb));

        n += vfBolt(q + n, x, 0.0f, tall * 0.85f, tall * 0.25f * (1.0f - 0.4f * u), at % VANISH_BOLT_LIFE, tall * vfBoltWide(rgb),
                    rgb, vfClamp((1.0f - u) * 2.0f), own);
    }
    return n;
}
#endif
