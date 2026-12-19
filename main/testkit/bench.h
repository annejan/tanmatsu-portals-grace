#pragma once
// =====================================================================
//  Bench  --  what drawing costs on the badge, with nobody at it
// ---------------------------------------------------------------------
//  Only in a build with `make BENCH=1`. /sd/portals/bench.txt starts it:
//  its first word is the seconds per scene, the rest demo names
//  (main/demo.h). The file is emptied before the run, so a crash cannot
//  start it again. Each scene plays its solution while the frames take
//  turns between one core and two, at half and at full resolution: all
//  four see the same scene in the same run. Now and then one frame is
//  drawn on one core and on two and compared, pixel for pixel. The
//  result goes to /sd/portals/bench-result.txt, then back to the launcher.
// =====================================================================
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool (*select)(char const* name);  // play this demo from its start
    void (*dual)(bool on);             // draw on both cores?
    uint32_t (*hash)(void);            // draw the current frame again, hash its pixels
} bench_hooks_t;

void bench_start(bench_hooks_t const* hooks);
void bench_update(void);             // once a frame, before drawing
bool bench_on(void);
bool bench_half(void);               // this frame's resolution
void bench_frame(int64_t render_us);  // this frame's cost
