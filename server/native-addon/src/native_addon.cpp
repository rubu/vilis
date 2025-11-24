#include "session_builder.hpp"

#include <napi.h>

#include <stdexcept>
#include <memory>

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

class SessionBuilderWrapper : public Napi::ObjectWrap<SessionBuilderWrapper>
{
public:
    static Napi::Object Init(Napi::Env env, Napi::Object exports)
    {
        Napi::Function func = DefineClass(env, "SessionBuilder", {
            InstanceMethod("getAnswer", &SessionBuilderWrapper::GetAnswer),
        });

        Napi::FunctionReference *constructor = new Napi::FunctionReference();
        *constructor = Napi::Persistent(func);
        env.SetInstanceData(constructor);

        exports.Set("SessionBuilder", func);
        return exports;
    }

    SessionBuilderWrapper(const Napi::CallbackInfo &info) : Napi::ObjectWrap<SessionBuilderWrapper>(info)
    {
        const auto &offer_path = info[0].As<Napi::String>();
        session_builder_ = std::make_unique<SessionBuilder>([](std::unique_ptr<Session> session) {
        });
        session_builder_->SetRemoteOffer(offer_path.ToString());
    }

private:
    Napi::Value GetAnswer(const Napi::CallbackInfo &info)
    {
        const auto &env = info.Env();
        try {
            std::string answer = session_builder_->GetAnswer();
            return Napi::String::New(env, answer);
        } catch (const std::exception &e) {
            throw Napi::Error::New(env, e.what());
        }
    }

    std::unique_ptr<SessionBuilder> session_builder_;
};

Napi::Value CreateSessionBuilder(const Napi::CallbackInfo &callback_info)
{
    const auto &env = callback_info.Env();
    Napi::FunctionReference *constructor = env.GetInstanceData<Napi::FunctionReference>();
    return constructor->New({ callback_info[0] });
}

Napi::Object Init(Napi::Env env, Napi::Object exports)
{
    avformat_network_init();
    exports.Set(Napi::String::New(env, "getNapiVersion"), Napi::Function::New<GetNapiVersion>(env));
    exports.Set(Napi::String::New(env, "testCppException"), Napi::Function::New<TestCppException>(env));
    exports.Set(Napi::String::New(env, "getLibavFormatVersion"), Napi::Function::New<GetLibavFormatVersion>(env));
    exports.Set(Napi::String::New(env, "createSessionBuilder"), Napi::Function::New<CreateSessionBuilder>(env));
    SessionBuilderWrapper::Init(env, exports);
    return exports;
}

NODE_API_MODULE(NODE_GYP_MODULE_NAME, Init);
