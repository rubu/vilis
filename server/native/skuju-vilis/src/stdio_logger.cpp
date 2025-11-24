#include "stdio_logger.hpp"

#include <iostream>
#include <format>

StdioLogger::StdioLogger(Level level) : Logger(level)
{
}

StdioLogger::~StdioLogger()
{
}

void StdioLogger::Log(Level level, const std::string &message)
{
    std::lock_guard<std::mutex> lock(mutex_);
    uint64_t thread_id = 0;
    pthread_threadid_np(pthread_self(), &thread_id);
    switch (level)
    {
    case Level::Error:
        std::cerr << "[error]" << "[" << thread_id << "] " << message << std::endl;
        break;
    case Level::Info:
        std::cout << "[info]" << "[" << thread_id << "] " << message << std::endl;
        break;
    case Level::Debug:
        std::cout << "[debug]" << "[" << thread_id << "] " << message << std::endl;
        break;
    }
}
