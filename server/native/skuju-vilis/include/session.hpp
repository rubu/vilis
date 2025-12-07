#pragma once

#include "session_callbacks.hpp"
#include "whisper/whisper.hpp"

class Session 
{
public:
    virtual ~Session();

protected:
    Session(SessionCallbacks session_callbacks
        , std::string whisper_model_path
    );

protected:
    SessionCallbacks session_callbacks_;
    WhisperContextPtr whisper_context_;
    whisper_full_params whisper_params_;
};
