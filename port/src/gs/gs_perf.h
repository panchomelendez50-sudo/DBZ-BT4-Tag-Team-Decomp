/* BT4_PERF_LOG=1: one line a second on stderr, "PERF|", with where a tick's time goes on the game's thread and on
   the render thread (gs_perf.inc, part of gs_draw.c). Without the variable every hook is one test of gPerfOn. */
#ifndef GS_PERF_H
#define GS_PERF_H
#include <stdint.h>

enum { PERF_VU_NONE, PERF_VU_FIGHTER, PERF_VU_SHADOW, PERF_VU_STAGE, PERF_VU_EFFECT, PERF_VU_GROUPS };

/* times in ns, added up during a tick */
enum {
    PG_TICK, PG_CALC, PG_COPY, PG_LIST, PG_WAIT_DRAW, PG_WAIT_PAD, PG_WAIT_BLANK, PG_COUNT
};
extern int gPerfOn, gPerfEmit;
extern int gPerfVuGroup;                      /* what the vertex program that is running has drawn */
extern uint64_t gPerfVuNs[PERF_VU_GROUPS];
extern unsigned gPerfVuCalls[PERF_VU_GROUPS], gPerfVuTotal;
extern uint64_t gPerfGame[PG_COUNT];          /* the game's thread only */
extern uint32_t gPerfBlockAt;                 /* where the list's block lies in the game's memory */

struct GsDraw;
void Perf_Init(const unsigned *stat);
void Perf_StateDirty(void);                   /* scissor, frame buffer or marker: the view may change */
void Perf_BlockEnd(const uint32_t *tag, uint32_t qwc);
void Perf_WalkEnd(void);
void Perf_EndParts(const uint64_t *t, uint64_t now); /* gs_gpu.c: the five times of ending a picture */
void Perf_Emit(const struct GsDraw *d);       /* gs_gpu.c, one picture a second: before each draw, NULL after the last */
void Perf_GameTick(uint64_t slept, int threaded);
#endif
