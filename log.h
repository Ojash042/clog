#ifndef LOGGER_LOGGER_H
#define LOGGER_LOGGER_H

#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#define FILE_LOCATION_LENGTH 512
#define LOG_MESSAGE_LENGTH 3040

#define ESC_CODE "\e["
#define REGULAR "0"
#define BOLD "1"
#define RED ";31m"			// ERROR && FATAL
#define YELLOW ";33m"		// WARN
#define BLUE ";34m"			// INFO
#define GREEN ";32m"		// Debug
#define RESET "\e[0m"

typedef struct
{
	FILE *file;
} LogFile;

typedef enum
{
	Never,
	Yearly,
	Monthly,
	Daily
} LogIntervals;

typedef enum
{
	Debug,
	Info,
	Warn,
	Error,
	Fatal,
	None
} LogLevel;


typedef struct
{
	LogLevel minimumFileLogLevel;
	LogLevel minimumConsoleLogLevel;
	LogIntervals interval;
} LogSettings;

static LogFile *s_LogFileInstance = NULL;
static LogSettings s_LogSettings;
static bool s_IsLogSetup = false;
static bool s_WriteToFile = true;

static void SetupLogs(const LogSettings log_settings)
{
	s_IsLogSetup = true;
	const time_t currentTime = time(NULL);
	const struct tm *localTime = localtime(&currentTime);
	char *logFileLocation = (char *) malloc(FILE_LOCATION_LENGTH * sizeof(char));

	char formattedTime[64];
	char dateTimeFormat[8];

	if (log_settings.interval == Never) {
		snprintf(logFileLocation, FILE_LOCATION_LENGTH, "./logs/chip-8%s.log", "");
	} else {
		switch (log_settings.interval) {
			case Monthly:
				strcpy(dateTimeFormat, "%Y-%m");
				break;
			case Yearly:
				strcpy(dateTimeFormat, "%Y");
				break;
			default:
				strcpy(dateTimeFormat, "%F");
				break;
		}

		strftime(formattedTime, sizeof(formattedTime), dateTimeFormat,
		         localTime);

		snprintf(logFileLocation, FILE_LOCATION_LENGTH, "../logs/chip-8_%s.log",
		         formattedTime);
	}


	s_LogSettings = log_settings;
	if (log_settings.minimumFileLogLevel == None) {
		s_WriteToFile = false;
		free(logFileLocation);
		return;
	}

	s_LogFileInstance = (LogFile *) malloc(sizeof(LogFile));
	s_LogFileInstance->file = fopen(logFileLocation, "a");
	free(logFileLocation);
}

static int LogEvent(const LogLevel logLevel, const size_t maxSize, const char *format, ...)
{
	if (!s_IsLogSetup) {
		perror("Logs not setup");
		abort();
	}
	char *logLevelString = (char *) malloc(sizeof(char) * 8);
	char *ANSIColour = (char *) malloc(sizeof(char) * 16);
	char *message = (char *) malloc(sizeof(char) * maxSize);

	va_list args;
	va_start(args, format);
	vsnprintf(message, maxSize, format, args);
	va_end(args);

	switch (logLevel) {
		case Debug:
			logLevelString = "Debug";
			snprintf(ANSIColour, 16, "%s%s%s", ESC_CODE, REGULAR, GREEN);
			break;
		case Info:
			logLevelString = "Info";
			snprintf(ANSIColour, 16, "%s%s%s", ESC_CODE, REGULAR, BLUE);
			break;
		case Warn:
			logLevelString = "Warn";
			snprintf(ANSIColour, 16, "%s%s%s", ESC_CODE, REGULAR, YELLOW);
			break;
		case Error:
			logLevelString = "Error";
			snprintf(ANSIColour, 16, "%s%s%s", ESC_CODE, REGULAR, RED);
			break;
		case Fatal:
			logLevelString = "Fatal";
			snprintf(ANSIColour, 16, "%s%s%s", ESC_CODE, BOLD, RED);
			break;
		case None:
			logLevelString = "";
			break;
	}

	if (s_WriteToFile && s_LogFileInstance == NULL) {
		perror("Could not open Log file");
		free(logLevelString);
		free(ANSIColour);
		free(message);
		return -1;
	}

	char *logMessageFile = (char *) malloc(sizeof(char) * LOG_MESSAGE_LENGTH);
	char *logMessageConsole = (char *) malloc(sizeof(char) * LOG_MESSAGE_LENGTH);

	const time_t currentTime = time(NULL);
	const struct tm *localTime = localtime(&currentTime);
	const char *dateTimeFormat = "%Y-%m-%d %H:%M:%S";
	char formattedTime[64];

	strftime(formattedTime, sizeof(formattedTime), dateTimeFormat, localTime);

	snprintf(logMessageFile, 3040, "%s [%s] %s\n", formattedTime,
	         logLevelString, message);
	snprintf(logMessageConsole, 3040, "%s%s [%s]%s %s\n", ANSIColour,
	         formattedTime, logLevelString, RESET, message);

	if (logLevel >= s_LogSettings.minimumFileLogLevel) {
		fputs(logMessageFile, s_LogFileInstance->file);
	}

	if (logLevel >= s_LogSettings.minimumConsoleLogLevel) {
		printf("%s", logMessageConsole);
	}

	free(ANSIColour);
	free(logMessageFile);
	free(logMessageConsole);
	free(message);

	return 0;
}

static int CloseLog()
{
	if (s_LogFileInstance == NULL) {
		return 0;
	}
	fclose(s_LogFileInstance->file);
	free(s_LogFileInstance);
	return 0;
}

#endif
