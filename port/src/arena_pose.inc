/* The character select's 3D view of a mod: its own standing motion (its animation file's motion 0, the one it fights
 * with) set on the floor by the soles of its own model, and how tall that model is.
 *
 * A mod built on another fighter's place answers with neither: the disc's viewer pose and camera distance of that
 * place were made for another body, and a hip a unit too low buries the feet. The hip of a motion is absolute. */
typedef struct ArenaBody {
    float local[71][3], head[71][3];
    int parent[71];
    float (*sole[2])[3]; /* the vertices of nodes 11 and 15, from the node */
    int soles[2];
    float tall;          /* the head's node above the floor */
} ArenaBody;
static const signed char kArenaLeg[12][2] = {{0, -1}, {1, 0}, {2, 1}, {3, 2}, {8, 3}, {9, 8}, {10, 9}, {11, 10}, {12, 3}, {13, 12}, {14, 13}, {15, 14}};
#define ARENA_SOLES 6000

static uint32_t arena_u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t arena_u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }

static void arena_body_free(ArenaBody *b) {
    free(b->sole[0]);
    free(b->sole[1]);
    b->sole[0] = b->sole[1] = NULL;
}

/* The model part (2) of a costume file. */
static int arena_body(const uint8_t *m, uint32_t size, ArenaBody *b) {
    int stack[128], depth = 0, cur = -1, n, k, i, seen[71] = {0};
    uint32_t p, est;
    float scale;

    memset(b, 0, sizeof(*b));
    if (m == NULL || size < 0x80 || memcmp(m, "pmdl", 4) != 0) return 0;
    for (k = 0; k < 2; k++) {
        if ((b->sole[k] = malloc(sizeof(float[3]) * ARENA_SOLES)) == NULL) goto bad;
    }
    p = arena_u32(m + 0x6C);
    for (n = 0; n < 512; n++) {
        uint32_t s;
        int pop, last, id;
        float at[3];

        if (p > size || size - p < 0x3C) goto bad;
        s = arena_u32(m + p);
        pop = arena_u16(m + p + 4);
        last = arena_u16(m + p + 6);
        id = arena_u16(m + p + 10);
        if (s > size - p) goto bad;
        memcpy(at, m + p + 0x30, 12);
        if (id < 71) {
            for (k = 0; k < 3; k++) {
                b->local[id][k] = at[k];
                b->head[id][k] = at[k] + (cur >= 0 ? b->head[cur][k] : 0.0f);
            }
            b->parent[id] = cur;
            seen[id] = 1;
            if (id == 11 || id == 15) {
                int f = id == 15;
                uint32_t q = p + (s > 0x6C && (arena_u32(m + p + 0x68) >> 24 & 0x7F) == 0x6C ? 0x68 : 0x70);

                while (s > 4 && q < p + s - 4) {
                    uint32_t w = arena_u32(m + q), cmd = w >> 24 & 0x7F, num = w >> 16 & 0xFF;

                    if (cmd < 0x60) { q += 4; continue; }
                    if (num != 5) {
                        for (i = 0; i < (int)num / 3; i++) {
                            uint32_t at4 = q + 4 + (uint32_t)i * 48;
                            float v[4];

                            if (at4 + 16 > p + s) break;
                            memcpy(v, m + at4, 16);
                            if (!(v[3] > 0.5f && fabsf(v[3]) < 1000.0f && fabsf(v[0]) < 1000.0f && fabsf(v[1]) < 1000.0f && fabsf(v[2]) < 1000.0f) ||
                                b->soles[f] >= ARENA_SOLES) continue;
                            for (k = 0; k < 3; k++) b->sole[f][b->soles[f]][k] = v[k] - b->head[id][k];
                            b->soles[f]++;
                        }
                    }
                    q += 4 + (num ? num : 256) * 16;
                }
            }
        }
        if (depth >= 128) goto bad;
        stack[depth++] = cur;
        cur = id < 71 ? id : cur;
        for (i = pop < depth ? pop : depth; i > 0; i--) cur = stack[--depth];
        if (last || s == 0) break;
        p += s;
    }
    for (i = 0; i < 12; i++) {
        if (!seen[kArenaLeg[i][0]] || b->parent[kArenaLeg[i][0]] != kArenaLeg[i][1]) goto bad;
    }
    if (!b->soles[0] || !b->soles[1] || b->local[2][1] > -0.5f) goto bad;
    est = arena_u32(m + 0x74);
    memcpy(&scale, &est, 4);
    if (!(scale > 0.05f && scale < 20.0f)) scale = 1.0f;
    b->tall = (seen[47] && b->head[47][1] < -1.0f ? -b->head[47][1] : -b->local[2][1] * 1.62f) * scale;
    return 1;
bad:
    arena_body_free(b);
    return 0;
}

static void arena_quat(const uint8_t *p, float *q) {
    uint64_t v;
    int big, i, k = 0;
    float rest = 1.0f;

    memcpy(&v, p, 8);
    big = (int)(v >> 60 & 3);
    for (i = 0; i < 4; i++) {
        if (i == big) continue;
        q[i] = (float)((v >> (k++ * 20)) & 0xFFFFF) * (1.41421356f / 1048575.0f) - 0.70710678f;
        rest -= q[i] * q[i];
    }
    q[big] = rest > 0.0f ? sqrtf(rest) : 0.0f;
}

