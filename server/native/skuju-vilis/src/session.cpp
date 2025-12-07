#include "session.hpp"

Session::Session(SessionCallbacks session_callbacks
    , std::string whisper_model_path
) : session_callbacks_(std::move(session_callbacks))
    , whisper_context_(FromModelPath(whisper_model_path))
    , whisper_params_(whisper_full_default_params(WHISPER_SAMPLING_GREEDY))
{
    whisper_params_.language = "lv";
    whisper_params_.suppress_nst = true;
    whisper_params_.no_speech_thold = 0.8f;
    whisper_params_.entropy_thold = 2.0f;
    whisper_params_.logprob_thold = -0.5f;
    whisper_params_.print_progress = false;
    whisper_params_.print_timestamps = false;
}

Session::~Session()
{
}
