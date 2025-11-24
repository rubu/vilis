#include "node_logger.hpp"

NodeLogger::NodeLogger(Level level
    , Napi::Env env
    , const Napi::Function &js_log_callback
) : Logger(level)
    , thread_safe_log_callback_(CreateThreadSafeFunction<Logger::Level, const std::string &>(env
        , js_log_callback
        , "logCallback"
        , [](const Napi::Env &env
            , const Napi::Function &js_callback
            , Logger::Level level
            , const std::string &message
        )
        {
            Napi::Object result = Napi::Object::New(env);
            result.Set("level", Napi::Number::New(env, static_cast<uint32_t>(level)));
            result.Set("message", Napi::String::New(env, message));
            js_callback.Call({ result });
        }
    ))
{
}

void NodeLogger::Log(Level level, const std::string &message)
{
    thread_safe_log_callback_->Invoke(level, message);
}