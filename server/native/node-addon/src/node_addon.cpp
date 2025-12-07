#include "session_builder.hpp"
#include "glib/glib_main_loop.hpp"
#include "node_logger.hpp"

#include <napi.h>

#include <stdexcept>
#include <memory>

extern "C"
{
#include <gst/gst.h>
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

class SessionBuilderWrapper : public Napi::ObjectWrap<SessionBuilderWrapper>
{
public:
    static Napi::Object Init(Napi::Env env, Napi::Object exports)
    {
        Napi::Function func = DefineClass(env, "SessionBuilder", {
            InstanceMethod("addIceCandidate", &SessionBuilderWrapper::AddIceCandidate),
            InstanceMethod("createAnswer", &SessionBuilderWrapper::CreateAnswer),
            InstanceMethod("setLocalDescription", &SessionBuilderWrapper::SetLocalDescription),
        });

        Napi::FunctionReference *constructor = new Napi::FunctionReference();
        *constructor = Napi::Persistent(func);
        env.SetInstanceData(constructor);

        exports.Set("SessionBuilder", func);
        return exports;
    }

    SessionBuilderWrapper(const Napi::CallbackInfo &info) : Napi::ObjectWrap<SessionBuilderWrapper>(info)
    {
        const auto &env = info.Env();
        const auto &params = info[0].As<Napi::Object>();
        const auto &offer_path = params.Get("remoteOffer").As<Napi::String>();
        const auto &whisper_model_path = params.Get("whisperModelPath").As<Napi::String>();
        const auto &whisper_vad_model_path = params.Get("whisperVadModelPath").As<Napi::String>();
        const auto &js_log_callback = params.Get("logCallback").As<Napi::Function>();
        const auto &session_builder_callbacks = params.Get("sessionBuilderCallbacks").As<Napi::Object>();
        const auto &on_answer_created = session_builder_callbacks.Get("onAnswerCreated").As<Napi::Function>();
        auto thread_safe_on_answer_created = CreateThreadSafeFunction<const std::string &>(env, on_answer_created, "onAnswerCreated", [](const Napi::Env &env, const Napi::Function &js_callback, const std::string &answer) {
            js_callback.Call({ Napi::String::New(env, answer) });
        });
        const auto &on_signalling_state_changed = session_builder_callbacks.Get("onSignallingStateChanged").As<Napi::Function>();
        auto thread_safe_on_signalling_state_changed = CreateThreadSafeFunction<WebrtcSignallingState>(env, on_signalling_state_changed, "onSignallingStateChanged", [](const Napi::Env &env, const Napi::Function &js_callback, WebrtcSignallingState state) {
            js_callback.Call({ Napi::Number::New(env, static_cast<uint32_t>(state)) });
        });
        const auto &session_callbacks = params.Get("sessionCallbacks").As<Napi::Object>();
        const auto &on_transcribed_segment = session_callbacks.Get("onTranscribedSegment").As<Napi::Function>();
        auto thread_safe_on_transcribed_segment = CreateThreadSafeFunction<const std::string &, std::vector<float>>(env
            , on_transcribed_segment
            , "onTranscribedSegment"
            , [](const Napi::Env &env
                , const Napi::Function &js_callback
                , const std::string &segment_text
                , std::vector<float> samples)
                {
                    Napi::Float32Array samples_array = Napi::Float32Array::New(env, samples.size());
                    for (size_t i = 0; i < samples.size(); ++i) {
                        samples_array[i] = Napi::Number::New(env, samples[i]);
                    }
                    Napi::Object result = Napi::Object::New(env);
                    result.Set("text", Napi::String::New(env, segment_text));
                    result.Set("samples", samples_array);
                    js_callback.Call({ result });
                }
        );
        node_logger_ = std::make_unique<NodeLogger>(Logger::Level::Debug, env, js_log_callback);
        session_builder_ = SessionBuilder::Create(SessionBuilder::SessionBuilderType::GStreamer
            , *node_logger_
            , SessionBuilderCallbacks
            {
                .on_answer_created_ = [thread_safe_on_answer_created](SessionBuilder &session_builder, const std::string &answer) 
                {
                    thread_safe_on_answer_created->Invoke(answer);
                },
                .on_signalling_state_changed_ = [thread_safe_on_signalling_state_changed](SessionBuilder &session_builder, WebrtcSignallingState state) 
                {
                    thread_safe_on_signalling_state_changed->Invoke(state);
                }
            }
            , SessionCallbacks
            {
                .on_transcribed_segment_ = [thread_safe_on_transcribed_segment](const std::string &segment_text, std::vector<float> samples)
                {
                    thread_safe_on_transcribed_segment->Invoke(segment_text, samples);
                }
            }
            , whisper_model_path.ToString()
            , whisper_vad_model_path.ToString()
        );
        session_builder_->SetRemoteOffer(offer_path.ToString());
    }

    Napi::Value CreateAnswer(const Napi::CallbackInfo &info)
    {
        const auto &env = info.Env();
        session_builder_->CreateAnswer();
        return env.Null();
    }

    Napi::Value SetLocalDescription(const Napi::CallbackInfo &info)
    {
        const auto &env = info.Env();
        const auto &params = info[0].As<Napi::Object>();
        const auto &sdp = params.Get("sdp").As<Napi::String>().ToString();
        const auto &isAnswer = params.Get("isAnswer").As<Napi::Boolean>().Value();
        session_builder_->SetLocalDescription(sdp, isAnswer);
        return env.Null();
    }

    Napi::Value AddIceCandidate(const Napi::CallbackInfo &info)
    {
        const auto &env = info.Env();
        const auto &params = info[0].As<Napi::Object>();
        const auto &candidate = params.Get("candidate").As<Napi::Object>();
        session_builder_->AddIceCandidate(params.Get("sdpMLineIndex").As<Napi::Number>().Uint32Value(), candidate.ToString());
        return env.Undefined();
    }

    std::unique_ptr<NodeLogger> node_logger_;
    std::shared_ptr<SessionBuilder> session_builder_;
};

Napi::Value CreateSessionBuilder(const Napi::CallbackInfo &callback_info)
{
    const auto &env = callback_info.Env();
    Napi::FunctionReference *constructor = env.GetInstanceData<Napi::FunctionReference>();
    const auto &params = callback_info[0].As<Napi::Object>();
    return constructor->New({ params });
}

Napi::Value GetGstVersion(const Napi::CallbackInfo &callback_info)
{
    return Napi::String::New(callback_info.Env(), gst_version_string());
}

Napi::Object Init(Napi::Env env, Napi::Object exports)
{
    gst_init(nullptr, nullptr);

    exports.Set(Napi::String::New(env, "getGstVersion"), Napi::Function::New<GetGstVersion>(env));
    exports.Set(Napi::String::New(env, "getNapiVersion"), Napi::Function::New<GetNapiVersion>(env));
    exports.Set(Napi::String::New(env, "testCppException"), Napi::Function::New<TestCppException>(env));
    exports.Set(Napi::String::New(env, "createSessionBuilder"), Napi::Function::New<CreateSessionBuilder>(env));

    SessionBuilderWrapper::Init(env, exports);

    return exports;
}

NODE_API_MODULE(NODE_GYP_MODULE_NAME, Init);
