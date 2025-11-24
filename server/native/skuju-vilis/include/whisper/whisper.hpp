#pragma once

#include <memory>
#include <string>
#include <functional>

#include <whisper.h>

struct WhisperContextDeleter
{
    void operator()(whisper_context * ctx);
};

using NewSegmetnCallback = std::function<void(const std::string &segment_text)>;

using WhisperContextPtr = std::unique_ptr<whisper_context, WhisperContextDeleter>;

WhisperContextPtr FromModelPath(const std::string &model_path, NewSegmetnCallback new_segment_callback);
