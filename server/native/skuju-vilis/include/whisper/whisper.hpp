#pragma once

#include <memory>
#include <string>
#include <functional>

#include <whisper.h>

struct WhisperContextDeleter
{
    void operator()(whisper_context * ctx);
};

struct WhisperVadContextDeleter
{
    void operator()(whisper_vad_context *ctx);
};

struct WhisperVadSegments
{
    WhisperVadSegments(whisper_vad_segments *segments);
    ~WhisperVadSegments();

    whisper_vad_segments *segments_;
    int n_segments_;
};

using WhisperContextPtr = std::unique_ptr<whisper_context, WhisperContextDeleter>;
using WhisperVadContextPtr = std::unique_ptr<whisper_vad_context, WhisperVadContextDeleter>;

WhisperContextPtr FromModelPath(const std::string &model_path);
WhisperVadContextPtr FromVadModelPath(const std::string &vad_model_path);
