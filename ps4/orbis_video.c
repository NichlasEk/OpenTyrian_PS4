/* OpenTyrian PS4 native video backend via sceVideoOut (no libSDL2.a).
 * Triple-buffered 1280x720 BGRA8888 scanout adapted from gears-of-war-2-ps4/ps4/movie.c. */
#include "orbis_common.h"

#include <SDL.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
	PS4_SCREEN_W = 1280,
	PS4_SCREEN_H = 720,
	PS4_BUFFER_COUNT = 3
};

static int g_video_handle = -1;
static OrbisKernelEqueue g_flip_queue = 0;
static void *g_dmem_base = NULL;
static off_t g_dmem_offset = 0;
static size_t g_dmem_size = 0;
static uint32_t *g_buffers[PS4_BUFFER_COUNT];
static int g_cur_buf = 0;
static int64_t g_flip_arg = 0;
static uint32_t g_clear_color = 0xFF000000u;
static int g_video_ready = 0;

struct SDL_Window {
	int w;
	int h;
};

struct SDL_Renderer {
	struct SDL_Window *window;
};

struct SDL_Texture {
	Uint32 format;
	int w;
	int h;
	int pitch;
	uint8_t *pixels;
};

static struct SDL_Window g_window = { PS4_SCREEN_W, PS4_SCREEN_H };
static struct SDL_Renderer g_renderer = { &g_window };

int orbis_video_init(void) {
	if (g_video_ready)
		return 0;

	size_t bytes = (size_t)PS4_SCREEN_W * PS4_SCREEN_H * 4 * PS4_BUFFER_COUNT;
	const size_t alignment = 0x200000;
	g_dmem_size = (bytes + alignment - 1) & ~(alignment - 1);

	g_video_handle = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, NULL);
	if (g_video_handle < 0) {
		orbis_log("orbis_video: sceVideoOutOpen failed: 0x%x\n", g_video_handle);
		orbis_set_error("sceVideoOutOpen failed");
		return -1;
	}

	if (sceKernelCreateEqueue(&g_flip_queue, "opentyrian-flip") < 0 ||
	    sceVideoOutAddFlipEvent(g_flip_queue, g_video_handle, NULL) < 0) {
		orbis_log("orbis_video: flip equeue setup failed\n");
		orbis_set_error("flip equeue setup failed");
		return -1;
	}

	if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), g_dmem_size,
	                                  alignment, 3, &g_dmem_offset) < 0 ||
	    sceKernelMapDirectMemory(&g_dmem_base, g_dmem_size, 0x33, 0, g_dmem_offset, alignment) < 0) {
		orbis_log("orbis_video: direct memory allocation/map failed\n");
		orbis_set_error("direct memory allocation failed");
		return -1;
	}

	memset(g_dmem_base, 0, bytes);

	void *buf_ptrs[PS4_BUFFER_COUNT];
	for (int i = 0; i < PS4_BUFFER_COUNT; ++i) {
		buf_ptrs[i] = (uint8_t *)g_dmem_base + (size_t)i * PS4_SCREEN_W * PS4_SCREEN_H * 4;
		g_buffers[i] = (uint32_t *)buf_ptrs[i];
	}

	OrbisVideoOutBufferAttribute attr;
	sceVideoOutSetBufferAttribute(&attr, 0x80000000, 1, 0, PS4_SCREEN_W, PS4_SCREEN_H, PS4_SCREEN_W);
	int rc = sceVideoOutRegisterBuffers(g_video_handle, 0, buf_ptrs, PS4_BUFFER_COUNT, &attr);
	if (rc < 0) {
		orbis_log("orbis_video: sceVideoOutRegisterBuffers failed: 0x%x\n", rc);
		orbis_set_error("sceVideoOutRegisterBuffers failed");
		return -1;
	}

	sceVideoOutSetFlipRate(g_video_handle, 0); /* 60 Hz */
	g_cur_buf = 0;
	g_flip_arg = 0;
	g_video_ready = 1;
	orbis_log("orbis_video: initialized %dx%d x%d BGRA8888 via sceVideoOut\n",
	          PS4_SCREEN_W, PS4_SCREEN_H, PS4_BUFFER_COUNT);
	return 0;
}

