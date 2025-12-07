#include "whisper/whisper.hpp"

#include <stdexcept>

void WhisperContextDeleter::operator()(whisper_context * ctx)
{
    whisper_free(ctx);
}

void WhisperVadContextDeleter::operator()(whisper_vad_context * ctx)
{
    whisper_vad_free(ctx);
}

WhisperVadSegments::WhisperVadSegments(whisper_vad_segments *segments) : segments_(segments)
{
    if (!segments)
    {
        throw std::runtime_error("cannot initialize whisper vad segments from nullptr");
    }
    n_segments_ = whisper_vad_segments_n_segments(segments);
}

WhisperVadSegments::~WhisperVadSegments()
{
    whisper_vad_free_segments(segments_);
}

WhisperContextPtr FromModelPath(const std::string &model_path)
{
    whisper_context_params context_params = whisper_context_default_params();
    whisper_context * context = whisper_init_from_file_with_params(model_path.c_str(), context_params);
    if (context == nullptr)
    {
        throw std::runtime_error("failed to initialize whisper context from model path " + model_path);
    }
    return WhisperContextPtr(context);
}


WhisperVadContextPtr FromVadModelPath(const std::string &vad_model_path)
{
    whisper_vad_context_params vad_context_params = whisper_vad_default_context_params();
    whisper_vad_context * vad_context = whisper_vad_init_from_file_with_params(vad_model_path.c_str(), vad_context_params);
    if (vad_context == nullptr)
    {
        throw std::runtime_error("failed to initialize whisper vad context from vad model path " + vad_model_path);
    }   
    return WhisperVadContextPtr(vad_context);
}