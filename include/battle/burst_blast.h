#ifndef BATTLE_BURST_BLAST_H
#define BATTLE_BURST_BLAST_H
/* PC build: the planet of the stage-change scene breaking up, for a stage that leads to an added one.
 *
 * The scene's planet is a half shell around the origin (radius 50, z from -50 to 0). It is split once into
 * BLAST_CELLS pieces a half by the nearest of a set of directions; every edge between two pieces, or on the
 * rim, is closed with a wall down to the piece's own inner tip, so each one is a solid rock. The other half is
 * the same one mirrored. Only drawing: no rand(), nothing the simulation reads. */

#define BLAST_FRAME 80   /* the planet goes */
#define BLAST_LENGTH 210 /* the scene's length then (150 without it) */
#define BLAST_CELLS 44
#define BLAST_TRIS 1600
#define BLAST_VERTS 2400
#define BLAST_FANS 10

typedef struct BlastVtx {
    f32 pos[4];
    f32 st[4];
    f32 rgb[3];
} BlastVtx;

typedef struct BlastCell {
    f32 mid[3]; /* turns about this */
    f32 axis[3];
    f32 speed;
    f32 spin;
    f32 small; /* what is left of its size when it goes up in fire (burst_zero.h) */
} BlastCell;

static u8 sBlastCellOf[BLAST_TRIS];
static u8 sBlastWalls[BLAST_TRIS]; /* bit k: the edge k, k + 1 is a border */
static BlastCell sBlastCells[BLAST_CELLS];
static s32 sBlastTris;

static f32 Blast_Hash(s32 n) {
    u32 h = (u32)n * 0x9E3779B1u;

    h ^= h >> 15;
    h *= 0x85EBCA77u;
    h ^= h >> 13;
    return (f32)(h & 0xFFFF) * (1.0f / 65536.0f);
}

static void Blast_Unit(f32 *v) {
    f32 len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);

    if (len > 0.0001f) {
        v[0] /= len;
        v[1] /= len;
        v[2] /= len;
    }
}

/* Splits the shell. verts: 3 s16 a vertex; tris: 15 s16 a triangle, the first three its vertices. */
static void Blast_Build(const s16 *verts, const s16 *tris, s32 count, f32 scale) {
    static s16 same[BLAST_VERTS];
    static s16 fan[BLAST_VERTS][BLAST_FANS];
    static u8 fans[BLAST_VERTS];
    f32 seed[BLAST_CELLS][3];
    s32 num[BLAST_CELLS];
    s32 top = 0;
    s32 a, b, k, c, f;

    sBlastTris = 0;
    if (count <= 0 || count > BLAST_TRIS) {
        return;
    }
    for (a = 0; a < count * 15; a += 15) {
        for (k = 0; k < 3; k++) {
            if (tris[a + k] < 0 || tris[a + k] >= BLAST_VERTS) {
                return;
            }
            if (tris[a + k] >= top) {
                top = tris[a + k] + 1;
            }
        }
    }
    for (a = 0; a < top; a++) { /* the seams of the texture repeat vertices */
        for (b = 0; b < a; b++) {
            if (verts[a * 3] == verts[b * 3] && verts[a * 3 + 1] == verts[b * 3 + 1] &&
                verts[a * 3 + 2] == verts[b * 3 + 2]) {
                break;
            }
        }
        same[a] = b;
        fans[a] = 0;
    }
    for (c = 0; c < BLAST_CELLS; c++) {
        f32 z = ((f32)c + 0.5f) / BLAST_CELLS;
        f32 r = sqrtf(1.0f - z * z);
        f32 ang = (f32)c * 2.399963f + Blast_Hash(c) * 0.7f;

        seed[c][0] = cosf(ang) * r + (Blast_Hash(c + 100) - 0.5f) * 0.25f;
        seed[c][1] = sinf(ang) * r + (Blast_Hash(c + 200) - 0.5f) * 0.25f;
        seed[c][2] = -z;
        Blast_Unit(seed[c]);
        num[c] = 0;
        sBlastCells[c].mid[0] = sBlastCells[c].mid[1] = sBlastCells[c].mid[2] = 0.0f;
        sBlastCells[c].axis[0] = Blast_Hash(c + 300) - 0.5f;
        sBlastCells[c].axis[1] = Blast_Hash(c + 400) - 0.5f;
        sBlastCells[c].axis[2] = Blast_Hash(c + 500) - 0.5f;
        Blast_Unit(sBlastCells[c].axis);
        sBlastCells[c].speed = 40.0f + 65.0f * Blast_Hash(c + 600);
        sBlastCells[c].spin = 0.7f + 1.9f * Blast_Hash(c + 700);
        {
            f32 part = Blast_Hash(c + 800);

            sBlastCells[c].small = 0.18f + 0.6f * part * part * part;
        }
    }
    for (a = 0; a < count; a++) {
        const s16 *t = &tris[a * 15];
        f32 m[3];
        f32 best = -1.0e9f;
        s32 at = 0;

        for (k = 0; k < 3; k++) {
            m[k] = (f32)(verts[t[0] * 3 + k] + verts[t[1] * 3 + k] + verts[t[2] * 3 + k]) * scale / 12288.0f;
        }
        for (c = 0; c < BLAST_CELLS; c++) {
            f32 dot = m[0] * seed[c][0] + m[1] * seed[c][1] + m[2] * seed[c][2];

            if (dot > best) {
                best = dot;
                at = c;
            }
        }
        sBlastCellOf[a] = at;
        num[at]++;
        for (k = 0; k < 3; k++) {
            s32 v = same[t[k]];

            sBlastCells[at].mid[k] += m[k];
            if (fans[v] < BLAST_FANS) {
                fan[v][fans[v]++] = a;
            }
        }
    }
    for (c = 0; c < BLAST_CELLS; c++) {
        for (k = 0; k < 3 && num[c] != 0; k++) {
            sBlastCells[c].mid[k] = sBlastCells[c].mid[k] / num[c] * 0.82f;
        }
    }
    for (a = 0; a < count; a++) {
        const s16 *t = &tris[a * 15];

        sBlastWalls[a] = 0;
        for (k = 0; k < 3; k++) {
            s32 v = same[t[k]];
            s32 w = same[t[(k + 1) % 3]];
            s32 inside = 0;

            for (f = 0; f < fans[v]; f++) {
                s32 o = fan[v][f];
                const s16 *u = &tris[o * 15];

                if (o != a && sBlastCellOf[o] == sBlastCellOf[a] &&
                    (same[u[0]] == w || same[u[1]] == w || same[u[2]] == w)) {
                    inside = 1;
                    break;
                }
            }
            if (!inside) {
                sBlastWalls[a] |= 1 << k;
            }
        }
    }
    sBlastTris = count;
}

