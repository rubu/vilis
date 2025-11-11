#include <napi.h>

#include <stdexcept>

Napi::Value GetNapiVersion(const Napi::CallbackInfo &callback_info)
{
    const auto &env = callback_info.Env();
    return Napi::Number::New(env, NAPI_VERSION);
}

Napi::Value TestCppException(const Napi::CallbackInfo &callback_info)
{
    throw std::runtime_error("This is a test cpp exception");
}


Napi::Object Init(Napi::Env env, Napi::Object exports)
{
    exports.Set(Napi::String::New(env, "getNapiVersion"), Napi::Function::New<GetNapiVersion>(env));
    exports.Set(Napi::String::New(env, "testCppException"), Napi::Function::New<TestCppException>(env));
    return exports;
}

NODE_API_MODULE(NODE_GYP_MODULE_NAME, Init);
