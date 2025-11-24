#pragma once

#include <string>
#include <cstdint>

class Logger
{
public:
    enum class Level : uint32_t
    {
        Error = 0,
        Info = 1,
        Debug = 2,
    };

    virtual void Log(Level level, const std::string &message) = 0;

protected:
    Logger(Level level);

    virtual ~Logger() = default;

private:
    const Level level_;
};
