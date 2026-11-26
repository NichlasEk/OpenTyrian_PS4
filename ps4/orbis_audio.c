/* OpenTyrian PS4 native audio backend via sceAudioOut (no libSDL2.a).
 * Runs a dedicated Orbis pthread feeding 48000 Hz stereo S16 PCM to sceAudioOut. */
#include "orbis_common.h"

#include <SDL.h>
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
	PS4_AUDIO_RATE = 48000,
	PS4_AUDIO_SAMPLES = 512
};

static int g_audio_inited = 0;
static int32_t g_audio_handle = -1;
static OrbisPthread g_audio_thread;
static int g_audio_thread_running = 0;
static volatile int g_audio_stop = 0;
static volatile int g_audio_paused = 1;
static OrbisPthreadMutex g_audio_mutex;
static int g_audio_mutex_ready = 0;
static SDL_AudioSpec g_audio_spec;

static void *audio_thread_fn(void *arg) {
	(void)arg;
	int16_t mono[PS4_AUDIO_SAMPLES];
	int16_t stereo[PS4_AUDIO_SAMPLES * 2];

	while (!g_audio_stop) {
		if (g_audio_paused || !g_audio_spec.callback) {
			memset(stereo, 0, sizeof(stereo));
		} else {
			scePthreadMutexLock(&g_audio_mutex);
			memset(mono, 0, sizeof(mono));
			g_audio_spec.callback(g_audio_spec.userdata, (Uint8 *)mono, sizeof(mono));
			scePthreadMutexUnlock(&g_audio_mutex);

			for (int i = 0; i < PS4_AUDIO_SAMPLES; ++i) {
				stereo[i * 2] = mono[i];
				stereo[i * 2 + 1] = mono[i];
			}
		}

		if (g_audio_handle >= 0) {
			sceAudioOutOutput(g_audio_handle, stereo);
		} else {
			sceKernelUsleep(10000);
		}
	}
	return NULL;
}

int orbis_audio_init(void) {
	if (g_audio_inited)
		return 0;
	int rc = sceAudioOutInit();
	if (rc < 0 && (uint32_t)rc != 0x80260002u) { /* ignore already initialized */
		orbis_log("orbis_audio: sceAudioOutInit failed: 0x%x\n", rc);
		orbis_set_error("sceAudioOutInit failed");
		return -1;
	}
	g_audio_inited = 1;
	return 0;
}

void orbis_audio_quit(void) {
	if (g_audio_thread_running) {
		SDL_CloseAudioDevice(1);
	}
	g_audio_inited = 0;
}

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *device, int iscapture,
                                      const SDL_AudioSpec *desired,
                                      SDL_AudioSpec *obtained,
                                      int allowed_changes) {
	(void)device; (void)iscapture; (void)allowed_changes;
	if (!desired)
		return 0;
	if (!g_audio_inited && orbis_audio_init() < 0)
		return 0;

	OrbisUserServiceUserId uid = (g_orbis_user_id != ORBIS_USER_SERVICE_USER_ID_INVALID)
	                                 ? g_orbis_user_id
	                                 : ORBIS_USER_SERVICE_USER_ID_SYSTEM;

	g_audio_handle = sceAudioOutOpen(uid, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
	                                 PS4_AUDIO_SAMPLES, PS4_AUDIO_RATE,
	                                 ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	if (g_audio_handle < 0) {
		orbis_log("orbis_audio: sceAudioOutOpen(uid=%d) failed: 0x%x, retrying SYSTEM\n",
		          (int)uid, g_audio_handle);
		g_audio_handle = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM,
		                                 ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
		                                 PS4_AUDIO_SAMPLES, PS4_AUDIO_RATE,
		                                 ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	}
	if (g_audio_handle < 0) {
		orbis_log("orbis_audio: sceAudioOutOpen failed: 0x%x\n", g_audio_handle);
		orbis_set_error("sceAudioOutOpen failed");
		return 0;
	}

	int32_t vols[2] = { 0x8000, 0x8000 };
	sceAudioOutSetVolume(g_audio_handle, 0x3, vols);

	g_audio_spec = *desired;
	g_audio_spec.freq = PS4_AUDIO_RATE;
	g_audio_spec.format = AUDIO_S16SYS;
	g_audio_spec.channels = 1;
	g_audio_spec.samples = PS4_AUDIO_SAMPLES;
	g_audio_spec.size = PS4_AUDIO_SAMPLES * sizeof(int16_t);
	if (obtained)
		*obtained = g_audio_spec;

	union { OrbisPthreadMutexattr attr; void *handle; } storage = {0};
	scePthreadMutexattrInit(&storage.attr);
	scePthreadMutexattrSettype(&storage.attr, PTHREAD_MUTEX_RECURSIVE);
	scePthreadMutexInit(&g_audio_mutex, &storage.attr, "opentyrian-audio");
	scePthreadMutexattrDestroy(&storage.attr);
	g_audio_mutex_ready = 1;

	g_audio_stop = 0;
	g_audio_paused = 1;
	if (scePthreadCreate(&g_audio_thread, NULL, audio_thread_fn, NULL, "opentyrian-audio") != 0) {
		orbis_log("orbis_audio: scePthreadCreate failed\n");
		sceAudioOutClose(g_audio_handle);
		g_audio_handle = -1;
		return 0;
	}
	g_audio_thread_running = 1;
	orbis_log("orbis_audio: opened %d Hz stereo S16 (%d samples/buf)\n",
	          PS4_AUDIO_RATE, PS4_AUDIO_SAMPLES);
	return 1;
}

void SDL_CloseAudioDevice(SDL_AudioDeviceID dev) {
	(void)dev;
	if (g_audio_thread_running) {
		g_audio_stop = 1;
		scePthreadJoin(g_audio_thread, NULL);
		g_audio_thread_running = 0;
	}
	if (g_audio_handle >= 0) {
		sceAudioOutClose(g_audio_handle);
		g_audio_handle = -1;
	}
	if (g_audio_mutex_ready) {
		scePthreadMutexDestroy(&g_audio_mutex);
		g_audio_mutex_ready = 0;
	}
}

void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on) {
	(void)dev;
	g_audio_paused = pause_on ? 1 : 0;
}

