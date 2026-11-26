/* OpenTyrian PS4 native input, timer, and SDL core shim via scePad + libkernel.
 * Maps DualShock 4 to both SDL_Joystick and synthetic keyboard events for menus. */
#include "orbis_common.h"

#include <SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 g_inited_subsystems = 0;
static char g_last_error[256] = "";
static uint64_t g_start_us = 0;

/* Event ring buffer */
enum { EVENT_QUEUE_SIZE = 128 };
static SDL_Event g_events[EVENT_QUEUE_SIZE];
static int g_ev_head = 0;
static int g_ev_tail = 0;
static int g_ev_count = 0;

/* DualShock 4 pad state */
struct _SDL_Joystick {
	int handle;
	OrbisPadData data;
	uint32_t prev_synth_mask;
	int open;
};

static struct _SDL_Joystick g_pad = { .handle = -1, .open = 0 };
static int g_pad_inited = 0;

void orbis_set_error(const char *msg) {
	if (!msg) {
		g_last_error[0] = '\0';
		return;
	}
	snprintf(g_last_error, sizeof(g_last_error), "%s", msg);
}

const char *SDL_GetError(void) {
	return g_last_error;
}

/* ---- Core init / quit / timers ---- */

int SDL_Init(Uint32 flags) {
	if (g_start_us == 0)
		g_start_us = sceKernelGetProcessTime();
	return SDL_InitSubSystem(flags);
}

int SDL_InitSubSystem(Uint32 flags) {
	if (g_start_us == 0)
		g_start_us = sceKernelGetProcessTime();
	if ((flags & SDL_INIT_VIDEO) && !(g_inited_subsystems & SDL_INIT_VIDEO)) {
		if (orbis_video_init() < 0)
			return -1;
		g_inited_subsystems |= SDL_INIT_VIDEO;
	}
	if ((flags & SDL_INIT_AUDIO) && !(g_inited_subsystems & SDL_INIT_AUDIO)) {
		if (orbis_audio_init() < 0)
			return -1;
		g_inited_subsystems |= SDL_INIT_AUDIO;
	}
	if ((flags & SDL_INIT_JOYSTICK) && !(g_inited_subsystems & SDL_INIT_JOYSTICK)) {
		orbis_pad_init();
		g_inited_subsystems |= SDL_INIT_JOYSTICK;
	}
	return 0;
}

Uint32 SDL_WasInit(Uint32 flags) {
	if (flags == 0)
		return g_inited_subsystems;
	return g_inited_subsystems & flags;
}

void SDL_QuitSubSystem(Uint32 flags) {
	if ((flags & SDL_INIT_AUDIO) && (g_inited_subsystems & SDL_INIT_AUDIO)) {
		orbis_audio_quit();
		g_inited_subsystems &= ~SDL_INIT_AUDIO;
	}
	if ((flags & SDL_INIT_VIDEO) && (g_inited_subsystems & SDL_INIT_VIDEO)) {
		orbis_video_quit();
		g_inited_subsystems &= ~SDL_INIT_VIDEO;
	}
	if ((flags & SDL_INIT_JOYSTICK) && (g_inited_subsystems & SDL_INIT_JOYSTICK)) {
		orbis_pad_quit();
		g_inited_subsystems &= ~SDL_INIT_JOYSTICK;
	}
}

void SDL_Quit(void) {
	SDL_QuitSubSystem(SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_VIDEO);
}

Uint32 SDL_GetTicks(void) {
	uint64_t now = sceKernelGetProcessTime();
	if (g_start_us == 0)
		g_start_us = now;
	return (Uint32)((now - g_start_us) / 1000u);
}

void SDL_Delay(Uint32 ms) {
	if (ms > 0)
		sceKernelUsleep(ms * 1000u);
}

/* ---- Event queue ---- */

int SDL_PushEvent(SDL_Event *event) {
	if (!event || g_ev_count >= EVENT_QUEUE_SIZE)
		return 0;
	g_events[g_ev_tail] = *event;
	g_ev_tail = (g_ev_tail + 1) % EVENT_QUEUE_SIZE;
	g_ev_count++;
	return 1;
}

