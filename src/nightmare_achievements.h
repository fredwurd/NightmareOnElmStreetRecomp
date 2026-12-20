#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct NmAchievement {
    unsigned id;
    const char *event;
    const char *title;
    const char *description;
    int points;
    const char *type;
} NmAchievement;

void nm_ach_init(void);
void nm_ach_shutdown(void);
void nm_ach_reset_state(void);
void nm_ach_frame(const uint8_t *ram, bool gameplay, bool cheats_active);
void nm_ach_mark_casual(void);

int nm_ach_count(void);
const NmAchievement *nm_ach_get(int index);
bool nm_ach_unlocked(int index);
int nm_ach_unlocked_count(void);
