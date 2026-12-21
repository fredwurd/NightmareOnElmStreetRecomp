/*
 * nightmare_extras.c - title additions for A Nightmare on Elm Street Recomp.
 *
 * Cheats write the game's own RAM (the same addresses the Game Genie and
 * Action Replay codes patch): Zzz meter, lives, hit counter, invulnerability
 * timer, Dream Warrior mask, boss HP and collected bones. The in-game menu
 * exposes them under "Cheats"; the launcher manifest exposes display settings.
 * Achievements live in nightmare_achievements.c.
 */
#include "cyc_host_extras.h"
#include "cyc_mod.h"
#include "cyc_core.h"
#include "rl_achievements.h"
#include "nightmare_achievements.h"

#ifdef CYC_WITH_RECOMP_UI
#include "cyc_input.h"
#include "cyc_ui.h"
#include "recomp_runtime_ui.h"
#endif
#ifdef CYC_WITH_SDL
#include <SDL.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    CH_INF_ZZZ = 0,
    CH_INF_LIVES,
    CH_INVINCIBLE,
    CH_INF_HEALTH,
    CH_ALL_WARRIORS,
    CH_ONE_HIT_BOSSES,
    CH_MAX_BONES,
    CH_COUNT
};

typedef struct NmCheatInfo {
    const char *key;   /* config.ini [Game] key */
    const char *id;    /* --cheat value and menu key suffix */
    const char *label; /* menu label */
    const char *desc;  /* menu description */
} NmCheatInfo;

static const NmCheatInfo k_cheats[CH_COUNT] = {
    { "CheatInfZzz",       "inf-zzz",        "Infinite Zzz",        "Keep the sleep meter full in the normal world." },
    { "CheatInfLives",     "inf-lives",      "Infinite Lives",      "Keep every active player at 9 lives." },
    { "CheatInvincible",   "invincible",     "Invincible",          "Hold the invulnerability timer on (Action Replay 06BA:52)." },
    { "CheatInfHealth",    "inf-health",     "Infinite Health",     "Reset the hit counter every frame (Action Replay 010A:00)." },
    { "CheatAllWarriors",  "all-warriors",   "All Dream Warriors",  "Unlock Shadow Warrior, Necromancer and Acrobat (06BE:07)." },
    { "CheatOneHitBosses", "one-hit-bosses", "One-Hit Bosses",      "Keep Freddy and stage boss HP at zero." },
    { "CheatMaxBones",     "max-bones",      "Bones Ready (31)",    "Keep the stage bone counter at 31." },
};

static bool s_cheats[CH_COUNT];
static int s_warrior_form; /* 0 normal, 1 Shadow, 2 Necromancer, 3 Acrobat */

static bool any_cheat_active(void)
{
    if (s_warrior_form != 0) return true;
    for (int i = 0; i < CH_COUNT; ++i)
        if (s_cheats[i]) return true;
    return false;
}

/* $06EC/$0699/$069A-$069D: game is running and at least one seat is still in play. */
static bool gameplay_active(const uint8_t *ram)
{
    if (ram[0x06EC] == 0 || ram[0x0699] != 1) return false;
    for (int p = 0; p < 4; ++p)
        if (ram[0x069A + p] == 0) return true;
    return false;
}

static bool seat_active(const uint8_t *ram, int p)
{
    return ram[0x069A + p] == 0;
}

static void apply_cheats(const uint8_t *ram)
{
    if (!gameplay_active(ram)) return;
    for (int p = 0; p < 4; ++p) {
        if (!seat_active(ram, p)) continue;
        if (s_cheats[CH_INF_ZZZ] && ram[0x06A2] == 0 && ram[0x06C8 + p] < 0x0A)
            cyc_mod_poke((uint16_t)(0x06C8 + p), 0x0A);
        if (s_cheats[CH_INF_LIVES] && ram[0x0139 + p] < 9)
            cyc_mod_poke((uint16_t)(0x0139 + p), 9);
        if (s_cheats[CH_INVINCIBLE] && ram[0x06BA + p] != 0x52)
            cyc_mod_poke((uint16_t)(0x06BA + p), 0x52);
        if (s_cheats[CH_INF_HEALTH] && ram[0x010A + p] != 0)
            cyc_mod_poke((uint16_t)(0x010A + p), 0);
        if (s_cheats[CH_ALL_WARRIORS] && (ram[0x06BE + p] & 7) != 7)
            cyc_mod_poke((uint16_t)(0x06BE + p), 7);
    }
    if (s_cheats[CH_ONE_HIT_BOSSES] && ram[0x0113] != 0)
        cyc_mod_poke(0x0113, 0);
    if (s_cheats[CH_MAX_BONES] && ram[0x06EB] < 0x1F)
        cyc_mod_poke(0x06EB, 0x1F);
    if (s_warrior_form >= 1 && s_warrior_form <= 3 && ram[0x054D] != (uint8_t)s_warrior_form)
        cyc_mod_poke(0x054D, (uint8_t)s_warrior_form);
}