void SDL_LockAudioDevice(SDL_AudioDeviceID dev) {
	(void)dev;
	if (g_audio_mutex_ready)
		scePthreadMutexLock(&g_audio_mutex);
}

void SDL_UnlockAudioDevice(SDL_AudioDeviceID dev) {
	(void)dev;
	if (g_audio_mutex_ready)
		scePthreadMutexUnlock(&g_audio_mutex);
}

/* OpenTyrian uses SDL_BuildAudioCVT / SDL_ConvertAudio solely to resample
 * mono S8 @ 11025 Hz SFX into mono S16SYS @ audioSampleRate (48000 Hz). */
int SDL_BuildAudioCVT(SDL_AudioCVT *cvt,
                      SDL_AudioFormat src_format, Uint8 src_channels, int src_rate,
                      SDL_AudioFormat dst_format, Uint8 dst_channels, int dst_rate) {
	if (!cvt || src_channels != 1 || dst_channels != 1 || src_rate <= 0 || dst_rate <= 0) {
		orbis_set_error("Unsupported AudioCVT parameters");
		return -1;
	}
	memset(cvt, 0, sizeof(*cvt));
	cvt->needed = 1;
	cvt->src_format = src_format;
	cvt->dst_format = dst_format;
	cvt->rate_incr = (double)dst_rate / (double)src_rate;
	int out_bytes_per_sample = (SDL_AUDIO_BITSIZE(dst_format) + 7) / 8;
	int in_bytes_per_sample = (SDL_AUDIO_BITSIZE(src_format) + 7) / 8;
	int mult = (int)((cvt->rate_incr * out_bytes_per_sample) / in_bytes_per_sample) + 2;
	cvt->len_mult = mult < 2 ? 2 : mult;
	cvt->len_ratio = cvt->rate_incr * ((double)out_bytes_per_sample / (double)in_bytes_per_sample);
	return 1;
}

int SDL_ConvertAudio(SDL_AudioCVT *cvt) {
	if (!cvt || !cvt->buf || cvt->len <= 0) {
		if (cvt) cvt->len_cvt = 0;
		return 0;
	}
	if (cvt->src_format != AUDIO_S8 || cvt->dst_format != AUDIO_S16SYS) {
		orbis_set_error("Unsupported AudioCVT format");
		return -1;
	}

	int in_samples = cvt->len;
	int out_samples = (int)((double)in_samples * cvt->rate_incr);
	if (out_samples <= 0) {
		cvt->len_cvt = 0;
		return 0;
	}

	int8_t *tmp = (int8_t *)malloc((size_t)in_samples);
	if (!tmp)
		return -1;
	memcpy(tmp, cvt->buf, (size_t)in_samples);

	int16_t *dst = (int16_t *)cvt->buf;
	double step = (double)in_samples / (double)out_samples;
	for (int i = 0; i < out_samples; ++i) {
		double pos = i * step;
		int idx = (int)pos;
		double frac = pos - idx;
		int s0 = (idx < in_samples) ? ((int)tmp[idx] << 8) : 0;
		int s1 = (idx + 1 < in_samples) ? ((int)tmp[idx + 1] << 8) : s0;
		dst[i] = (int16_t)(s0 + (int)((s1 - s0) * frac));
	}

	free(tmp);
	cvt->len_cvt = out_samples * (int)sizeof(int16_t);
	return 0;
}
