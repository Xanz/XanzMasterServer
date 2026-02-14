#pragma once
#pragma once
#include <stdarg.h>
#include <vector>
#include <string>

enum log_level_type_e
{
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_INFO
};

#define LOG_ERROR(msg, ...) Logger::Log(LOG_LEVEL_ERROR, msg, ##__VA_ARGS__)
#define LOG_WARNING(msg, ...) Logger::Log(LOG_LEVEL_WARNING, msg, ##__VA_ARGS__)
#define LOG_INFO(msg, ...) Logger::Log(LOG_LEVEL_INFO, msg, ##__VA_ARGS__)

extern std::vector<std::string> log_history;

class Logger
{
public:
    static void Init();

#ifndef NDEBUG
    static void PrintHistory();
#endif

    static void Log(enum log_level_type_e log_type, const char *message, ...);

    static void Destroy();
};