void orbis_video_quit(void) {
	if (!g_video_ready)
		return;
	if (g_flip_queue) {
		sceKernelDeleteEqueue(g_flip_queue);
		g_flip_queue = 0;
	}
	if (g_video_handle >= 0) {
		sceVideoOutClose(g_video_handle);
		g_video_handle = -1;
	}
	if (g_dmem_base) {
		sceKernelMunmap(g_dmem_base, g_dmem_size);
		g_dmem_base = NULL;
	}
	if (g_dmem_size) {
		sceKernelReleaseDirectMemory(g_dmem_offset, g_dmem_size);
		g_dmem_size = 0;
	}
	g_video_ready = 0;
}

static void wait_for_flip(int64_t target_arg) {
	OrbisVideoOutFlipStatus status;
	while (sceVideoOutGetFlipStatus(g_video_handle, &status) >= 0) {
		if (status.flipArg >= target_arg)
			return;
		OrbisKernelEvent ev;
		OrbisKernelUseconds timeout = 500000;
		int count = 0;
		if (sceKernelWaitEqueue(g_flip_queue, &ev, 1, &count, &timeout) < 0)
			return;
	}
}

/* ---- SDL PixelFormat & Surface ---- */

SDL_PixelFormat *SDL_AllocFormat(Uint32 pixel_format) {
	SDL_PixelFormat *fmt = (SDL_PixelFormat *)calloc(1, sizeof(SDL_PixelFormat));
	if (!fmt)
		return NULL;
	fmt->format = pixel_format;
	fmt->refcount = 1;
	if (pixel_format == SDL_PIXELFORMAT_RGB565) {
		fmt->BitsPerPixel = 16;
		fmt->BytesPerPixel = 2;
		fmt->Rmask = 0xF800u;
		fmt->Gmask = 0x07E0u;
		fmt->Bmask = 0x001Fu;
		fmt->Amask = 0;
		fmt->Rshift = 11;
		fmt->Gshift = 5;
		fmt->Bshift = 0;
		fmt->Rloss = 3;
		fmt->Gloss = 2;
		fmt->Bloss = 3;
		fmt->Aloss = 8;
	} else if (pixel_format == SDL_PIXELFORMAT_INDEX8) {
		fmt->BitsPerPixel = 8;
		fmt->BytesPerPixel = 1;
	} else {
		/* SDL_PIXELFORMAT_RGB888 (0x00RRGGBB in little-endian u32 == B,G,R,0 in memory) */
		fmt->BitsPerPixel = 32;
		fmt->BytesPerPixel = 4;
		fmt->Rmask = 0x00FF0000u;
		fmt->Gmask = 0x0000FF00u;
		fmt->Bmask = 0x000000FFu;
		fmt->Amask = 0;
		fmt->Rshift = 16;
		fmt->Gshift = 8;
		fmt->Bshift = 0;
		fmt->Aloss = 8;
	}
	return fmt;
}

void SDL_FreeFormat(SDL_PixelFormat *format) {
	free(format);
}

const char *SDL_GetPixelFormatName(Uint32 format) {
	if (format == SDL_PIXELFORMAT_RGB888)
		return "SDL_PIXELFORMAT_RGB888";
	if (format == SDL_PIXELFORMAT_RGB565)
		return "SDL_PIXELFORMAT_RGB565";
	if (format == SDL_PIXELFORMAT_INDEX8)
		return "SDL_PIXELFORMAT_INDEX8";
	return "SDL_PIXELFORMAT_UNKNOWN";
}

Uint32 SDL_MapRGB(const SDL_PixelFormat *format, Uint8 r, Uint8 g, Uint8 b) {
	if (format && format->BitsPerPixel == 16) {
		return ((Uint32)(r >> 3) << 11) | ((Uint32)(g >> 2) << 5) | (Uint32)(b >> 3);
	}
	return 0xFF000000u | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
}

