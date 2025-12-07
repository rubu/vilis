#pragma once

#include "glib/glib_main_loop.hpp"
#include "session.hpp"
#include "logger.hpp"
#include "session_builder_callbacks.hpp"
#include "session_callbacks.hpp"

#include <string>
#include <functional>
#include <memory>


class SessionBuilder
{
public:
    enum SessionDescriptionType
    {
        LocalAnswer,
        LocalOffer,
        RemoteAnswer,
        RemoteOffer,
    };

    enum SessionBuilderType
    {
        GStreamer,
    };

private:
    struct SessionDescriptionEntry
    {
        SessionDescriptionType type_;
        std::string description_;
    };

public:
    SessionBuilder(SessionBuilderCallbacks session_builder_callbacks
        , std::string whisper_model_path
        , std::string whisper_vad_model_path
    );
    virtual ~SessionBuilder() = default;

    virtual void AddIceCandidate(uint32_t mline_index, const std::string &candidate) = 0;
    virtual void CreateAnswer() = 0;
    virtual void SetRemoteOffer(const std::string &remote_offer) = 0;
    virtual void SetLocalDescription(const std::string &local_description, bool is_answer) = 0;

    static std::shared_ptr<SessionBuilder> Create(SessionBuilderType session_builder_type
        , Logger &logger
        , SessionBuilderCallbacks session_builder_callbacks
        , SessionCallbacks session_callbacks
        , std::string whisper_model_path
        , std::string whisper_vad_model_path
    );

protected:
    SessionBuilderCallbacks session_builder_callbacks_;
    std::vector<SessionDescriptionEntry> session_description_entries_;
    const std::string whisper_model_path_;
    const std::string whisper_vad_model_path_;
};
