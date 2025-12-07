#pragma once

#include "glib/glib_main_loop.hpp"
#include "gstreamer/gstreamer.hpp"
#include "gstreamer/gstreamer_signal_callback.hpp"
#include "logger.hpp"
#include "session_callbacks.hpp"
#include "session_builder_callbacks.hpp"
#include "session_builder.hpp"
#include "session.hpp"

#include <string>
#include <mutex>
#include <condition_variable>



#define GST_USE_UNSTABLE_API
#include <gst/webrtc/webrtc.h>
#include <gst/app/app.h>

class GStreamerSession : public SessionBuilder, public Session, public std::enable_shared_from_this<GStreamerSession>
{
public:
    struct GstSetSessionDescriptionContext
    {
        std::weak_ptr<GStreamerSession> gstreamer_webrtc_context_;
        GstWebRTCSessionDescriptionPtr session_description_;
        bool is_remote_;
        GstWebRTCSDPType session_description_type_;
    };

    ~GStreamerSession();

    void AddIceCandidate(uint32_t mline_index, const std::string &candidate) override;
    void CreateAnswer() override;
    GLibMainLoop &GetGLibMainLoop();
    GstElement *GetPipeline() const;
    void OnBusMessage(GstBus *bus, GstMessage *message);
    void OnAnswerCreated(GstPromise *promise);
    void OnIceCandidate(const GstElement *webrtc, guint mline_index, gchar *candidate);
    void OnIceCandidateAdded(GstPromise *promise);
    void OnNewSample(GstAppSink *appsink);
    void OnSessionDescriptionSet(GstSetSessionDescriptionContext &set_session_description_context);
    void OnSignallingStateChanged(GstWebRTCSignalingState state);
    void SetLocalDescription(const std::string &local_description, bool is_answer) override;
    void SetRemoteOffer(const std::string &remote_offer) override;
    void SetState(GstState state, GstElement *element);
    void Start();
    void WaitForState(GstState state, GstElement *element);

    static std::shared_ptr<GStreamerSession> FromSessionDescription(Logger &logger
        , SessionBuilderCallbacks session_builder_callbacks
        , SessionCallbacks session_callbacks
        , const std::string &session_description
        , std::string whisper_model_path
        , std::string whisper_vad_model_path
    );
    static std::shared_ptr<GStreamerSession> Create(Logger &logger
        , SessionBuilderCallbacks session_builder_callbacks
        , SessionCallbacks session_callbacks
        , std::string whisper_model_path
        , std::string whisper_vad_model_path
    );

private:
    GStreamerSession(Logger &logger
        , SessionBuilderCallbacks session_builder_callbacks
        , SessionCallbacks session_callbacks
        , std::string whisper_model_path
        , std::string whisper_vad_model_path
    );

private:
    std::mutex state_change_mutex_;
    std::condition_variable state_change_condition_variable_;
    std::unordered_map<uintptr_t, GstState> element_states_;
    GstElementPtr pipeline_;
    GstElement *webrtc_;
    GstElement *decode_queue_;
    GstElement *decodebin_;
    GstElement *audioresample_;
    GstElement *audioconvert_;
    GstElement *app_queue_;
    GstElement *appsink_;
    std::vector<std::shared_ptr<GStreamerSignalCallback>> gstreamer_signal_callbacks_;
    /*
        glib main loop must be last so that it is destroyed first,
    */
    GLibMainLoop glib_main_loop_; 
};
