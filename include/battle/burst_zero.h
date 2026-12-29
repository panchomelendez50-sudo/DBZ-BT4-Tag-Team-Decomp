#ifndef BATTLE_BURST_ZERO_H
#define BATTLE_BURST_ZERO_H
/* PC build: the planet's end told at length, when the scene's texture pack brings the three pictures for it
 * ([7] a jet of flame, [8] the explosion, [9] the ring of light): the camera draws back, a ring of light grows
 * round the planet, flames burst out of its edge while the sky turns red, a flash, and it goes up in fire, still
 * burning when the stage change's own white covers the screen.
 *
 * Only the picture: what to draw at a frame is worked out from the frame alone. The planet itself, and its
 * pieces after the flash, are burst_blast.h's and the scene's model. */

/* The scene is written in ticks, 270 of them, and lasts what the game's own does: 150 frames, 30 a second. */
#define ZERO_BOOM 150    /* tick of the flash: the planet goes */
#define ZERO_LENGTH 150  /* frames */
#define ZERO_PACE 1.8f   /* ticks a frame */
#define ZERO_BREAK 84    /* first frame from ZERO_BOOM on */
#define ZERO_TEXTURES 10 /* what the pack must have */
#define ZERO_QUADS 24
#define ZERO_LENS 1.593f /* the battle's view is wide: this one is as if taken from farther away */

typedef struct ZeroView {
    f32 eye[3];
    f32 right[3];
    f32 down[3];
    f32 fwd[3];
    f32 rim; /* the planet's edge as seen from here, measured on the plane through its middle */
} ZeroView;

typedef struct ZeroQuad {
    s32 tex;       /* in the pack; -1: the whole screen, plain */
    s32 add;       /* light on what is there, or over it */
    s32 over;      /* 0: hidden by what is in front of it */
    f32 pos[4][3]; /* (0, 1) (1, 1) (0, 0) (1, 0) of the picture */
    s32 rgb[3];    /* 128 leaves the picture as it is */
    s32 alpha;     /* 128 whole */
} ZeroQuad;

static f32 Zero_Step(f32 a, f32 b, f32 x) {
    f32 t = (x - a) / (b - a);

    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}

static void Zero_View(ZeroView *v, f32 frame) {
    f32 k = Zero_Step(0.0f, 105.0f, frame);
    f32 dist;
    s32 i;

    v->eye[0] = 4.0f + 4.0f * k;
    v->eye[1] = 22.0f + 6.0f * k;
    v->eye[2] = -118.0f - 82.0f * k;
    v->fwd[0] = -v->eye[0];
    v->fwd[1] = 2.0f - v->eye[1];
    v->fwd[2] = -v->eye[2];
    dist = sqrtf(v->fwd[0] * v->fwd[0] + v->fwd[1] * v->fwd[1] + v->fwd[2] * v->fwd[2]);
    for (i = 0; i < 3; i++) {
        v->fwd[i] /= dist;
    }
    dist = sqrtf(v->fwd[0] * v->fwd[0] + v->fwd[2] * v->fwd[2]);
    v->right[0] = -v->fwd[2] / dist;
    v->right[1] = 0.0f;
    v->right[2] = v->fwd[0] / dist;
    v->down[0] = v->fwd[1] * v->right[2] - v->fwd[2] * v->right[1];
    v->down[1] = v->fwd[2] * v->right[0] - v->fwd[0] * v->right[2];
    v->down[2] = v->fwd[0] * v->right[1] - v->fwd[1] * v->right[0];
    dist = v->eye[0] * v->eye[0] + v->eye[1] * v->eye[1] + v->eye[2] * v->eye[2];
    v->rim = 50.0f * sqrtf(dist / (dist - 2500.0f));
}

/* A picture facing the camera. (x, y): its middle from `at`, to the right and down; (ux, uy): from there to its
   upper border; wide: to its right border. */
static ZeroQuad *Zero_Put(ZeroQuad *q, const ZeroView *v, s32 tex, const f32 *at, f32 x, f32 y, f32 ux, f32 uy,
                          f32 wide, f32 alpha) {
    f32 len = sqrtf(ux * ux + uy * uy);
    f32 rx = -uy / len * wide;
    f32 ry = ux / len * wide;
    s32 c;
    s32 i;

    if (alpha <= 0.0f) {
        return q;
    }
    q->tex = tex;
    q->add = 1;
    q->over = 1;
    for (c = 0; c < 4; c++) {
        f32 px = x + ((c & 1) ? rx : -rx) + ((c & 2) ? ux : -ux);
        f32 py = y + ((c & 1) ? ry : -ry) + ((c & 2) ? uy : -uy);

        for (i = 0; i < 3; i++) {
            q->pos[c][i] = at[i] + v->right[i] * px + v->down[i] * py;
        }
    }
    q->rgb[0] = q->rgb[1] = q->rgb[2] = 128;
    q->alpha = (s32)((alpha > 1.0f ? 1.0f : alpha) * 128.0f);
    return q + 1;
}

/* A soft round light, `size` across its bright half. */
static ZeroQuad *Zero_Light(ZeroQuad *q, const ZeroView *v, const f32 *at, f32 size, s32 g, s32 b) {
    s32 n;

    for (n = 0; n < 2; n++) {
        ZeroQuad *from = q;
        f32 r = size * (n == 0 ? 1.3f : 2.3f);

        q = Zero_Put(q, v, 1, at, 0.0f, 0.0f, 0.0f, -r, r, n == 0 ? 1.0f : 0.3f);
        if (q != from) {
            from->rgb[1] = g;
            from->rgb[2] = b;
        }
    }
    return q;
}

