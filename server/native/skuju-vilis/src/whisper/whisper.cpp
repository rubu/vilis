#include "whisper/whisper.hpp"

#include <stdexcept>

void WhisperContextDeleter::operator()(whisper_context * ctx)
{
    whisper_free(ctx);
}

WhisperContextPtr FromModelPath(const std::string &model_path, NewSegmetnCallback new_segment_callback)
{
    whisper_context_params context_params = whisper_context_default_params();
    whisper_context * context = whisper_init_from_file_with_params(model_path.c_str(), context_params);
    if (context == nullptr)
    {
        throw std::runtime_error("failed to initialize whisper context from model path " + model_path);
    }
    return WhisperContextPtr(context);
}
