#include "game_options.h"
#include "menu_font.h"
#include "orbis_common.h"
#include <orbis/Pad.h>
#include <SDL.h>
#include <string.h>

int orbis_no_hits, orbis_no_deaths, orbis_game_selected;

const char *orbis_button_name(int button) {
	static const char *const names[] = {
		"CROSS", "CIRCLE", "L1", "R1", "OPT", "TOUCH",
		"SQUARE", "TRI", "L2", "R2", "L3", "R3"
	};
	return button >= 0 && button < 12 ? names[button] : "?";
}

static SDL_Texture *dialog_texture(void) {
	return SDL_CreateTexture(NULL, SDL_PIXELFORMAT_ARGB8888,
	                         SDL_TEXTUREACCESS_STREAMING, MENU_WIDTH, MENU_HEIGHT);
}

static uint32_t *begin_frame(SDL_Texture *texture) {
	void *buffer;
	int pitch;
	SDL_LockTexture(texture, NULL, &buffer, &pitch);
	uint32_t *pixels = buffer;
	for (int i = 0; i < MENU_WIDTH * MENU_HEIGHT; ++i)
		pixels[i] = 0x101e30;
	return pixels;
}

static void present(SDL_Texture *texture) {
	SDL_UnlockTexture(texture);
	SDL_RenderCopy(NULL, texture, NULL, NULL);
	SDL_RenderPresent(NULL);
}

static uint32_t next_press(uint32_t *previous) {
	for (;;) {
		SDL_Delay(16);
		uint32_t current = orbis_dialog_buttons();
		uint32_t pressed = current & ~*previous;
		*previous = current;
		if (pressed)
			return pressed;
	}
}

static void wait_release(void) {
	while (orbis_dialog_buttons())
		SDL_Delay(16);
}

void orbis_cheat_menu(void) {
	SDL_Texture *texture = dialog_texture();
	if (!texture) {
		wait_release();
		return;
	}
	void *background = orbis_save_frame();
	uint32_t previous = orbis_dialog_buttons();
	int row = 0;
	for (;;) {
		uint32_t *pixels = begin_frame(texture);
		orbis_label(pixels, 20, 16, "CHEATS", 0x73d6df, 2);
		const char *labels[] = {"NO HITS", "NO DEATHS", "RESUME"};
		for (int i = 0; i < 3; ++i) {
			uint32_t color = row == i ? 0xffcc68 : 0xffffff;
			orbis_label(pixels, 28, 55 + 24*i, labels[i], color, 2);
			if (i < 2)
				orbis_label(pixels, 228, 55 + 24*i, (i ? orbis_no_deaths : orbis_no_hits) ? "ON" : "OFF", color, 2);
		}
		orbis_label(pixels, 20, 154, "D-PAD  SELECT    CROSS  APPLY    CIRCLE  BACK", 0xadc2d4, 1);
		present(texture);
		uint32_t key = next_press(&previous);
		if (key & ORBIS_PAD_BUTTON_CIRCLE) break;
		if (key & ORBIS_PAD_BUTTON_UP) row = (row + 2) % 3;
		else if (key & ORBIS_PAD_BUTTON_DOWN) row = (row + 1) % 3;
		else if (key & ORBIS_PAD_BUTTON_CROSS) {
			if (row == 2) break;
			if (row == 0) orbis_no_hits ^= 1;
			else orbis_no_deaths ^= 1;
		}
	}
	wait_release();
	orbis_restore_frame(background);
	SDL_DestroyTexture(texture);
}

int orbis_highscore_name(char *name, size_t max_length, int player, int score, int allow_skip) {
	static const char keys[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	SDL_Texture *texture = dialog_texture();
	name[0] = 0;
	if (!texture)
		return 0;
	char caption[48];
	snprintf(caption, sizeof(caption), "PLAYER %d    SCORE %d", player, score);
	size_t length = 0;
	uint32_t previous = orbis_dialog_buttons();
	int row = 0, col = 0, accept = 0;
	for (;;) {
		uint32_t *pixels = begin_frame(texture);
		orbis_label(pixels, 18, 8, "HIGH SCORE", 0x73d6df, 2);
		orbis_label(pixels, 18, 30, caption, 0xadc2d4, 1);
		orbis_label(pixels, 18, 46, name, 0xffffff, 1);
		for (int i = 0; i < 36; ++i) {
			char letter[] = {keys[i], 0};
			orbis_label(pixels, 20 + (i%9)*34, 65 + (i/9)*20, letter,
			            i == row*9 + col ? 0xffcc68 : 0xb0cadb, 2);
		}
		orbis_label(pixels, 18, 149, "CROSS  TYPE    TRIANGLE  SPACE    SQUARE  DELETE", 0xadc2d4, 1);
		orbis_label(pixels, 18, 164, allow_skip ? "OPTIONS  SAVE    CIRCLE  SKIP" : "OPTIONS  SAVE", 0xffcc68, 1);
		present(texture);
		uint32_t key = next_press(&previous);
		if (key & ORBIS_PAD_BUTTON_OPTIONS) { accept = 1; break; }
		if (allow_skip && (key & ORBIS_PAD_BUTTON_CIRCLE)) break;
		if (key & ORBIS_PAD_BUTTON_LEFT) col = (col + 8) % 9;
		else if (key & ORBIS_PAD_BUTTON_RIGHT) col = (col + 1) % 9;
		else if (key & ORBIS_PAD_BUTTON_UP) row = (row + 3) % 4;
		else if (key & ORBIS_PAD_BUTTON_DOWN) row = (row + 1) % 4;
		else if ((key & ORBIS_PAD_BUTTON_SQUARE) && length)
			name[--length] = 0;
		else if ((key & (ORBIS_PAD_BUTTON_CROSS | ORBIS_PAD_BUTTON_TRIANGLE)) && length < max_length) {
			name[length++] = key & ORBIS_PAD_BUTTON_TRIANGLE ? ' ' : keys[row*9 + col];
			name[length] = 0;
		}
	}
	wait_release();
	SDL_DestroyTexture(texture);
	return accept;
}