void SDL_GetRGB(Uint32 pixel, const SDL_PixelFormat *format, Uint8 *r, Uint8 *g, Uint8 *b) {
	if (format && format->BitsPerPixel == 16) {
		if (r) *r = (Uint8)(((pixel >> 11) & 0x1F) << 3);
		if (g) *g = (Uint8)(((pixel >> 5) & 0x3F) << 2);
		if (b) *b = (Uint8)((pixel & 0x1F) << 3);
	} else {
		if (r) *r = (Uint8)((pixel >> 16) & 0xFF);
		if (g) *g = (Uint8)((pixel >> 8) & 0xFF);
		if (b) *b = (Uint8)(pixel & 0xFF);
	}
}

SDL_Surface *SDL_CreateRGBSurface(Uint32 flags, int width, int height, int depth,
                                  Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
	(void)flags; (void)Rmask; (void)Gmask; (void)Bmask; (void)Amask;
	SDL_Surface *s = (SDL_Surface *)calloc(1, sizeof(SDL_Surface));
	if (!s)
		return NULL;

	Uint32 pixfmt = (depth == 8) ? SDL_PIXELFORMAT_INDEX8 :
	                (depth == 16) ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_RGB888;
	s->format = SDL_AllocFormat(pixfmt);
	s->w = width;
	s->h = height;
	s->pitch = width * (depth / 8);
	s->pixels = calloc((size_t)height, (size_t)s->pitch);
	s->clip_rect.x = 0;
	s->clip_rect.y = 0;
	s->clip_rect.w = width;
	s->clip_rect.h = height;
	s->refcount = 1;
	return s;
}

void SDL_FreeSurface(SDL_Surface *surface) {
	if (!surface)
		return;
	free(surface->pixels);
	SDL_FreeFormat(surface->format);
	free(surface);
}

int SDL_FillRect(SDL_Surface *dst, const SDL_Rect *rect, Uint32 color) {
	if (!dst || !dst->pixels)
		return -1;
	int x0 = rect ? rect->x : 0;
	int y0 = rect ? rect->y : 0;
	int w = rect ? rect->w : dst->w;
	int h = rect ? rect->h : dst->h;
	if (x0 < 0) { w += x0; x0 = 0; }
	if (y0 < 0) { h += y0; y0 = 0; }
	if (x0 + w > dst->w) w = dst->w - x0;
	if (y0 + h > dst->h) h = dst->h - y0;
	if (w <= 0 || h <= 0)
		return 0;

	int bpp = dst->format->BytesPerPixel;
	for (int y = y0; y < y0 + h; ++y) {
		uint8_t *row = (uint8_t *)dst->pixels + y * dst->pitch + x0 * bpp;
		if (bpp == 1) {
			memset(row, (int)(color & 0xFF), (size_t)w);
		} else if (bpp == 2) {
			uint16_t *p = (uint16_t *)row;
			for (int x = 0; x < w; ++x) p[x] = (uint16_t)color;
		} else {
			uint32_t *p = (uint32_t *)row;
			for (int x = 0; x < w; ++x) p[x] = color;
		}
	}
	return 0;
}

int SDL_UpperBlit(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect) {
	if (!src || !dst || !src->pixels || !dst->pixels)
		return -1;
	int sx = srcrect ? srcrect->x : 0;
	int sy = srcrect ? srcrect->y : 0;
	int w = srcrect ? srcrect->w : src->w;
	int h = srcrect ? srcrect->h : src->h;
	int dx = dstrect ? dstrect->x : 0;
	int dy = dstrect ? dstrect->y : 0;

	if (sx < 0) { dx -= sx; w += sx; sx = 0; }
	if (sy < 0) { dy -= sy; h += sy; sy = 0; }
	if (dx < 0) { sx -= dx; w += dx; dx = 0; }
	if (dy < 0) { sy -= dy; h += dy; dy = 0; }
	if (sx + w > src->w) w = src->w - sx;
	if (sy + h > src->h) h = src->h - sy;
	if (dx + w > dst->w) w = dst->w - dx;
	if (dy + h > dst->h) h = dst->h - dy;
	if (w <= 0 || h <= 0)
		return 0;

	int bpp = src->format->BytesPerPixel;
	for (int y = 0; y < h; ++y) {
		const uint8_t *srow = (const uint8_t *)src->pixels + (sy + y) * src->pitch + sx * bpp;
		uint8_t *drow = (uint8_t *)dst->pixels + (dy + y) * dst->pitch + dx * bpp;
		memcpy(drow, srow, (size_t)w * (size_t)bpp);
	}
	return 0;
}

