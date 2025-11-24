#pragma once

#include "session.hpp"

#include <string>
#include <functional>
#include <memory>

extern "C"
{
#include "libavformat/avformat.h"
}

struct AVFormatContextDeleter
{
    void operator()(AVFormatContext *format_context)
    {
        avformat_close_input(&format_context);
    }
};

struct AVFormatContextOutputDeleter
{
    void operator()(AVFormatContext *format_context)
    {
        avformat_free_context(format_context);
    }
};

using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;
using AVFormatContextOutputPtr = std::unique_ptr<AVFormatContext, AVFormatContextOutputDeleter>;

class SessionBuilder
{
public:
    using SessionCreatedCallback = std::function<void(std::unique_ptr<Session>)>;

    SessionBuilder(SessionCreatedCallback session_created_callback);
    void SetRemoteOffer(const std::string &remote_offer);
    std::string GetAnswer();

private:
    SessionCreatedCallback session_created_callback_;
    AVFormatContextPtr format_context_;
    AVFormatContextOutputPtr output_format_context_;
};