#include "Logger.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

std::vector<std::string> log_history;

void Logger::Init()
{
    log_history.clear();
}

#ifndef NDEBUG
/// @brief Print all logs in current session. Used for debugging purpose.
void Logger::PrintHistory()
{
    printf("--- CONSOLE HISTORY STARTED --- \n");
    for (int i = 0; i < log_history.size(); i++)
    {
        std::string element = log_history[i];
        printf("%s \n", element.c_str());
    }
    printf("--- CONSOLE HISTORY ENDED --- \n");
}
#endif

void Logger::Log(enum log_level_type_e log_type, const char *message, ...)
{
    va_list args;
    va_start(args, message);

    char messageBody[1024];
    vsnprintf(messageBody, 1024, message, args);

    va_end(args);

    const char *message_type;
    switch (log_type)
    {
    case LOG_LEVEL_ERROR:
        message_type = "[ERROR]";
        break;
    case LOG_LEVEL_WARNING:
        message_type = "[WARNING]";
        break;
    case LOG_LEVEL_INFO:
        message_type = "[INFO]";
        break;
    }

    char formattedMessage[1024];

    // Xanz - Combine prefix and message
    snprintf(formattedMessage, 1024, "%s %s\n", message_type, messageBody);

    // Xanz - Now print the fully composed log
    printf("%s", formattedMessage);

    // Xanz - Push to logs.
    log_history.push_back(formattedMessage);

    // Xanz - Exit the engine.
    if (log_type == LOG_LEVEL_ERROR)
    {
#ifndef NDEBUG
        assert(true);
#else
        exit(0);
#endif
    }
}

// Cleanup logger
void Logger::Destroy()
{
#ifdef LOGGER_DEBUG
    logger_print_history();
#endif
    log_history.clear();
}
