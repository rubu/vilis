#include "session_builder.hpp"
#include "gstreamer/gstreamer_session.hpp"

SessionBuilder::SessionBuilder(SessionBuilderCallbacks session_builder_callbacks
    , std::string whisper_model_path
    , std::string whisper_vad_model_path
) : session_builder_callbacks_(std::move(session_builder_callbacks))
    , whisper_model_path_(std::move(whisper_model_path))
    , whisper_vad_model_path_(std::move(whisper_vad_model_path))
{
}

std::shared_ptr<SessionBuilder> SessionBuilder::Create(SessionBuilderType session_builder_type
    , Logger &logger
    , SessionBuilderCallbacks session_builder_callbacks
    , SessionCallbacks session_callbacks
    , std::string whisper_model_path
    , std::string whisper_vad_model_path
)
{
    switch (session_builder_type)
    {
    case SessionBuilderType::GStreamer:
        {
            auto gstreamer_session = GStreamerSession::Create(logger
                , std::move(session_builder_callbacks)
                , std::move(session_callbacks)
                , std::move(whisper_model_path)
                , std::move(whisper_vad_model_path)
            );
            gstreamer_session->Start();
            return gstreamer_session;
        }
    }
}
