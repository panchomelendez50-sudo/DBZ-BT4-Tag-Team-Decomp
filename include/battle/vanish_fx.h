#ifndef BATTLE_VANISH_FX_H
#define BATTLE_VANISH_FX_H
/*
 * mi-version: the drawings of a new fighter's own teleport, in flat quads without a texture.
 *   VanishLog_Build    the log of a substitution (vanish_log=1), as a plain drawing that faces the camera
 *   VanishGlow_Build   the fighter turned into a glow (vanish_flash=RRGGBB)
 *   VanishTrail_Build  the thick trail it leaves in the air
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
#define VANISH_QUADS 256 /* the most any of them makes */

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
/* A point of its side: u -1..1 across, v 0..1 from the cut end down. The edges are not straight, the foot is torn. */
#define VF_LOG_R 2.7f
#define VF_LOG_H 5.6f
#define VF_LOG_E 1.0f
static void vfLogBark(f32 u, f32 v, f32 grow, f32 *x, f32 *y) {
    static const f32 edge[2][8] = { /* left, right, from the top to the foot */
        { 1.05f, 0.97f, 1.01f, 0.91f, 0.95f, 0.90f, 1.02f, 1.13f }, { 1.00f, 1.06f, 0.95f, 0.98f, 0.89f, 0.99f, 0.97f, 1.10f } };
    static const f32 torn[9] = { 0.10f, 0.62f, -0.05f, 0.45f, 0.95f, 0.20f, 0.70f, -0.10f, 0.30f };
    f32 a = v * 7.0f, b = (u + 1.0f) * 4.0f, w, foot;
    s32 i = a >= 7.0f ? 6 : (s32)a, k = b >= 8.0f ? 7 : (s32)b, side = u > 0.0f;

    a -= (f32)i;
    b -= (f32)k;
    w = VF_LOG_R * (edge[side][i] + (edge[side][i + 1] - edge[side][i]) * a) + grow;
    foot = VF_LOG_E * vfCos(1.5707963f * u) + torn[k] + (torn[k + 1] - torn[k]) * b + grow;
    *x = u * w;
    *y = VF_LOG_H - v * (2.0f * VF_LOG_H + foot);
}
/* a piece of the bark between two lines that go down it */
static void vfLogStrip(VfLog *l, f32 u0, f32 u1, f32 v0, f32 u2, f32 u3, f32 v1, f32 grow, s32 left, s32 right) {
    f32 p[4][2];

    vfLogBark(u0, v0, grow, &p[0][0], &p[0][1]);
    vfLogBark(u1, v0, grow, &p[1][0], &p[1][1]);
    vfLogBark(u2, v1, grow, &p[2][0], &p[2][1]);
    vfLogBark(u3, v1, grow, &p[3][0], &p[3][1]);
    vfLogQuad(l, p[0][0], p[0][1], p[1][0], p[1][1], p[2][0], p[2][1], p[3][0], p[3][1], left, right);
}
/* a point of an uneven round, s = its size; the cut is a little higher at the back left */
static void vfLogRound(f32 a, f32 s, f32 rx, f32 ry, f32 *x, f32 *y) {
    f32 r = s * (1.0f + 0.045f * vfSin(2.0f * a + 0.8f) + 0.04f * vfSin(3.0f * a + 2.1f) + 0.025f * vfSin(7.0f * a));

    *x = rx * r * vfCos(a);
    *y = ry * r * vfSin(a) - 0.07f * *x;
}
static void vfLogDisc(VfLog *l, f32 cx, f32 cy, f32 s, f32 rx, f32 ry, s32 rgb) {
    f32 p[3][2];
    s32 i, k;

    for (i = 0; i < 8; i++) {
        for (k = 0; k < 3; k++) {
            vfLogRound(6.2831853f * (f32)(i * 2 + k) / 16.0f, s, rx, ry, &p[k][0], &p[k][1]);
        }
        vfLogQuad(l, cx + p[0][0], cy + p[0][1], cx, cy, cx + p[1][0], cy + p[1][1], cx + p[2][0], cy + p[2][1], rgb, rgb);
    }
}
/* part of a ring of the wood */
static void vfLogRing(VfLog *l, f32 cx, f32 cy, f32 s, f32 wide, f32 rx, f32 ry, f32 from, f32 to, s32 n, s32 rgb) {
    f32 p[4][2];
    s32 i, k;

    for (i = 0; i < n; i++) {
        for (k = 0; k < 4; k++) {
            f32 v = (f32)(i + (k >> 1)) / (f32)n;

            vfLogRound(from + (to - from) * v, s + ((k & 1) ? wide * (0.35f + 0.65f * vfSin(3.14159265f * v)) : 0.0f), rx, ry, &p[k][0], &p[k][1]);
        }
        vfLogQuad(l, cx + p[0][0], cy + p[0][1], cx + p[1][0], cy + p[1][1], cx + p[2][0], cy + p[2][1], cx + p[3][0],
                  cy + p[3][1], rgb, rgb);
    }
}
/* t: ticks since it appeared; tall: the fighter's height. Its middle is at 0, 0. */
static s32 VanishLog_Build(VanishQuad *q, f32 t, f32 tall) {
    static const s32 shade[6] = { 0x553F2A, 0x80623F, 0x8E6E48, 0x74573A, 0x59412B, 0x3D2C1D };
    static const f32 plate[7] = { -1.0f, -0.74f, -0.36f, 0.06f, 0.44f, 0.76f, 1.0f };
    static const f32 crack[11][5] = { /* across, from, to (down), width, lean */
        { -0.76f, 0.10f, 0.62f, 0.050f, 0.05f }, { -0.55f, 0.44f, 1.00f, 0.060f, -0.06f }, { -0.38f, 0.06f, 0.50f, 0.075f, 0.07f },
        { -0.16f, 0.36f, 0.90f, 0.060f, -0.05f }, { 0.05f, 0.13f, 0.72f, 0.085f, 0.06f }, { 0.24f, 0.60f, 1.00f, 0.065f, 0.05f },
        { 0.40f, 0.10f, 0.46f, 0.060f, -0.05f }, { 0.50f, 0.40f, 0.94f, 0.070f, 0.06f }, { 0.72f, 0.08f, 0.60f, 0.060f, -0.04f },
        { 0.85f, 0.50f, 0.98f, 0.045f, 0.02f }, { -0.88f, 0.60f, 0.97f, 0.040f, 0.02f } };
    static const f32 chip[8][3] = { /* short nicks between them: across, down, length */
        { -0.62f, 0.27f, 0.13f }, { -0.24f, 0.24f, 0.10f }, { 0.20f, 0.36f, 0.12f }, { 0.58f, 0.25f, 0.10f },
        { -0.40f, 0.72f, 0.12f }, { 0.08f, 0.83f, 0.11f }, { 0.36f, 0.68f, 0.10f }, { -0.70f, 0.84f, 0.09f } };
    const f32 R = VF_LOG_R, H = VF_LOG_H, E = VF_LOG_E;
    const s32 dark = 0x1E140C;
    f32 fall = vfClamp((t - 3.0f) / 13.0f), a;
    VfLog l;
    s32 i, k;

    l.q = q;
    l.n = 0;
    a = 0.14f + 1.05f * fall * fall;
    l.cs = vfCos(a);
    l.sn = vfSin(a);
    l.scale = tall / 18.0f * (t < 2.0f ? 0.6f + 0.26f * t : t < 3.0f ? 1.12f - 0.12f * (t - 2.0f) : 1.0f);
    l.alpha = vfClamp(((f32)VANISH_LOG_TICKS - t) / 5.0f);
    /* the stub of a branch, short and thick, cut askew */
    vfLogQuad(&l, -R * 0.7f, 4.1f, -R * 0.7f, 0.5f, -R * 1.50f, 4.15f, -R * 1.42f, 1.75f, dark, dark);
    vfLogQuad(&l, -R * 0.7f, 3.75f, -R * 0.7f, 2.3f, -R * 1.42f, 3.9f, -R * 1.40f, 2.9f, 0x80623F, 0x6A5034);
    vfLogQuad(&l, -R * 0.7f, 2.3f, -R * 0.7f, 0.95f, -R * 1.40f, 2.9f, -R * 1.36f, 2.05f, 0x59412B, 0x3D2C1D);
    vfLogDisc(&l, -R * 1.45f, 2.95f, 1.0f, 0.55f, 1.18f, dark);
    vfLogDisc(&l, -R * 1.47f, 2.95f, 1.0f, 0.36f, 0.90f, 0xBC9560);
    vfLogDisc(&l, -R * 1.47f, 2.95f, 1.0f, 0.16f, 0.42f, 0x7A5732);
    /* its edge, then the bark in plates that do not run straight */
    for (i = 0; i < 7; i++) {
        vfLogStrip(&l, -1.0f, 0.0f, (f32)i / 7.0f, -1.0f, 0.0f, (f32)(i + 1) / 7.0f, 0.34f, dark, dark);
        vfLogStrip(&l, 0.0f, 1.0f, (f32)i / 7.0f, 0.0f, 1.0f, (f32)(i + 1) / 7.0f, 0.34f, dark, dark);
    }
    for (k = 0; k < 8; k++) { /* (its torn foot) */
        vfLogStrip(&l, (f32)k * 0.25f - 1.0f, (f32)k * 0.25f - 0.75f, 0.86f, (f32)k * 0.25f - 1.0f, (f32)k * 0.25f - 0.75f, 1.0f, 0.34f, dark, dark);
        vfLogStrip(&l, (f32)k * 0.25f - 1.0f, (f32)k * 0.25f - 0.75f, 0.84f, (f32)k * 0.25f - 1.0f, (f32)k * 0.25f - 0.75f, 1.0f, 0.0f,
                   k == 0 ? 0x4A3624 : k < 4 ? 0x6E5437 : k < 6 ? 0x5A422B : 0x352618, k == 0 ? 0x4A3624 : k < 4 ? 0x6E5437 : k < 6 ? 0x5A422B : 0x352618);
    }
    for (i = 0; i < 6; i++) {
        f32 v0 = (f32)i / 7.0f, v1 = (f32)(i + 1) / 7.0f;

        for (k = 0; k < 6; k++) {
            f32 w0 = k == 0 ? 0.0f : 0.05f * vfSin((f32)(i * 2 + k * 3)), w1 = k == 0 ? 0.0f : 0.05f * vfSin((f32)(i * 2 + 2 + k * 3));
            f32 x0 = k == 5 ? 0.0f : 0.05f * vfSin((f32)(i * 2 + k * 3 + 3)), x1 = k == 5 ? 0.0f : 0.05f * vfSin((f32)(i * 2 + 5 + k * 3));

            vfLogStrip(&l, plate[k] + w0, plate[k + 1] + x0, v0, plate[k] + w1, plate[k + 1] + x1, v1, 0.0f, shade[k], shade[k]);
        }
    }
    /* the cracks: thin at their ends, with a light lip */
    for (i = 0; i < 11; i++) {
        f32 u = crack[i][0], v = crack[i][1], h = (crack[i][2] - crack[i][1]) / 3.0f, w = crack[i][3], s = crack[i][4];

        vfLogStrip(&l, u + s - w * 1.5f, u + s, v + h, u - s * 0.4f - w * 1.4f, u - s * 0.4f, v + h * 2.0f, 0.0f, 0xA98A5E, 0xA98A5E);
        vfLogStrip(&l, u, u, v, u + s - w * 0.5f, u + s + w * 0.5f, v + h, 0.0f, 0x2A1C11, 0x2A1C11);
        vfLogStrip(&l, u + s - w * 0.5f, u + s + w * 0.5f, v + h, u - s * 0.4f - w * 0.4f, u - s * 0.4f + w * 0.4f, v + h * 2.0f, 0.0f, 0x2A1C11, 0x2A1C11);
        vfLogStrip(&l, u - s * 0.4f - w * 0.4f, u - s * 0.4f + w * 0.4f, v + h * 2.0f, u + s * 0.7f, u + s * 0.7f, v + h * 3.0f, 0.0f, 0x2A1C11, 0x2A1C11);
    }
    for (i = 0; i < 8; i++) {
        f32 u = chip[i][0], v = chip[i][1], w = chip[i][2];

        vfLogStrip(&l, u, u, v - w * 0.55f, u + 0.02f, u + 0.065f, v + w * 0.35f, 0.0f, 0x35251A, 0x35251A);
    }
    /* the cut end: a thick rim of bark, pale wood, crooked rings that do not close, and splits from the heart */
    vfLogDisc(&l, 0.0f, H, 1.0f, R * 1.06f + 0.34f, E + 0.36f, dark);
    vfLogDisc(&l, 0.0f, H, 1.0f, R * 1.05f, E * 1.06f, 0x6A5034);
    vfLogDisc(&l, 0.0f, H, 0.87f, R, E, 0xC6A06A);
    vfLogRing(&l, 0.0f, H, 0.70f, 0.050f, R, E, 0.4f, 5.6f, 10, 0x8A6439);
    vfLogRing(&l, 0.05f, H, 0.52f, 0.055f, R, E, 2.4f, 7.6f, 9, 0x8A6439);
    vfLogRing(&l, 0.10f, H, 0.34f, 0.060f, R, E, 0.0f, 5.2f, 8, 0x8A6439);
    vfLogDisc(&l, 0.15f, H, 0.14f, R, E, 0x7A5732);
    vfLogQuad(&l, 0.15f, H + 0.05f, 0.2f, H - 0.08f, R * 0.44f, H + E * 0.50f, R * 0.50f, H + E * 0.44f, 0x4A3320, 0x4A3320);
    vfLogQuad(&l, 0.1f, H + 0.05f, 0.2f, H - 0.05f, -R * 0.70f, H - E * 0.22f, -R * 0.66f, H - E * 0.32f, 0x4A3320, 0x4A3320);
    vfLogQuad(&l, 0.1f, H, 0.24f, H, R * 0.22f, H - E * 0.74f, R * 0.28f, H - E * 0.72f, 0x4A3320, 0x4A3320);
    return l.n;
}