static void push_key_event(SDL_Scancode sc, SDL_Keycode sym, int down) {
	SDL_Event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
	ev.key.state = down ? SDL_PRESSED : SDL_RELEASED;
	ev.key.keysym.scancode = sc;
	ev.key.keysym.sym = sym;
	SDL_PushEvent(&ev);
}

/* ---- scePad DualShock 4 ---- */

int orbis_pad_init(void) {
	if (g_pad_inited)
		return 0;
	int rc = scePadInit();
	if (rc < 0) {
		orbis_log("orbis_pad: scePadInit failed: 0x%x\n", rc);
	}
	g_pad_inited = 1;

	OrbisUserServiceUserId uid = (g_orbis_user_id != ORBIS_USER_SERVICE_USER_ID_INVALID)
	                                 ? g_orbis_user_id
	                                 : 0;
	g_pad.handle = scePadOpen(uid, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
	if (g_pad.handle >= 0) {
		g_pad.open = 1;
		orbis_log("orbis_pad: DualShock 4 opened (handle=%d, uid=%d)\n", g_pad.handle, (int)uid);
	} else {
		orbis_log("orbis_pad: scePadOpen(uid=%d) returned 0x%x (will retry on poll)\n", (int)uid, g_pad.handle);
	}
	return 0;
}

void orbis_pad_quit(void) {
	if (g_pad.handle >= 0) {
		scePadClose(g_pad.handle);
		g_pad.handle = -1;
	}
	g_pad.open = 0;
	g_pad_inited = 0;
}

static void poll_pad_and_synthesize_keys(void) {
	if (!g_pad_inited)
		orbis_pad_init();
	if (g_pad.handle < 0)
		return;

	OrbisPadData d;
	memset(&d, 0, sizeof(d));
	if (scePadReadState(g_pad.handle, &d) < 0)
		return;
	g_pad.data = d;

	/* Build synthetic key bitmask from DS4 buttons + left stick */
	enum {
		K_UP     = 1u << 0,
		K_DOWN   = 1u << 1,
		K_LEFT   = 1u << 2,
		K_RIGHT  = 1u << 3,
		K_RETURN = 1u << 4,
		K_SPACE  = 1u << 5,
		K_ESC    = 1u << 6,
		K_LCTRL  = 1u << 7,
		K_LALT   = 1u << 8,
		K_PAUSE  = 1u << 9,
	};

	uint32_t mask = 0;
	uint32_t b = d.buttons;
	if ((b & ORBIS_PAD_BUTTON_UP) || d.leftStick.y < 64) mask |= K_UP;
	if ((b & ORBIS_PAD_BUTTON_DOWN) || d.leftStick.y > 192) mask |= K_DOWN;
	if ((b & ORBIS_PAD_BUTTON_LEFT) || d.leftStick.x < 64) mask |= K_LEFT;
	if ((b & ORBIS_PAD_BUTTON_RIGHT) || d.leftStick.x > 192) mask |= K_RIGHT;
	if (b & (ORBIS_PAD_BUTTON_CROSS | ORBIS_PAD_BUTTON_TRIANGLE)) mask |= K_RETURN;
	if ((b & (ORBIS_PAD_BUTTON_SQUARE | ORBIS_PAD_BUTTON_R2)) || d.analogButtons.r2 > 64) mask |= K_SPACE;
	if (b & (ORBIS_PAD_BUTTON_CIRCLE | ORBIS_PAD_BUTTON_OPTIONS)) mask |= K_ESC;
	if (b & ORBIS_PAD_BUTTON_L1) mask |= K_LCTRL;
	if (b & ORBIS_PAD_BUTTON_R1) mask |= K_LALT;
	if (b & ORBIS_PAD_BUTTON_TOUCH_PAD) mask |= K_PAUSE;

	static const struct { uint32_t bit; SDL_Scancode sc; SDL_Keycode sym; } map[] = {
		{ K_UP,     SDL_SCANCODE_UP,     SDLK_UP     },
		{ K_DOWN,   SDL_SCANCODE_DOWN,   SDLK_DOWN   },
		{ K_LEFT,   SDL_SCANCODE_LEFT,   SDLK_LEFT   },
		{ K_RIGHT,  SDL_SCANCODE_RIGHT,  SDLK_RIGHT  },
		{ K_RETURN, SDL_SCANCODE_RETURN, SDLK_RETURN },
		{ K_SPACE,  SDL_SCANCODE_SPACE,  SDLK_SPACE  },
		{ K_ESC,    SDL_SCANCODE_ESCAPE, SDLK_ESCAPE },
		{ K_LCTRL,  SDL_SCANCODE_LCTRL,  SDLK_LCTRL  },
		{ K_LALT,   SDL_SCANCODE_LALT,   SDLK_LALT   },
		{ K_PAUSE,  SDL_SCANCODE_P,      SDLK_p      },
	};

	uint32_t changed = mask ^ g_pad.prev_synth_mask;
	if (changed) {
		for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); ++i) {
			if (changed & map[i].bit) {
				push_key_event(map[i].sc, map[i].sym, (mask & map[i].bit) != 0);
			}
		}
		g_pad.prev_synth_mask = mask;
	}
}