static void power_on(void *ctx)
{
    (void)ctx;
    nm_ach_init();
    nm_ach_reset_state();
    if (any_cheat_active()) nm_ach_mark_casual();
}

static void frame_begin(void *ctx)
{
    (void)ctx;
    const uint8_t *ram = cyc_cpu_ram();
    if (!ram) return;
    if (any_cheat_active()) nm_ach_mark_casual();
    apply_cheats(ram);
}

static void frame_end(void *ctx)
{
    (void)ctx;
    const uint8_t *ram = cyc_cpu_ram();
    if (!ram) return;
    bool gameplay = gameplay_active(ram);
    nm_ach_frame(ram, gameplay, any_cheat_active());
    if (gameplay) rl_ach_presence(ram[0x06A2] ? "Dream World" : "Elm Street");
}

static void load_setting(void *ctx, const char *key, const char *value)
{
    (void)ctx;
    if (!key || !value) return;
    for (int i = 0; i < CH_COUNT; ++i)
        if (!strcmp(key, k_cheats[i].key)) { s_cheats[i] = atoi(value) != 0; return; }
    if (!strcmp(key, "WarriorForm")) {
        int v = atoi(value);
        s_warrior_form = v < 0 ? 0 : v > 3 ? 3 : v;
    }
}

static void save_settings(void *ctx, FILE *f)
{
    (void)ctx;
    for (int i = 0; i < CH_COUNT; ++i)
        fprintf(f, "%s = %d\n", k_cheats[i].key, s_cheats[i] ? 1 : 0);
    fprintf(f, "WarriorForm = %d\n", s_warrior_form);
}

static const CycHostOption k_options[] = {
    { "--cheat", true,
      "Enable a cheat: inf-zzz, inf-lives, invincible, inf-health, all-warriors, one-hit-bosses, max-bones" },
    { "--warrior-form", true,
      "Force P1 Dream Warrior form: 0 normal, 1 Shadow, 2 Necromancer, 3 Acrobat" },
};

static bool option(void *ctx, const char *name, const char *value)
{
    (void)ctx;
    if (!name) return false;
    if (!strcmp(name, "--cheat")) {
        if (!value) return false;
        for (int i = 0; i < CH_COUNT; ++i)
            if (!strcmp(value, k_cheats[i].id)) { s_cheats[i] = true; return true; }
        return false;
    }
    if (!strcmp(name, "--warrior-form")) {
        if (!value) return false;
        char *end = NULL;
        long v = strtol(value, &end, 10);
        if (end == value || *end || v < 0 || v > 3) return false;
        s_warrior_form = (int)v;
        return true;
    }
    return false;
}

#ifdef CYC_WITH_RECOMP_UI
/*
 * Controller defaults. SDL's game-controller layer gives the same names to
 * the same physical buttons on Xbox, DualSense and Switch Pro pads:
 *   NES A = bottom face button (Xbox A, DualSense Cross, Switch Pro B)
 *   NES B = left face button   (Xbox X, DualSense Square, Switch Pro Y)
 *   Select = Back/Create/Minus, Start = Start/Options/Plus, D-pad = D-pad.
 * Menu and shortcuts use the shoulder button, trigger and stick-click combos.
 * Players 1 to 4 use the first to fourth connected controllers.
 */
static const CycInputProfile k_input_profile = {
    .id = "nightmare-on-elm-street",
    .shortcut_pad = {
        [CYC_SC_MENU] = "rightshoulder",
        [CYC_SC_FAST_FORWARD] = "righttrigger+",
        [CYC_SC_STATE_MENU] = "back+leftstick",
        [CYC_SC_REWIND] = "back+rightstick",
    },
};

#define NM_MENU_MAX_ITEMS (CH_COUNT + 1 + 16)
static const char *const k_warrior_choices[] = { "Normal", "Shadow Warrior", "Necromancer", "Acrobat" };
static const int k_warrior_values[] = { 0, 1, 2, 3 };

static RecompRuntimeUiItem s_menu_items[NM_MENU_MAX_ITEMS];
static size_t s_menu_item_count;
static bool s_menu_built;
static char s_cheat_menu_keys[CH_COUNT][48];
static char s_ach_menu_keys[16][16];
static char s_ach_menu_descs[16][160];

static int cheat_index_by_menu_key(const char *key)
{
    if (!key || strncmp(key, "nm.cheat.", 9) != 0) return -1;
    for (int i = 0; i < CH_COUNT; ++i)
        if (!strcmp(key + 9, k_cheats[i].id)) return i;
    return -1;
}

