/*
 * nightmare_achievements.c - local achievement tracking and Recomp Achievements events.
 *
 * The local list is always available (window and headless). Each unlock is saved
 * under RECOMPLAUNCHER_DATA when RecompLauncher starts the game, otherwise in
 * achievements.txt in the working directory. The same unlock also fires the
 * matching Recomp Achievements event for the launcher's hosted list.
 */
#include "nightmare_achievements.h"

#include "rl_achievements.h"
#ifdef CYC_WITH_RECOMP_UI
#include "cyc_ui.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NM_VERSION
#define NM_VERSION "1.0.0"
#endif

#define NM_ACH_COUNT 10
#define NM_ACH_ALL ((1u << NM_ACH_COUNT) - 1u)

static const NmAchievement k_ach[NM_ACH_COUNT] = {
    { 1,  "game_start",    "Welcome to Elm Street", "Start a game.",                         5,  "progression" },
    { 2,  "enter_dream",   "Sweet Dreams",          "Fall into the Dream World.",            10, "progression" },
    { 3,  "first_warrior", "Dream Warrior",         "Unlock your first Dream Warrior.",      10, "progression" },
    { 4,  "all_warriors",  "Dream Team",            "Unlock all three Dream Warriors.",      25, "progression" },
    { 5,  "warrior_form",  "Warrior Within",        "Transform into a Dream Warrior.",       10, "progression" },
    { 6,  "bones_10",      "Bone Collector",        "Collect 10 bones in one stage.",        10, "progression" },
    { 7,  "bones_31",      "Bone Dry",              "Collect 31 bones in one stage.",        25, "progression" },
    { 8,  "boss_slain",    "No More Nightmares",    "Defeat a stage boss.",                  25, "progression" },
    { 9,  "final_stage",   "Elm Street High",       "Reach the final stage.",                25, "progression" },
    { 10, "beat_game",     "Freddy's End",          "Beat the game.",                        50, "win" },
};

static bool s_inited;
static bool s_casual;
static bool s_primed;
static bool s_saw_boss;
static uint32_t s_unlocked;
static uint32_t s_blocked;
static uint32_t s_event_sent;
static uint8_t s_prev_0104;
static uint8_t s_prev_06a2;
static int s_toast_frames;
static unsigned s_frame;
static char s_path[1024];

static void resolve_path(void)
{
    const char *override = getenv("NIGHTMARE_ACH_FILE");
    if (override && *override) {
        snprintf(s_path, sizeof s_path, "%s", override);
        return;
    }
    const char *data = getenv("RECOMPLAUNCHER_DATA");
    if (data && *data) {
        snprintf(s_path, sizeof s_path, "%s/achievements.txt", data);
        return;
    }
    snprintf(s_path, sizeof s_path, "achievements.txt");
}

static void load_progress(void)
{
    FILE *f = fopen(s_path, "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') ++p;
        if (*p == '#' || *p == '\n' || *p == '\r' || !*p) continue;
        long id = strtol(p, NULL, 10);
        if (id >= 1 && id <= NM_ACH_COUNT) s_unlocked |= 1u << (unsigned)(id - 1);
    }
    fclose(f);
}

static void save_progress(void)
{
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", s_path);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, "# A Nightmare on Elm Street Recomp - unlocked achievement ids\n");
    for (int i = 0; i < NM_ACH_COUNT; ++i)
        if (s_unlocked & (1u << i)) fprintf(f, "%u\n", k_ach[i].id);
    fclose(f);
    remove(s_path);
    if (rename(tmp, s_path) != 0) remove(tmp);
}

static void toast_show(const NmAchievement *a)
{
#ifdef CYC_WITH_RECOMP_UI
    char body[256];
    snprintf(body, sizeof body, "%s (+%d)", a->title, a->points);
    cyc_ui_set_toast("Achievement unlocked", body);
    s_toast_frames = 180;
#else
    (void)a;
#endif
}

static void toast_clear(void)
{
#ifdef CYC_WITH_RECOMP_UI
    cyc_ui_set_toast(NULL, NULL);
#endif
}