static ZeroQuad *Zero_Screen(ZeroQuad *q, f32 r, f32 g, f32 b, s32 over) {
    s32 i;

    q->tex = -1;
    q->add = 1;
    q->over = over;
    q->rgb[0] = (s32)r;
    q->rgb[1] = (s32)g;
    q->rgb[2] = (s32)b;
    for (i = 0; i < 12; i++) {
        q->pos[i / 3][i % 3] = 0.0f;
    }
    q->alpha = 128;
    return q + 1;
}

/* Everything but the planet, in the order it is drawn; returns how many. */
static s32 Zero_Scene(ZeroQuad *out, const ZeroView *v, f32 frame) {
    /* where on the edge (degrees, down is +), when, how long */
    static const f32 jets[8][3] = {
        { -38.0f, 62.0f, 1.55f },  { 205.0f, 74.0f, 0.80f }, { 168.0f, 86.0f, 0.72f }, { 118.0f, 96.0f, 0.95f },
        { -150.0f, 104.0f, 0.85f }, { 75.0f, 112.0f, 0.70f }, { -85.0f, 118.0f, 0.78f }, { 20.0f, 124.0f, 0.65f },
    };
    static const f32 fire[3][3] = { { 1.0f, 0.4f, 1.0f }, { 0.8f, 2.2f, 1.25f }, { 0.55f, 4.1f, 1.5f } };
    f32 mid[3] = { 0.0f, 0.0f, 0.0f };
    f32 crater[3] = { 0.0f, 0.0f, -50.0f };
    ZeroQuad *q = out;
    f32 R = v->rim;
    f32 since = frame - ZERO_BOOM;
    f32 red = Zero_Step(60.0f, ZERO_BOOM - 5, frame);
    f32 dark = Zero_Step(ZERO_BOOM, ZERO_BOOM + 12, frame);
    s32 n;

    q = Zero_Screen(q, ((5.0f + 195.0f * red) * (1.0f - dark) + 105.0f * dark),
                    ((8.0f + 16.0f * red) * (1.0f - dark) + 10.0f * dark),
                    ((60.0f - 20.0f * red) * (1.0f - dark) + 28.0f * dark), 0);
    if (since < 0.0f) {
        for (n = 0; n < 8; n++) {
            f32 g = frame - jets[n][1];
            f32 ang = jets[n][0] * (3.14159265f / 180.0f);
            f32 x = cosf(ang);
            f32 y = sinf(ang);
            f32 len;
            ZeroQuad *from = q;

            if (g <= 0.0f) {
                continue;
            }
            len = R * jets[n][2] * (0.35f + 0.65f * Zero_Step(0.0f, 34.0f, g)) * Zero_Step(0.0f, 9.0f, g) *
                  (1.0f + 0.05f * sinf(frame * 0.9f + jets[n][0]));
            q = Zero_Put(q, v, 7, mid, x * (R * 0.93f + len), y * (R * 0.93f + len), x * len, y * len, len * 0.62f, 1.0f);
            from->over = 0;
        }
        { /* the picture has the planet's edge at 0.60 of its half */
            f32 r = R / 0.60f * (1.0f + 0.03f * sinf(frame * 0.5f));

            q = Zero_Put(q, v, 9, mid, 0.0f, 0.0f, 0.0f, -r, r, Zero_Step(25.0f, ZERO_BOOM - 8, frame));
            q = Zero_Put(q, v, 9, mid, 0.0f, 0.0f, 0.0f, -r * 1.08f, r * 1.08f, Zero_Step(80.0f, ZERO_BOOM, frame) * 0.6f);
        }
        q = Zero_Light(q, v, crater, 7.0f + 1.5f * sinf(frame * 0.7f) + 60.0f * Zero_Step(ZERO_BOOM - 14, ZERO_BOOM, frame),
                       112, 82);
        return q - out;
    }
    for (n = 0; n < 3; n++) {
        ZeroQuad *from = q;
        f32 r = R * (0.7f + 3.5f * (1.0f - 1.0f / (1.0f + since * 0.055f * fire[n][2]))) * fire[n][0];
        f32 ang = fire[n][1] + since * ((n & 1) ? -0.0012f : 0.0012f);

        q = Zero_Put(q, v, 8, mid, 0.0f, 0.0f, sinf(ang) * r, -cosf(ang) * r, r,
                     n == 0 ? 1.0f : 0.85f);
        if (q != from) {
            from->add = 0;
            from->over = 0; /* the pieces come out of it */
            from->rgb[1] = (s32)(128.0f * (1.0f - 0.30f * Zero_Step(25.0f, 95.0f, since)));
            from->rgb[2] = (s32)(128.0f * (1.0f - 0.55f * Zero_Step(15.0f, 80.0f, since)));
        }
    }
    if (since < 70.0f) {
        q = Zero_Light(q, v, mid, R * (0.45f + 0.55f * Zero_Step(0.0f, 14.0f, since)) * (1.0f - Zero_Step(14.0f, 70.0f, since)) + 0.1f,
                       120, 100);
    }
    if (since > 95.0f) { /* it swells into the white */
        q = Zero_Light(q, v, mid, R * 1.8f * Zero_Step(95.0f, 175.0f, since) + 0.1f, 120, 100);
    }
    if (since < 9.0f) {
        f32 w = 255.0f * (1.0f - since / 9.0f);

        q = Zero_Screen(q, w, w, w, 1);
    }
    return q - out;
}

/* How bright the planet is. */
static f32 Zero_Glow(f32 frame) {
    return 1.0f + 0.30f * Zero_Step(20.0f, ZERO_BOOM, frame) * (1.0f + 0.25f * sinf(frame * 0.35f));
}
#endif