int SDL_PollEvent(SDL_Event *event) {
	poll_pad_and_synthesize_keys();
	if (g_ev_count == 0)
		return 0;
	if (event)
		*event = g_events[g_ev_head];
	g_ev_head = (g_ev_head + 1) % EVENT_QUEUE_SIZE;
	g_ev_count--;
	return 1;
}

/* ---- SDL Joystick API ---- */

int SDL_NumJoysticks(void) {
	if (!g_pad_inited)
		orbis_pad_init();
	return g_pad.handle >= 0 ? 1 : 0;
}

SDL_Joystick *SDL_JoystickOpen(int device_index) {
	if (device_index != 0)
		return NULL;
	if (!g_pad_inited)
		orbis_pad_init();
	return g_pad.handle >= 0 ? &g_pad : NULL;
}

void SDL_JoystickClose(SDL_Joystick *joystick) { (void)joystick; }
const char *SDL_JoystickName(SDL_Joystick *joystick) {
	(void)joystick;
	return "DualShock 4";
}
int SDL_JoystickNumAxes(SDL_Joystick *joystick) { (void)joystick; return 2; }
int SDL_JoystickNumButtons(SDL_Joystick *joystick) { (void)joystick; return 10; }
int SDL_JoystickNumHats(SDL_Joystick *joystick) { (void)joystick; return 1; }
int SDL_JoystickEventState(int state) { return state; }

void SDL_JoystickUpdate(void) {
	poll_pad_and_synthesize_keys();
}

Sint16 SDL_JoystickGetAxis(SDL_Joystick *joystick, int axis) {
	if (!joystick)
		return 0;
	int v = (axis == 0) ? ((int)joystick->data.leftStick.x - 128) :
	        (axis == 1) ? ((int)joystick->data.leftStick.y - 128) : 0;
	int scaled = v * 256;
	if (scaled > 32767) scaled = 32767;
	if (scaled < -32768) scaled = -32768;
	return (Sint16)scaled;
}

