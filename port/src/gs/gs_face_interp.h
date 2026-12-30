#ifndef GS_FACE_INTERP_H
#define GS_FACE_INTERP_H
#include <math.h>
#include <string.h>
/* A fighter's face is another mesh for each shape of the mouth (ObjDraw_DrawParts: mdl->chains), so in the tick the
   mouth opens or closes it has no partner by its vertices, and one that moves fast is not "nearly where it was"
   either: it stayed at this picture's place while the body was drawn on its way there, a face ahead of its head
   when flying and talking. What does not change with the mouth is where the part hangs: its two pivots. Returns the
   free block of the previous picture drawn the same way for the same object with the very same pivots (the nearest
   of several), -1 = none. */
static int GsFace_Partner(const Vu0Uniform *c, const Vu0Uniform *prev, uint32_t count, const uint8_t *used,
                          const uint16_t *prevKind, uint16_t kind, const uint32_t *prevView, uint32_t view,
                          const uint32_t *prevObject, uint32_t object) {
    const float *cf = (const float *)c;
    float bestDist = 0.0f;
    uint32_t j;
    int k, best = -1;

    if ((kind >> 6) != 1) {
        return -1; /* (only the models with bones and pivots) */
    }
    if (c->pivotA[0] == 0.0f && c->pivotA[1] == 0.0f && c->pivotA[2] == 0.0f) {
        return -1; /* (no pivot: it names nothing) */
    }
    for (j = 0; j < count; j++) {
        const float *pf = (const float *)&prev[j];
        float dist = 0.0f;

        if (used[j] || prevKind[j] != kind || prevView[j] != view || prevObject[j] != object ||
            memcmp(prev[j].pivotA, c->pivotA, 8 * sizeof(float)) != 0) {
            continue;
        }
        for (k = 0; k < 32; k++) {
            dist += fabsf(pf[k] - cf[k]);
        }
        if (best < 0 || dist < bestDist) {
            best = (int)j;
            bestDist = dist;
        }
    }
    return best;
}
#endif
