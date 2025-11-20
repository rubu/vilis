#include "session_builder.hpp"

#include <napi.h>

#include <stdexcept>

extern "C"
{
#include "libavformat/avformat.h"
}

Napi::Value GetNapiVersion(const Napi::CallbackInfo &callback_info)
{
    const auto &env = callback_info.Env();
    return Napi::Number::New(env, NAPI_VERSION);
}

Napi::Value TestCppException(const Napi::CallbackInfo &callback_info)
{
    throw std::runtime_error("This is a test cpp exception");
}

Napi::Value GetLibavFormatVersion(const Napi::CallbackInfo &callback_info)
{
    return Napi::String::New(callback_info.Env(), LIBAVFORMAT_IDENT);
}

Napi::Value CreateSessionBuilder(const Napi::CallbackInfo &callback_info)
{
    const auto &env = callback_info.Env();
    const auto &offer_path = callback_info[0].As<Napi::String>();
    auto session_builder = std::make_unique<SessionBuilder>([](std::unique_ptr<Session> session) {
    });
    session_builder->SetRemoteOffer(offer_path.ToString());
    return Napi::External<SessionBuilder>::New(env, session_builder.release());
}

Napi::Object Init(Napi::Env env, Napi::Object exports)
{
    avformat_network_init();
    exports.Set(Napi::String::New(env, "getNapiVersion"), Napi::Function::New<GetNapiVersion>(env));
    exports.Set(Napi::String::New(env, "testCppException"), Napi::Function::New<TestCppException>(env));
    exports.Set(Napi::String::New(env, "getLibavFormatVersion"), Napi::Function::New<GetLibavFormatVersion>(env));
    exports.Set(Napi::String::New(env, "createSessionBuilder"), Napi::Function::New<CreateSessionBuilder>(env));
    return exports;
}

NODE_API_MODULE(NODE_GYP_MODULE_NAME, Init);