/* One piece's place at `sec` seconds after the break: rows of the turn, and where its middle is. */
typedef struct BlastPose {
    f32 m[3][3];
    f32 mid[3];
    f32 at[3];
    f32 size;
} BlastPose;

static void Blast_Pose(BlastPose *o, s32 cell, s32 back, f32 sec) {
    const BlastCell *c = &sBlastCells[cell];
    f32 side = back ? -1.0f : 1.0f;
    f32 ang = c->spin * sec * side;
    f32 s = sinf(ang);
    f32 n = cosf(ang);
    f32 q = 1.0f - n;
    f32 x = c->axis[0];
    f32 y = c->axis[1];
    f32 z = c->axis[2] * side;
    /* thrown at once, slower and slower */
    f32 far_ = c->speed * (back ? 0.85f : 1.0f) * (1.0f - 1.0f / (1.0f + 1.3f * sec + 0.6f * sec * sec)) * 1.3f;
    f32 dir[3];
    s32 k;

    o->size = 1.0f;
    o->m[0][0] = n + x * x * q;
    o->m[0][1] = x * y * q - z * s;
    o->m[0][2] = x * z * q + y * s;
    o->m[1][0] = y * x * q + z * s;
    o->m[1][1] = n + y * y * q;
    o->m[1][2] = y * z * q - x * s;
    o->m[2][0] = z * x * q - y * s;
    o->m[2][1] = z * y * q + x * s;
    o->m[2][2] = n + z * z * q;
    o->mid[0] = c->mid[0];
    o->mid[1] = c->mid[1];
    o->mid[2] = c->mid[2] * side;
    for (k = 0; k < 3; k++) {
        dir[k] = o->mid[k];
    }
    Blast_Unit(dir);
    if (!back) { /* the camera is 60 in front of the surface: they go round it, not through it */
        f32 flat = sqrtf(dir[0] * dir[0] + dir[1] * dir[1]);

        if (flat < 0.05f) {
            dir[0] = 0.05f;
            flat = sqrtf(dir[0] * dir[0] + dir[1] * dir[1]);
        }
        if (flat < 0.75f) {
            dir[0] *= 0.75f / flat;
            dir[1] *= 0.75f / flat;
        }
        dir[2] *= 0.22f;
    }
    for (k = 0; k < 3; k++) {
        o->at[k] = o->mid[k] + dir[k] * far_;
    }
}

