/* OpenTyrian PS4 native bootstrap & wrappers.
 * Reuses OpenOrbis startup/clock/libc-lock patterns from PsyDoom_PS4 & gears-of-war-2-ps4. */
#include "libc_threading.h"
#include "orbis_common.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

OrbisUserServiceUserId g_orbis_user_id = ORBIS_USER_SERVICE_USER_ID_INVALID;
FILE *g_orbis_log = NULL;

extern int opentyrian2000_main(int argc, char *argv[]);
extern int opentyrian_main(int argc, char *argv[]);
extern void __real__exit(int status) __attribute__((noreturn));
extern int __real_clock_gettime(clockid_t clock, struct timespec *value);

void orbis_log(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	if (g_orbis_log) {
		va_start(ap, fmt);
		vfprintf(g_orbis_log, fmt, ap);
		va_end(ap);
		fflush(g_orbis_log);
	}
}

void __wrap__exit(int status) {
	orbis_log("OpenTyrian PS4: exiting with status %d\n", status);
	if (g_orbis_log) {
		fclose(g_orbis_log);
		g_orbis_log = NULL;
	}
	sceSystemServiceLoadExec("exit", NULL);
	__real__exit(status);
}

int __wrap_clock_gettime(clockid_t clock, struct timespec *value) {
	return __real_clock_gettime(clock == CLOCK_MONOTONIC ? 4 : clock, value);
}

int main(int argc, char *argv[]) {
	(void)argc;
	(void)argv;

	ps4EnableLibcLocks();

	mkdir("/data", 0777);
	mkdir("/data/opentyrian", 0777);
	setenv("XDG_CONFIG_HOME", "/data", 1);

	g_orbis_log = fopen("/data/opentyrian/ps4.log", "w");
	if (g_orbis_log)
		setvbuf(g_orbis_log, NULL, _IONBF, 0);

	orbis_log("OpenTyrian PS4 native (OpenOrbis) bootstrap entered\n");

	int mod_sys = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE);
	int mod_user = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);
	int mod_pad = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
	int user_rc = sceUserServiceInitialize(NULL);
	int init_user_rc = sceUserServiceGetInitialUser(&g_orbis_user_id);
	orbis_log("Sysmodule sys=%d user=%d pad=%d | UserService init=%d initialUser=%d (id=%d)\n",
	          mod_sys, mod_user, mod_pad, user_rc, init_user_rc, (int)g_orbis_user_id);

	const char *dir = NULL;
	int game = orbis_choose_game(&dir);
	if (game < 0)
		return 1;
	char *args[] = {game ? "opentyrian2000" : "opentyrian", "-t", (char *)dir, NULL};
	orbis_log("Launching %s with data in %s\n", args[0], dir);
	return game ? opentyrian2000_main(3, args) : opentyrian_main(3, args);
}
