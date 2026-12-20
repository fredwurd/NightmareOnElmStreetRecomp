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
#include "cyc_ui.h"
#include "recomp_runtime_ui.h"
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

static const char *const k_cheat_keys[CH_COUNT] = {
    "CheatInfZzz", "CheatInfLives", "CheatInvincible", "CheatInfHealth",
    "CheatAllWarriors", "CheatOneHitBosses", "CheatMaxBones"
};
static const char *const k_cheat_ids[CH_COUNT] = {
    "inf-zzz", "inf-lives", "invincible", "inf-health",
    "all-warriors", "one-hit-bosses", "max-bones"
};
static const char *const k_cheat_menu_keys[CH_COUNT] = {
    "nm.cheat.inf_zzz", "nm.cheat.inf_lives", "nm.cheat.invincible", "nm.cheat.inf_health",
    "nm.cheat.all_warriors", "nm.cheat.one_hit_bosses", "nm.cheat.max_bones"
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

static bool gameplay_active(const uint8_t *ram)
{
    return ram[0x06EC] != 0 && ram[0x0699] == 1 && ram[0x069A] == 0;
}

static void apply_cheats(const uint8_t *ram)
{
    if (!gameplay_active(ram)) return;
    for (int p = 0; p < 4; ++p) {
        if (ram[0x069A + p] != 0) continue; /* seat not in this game */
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
        if (!strcmp(key, k_cheat_keys[i])) { s_cheats[i] = atoi(value) != 0; return; }
    if (!strcmp(key, "WarriorForm")) {
        int v = atoi(value);
        s_warrior_form = v < 0 ? 0 : v > 3 ? 3 : v;
    }
}

static void save_settings(void *ctx, FILE *f)
{
    (void)ctx;
    for (int i = 0; i < CH_COUNT; ++i)
        fprintf(f, "%s = %d\n", k_cheat_keys[i], s_cheats[i] ? 1 : 0);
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
            if (!strcmp(value, k_cheat_ids[i])) { s_cheats[i] = true; return true; }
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
static const char *const k_warrior_choices[] = { "Normal", "Shadow Warrior", "Necromancer", "Acrobat" };
static const int k_warrior_values[] = { 0, 1, 2, 3 };

static const RecompRuntimeUiItem k_menu_items[] = {
    { "nm.cheat.inf_zzz", "Cheats", "Infinite Zzz", "Keep the sleep meter full in the normal world.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.cheat.inf_lives", "Cheats", "Infinite Lives", "Keep every active player at 9 lives.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.cheat.invincible", "Cheats", "Invincible", "Hold the invulnerability timer on (Action Replay 06BA:52).", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.cheat.inf_health", "Cheats", "Infinite Health", "Reset the hit counter every frame (Action Replay 010A:00).", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.cheat.all_warriors", "Cheats", "All Dream Warriors", "Unlock Shadow Warrior, Necromancer and Acrobat (06BE:07).", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.cheat.one_hit_bosses", "Cheats", "One-Hit Bosses", "Keep Freddy and stage boss HP at zero.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.cheat.max_bones", "Cheats", "Bones Ready (31)", "Keep the stage bone counter at 31.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.warrior_form", "Cheats", "Warrior Form (P1)", "Force the first player's Dream Warrior form.", RECOMP_RUNTIME_UI_CHOICE, 0, 3, 1, k_warrior_choices, 4, k_warrior_values },
    { "nm.ach.0", "Achievements", "Welcome to Elm Street", "5 points - Start a game.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.1", "Achievements", "Sweet Dreams", "10 points - Fall into the Dream World.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.2", "Achievements", "Dream Warrior", "10 points - Unlock your first Dream Warrior.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.3", "Achievements", "Dream Team", "25 points - Unlock all three Dream Warriors.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.4", "Achievements", "Warrior Within", "10 points - Transform into a Dream Warrior.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.5", "Achievements", "Bone Collector", "10 points - Collect 10 bones in one stage.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.6", "Achievements", "Bone Dry", "25 points - Collect 31 bones in one stage.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.7", "Achievements", "No More Nightmares", "25 points - Defeat a stage boss.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.8", "Achievements", "Elm Street High", "25 points - Reach the final stage.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
    { "nm.ach.9", "Achievements", "Freddy's End", "50 points - Beat the game.", RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
};

static int cheat_index(const char *key)
{
    for (int i = 0; i < CH_COUNT; ++i)
        if (!strcmp(key, k_cheat_menu_keys[i])) return i;
    return -1;
}

static int menu_get_value(void *ctx, const RecompRuntimeUiItem *it, int *out)
{
    (void)ctx;
    if (!it || !it->key || !out) return 0;
    int ci = cheat_index(it->key);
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
    int ci = cheat_index(it->key);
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

static const CycHostExtras k_extras = {
    .ctx = NULL,
#ifdef CYC_WITH_RECOMP_UI
    .menu_items = k_menu_items,
    .menu_item_count = sizeof(k_menu_items) / sizeof(k_menu_items[0]),
    .menu_callbacks = &k_menu_callbacks,
#endif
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
    return &k_extras;
}