/* ---- SDL Window / Renderer / Texture ---- */

int SDL_GetNumVideoDisplays(void) { return 1; }

int SDL_GetDisplayBounds(int displayIndex, SDL_Rect *rect) {
	(void)displayIndex;
	if (rect) {
		rect->x = 0;
		rect->y = 0;
		rect->w = PS4_SCREEN_W;
		rect->h = PS4_SCREEN_H;
	}
	return 0;
}

SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags) {
	(void)title; (void)x; (void)y; (void)w; (void)h; (void)flags;
	g_window.w = PS4_SCREEN_W;
	g_window.h = PS4_SCREEN_H;
	return &g_window;
}

void SDL_DestroyWindow(SDL_Window *window) { (void)window; }
int SDL_GetWindowDisplayIndex(SDL_Window *window) { (void)window; return 0; }
void SDL_GetWindowSize(SDL_Window *window, int *w, int *h) {
	(void)window;
	if (w) *w = PS4_SCREEN_W;
	if (h) *h = PS4_SCREEN_H;
}
void SDL_SetWindowSize(SDL_Window *window, int w, int h) { (void)window; (void)w; (void)h; }
void SDL_SetWindowPosition(SDL_Window *window, int x, int y) { (void)window; (void)x; (void)y; }
int SDL_SetWindowFullscreen(SDL_Window *window, Uint32 flags) { (void)window; (void)flags; return 0; }
void SDL_ShowWindow(SDL_Window *window) {
	(void)window;
	SDL_Event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = SDL_WINDOWEVENT;
	ev.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
	SDL_PushEvent(&ev);
}

SDL_Renderer *SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags) {
	(void)index; (void)flags;
	g_renderer.window = window ? window : &g_window;
	return &g_renderer;
}

void SDL_DestroyRenderer(SDL_Renderer *renderer) { (void)renderer; }

SDL_Texture *SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h) {
	(void)renderer; (void)access;
	SDL_Texture *tex = (SDL_Texture *)calloc(1, sizeof(SDL_Texture));
	if (!tex)
		return NULL;
	int bpp = (format == SDL_PIXELFORMAT_RGB565) ? 2 : 4;
	tex->format = format;
	tex->w = w;
	tex->h = h;
	tex->pitch = w * bpp;
	tex->pixels = (uint8_t *)calloc((size_t)h, (size_t)tex->pitch);
	if (!tex->pixels) {
		free(tex);
		return NULL;
	}
	return tex;
}

void SDL_DestroyTexture(SDL_Texture *texture) {
	if (!texture)
		return;
	free(texture->pixels);
	free(texture);
}

int SDL_QueryTexture(SDL_Texture *texture, Uint32 *format, int *access, int *w, int *h) {
	if (!texture)
		return -1;
	if (format) *format = texture->format;
	if (access) *access = SDL_TEXTUREACCESS_STREAMING;
	if (w) *w = texture->w;
	if (h) *h = texture->h;
	return 0;
}

int SDL_LockTexture(SDL_Texture *texture, const SDL_Rect *rect, void **pixels, int *pitch) {
	(void)rect;
	if (!texture)
		return -1;
	if (pixels) *pixels = texture->pixels;
	if (pitch) *pitch = texture->pitch;
	return 0;
}

void SDL_UnlockTexture(SDL_Texture *texture) { (void)texture; }

int SDL_SetRenderDrawColor(SDL_Renderer *renderer, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
	(void)renderer;
	g_clear_color = ((Uint32)a << 24) | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
	return 0;
}

int SDL_RenderClear(SDL_Renderer *renderer) {
	(void)renderer;
	if (!g_video_ready)
		return 0;
	uint32_t *fb = g_buffers[g_cur_buf];
	if (g_clear_color == 0xFF000000u || g_clear_color == 0) {
		memset(fb, 0, (size_t)PS4_SCREEN_W * PS4_SCREEN_H * 4);
	} else {
		for (int i = 0; i < PS4_SCREEN_W * PS4_SCREEN_H; ++i)
			fb[i] = g_clear_color;
	}
	return 0;
}

