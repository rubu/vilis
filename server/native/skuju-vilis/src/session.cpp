#pragma once

#include "session.hpp"

Session::Session(SessionCallbacks session_callbacks
    , std::string whisper_model_path
) : session_callbacks_(std::move(session_callbacks))
    , whisper_context_(FromModelPath(whisper_model_path, [this](const std::string &segment)
        {
            if (session_callbacks_.on_transcribed_segment_)
            {
                (*session_callbacks_.on_transcribed_segment_)(segment);
            }
        }
    ))
{
}

Session::~Session()
{
}
