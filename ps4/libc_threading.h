#ifndef PS4LIBC_THREADING_H
#define PS4LIBC_THREADING_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sched.h>
#include <pthread.h>
#include <orbis/libkernel.h>

/* OpenOrbis links musl statically but imports pthread_create from libkernel.
 * Serialize libc heap entry across kernel-created threads (adapted from PsyDoom_PS4 / ScummVM-PS4). */
struct PS4MuslPrefix {
	int can_do_threads, threaded, secure;
	volatile int threads_minus_1;
};
extern struct PS4MuslPrefix __libc;
_Static_assert(offsetof(struct PS4MuslPrefix, threads_minus_1) == 12, "OpenOrbis musl lock ABI");

static OrbisPthreadMutex allocator_mutex;
static int allocator_ready;

static inline void ps4EnableLibcLocks(void) {
	union { OrbisPthreadMutexattr attr; void *handle; } storage = {0};
	__libc.threads_minus_1 = 1;
	if (scePthreadMutexattrInit(&storage.attr) ||
	    scePthreadMutexattrSettype(&storage.attr, PTHREAD_MUTEX_RECURSIVE) ||
	    scePthreadMutexInit(&allocator_mutex, &storage.attr, "opentyrian-alloc")) {
		abort();
	}
	scePthreadMutexattrDestroy(&storage.attr);
	allocator_ready = 1;
}

extern void *__real_malloc(size_t);
extern void *__real_calloc(size_t, size_t);
extern void *__real_realloc(void *, size_t);
extern void __real_free(void *);

static void allocator_lock(void) {
	if (allocator_ready && scePthreadMutexLock(&allocator_mutex))
		abort();
}

static void allocator_unlock(void) {
	if (allocator_ready && scePthreadMutexUnlock(&allocator_mutex))
		abort();
}

void *__wrap_malloc(size_t bytes) {
	allocator_lock();
	void *p = __real_malloc(bytes);
	allocator_unlock();
	return p;
}

void *__wrap_calloc(size_t count, size_t bytes) {
	allocator_lock();
	void *p = __real_calloc(count, bytes);
	allocator_unlock();
	return p;
}

void *__wrap_realloc(void *old, size_t bytes) {
	allocator_lock();
	void *p = __real_realloc(old, bytes);
	allocator_unlock();
	return p;
}

void __wrap_free(void *p) {
	allocator_lock();
	__real_free(p);
	allocator_unlock();
}

#endif