int SDL_RenderCopy(SDL_Renderer *renderer, SDL_Texture *texture,
                   const SDL_Rect *srcrect, const SDL_Rect *dstrect) {
	(void)renderer;
	if (!g_video_ready || !texture || !texture->pixels)
		return -1;

	int sx = srcrect ? srcrect->x : 0;
	int sy = srcrect ? srcrect->y : 0;
	int sw = srcrect ? srcrect->w : texture->w;
	int sh = srcrect ? srcrect->h : texture->h;

	int dx = dstrect ? dstrect->x : 0;
	int dy = dstrect ? dstrect->y : 0;
	int dw = dstrect ? dstrect->w : PS4_SCREEN_W;
	int dh = dstrect ? dstrect->h : PS4_SCREEN_H;

	if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
		return 0;

	/* Precompute X lookup table for fast nearest-neighbor scanout */
	int x_start = dx < 0 ? 0 : dx;
	int x_end = (dx + dw > PS4_SCREEN_W) ? PS4_SCREEN_W : (dx + dw);
	int y_start = dy < 0 ? 0 : dy;
	int y_end = (dy + dh > PS4_SCREEN_H) ? PS4_SCREEN_H : (dy + dh);
	if (x_start >= x_end || y_start >= y_end)
		return 0;

	int x_map[PS4_SCREEN_W];
	for (int x = x_start; x < x_end; ++x)
		x_map[x] = sx + ((x - dx) * sw) / dw;

	uint32_t *fb = g_buffers[g_cur_buf];
	if (texture->format == SDL_PIXELFORMAT_RGB565) {
		for (int y = y_start; y < y_end; ++y) {
			int src_y = sy + ((y - dy) * sh) / dh;
			const uint16_t *srow = (const uint16_t *)(texture->pixels + src_y * texture->pitch);
			uint32_t *drow = fb + y * PS4_SCREEN_W;
			for (int x = x_start; x < x_end; ++x) {
				uint16_t p = srow[x_map[x]];
				uint32_t r = ((p >> 11) & 0x1Fu) << 3;
				uint32_t g = ((p >> 5) & 0x3Fu) << 2;
				uint32_t b = (p & 0x1Fu) << 3;
				drow[x] = 0xFF000000u | (r << 16) | (g << 8) | b;
			}
		}
	} else {
		for (int y = y_start; y < y_end; ++y) {
			int src_y = sy + ((y - dy) * sh) / dh;
			const uint32_t *srow = (const uint32_t *)(texture->pixels + src_y * texture->pitch);
			uint32_t *drow = fb + y * PS4_SCREEN_W;
			for (int x = x_start; x < x_end; ++x) {
				drow[x] = 0xFF000000u | srow[x_map[x]];
			}
		}
	}
	return 0;
}

void SDL_RenderPresent(SDL_Renderer *renderer) {
	(void)renderer;
	if (!g_video_ready)
		return;

	/* Never overwrite a buffer that is still pending flip */
	if (g_flip_arg >= 2)
		wait_for_flip(g_flip_arg - 1);

	int64_t next_arg = g_flip_arg + 1;
	if (sceVideoOutSubmitFlip(g_video_handle, g_cur_buf, ORBIS_VIDEO_OUT_FLIP_VSYNC, next_arg) == 0) {
		g_flip_arg = next_arg;
		g_cur_buf = (g_cur_buf + 1) % PS4_BUFFER_COUNT;
	}
}

void *orbis_save_frame(void) {
	if (!g_video_ready || !g_flip_arg)
		return NULL;
	size_t bytes = PS4_SCREEN_W * PS4_SCREEN_H * sizeof(uint32_t);
	void *copy = malloc(bytes);
	if (copy)
		memcpy(copy, g_buffers[(g_cur_buf + PS4_BUFFER_COUNT - 1) % PS4_BUFFER_COUNT], bytes);
	return copy;
}

void orbis_restore_frame(void *frame) {
	if (frame) {
		memcpy(g_buffers[g_cur_buf], frame, PS4_SCREEN_W * PS4_SCREEN_H * sizeof(uint32_t));
		free(frame);
		SDL_RenderPresent(NULL);
	}
}
