#pragma once

#include "logger.hpp"

#include <mutex>

class StdioLogger : public Logger
{
public:
    StdioLogger(Level level);
    ~StdioLogger();

    void Log(Level level, const std::string &message) override;

private:
    std::mutex mutex_;
};