static void build_menu_items(void)
{
    if (s_menu_built) return;
    s_menu_built = true;
    size_t n = 0;
    for (int i = 0; i < CH_COUNT; ++i) {
        snprintf(s_cheat_menu_keys[i], sizeof s_cheat_menu_keys[i], "nm.cheat.%s", k_cheats[i].id);
        s_menu_items[n++] = (RecompRuntimeUiItem){
            .key = s_cheat_menu_keys[i], .section = "Cheats", .label = k_cheats[i].label,
            .description = k_cheats[i].desc, .type = RECOMP_RUNTIME_UI_BOOL,
            .minimum = 0, .maximum = 1, .step = 1 };
    }
    s_menu_items[n++] = (RecompRuntimeUiItem){
        .key = "nm.warrior_form", .section = "Cheats", .label = "Warrior Form (P1)",
        .description = "Force the first player's Dream Warrior form.",
        .type = RECOMP_RUNTIME_UI_CHOICE, .minimum = 0, .maximum = 3, .step = 1,
        .choices = k_warrior_choices, .choice_count = 4, .choice_values = k_warrior_values };
    int ach_count = nm_ach_count();
    if (ach_count > 16) ach_count = 16;
    for (int i = 0; i < ach_count; ++i) {
        const NmAchievement *a = nm_ach_get(i);
        snprintf(s_ach_menu_keys[i], sizeof s_ach_menu_keys[i], "nm.ach.%d", i);
        snprintf(s_ach_menu_descs[i], sizeof s_ach_menu_descs[i], "%d points - %s", a->points, a->description);
        s_menu_items[n++] = (RecompRuntimeUiItem){
            .key = s_ach_menu_keys[i], .section = "Achievements", .label = a->title,
            .description = s_ach_menu_descs[i], .type = RECOMP_RUNTIME_UI_BOOL,
            .minimum = 0, .maximum = 1, .step = 1 };
    }
    s_menu_item_count = n;
}

static int menu_get_value(void *ctx, const RecompRuntimeUiItem *it, int *out)
{
    (void)ctx;
    if (!it || !it->key || !out) return 0;
    int ci = cheat_index_by_menu_key(it->key);
    if (ci >= 0) { *out = s_cheats[ci] ? 1 : 0; return 1; }
    if (!strcmp(it->key, "nm.warrior_form")) { *out = s_warrior_form; return 1; }
    if (!strncmp(it->key, "nm.ach.", 7)) {
        int i = atoi(it->key + 7);
        *out = nm_ach_unlocked(i) ? 1 : 0;
        return 1;
    }
    return 0;
}

static int menu_set_value(void *ctx, const RecompRuntimeUiItem *it, int v)
{
    (void)ctx;
    if (!it || !it->key) return 0;
    int ci = cheat_index_by_menu_key(it->key);
    if (ci >= 0) {
        s_cheats[ci] = v != 0;
        if (s_cheats[ci]) nm_ach_mark_casual();
        return 1;
    }
    if (!strcmp(it->key, "nm.warrior_form")) {
        if (v < 0 || v > 3) return 0;
        s_warrior_form = v;
        if (v != 0) nm_ach_mark_casual();
        return 1;
    }
    return 0;
}

static int menu_is_enabled(void *ctx, const RecompRuntimeUiItem *it)
{
    (void)ctx;
    if (it && it->key && !strncmp(it->key, "nm.ach.", 7)) return 0; /* read-only progress rows */
    return 1;
}

static const RecompRuntimeUiCallbacks k_menu_callbacks = {
    NULL, menu_get_value, menu_set_value, NULL, menu_is_enabled, NULL, NULL, NULL, NULL
};
#endif

static CycHostExtras s_extras = {
    .ctx = NULL,
    .load_setting = load_setting,
    .save_settings = save_settings,
    .power_on = power_on,
    .frame_begin = frame_begin,
    .frame_end = frame_end,
    .options = k_options,
    .option_count = sizeof(k_options) / sizeof(k_options[0]),
    .option = option,
};

const CycHostExtras *cyc_host_extras(void)
{
#ifdef CYC_WITH_SDL
    /* Match the launcher's controller layout: read physical positions, not
     * printed labels. SDL defaults Switch Pro to labels (A right, B bottom),
     * which swaps NES A/B. RecompLauncher sets NESRECOMP_NO_LAUNCHER=1, so
     * the recomp-ui launcher window that sets this hint is skipped. */
    SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0", SDL_HINT_DEFAULT);
#endif
#ifdef CYC_WITH_RECOMP_UI
    build_menu_items();
    s_extras.menu_items = s_menu_items;
    s_extras.menu_item_count = s_menu_item_count;
    s_extras.menu_callbacks = &k_menu_callbacks;
    s_extras.input_profile = &k_input_profile;
#endif
    return &s_extras;
}
