/* The launcher owns its texture. Video and pad stay open for the selected game. */
#include "orbis_common.h"
#include <SDL.h>


enum { WIDTH = 320, HEIGHT = 180 };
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

/* Each column is one seven-bit strip, top pixel first. */
static const unsigned char font[][5] = {
	['A']={126,9,9,9,126}, ['B']={127,73,73,73,54}, ['C']={62,65,65,65,34},
	['D']={127,65,65,34,28}, ['E']={127,73,73,73,65}, ['F']={127,9,9,9,1},
	['G']={62,65,73,73,58}, ['H']={127,8,8,8,127}, ['I']={0,65,127,65,0},
	['J']={32,64,65,63,1}, ['K']={127,8,20,34,65}, ['L']={127,64,64,64,64},
	['M']={127,2,12,2,127}, ['N']={127,2,4,8,127}, ['O']={62,65,65,65,62},
	['P']={127,9,9,9,6}, ['Q']={62,65,81,33,94}, ['R']={127,9,25,41,70},
	['S']={38,73,73,73,50}, ['T']={1,1,127,1,1}, ['U']={63,64,64,64,63},
	['V']={31,32,64,32,31}, ['W']={127,32,24,32,127}, ['X']={99,20,8,20,99},
	['Y']={3,4,120,4,3}, ['Z']={97,81,73,69,67}, ['0']={62,81,73,69,62},
	['2']={98,81,73,73,70}, ['1']={0,66,127,64,0}, ['.']={0,96,96,0,0},
	['/']={64,32,16,8,4}, ['a']={32,84,84,84,120}, ['d']={56,68,68,72,127},
	['e']={56,84,84,84,24}, ['i']={0,68,125,64,0}, ['n']={124,8,4,4,120},
	['o']={56,68,68,68,56}, ['p']={124,20,20,20,8}, ['r']={124,8,4,4,8},
	['t']={4,63,68,64,32}, ['y']={12,80,80,80,60}
};

static void label(uint32_t *pixels, int x, int y, const char *s, uint32_t color, int scale) {
	for (; *s; ++s, x += 6 * scale) {
		for (int col = 0; col < 5 * scale; ++col)
			for (int row = 0; row < 7 * scale; ++row)
				if (font[(unsigned char)*s][col / scale] & (1 << (row / scale)))
					pixels[(y + row) * WIDTH + x + col] = color;
	}
}

static void draw(SDL_Renderer *renderer, SDL_Texture *texture, int game, int missing) {
	void *buffer;
	int pitch;
	SDL_LockTexture(texture, NULL, &buffer, &pitch);
	uint32_t *pixels = buffer;
	for (int y = 0; y < HEIGHT; ++y)
		for (int x = 0; x < WIDTH; ++x)
			pixels[y * WIDTH + x] = 0x0c182a;
	label(pixels, 24, 18, "SELECT GAME", 0x73d6df, 1);
	for (int i = 0; i < 2; ++i) {
		int top = 44 + i * 35;
		for (int y = top; y < top + 29; ++y)
			for (int x = 24; x < WIDTH - 24; ++x)
				pixels[y * WIDTH + x] = i == game ? (x < 28 ? 0xffcc68 : 0x254660) : 0x15283c;
		label(pixels, 38, top + 7, i ? "TYRIAN 2000" : "TYRIAN 2.1",
		      i == game ? 0xffffff : 0xadc2d4, 2);
	}
	if (missing) {
		label(pixels, 24, 124, "COPY GAME FILES TO", 0xffcc68, 1);
		label(pixels, 24, 138, paths[game][1], 0xffffff, 1);
	}
	label(pixels, 24, 157, "UP/DOWN  SELECT     CROSS  START", 0xadc2d4, 1);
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
	                                         SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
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
	return game;
}
