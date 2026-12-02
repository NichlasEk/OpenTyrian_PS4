#ifndef GAME_OPTIONS_H
#define GAME_OPTIONS_H
#include <stddef.h>
#include <stdint.h>

extern int orbis_no_hits, orbis_no_deaths, orbis_game_selected;
/* Section numbers in both editions of Episode 1. */
enum { ORBIS_EP1_END = 26 };
extern int orbis_level_select_available, orbis_level_section;
uint32_t orbis_dialog_buttons(void);
void orbis_cheat_menu(void);
const char *orbis_button_name(int button);
int orbis_highscore_name(char *name, size_t max_length, int player, int score, int allow_skip);
int orbis_save_name(char name[15], const char *previous, int slot);
#endif
