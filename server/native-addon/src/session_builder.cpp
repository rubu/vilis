#include "session_builder.hpp"

#include <stdexcept>
#include <string>
#include <cstring>
#include <sstream>
#include <vector>

extern "C"
{
#include "libavformat/avformat.h"
#include "libavcodec/avcodec.h"
#include "libavutil/avutil.h"
}

static std::string FfmpegErrorToString(int errnum)
{
    std::string errbuf(AV_ERROR_MAX_STRING_SIZE, '\0');
    av_strerror(errnum, errbuf.data(), errbuf.size());
    // Remove any trailing null char
    errbuf.resize(std::strlen(errbuf.data()));
    return errbuf;
}



SessionBuilder::SessionBuilder(SessionCreatedCallback session_created_callback) 
    : format_context_(nullptr), output_format_context_(nullptr)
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

std::string SessionBuilder::GetAnswer()
{
    if (!format_context_) {
        throw std::runtime_error("format context not initialized");
    }

    // Only create output context if it doesn't exist yet
    if (!output_format_context_) {
        AVFormatContext *output_format_context = nullptr;
        int ret = avformat_alloc_output_context2(&output_format_context, nullptr, "sdp", nullptr);
        if (ret < 0 || !output_format_context) {
            throw std::runtime_error("failed to allocate output context: " + FfmpegErrorToString(ret));
        }

        // Copy streams from input to output
        for (unsigned int i = 0; i < format_context_->nb_streams; i++) {
            AVStream *in_stream = format_context_->streams[i];
            AVStream *out_stream = avformat_new_stream(output_format_context, nullptr);
            if (!out_stream) {
                avformat_free_context(output_format_context);
                throw std::runtime_error("failed to allocate output stream");
            }
            ret = avcodec_parameters_copy(out_stream->codecpar, in_stream->codecpar);
            if (ret < 0) {
                avformat_free_context(output_format_context);
                throw std::runtime_error("failed to copy codec parameters: " + FfmpegErrorToString(ret));
            }
            out_stream->codecpar->codec_tag = 0;
        }

        output_format_context_ = AVFormatContextOutputPtr(output_format_context);
    }

    // Generate SDP
    char *sdp_buffer = nullptr;
    int sdp_size = 0;
    int ret = av_sdp_create(output_format_context_.get(), 0, &sdp_buffer, &sdp_size);
    if (ret < 0) {
        throw std::runtime_error("failed to create SDP: " + FfmpegErrorToString(ret));
    }

    std::string answer(sdp_buffer, sdp_size);
    av_free(sdp_buffer);

    return answer;
}