/* A node's place (when its track has one) and turn at a frame. The motion has been checked (arena_pose_valid). */
static void arena_track(const uint8_t *a, int node, int frame, float *pos, float *q) {
    uint32_t at = arena_u16(a + 6 + 2 * node) * 4u;
    int flags, n, j, x, y;
    float t = 0.0f, r[4], d = 0.0f, one = 1.0f;

    q[0] = q[1] = q[2] = 0.0f;
    q[3] = 1.0f;
    if (at == 0 || (n = arena_u16(a + at + 2)) == 0) return;
    flags = arena_u16(a + at);
    x = y = n - 1;
    for (j = 0; j < n; j++) {
        int here = flags & 1 ? (n > 1 ? arena_u16(a + at + 4 + 8 * n + 2 * j) : 0) : (int)arena_u32(a + at + 4 + 24 * j + 12);

        if (here < frame) continue;
        x = y = j;
        if (here > frame && j > 0) {
            int before = flags & 1 ? arena_u16(a + at + 4 + 8 * n + 2 * (j - 1)) : (int)arena_u32(a + at + 4 + 24 * (j - 1) + 12);

            if (before < frame) {
                x = j - 1;
                t = (float)(frame - before) / (float)(here - before);
            }
        }
        break;
    }
    arena_quat(a + at + 4 + (flags & 1 ? 8 * x : 24 * x + 16), q);
    arena_quat(a + at + 4 + (flags & 1 ? 8 * y : 24 * y + 16), r);
    for (j = 0; j < 4; j++) d += q[j] * r[j];
    if (d < 0.0f) one = -1.0f;
    for (j = 0, d = 0.0f; j < 4; j++) {
        q[j] += (one * r[j] - q[j]) * t;
        d += q[j] * q[j];
    }
    d = d > 0.0f ? 1.0f / sqrtf(d) : 1.0f;
    for (j = 0; j < 4; j++) q[j] *= d;
    if (!(flags & 1)) {
        float u[3], v[3];

        memcpy(u, a + at + 4 + 24 * x, 12);
        memcpy(v, a + at + 4 + 24 * y, 12);
        for (j = 0; j < 3; j++) pos[j] = u[j] + (v[j] - u[j]) * t;
    }
}

/* How far under the floor the lowest sole gets in the whole motion (negative: it never touches it). `up` is the world's
   vertical as the hip's track sees it. */
static float arena_depth(const uint8_t *a, const ArenaBody *b, float *up) {
    int frames = arena_u16(a + 2) + 1, f, i, k, step = frames > 90 ? frames / 45 : 2;
    float deepest = -1.0e9f;

    for (f = 0; f < frames; f += step) {
        float row[71][3], high[71];

        for (i = 0; i < 12; i++) {
            const int node = kArenaLeg[i][0], from = kArenaLeg[i][1];
            const float down[3] = {0.0f, 1.0f, 0.0f}, *r = from < 0 ? down : row[from];
            float pos[3], q[4], x, y, z, w;

            memcpy(pos, b->local[node], sizeof(pos));
            arena_track(a, node, f, pos, q);
            if (node == 2 && f == 0) memcpy(up, r, 12);
            high[node] = (from < 0 ? 0.0f : high[from]) + r[0] * pos[0] + r[1] * pos[1] + r[2] * pos[2];
            x = q[0], y = q[1], z = q[2], w = q[3];
            row[node][0] = r[0] * (1 - 2 * (y * y + z * z)) + r[1] * 2 * (x * y + w * z) + r[2] * 2 * (x * z - w * y);
            row[node][1] = r[0] * 2 * (x * y - w * z) + r[1] * (1 - 2 * (x * x + z * z)) + r[2] * 2 * (y * z + w * x);
            row[node][2] = r[0] * 2 * (x * z + w * y) + r[1] * 2 * (y * z - w * x) + r[2] * (1 - 2 * (x * x + y * y));
        }
        for (k = 0; k < 2; k++) {
            const int node = k ? 15 : 11;

            for (i = 0; i < b->soles[k]; i++) {
                const float *v = b->sole[k][i], h = high[node] + row[node][0] * v[0] + row[node][1] * v[1] + row[node][2] * v[2];

                if (h > deepest) deepest = h;
            }
        }
    }
    return deepest;
}

/* The motion with its soles on the floor. */
static float arena_ground(uint8_t *a, const ArenaBody *b) {
    uint32_t at = arena_u16(a + 6 + 2 * 2) * 4u;
    float up[3] = {0.0f, 1.0f, 0.0f}, depth = arena_depth(a, b, up);
    int j, k;

    if (at == 0 || (arena_u16(a + at) & 1) || !(depth > -60.0f && depth < 60.0f)) return 0.0f;
    for (j = 0; j < arena_u16(a + at + 2); j++) {
        float pos[3];

        memcpy(pos, a + at + 4 + 24 * j, 12);
        for (k = 0; k < 3; k++) pos[k] -= up[k] * depth;
        memcpy(a + at + 4 + 24 * j, pos, 12);
    }
    return depth;
}