static void trigger(int index, bool blocked)
{
    if (index < 0 || index >= NM_ACH_COUNT) return;
    const NmAchievement *a = &k_ach[index];
    uint32_t bit = 1u << (unsigned)index;
    if (!(s_event_sent & bit)) {
        s_event_sent |= bit;
        rl_ach_event(a->event);
    }
    if (blocked) {
        s_blocked |= bit;
        return;
    }
    if (s_unlocked & bit) return;
    s_unlocked |= bit;
    save_progress();
    printf("[achievements] unlocked: %s (%d points)\n", a->title, a->points);
    fflush(stdout);
    toast_show(a);
}

void nm_ach_init(void)
{
    if (s_inited) return;
    s_inited = true;
    resolve_path();
    load_progress();
    rl_ach_set_info("nightmare-on-elm-street", NM_VERSION);
    rl_ach_init("", NULL, NULL);
    for (int i = 0; i < NM_ACH_COUNT; ++i)
        if (s_unlocked & (1u << i)) rl_ach_event_earlier(k_ach[i].event);
    atexit(nm_ach_shutdown);
}

void nm_ach_shutdown(void)
{
    if (!s_inited) return;
    s_inited = false;
    rl_ach_shutdown();
}

void nm_ach_reset_state(void)
{
    s_primed = false;
    s_saw_boss = false;
    s_prev_0104 = 0;
    s_prev_06a2 = 0;
    s_frame = 0;
}

void nm_ach_mark_casual(void)
{
    if (s_casual) return;
    s_casual = true;
    rl_ach_casual("cheats");
}

void nm_ach_frame(const uint8_t *ram, bool gameplay, bool cheats_active)
{
    if (!s_inited) nm_ach_init();
    rl_ach_frame();
    if (s_toast_frames > 0 && --s_toast_frames == 0) toast_clear();
    if (!ram) return;

    if (!s_primed) {
        s_primed = true;
        s_prev_0104 = ram[0x0104];
        s_prev_06a2 = ram[0x06A2];
    }
    bool blocked = cheats_active || s_casual;

    if (gameplay) {
        trigger(0, blocked);                                             /* game_start */
        if (ram[0x06A2] == 1 && s_prev_06a2 == 0) trigger(1, blocked);   /* enter_dream */
        if ((ram[0x06BE] & 7) != 0) trigger(2, blocked);                 /* first_warrior */
        if ((ram[0x06BE] & 7) == 7) trigger(3, blocked);                 /* all_warriors */
        if ((ram[0x06BE] & 7) != 0 && ram[0x054D] >= 1 && ram[0x054D] <= 3)
            trigger(4, blocked);                                         /* warrior_form */
        if (ram[0x06EB] >= 10) trigger(5, blocked);                      /* bones_10 */
        if (ram[0x06EB] >= 31) trigger(6, blocked);                      /* bones_31 */
        if (ram[0x0113] >= 0x10) s_saw_boss = true;
        if (s_saw_boss && ram[0x0113] == 0) {                            /* boss_slain */
            trigger(7, blocked);
            s_saw_boss = false;
        }
        if (ram[0x06EF] == 0x10) trigger(8, blocked);                    /* final_stage */
    } else {
        s_saw_boss = false;
    }
    /* $0104 is scratch during menus, but it is incremented on the final stage
       clear path ($9E84) while $06EF is still 0x10. */
    if (ram[0x06EF] == 0x10 && ram[0x0104] > s_prev_0104) trigger(9, blocked); /* beat_game */
    s_prev_0104 = ram[0x0104];
    s_prev_06a2 = ram[0x06A2];
    ++s_frame;
}

int nm_ach_count(void) { return NM_ACH_COUNT; }

const NmAchievement *nm_ach_get(int index)
{
    if (index < 0 || index >= NM_ACH_COUNT) return NULL;
    return &k_ach[index];
}

bool nm_ach_unlocked(int index)
{
    if (index < 0 || index >= NM_ACH_COUNT) return false;
    return (s_unlocked & (1u << (unsigned)index)) != 0;
}

int nm_ach_unlocked_count(void)
{
    uint32_t v = s_unlocked & NM_ACH_ALL;
    int n = 0;
    while (v) { n += (int)(v & 1u); v >>= 1; }
    return n;
}
