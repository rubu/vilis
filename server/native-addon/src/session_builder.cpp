#include "session_builder.hpp"

#include <stdexcept>
#include <string>
#include <cstring>

static std::string FfmpegErrorToString(int errnum)
{
    std::string errbuf(AV_ERROR_MAX_STRING_SIZE, '\0');
    av_strerror(errnum, errbuf.data(), errbuf.size());
    // Remove any trailing null char
    errbuf.resize(std::strlen(errbuf.data()));
    return errbuf;
}



SessionBuilder::SessionBuilder(SessionCreatedCallback session_created_callback) : format_context_(nullptr)
{
}

void SessionBuilder::SetRemoteOffer(const std::string &offer_path)
{
    AVFormatContext *format_context = nullptr;
    int ret = avformat_open_input(&format_context, ("sdp://" + offer_path).c_str(), nullptr, nullptr);
    if (ret < 0) {
        throw std::runtime_error("failed to open input " + offer_path + ": " + FfmpegErrorToString(ret));
    }
    format_context_ = AVFormatContextPtr(format_context);

}
