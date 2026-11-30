/* The launcher owns its texture. Video and pad stay open for the selected game. */
#include "orbis_common.h"
#include <SDL.h>
#include "game_options.h"
#include "menu_font.h"



static const char *const paths[][5] = {
	{"/app0/data", "/data/opentyrian/data", "/data/opentyrian",
	 "/mnt/usb0/opentyrian/data", "/mnt/usb0/opentyrian"},
	{"/app0/data2000", "/data/opentyrian2000/data", "/data/opentyrian2000",
	 "/mnt/usb0/opentyrian2000/data", "/mnt/usb0/opentyrian2000"}
};

static long file_size(const char *dir, const char *file) {
	char path[128];
	snprintf(path, sizeof(path), "%s/%s", dir, file);
	FILE *fp = fopen(path, "rb");
	if (!fp)
		return -1;
	long size = fseek(fp, 0, SEEK_END) == 0 ? ftell(fp) : -1;
	fclose(fp);
	return size;
}

static const char *find_data(int game) {
	/* The two releases use the same names for incompatible files. */
	const int hdt_size[] = {153657, 295069};
	for (int i = 0; i < 5; ++i) {
		const char *dir = paths[game][i];
		if (file_size(dir, "tyrian.hdt") == hdt_size[game] &&
		    file_size(dir, "tyrian1.lvl") > 0 &&
		    (!game || file_size(dir, "tyrian5.lvl") > 0))
			return dir;
	}
	return NULL;
}

static void draw(SDL_Renderer *renderer, SDL_Texture *texture, int game, int missing) {
	void *buffer;
	int pitch;
	SDL_LockTexture(texture, NULL, &buffer, &pitch);
	uint32_t *pixels = buffer;
	for (int y = 0; y < MENU_HEIGHT; ++y)
		for (int x = 0; x < MENU_WIDTH; ++x)
			pixels[y * MENU_WIDTH + x] = 0x0c182a;
	orbis_label(pixels, 24, 18, "SELECT GAME", 0x73d6df, 1);
	for (int i = 0; i < 2; ++i) {
		int top = 44 + i * 35;
		for (int y = top; y < top + 29; ++y)
			for (int x = 24; x < MENU_WIDTH - 24; ++x)
				pixels[y * MENU_WIDTH + x] = i == game ? (x < 28 ? 0xffcc68 : 0x254660) : 0x15283c;
		orbis_label(pixels, 38, top + 7, i ? "TYRIAN 2000" : "TYRIAN 2.1",
		      i == game ? 0xffffff : 0xadc2d4, 2);
	}
	if (missing) {
		orbis_label(pixels, 24, 124, "COPY GAME FILES TO", 0xffcc68, 1);
		orbis_label(pixels, 24, 138, paths[game][1], 0xffffff, 1);
	}
	orbis_label(pixels, 24, 157, "UP/DOWN  SELECT     CROSS  START", 0xadc2d4, 1);
	SDL_UnlockTexture(texture);
	SDL_RenderCopy(renderer, texture, NULL, NULL);
	SDL_RenderPresent(renderer);
}

int orbis_choose_game(const char **data) {
	/* Both engines use SDL_WasInit(VIDEO) to guard their surface setup.
	 * Open the scanout directly so each engine still initializes its SDL video. */
	if (orbis_video_init() < 0 || SDL_Init(SDL_INIT_JOYSTICK) < 0)
		return -1;
	SDL_Renderer *renderer = SDL_CreateRenderer(NULL, -1, 0);
	SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
	                                         SDL_TEXTUREACCESS_STREAMING, MENU_WIDTH, MENU_HEIGHT);
	if (!texture)
		return -1;
	int game = 0, confirm_down = 1;
	draw(renderer, texture, game, 0);
	for (;;) {
		SDL_Joystick *pad = SDL_JoystickOpen(0);
		SDL_JoystickUpdate();
		int hat = SDL_JoystickGetHat(pad, 0);
		int axis = SDL_JoystickGetAxis(pad, 1);
		int choice = game;
		if ((hat & SDL_HAT_DOWN) || axis > 16000)
			choice = 1;
		else if ((hat & SDL_HAT_UP) || axis < -16000)
			choice = 0;
		if (choice != game) {
			game = choice;
			draw(renderer, texture, game, 0);
		}
		int confirm = SDL_JoystickGetButton(pad, 0);
		if (confirm && !confirm_down) {
			*data = find_data(game);
			if (*data) {
				do {
					SDL_Delay(16);
					SDL_JoystickUpdate();
				} while (SDL_JoystickGetButton(pad, 0));
				break;
			}
			draw(renderer, texture, game, 1);
		}
		confirm_down = confirm;
		SDL_Delay(16);
	}
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	orbis_game_selected = 1;
	return game;
}
