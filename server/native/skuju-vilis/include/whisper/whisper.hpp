#pragma once

#include <memory>
#include <string>
#include <functional>

#include <whisper.h>

struct WhisperContextDeleter
{
    void operator()(whisper_context * ctx);
};


using WhisperContextPtr = std::unique_ptr<whisper_context, WhisperContextDeleter>;

WhisperContextPtr FromModelPath(const std::string &model_path);