Uint8 SDL_JoystickGetButton(SDL_Joystick *joystick, int button) {
	if (!joystick)
		return 0;
	uint32_t b = joystick->data.buttons;
	switch (button) {
		case 0: return (b & ORBIS_PAD_BUTTON_CROSS) ? 1 : 0;
		case 1: return (b & ORBIS_PAD_BUTTON_CIRCLE) ? 1 : 0;
		case 2: return (b & ORBIS_PAD_BUTTON_SQUARE) ? 1 : 0;
		case 3: return (b & ORBIS_PAD_BUTTON_TRIANGLE) ? 1 : 0;
		case 4: return (b & ORBIS_PAD_BUTTON_L1) ? 1 : 0;
		case 5: return (b & ORBIS_PAD_BUTTON_R1) ? 1 : 0;
		case 6: return ((b & ORBIS_PAD_BUTTON_L2) || joystick->data.analogButtons.l2 > 64) ? 1 : 0;
		case 7: return ((b & ORBIS_PAD_BUTTON_R2) || joystick->data.analogButtons.r2 > 64) ? 1 : 0;
		case 8: return (b & ORBIS_PAD_BUTTON_OPTIONS) ? 1 : 0;
		case 9: return (b & ORBIS_PAD_BUTTON_TOUCH_PAD) ? 1 : 0;
		default: return 0;
	}
}

Uint8 SDL_JoystickGetHat(SDL_Joystick *joystick, int hat) {
	if (!joystick || hat != 0)
		return SDL_HAT_CENTERED;
	uint32_t b = joystick->data.buttons;
	Uint8 res = SDL_HAT_CENTERED;
	if (b & ORBIS_PAD_BUTTON_UP) res |= SDL_HAT_UP;
	if (b & ORBIS_PAD_BUTTON_DOWN) res |= SDL_HAT_DOWN;
	if (b & ORBIS_PAD_BUTTON_LEFT) res |= SDL_HAT_LEFT;
	if (b & ORBIS_PAD_BUTTON_RIGHT) res |= SDL_HAT_RIGHT;
	return res;
}

/* ---- Misc SDL helpers ---- */

int SDL_ShowCursor(int toggle) { (void)toggle; return SDL_DISABLE; }
SDL_bool SDL_SetHint(const char *name, const char *value) { (void)name; (void)value; return SDL_TRUE; }
int SDL_SetRelativeMouseMode(SDL_bool enabled) { (void)enabled; return 0; }
void SDL_StartTextInput(void) {}
void SDL_StopTextInput(void) {}

size_t SDL_strlcpy(char *dst, const char *src, size_t maxlen) {
	size_t srclen = strlen(src);
	if (maxlen > 0) {
		size_t copy = srclen < maxlen - 1 ? srclen : maxlen - 1;
		memcpy(dst, src, copy);
		dst[copy] = '\0';
	}
	return srclen;
}

static const struct { SDL_Scancode sc; const char *name; } g_scancode_names[] = {
	{ SDL_SCANCODE_UP, "Up" },
	{ SDL_SCANCODE_DOWN, "Down" },
	{ SDL_SCANCODE_LEFT, "Left" },
	{ SDL_SCANCODE_RIGHT, "Right" },
	{ SDL_SCANCODE_SPACE, "Space" },
	{ SDL_SCANCODE_RETURN, "Return" },
	{ SDL_SCANCODE_ESCAPE, "Escape" },
	{ SDL_SCANCODE_LCTRL, "Left Ctrl" },
	{ SDL_SCANCODE_RCTRL, "Right Ctrl" },
	{ SDL_SCANCODE_LALT, "Left Alt" },
	{ SDL_SCANCODE_RALT, "Right Alt" },
	{ SDL_SCANCODE_LSHIFT, "Left Shift" },
	{ SDL_SCANCODE_P, "P" },
};

const char *SDL_GetScancodeName(SDL_Scancode scancode) {
	for (size_t i = 0; i < sizeof(g_scancode_names) / sizeof(g_scancode_names[0]); ++i) {
		if (g_scancode_names[i].sc == scancode)
			return g_scancode_names[i].name;
	}
	return "";
}

SDL_Scancode SDL_GetScancodeFromName(const char *name) {
	if (!name || !name[0])
		return SDL_SCANCODE_UNKNOWN;
	for (size_t i = 0; i < sizeof(g_scancode_names) / sizeof(g_scancode_names[0]); ++i) {
		if (strcasecmp(g_scancode_names[i].name, name) == 0)
			return g_scancode_names[i].sc;
	}
	return SDL_SCANCODE_UNKNOWN;
}