/* ---- the glow and its trail: three layers, from the dark edge of a flame to its light middle ---- */
static s32 vfFlame(s32 rgb, s32 layer) {
    static const f32 part[3][3] = { { 1.0f, 0.30f, 0.05f }, { 1.0f, 0.55f, 0.25f }, { 1.0f, 1.0f, 2.6f } };
    f32 r = (f32)((rgb >> 16) & 0xFF) * part[layer][0], g = (f32)((rgb >> 8) & 0xFF) * part[layer][1];
    f32 b = (f32)(rgb & 0xFF) * part[layer][2];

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
        q[i].add = 1;
    }
    return 4;
}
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
                q[n].add = 1;
            }
        }
    }
    for (i = 0; i < 6; i++) {
        f32 a = vfRand(&seed), b = vfRand(&seed), c = vfRand(&seed), u = vfClamp(t / (f32)VANISH_GLOW_TICKS);

        n += vfPuff(q + n, tall * (a - 0.5f) * (0.5f + 0.5f * u), tall * (0.9f * b - 0.45f + 0.3f * u),
                    tall * (0.10f + 0.07f * c) * (1.0f - 0.6f * u), 1.9f, vfFlame(rgb, 1), 0.85f * out * open);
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
                q[n].add = 1;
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
    return n;
}
#endif
