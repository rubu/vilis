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

using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;

class SessionBuilder
{
public:
    using SessionCreatedCallback = std::function<void(std::unique_ptr<Session>)>;

    SessionBuilder(SessionCreatedCallback session_created_callback);
    void SetRemoteOffer(const std::string &remote_offer);

private:
    SessionCreatedCallback session_created_callback_;
    AVFormatContextPtr format_context_;
};