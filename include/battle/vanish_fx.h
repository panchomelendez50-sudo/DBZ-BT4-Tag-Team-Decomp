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
#define VANISH_QUADS 128 /* the most any of them makes */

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
static void vfLogOval(VfLog *l, f32 cx, f32 cy, f32 rx, f32 ry, s32 rgb) {
    s32 i;

    for (i = 0; i < 8; i++) {
        f32 a = -vfCos(3.14159265f * (f32)i / 8.0f), b = -vfCos(3.14159265f * (f32)(i + 1) / 8.0f);
        f32 h = vfSin(3.14159265f * (f32)i / 8.0f), k = vfSin(3.14159265f * (f32)(i + 1) / 8.0f);

        vfLogQuad(l, cx + rx * a, cy + ry * h, cx + rx * b, cy + ry * k, cx + rx * a, cy - ry * h, cx + rx * b,
                  cy - ry * k, rgb, rgb);
    }
}
/* t: ticks since it appeared; tall: the fighter's height. Its middle is at 0, 0. */
static s32 VanishLog_Build(VanishQuad *q, f32 t, f32 tall) {
    static const s32 shade[7] = { 0x5A341C, 0x8A5530, 0xB87A48, 0xC48A54, 0xA0683C, 0x744626, 0x4C2A16 };
    static const f32 mark[7][3] = { /* x, y, length, in radii / half lengths */
        { -0.62f, 0.10f, 0.42f }, { -0.30f, -0.50f, 0.34f }, { -0.12f, 0.34f, 0.30f }, { 0.12f, -0.18f, 0.40f },
        { 0.36f, 0.28f, 0.36f }, { 0.52f, -0.58f, 0.28f }, { 0.74f, -0.05f, 0.34f } };
    const f32 R = 2.7f, H = 5.6f, E = 0.95f, O = 0.34f;
    f32 fall = vfClamp((t - 3.0f) / 13.0f), a;
    VfLog l;
    s32 i;

    l.q = q;
    l.n = 0;
    a = 0.14f + 1.05f * fall * fall;
    l.cs = vfCos(a);
    l.sn = vfSin(a);
    l.scale = tall / 18.0f * (t < 2.0f ? 0.6f + 0.26f * t : t < 3.0f ? 1.12f - 0.12f * (t - 2.0f) : 1.0f);
    l.alpha = vfClamp(((f32)VANISH_LOG_TICKS - t) / 5.0f);
    /* the cut branch */
    vfLogQuad(&l, R * 0.6f, 2.5f, R * 0.6f, -0.1f, R * 1.75f, 3.9f, R * 1.98f, 1.9f, 0x28160C, 0x28160C);
    vfLogQuad(&l, R * 0.6f, 2.0f, R * 0.6f, 0.4f, R * 1.68f, 3.45f, R * 1.84f, 2.2f, 0xA0683C, 0x5A341C);
    vfLogOval(&l, R * 1.80f, 2.85f, 0.50f, 0.72f, 0xE2B87C);
    /* its edge, then the bark, lighter in the middle */
    for (i = 0; i < 12; i++) {
        s32 in = i >= 6, k = i % 6;
        f32 r = in ? R : R + O, e = in ? E : E + O;
        f32 u = -vfCos(3.14159265f * (f32)k / 6.0f), v = -vfCos(3.14159265f * (f32)(k + 1) / 6.0f);

        vfLogQuad(&l, r * u, H, r * v, H, r * u, -H - e * vfSin(3.14159265f * (f32)k / 6.0f), r * v,
                  -H - e * vfSin(3.14159265f * (f32)(k + 1) / 6.0f), in ? shade[k] : 0x28160C, in ? shade[k + 1] : 0x28160C);
    }
    for (i = 0; i < 7; i++) {
        f32 x = mark[i][0] * R, y = mark[i][1] * H, h = mark[i][2] * H * 0.5f;

        vfLogQuad(&l, x - 0.05f, y + h, x + 0.09f, y + h, x - 0.14f, y - h, x + 0.14f, y - h, 0x4A2A16, 0x4A2A16);
    }
    /* the cut end with its rings */
    vfLogOval(&l, 0.0f, H, R + O, E + O, 0x28160C);
    vfLogOval(&l, 0.0f, H, R, E, 0xEBC48A);
    vfLogOval(&l, 0.0f, H, R * 0.70f, E * 0.70f, 0xB8804A);
    vfLogOval(&l, 0.0f, H, R * 0.58f, E * 0.58f, 0xEBC48A);
    vfLogOval(&l, 0.0f, H, R * 0.30f, E * 0.30f, 0xB8804A);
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
