#pragma once

#include "logger.hpp"
#include "napi/thread_safe_function.hpp"

#include <napi.h>

class NodeLogger : public Logger
{
public:
    NodeLogger(Level level, Napi::Env env, const Napi::Function &js_log_callback);

    void Log(Level level, const std::string &message) override;

private:
    std::shared_ptr<ThreadSafeFunction<Logger::Level, const std::string &>> thread_safe_log_callback_;
};