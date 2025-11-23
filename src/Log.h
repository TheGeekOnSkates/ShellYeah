#ifndef _LOG_H
#define _LOG_H

#include <stdio.h>
#include <errno.h>
#include <stdbool.h>
#include <libgen.h>

/**
 * Logs a message to log.txt
 * @param[in] The message
 */
void Log(const char* message);

/**
 * Logs an error message to log.txt, followed by the last 
 * system error (the string equivalent of "errno")
 * @param[in] The message
 */
void LogError(const char* message);

/**
 * Logs an error message to log.txt, followed by the last 
 * error encountered by a library (like SDL, sqlite3, etc.)
 * @param[in] The message
 * @param[in] The library-defined error message
 */
void LogLibraryError(const char* message, const char* error);

/**
 * Closes the log file
 */
void CloseLog(void);

#ifdef LOG_DEFINITIONS_HERE

FILE* _log = NULL;
char _logPath[PATH_MAX + 10];

bool _OpenLog() {
	static char temp[PATH_MAX];
	
	// readlink doesn't add a NULL terminator, so
	memset(_logPath, 0, sizeof(temp));
	memset(_logPath, 0, sizeof(_logPath));
	
	// Get the app's path, followed by "log.txt"
	if (readlink("/proc/self/exe", temp, PATH_MAX) == -1)
		return false;
	(void)snprintf(_logPath, PATH_MAX + 10, "%s/log.txt", dirname(temp));
	
	// Open the file
	if (!_log) _log = fopen(_logPath, "a");
	if (!_log) return false;
	return true;
}

void Log(const char* message) {
	if (!_log) _OpenLog();
	if (!_log) return;
	(void)fprintf(_log, "%s\n", message);
}

void LogError(const char* message) {
	if (!_log) _OpenLog();
	if (!_log) return;
	(void)fprintf(_log, "%s: %s\n", message, strerror(errno));
}

void LogLibraryError(const char* message, const char* error) {
	if (!_log) _OpenLog();
	if (!_log) return;
	fprintf(_log, "%s: %s\n", message, error);
}

void CloseLog(void) {
	if (!_log) return;
	(void)fclose(_log);
}

#endif
#endif

