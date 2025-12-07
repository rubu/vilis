#include "session.hpp"

#include <sstream>

Session::Session(Logger &logger
    , SessionCallbacks session_callbacks
    , std::string whisper_model_path
    , std::string whisper_vad_model_path
) : logger_(logger)
    , session_callbacks_(std::move(session_callbacks))
    , whisper_context_(FromModelPath(whisper_model_path))
    , whisper_params_(whisper_full_default_params(WHISPER_SAMPLING_GREEDY))
    , whisper_vad_context_(FromVadModelPath(whisper_vad_model_path))
    , whisper_vad_params_(whisper_vad_default_params())
    , vad_end_index_(0)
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

void Session::ResetVad()
{
    vad_end_index_ = 0;
    audio_samples_.clear();
    vad_segments_.clear();
}

void Session::AddAudioSamples(const float *samples, size_t n_samples)
{
    const size_t n_existing_samples = audio_samples_.size();
    audio_samples_.resize(n_existing_samples + n_samples);
    memcpy(audio_samples_.data() + n_existing_samples, samples, n_samples * sizeof(float));
    if (audio_samples_.size() - vad_end_index_ < 8000)
    {
        return;
    }
    whisper_vad_segments * vad_segments = whisper_vad_segments_from_samples(whisper_vad_context_.get()
        , whisper_vad_params_
        , reinterpret_cast<float*>(audio_samples_.data() + vad_end_index_)
        , static_cast<int>(audio_samples_.size() - vad_end_index_)
    );
    if (!vad_segments)
    {
        logger_.Log(Logger::Level::Error, "failed to detect speech");
        ResetVad();
        return;
    }
    WhisperVadSegments whisper_vad_segments(vad_segments);
    if (whisper_vad_segments.n_segments_ == 0 && vad_segments_.size() == 0)
    {
        logger_.Log(Logger::Level::Error, "no speech detected");
        ResetVad();
        return;
    }
    vad_end_index_ = audio_samples_.size();
    for (int i = 0; i < whisper_vad_segments.n_segments_; ++i)
    {
        const float t0 = whisper_vad_segments_get_segment_t0(whisper_vad_segments.segments_, i);
        const float t1 = whisper_vad_segments_get_segment_t1(whisper_vad_segments.segments_, i);
        vad_segments_.emplace_back(t0, t1);
    }
    if (audio_samples_.size() != 0 && whisper_vad_segments.n_segments_ == 0)
    {
        if (whisper_full(whisper_context_.get()
            , whisper_params_
            , reinterpret_cast<float*>(audio_samples_.data())
            , static_cast<int>(audio_samples_.size())
            ) == -1)
        {
            logger_.Log(Logger::Level::Error, "failed to transcribe audio");
            return;
        }

        const int n_segments = whisper_full_n_segments(whisper_context_.get());
        if (n_segments != 0)
        {
            std::stringstream log_message_stream;
            log_message_stream << "transcribed "
                << audio_samples_.size() 
                << " audio samples to "
                << n_segments
                << " segments";
            logger_.Log(Logger::Level::Debug, log_message_stream.str());
            for (int i = 0; i < n_segments; ++i)
            {
                const char * text = whisper_full_get_segment_text(whisper_context_.get(), i);
                (*session_callbacks_.on_transcribed_segment_)(text, audio_samples_);
            }
        }
        ResetVad();
    }
}
