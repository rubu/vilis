#pragma once

#include "session_callbacks.hpp"
#include "whisper/whisper.hpp"
#include "logger.hpp"

class Session 
{
public:
    virtual ~Session();

protected:
    Session(Logger &logger
        , SessionCallbacks session_callbacks
        , std::string whisper_model_path
        , std::string whipser_vad_model_path
    );

    void AddAudioSamples(const float *samples, size_t n_samples);
    void ResetVad();

protected:
    Logger &logger_;
    SessionCallbacks session_callbacks_;
    WhisperContextPtr whisper_context_;
    whisper_full_params whisper_params_;
    WhisperVadContextPtr whisper_vad_context_;
    whisper_vad_params whisper_vad_params_;
    std::vector<float> audio_samples_;
    size_t vad_end_index_;
    std::vector<std::pair<float, float>> vad_segments_;
};
