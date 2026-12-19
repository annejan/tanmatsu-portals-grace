// =====================================================================
//  Bench  --  what drawing costs on the badge (see bench.h)
// =====================================================================
#ifdef PORTALS_BENCH
#include "bench.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../card.h"
#include "bsp/device.h"
#include "esp_timer.h"
#include "synthengine3d.h"

#define TRIGGER  "/sd/portals/bench.txt"
#define RESULT   "/sd/portals/bench-result.txt"
#define SCENES   24
#define CONFIGS  4   // bit 0: two cores, bit 1: full resolution
#define CHECK_US 1500000

static bench_hooks_t const* s_hooks;
static bool                 s_on;
static char                 s_names[SCENES][48];
static int                  s_n, s_k, s_cfg, s_checks, s_differ;
static int64_t              s_len_us, s_t0, s_check_at;
static struct {
    int     frames;
    int64_t us, worst, flat, tex, px;
} s_acc[SCENES][CONFIGS];

static void scene_start(int k) {
    s_k = k;
    if (!s_hooks->select(s_names[k])) s_names[k][0] = '\0';
    s_t0       = esp_timer_get_time();
    s_check_at = s_t0 + CHECK_US;
}

void bench_start(bench_hooks_t const* hooks) {
    s_hooks = hooks;
    char  text[SCENES * 48] = "";
    FILE* f                 = card_fopen(TRIGGER, "r");
    if (f == NULL) return;
    size_t const n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = '\0';
    char* p       = text;
    long const s  = strtol(p, &p, 10);
    while (s > 0 && s_n < SCENES) {
        p += strspn(p, " \r\n\t");
        size_t const len = strcspn(p, " \r\n\t");
        if (len == 0) break;
        snprintf(s_names[s_n++], sizeof(s_names[0]), "%.*s", (int)len, p);
        p += len;
    }
    f = card_fopen(TRIGGER, "w");  // emptied: one run
    if (f == NULL) return;
    fclose(f);
    if (s_n == 0) return;
    s_len_us = s * 1000000;
    s_on     = true;
    printf("BENCH start: %d scenes of %ld s\n", s_n, s);
    scene_start(0);
}

bool bench_on(void) {
    return s_on;
}
bool bench_half(void) {
    return (s_cfg & 2) == 0;
}

static void finish(void) {
    FILE* f = card_fopen(RESULT, "w");
    if (f != NULL) {
        fprintf(f, "# render ms a frame: mean/worst; flat and textured core-ms; kpx covered in the last pass\n");
        for (int k = 0; k < s_n; k++) {
            for (int c = 0; c < CONFIGS; c++) {
                double const n = s_acc[k][c].frames > 0 ? s_acc[k][c].frames : 1;
                fprintf(f, "%s\t%s\t%d core\t%d frames\t%.2f\t%.2f\t%.2f\t%.2f\t%.0f\n", s_names[k][0] ? s_names[k] : "?",
                        c & 2 ? "full" : "half", c & 1 ? 2 : 1, s_acc[k][c].frames, (double)s_acc[k][c].us / n / 1000.0,
                        (double)s_acc[k][c].worst / 1000.0, (double)s_acc[k][c].flat / n / 1000.0,
                        (double)s_acc[k][c].tex / n / 1000.0, (double)s_acc[k][c].px / n / 1000.0);
            }
        }
        fprintf(f, "compared\t%d frames\t%d differ\n", s_checks, s_differ);
        fclose(f);
    }
    printf("BENCH done\n");
    fflush(stdout);
    s_on = false;
    vTaskDelay(pdMS_TO_TICKS(300));
    audio_mixer_shutdown();
    bsp_device_restart_to_launcher();
}

void bench_update(void) {
    if (!s_on) return;
    s_cfg = (s_cfg + 1) % CONFIGS;
    s_hooks->dual((s_cfg & 1) != 0);
    if (esp_timer_get_time() - s_t0 < s_len_us) return;
    if (s_k + 1 < s_n)
        scene_start(s_k + 1);
    else
        finish();
}

void bench_frame(int64_t render_us) {
    if (!s_on) return;
    int     tn, ln, xn;
    int64_t tu, lu, xu, tp, xp;
    scene_raster_stats(&tn, &ln, &tu, &lu);
    scene_textured_stats(&xn, &xu);
    scene_fill_stats(&tp, &xp, NULL, NULL);
    s_acc[s_k][s_cfg].frames++;
    s_acc[s_k][s_cfg].us += render_us;
    s_acc[s_k][s_cfg].flat += tu;
    s_acc[s_k][s_cfg].tex += xu;
    s_acc[s_k][s_cfg].px += tp + xp;
    if (render_us > s_acc[s_k][s_cfg].worst) s_acc[s_k][s_cfg].worst = render_us;
    if (esp_timer_get_time() < s_check_at) return;
    s_check_at = esp_timer_get_time() + CHECK_US;
    s_hooks->dual(false);
    uint32_t const one = s_hooks->hash();
    s_hooks->dual(true);
    uint32_t const two = s_hooks->hash();
    s_checks++;
    if (one != two) s_differ++;
}
#endif
