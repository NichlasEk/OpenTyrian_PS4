#ifndef ORBIS_COMMON_H
#define ORBIS_COMMON_H

#include <stdint.h>
#include <stdio.h>
#include <orbis/UserService.h>

extern OrbisUserServiceUserId g_orbis_user_id;
extern FILE *g_orbis_log;

void orbis_log(const char *fmt, ...);
void orbis_set_error(const char *msg);

int orbis_choose_game(const char **data);

int orbis_video_init(void);
void orbis_video_quit(void);
void *orbis_save_frame(void);
void orbis_restore_frame(void *frame);

int orbis_audio_init(void);
void orbis_audio_quit(void);

int orbis_pad_init(void);
void orbis_pad_quit(void);

#endif