static void Blast_Place(f32 *out, const BlastPose *o, const f32 *p) {
    f32 d[3];
    s32 k;

    for (k = 0; k < 3; k++) {
        d[k] = (p[k] - o->mid[k]) * o->size;
    }
    for (k = 0; k < 3; k++) {
        out[k] = o->m[k][0] * d[0] + o->m[k][1] * d[1] + o->m[k][2] * d[2] + o->at[k];
    }
    out[3] = 1.0f;
}

static f32 Blast_Clamp(f32 v) {
    return v < 0.0f ? 0.0f : v > 255.0f ? 255.0f : v;
}

/* The three corners of triangle `tri` on the piece's outside. rgb: 128 leaves the texture as it is. */
static void Blast_Outer(BlastVtx *out, const BlastPose *o, const s16 *verts, const s16 *t, f32 scale, s32 back,
                        f32 heat) {
    s32 k;

    for (k = 0; k < 3; k++) {
        const s16 *v = &verts[t[k] * 3];
        const u8 *col = (const u8 *)&t[9 + k * 2];
        f32 p[3];
        f32 n[3];
        f32 lit;
        s32 i;

        for (i = 0; i < 3; i++) {
            p[i] = (f32)v[i] * scale * (1.0f / 4096.0f);
        }
        if (back) {
            p[2] = -p[2];
        }
        Blast_Place(out[k].pos, o, p);
        for (i = 0; i < 3; i++) {
            n[i] = (o->m[i][0] * p[0] + o->m[i][1] * p[1] + o->m[i][2] * p[2]) * (1.0f / 50.0f);
        }
        lit = -0.45f * n[0] - 0.85f * n[2];
        lit = 0.45f + (lit > 0.0f ? lit * 0.75f : 0.0f);
        out[k].st[0] = (f32)t[3 + k * 2] * (1.0f / 4096.0f);
        out[k].st[1] = (f32)t[4 + k * 2] * (1.0f / 4096.0f);
        out[k].st[2] = out[k].st[3] = 0.0f;
        out[k].rgb[0] = Blast_Clamp(col[0] * lit + heat * 150.0f);
        out[k].rgb[1] = Blast_Clamp(col[1] * lit + heat * 60.0f);
        out[k].rgb[2] = Blast_Clamp(col[2] * lit + heat * 12.0f);
    }
}

/* The wall below edge k: crust at the border, molten at the tip. rgb is the colour itself. */
static void Blast_Wall(BlastVtx *out, const BlastPose *o, const s16 *verts, const s16 *t, f32 scale, s32 back,
                       f32 heat, s32 k) {
    f32 p[3][3];
    s32 i;
    s32 j;

    for (j = 0; j < 2; j++) {
        const s16 *v = &verts[t[(k + j) % 3] * 3];

        for (i = 0; i < 3; i++) {
            p[j][i] = (f32)v[i] * scale * (1.0f / 4096.0f);
        }
        if (back) {
            p[j][2] = -p[j][2];
        }
    }
    for (i = 0; i < 3; i++) {
        p[2][i] = o->mid[i] * 0.62f;
    }
    for (j = 0; j < 3; j++) {
        Blast_Place(out[j].pos, o, p[j]);
    }
    { /* flat shaded, each facet with a tone of its own: broken rock */
        f32 a[3];
        f32 b[3];
        f32 n[3];
        f32 lit;

        for (i = 0; i < 3; i++) {
            a[i] = out[1].pos[i] - out[0].pos[i];
            b[i] = out[2].pos[i] - out[0].pos[i];
        }
        n[0] = a[1] * b[2] - a[2] * b[1];
        n[1] = a[2] * b[0] - a[0] * b[2];
        n[2] = a[0] * b[1] - a[1] * b[0];
        Blast_Unit(n);
        lit = 0.45f * n[0] + 0.85f * n[2];
        lit = (0.35f + (lit < 0.0f ? -lit : lit) * 0.8f) * (0.6f + 0.8f * Blast_Hash(t[k] * 7 + t[(k + 1) % 3] * 3));
        for (j = 0; j < 3; j++) {
            f32 hot = heat * (j < 2 ? 0.35f + 0.5f * Blast_Hash(t[(k + j) % 3] + 6000) : 1.6f);

            out[j].rgb[0] = Blast_Clamp(78.0f * lit + 185.0f * hot);
            out[j].rgb[1] = Blast_Clamp(62.0f * lit + 85.0f * hot * hot + 25.0f * hot);
            out[j].rgb[2] = Blast_Clamp(55.0f * lit + 40.0f * hot * hot);
        }
    }
}

/* How hot the pieces are: 1 when it breaks, a fifth of it a second later. */
static f32 Blast_Heat(f32 sec) {
    return 1.0f / (1.0f + 2.5f * sec + 2.0f * sec * sec);
}
#endif
