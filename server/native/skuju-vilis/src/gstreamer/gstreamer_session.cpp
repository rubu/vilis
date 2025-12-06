#include "gstreamer/gstreamer_session.hpp"
#include "glib/glib_main_loop.hpp"
#include "webrtc_signalling_state.hpp"

#include <iostream>

#define GST_USE_UNSTABLE_API
#include <gst/sdp/sdp.h>
#include <gst/webrtc/webrtc.h>

static void GstOnAnswerCreated(GstPromise *promise, gpointer user_data)
{
    gst_promise_unref(promise);
    auto weak_gstreamer_webrtc_context = static_cast<std::weak_ptr<GStreamerSession> *>(user_data);
    auto gstreamer_webrtc_context = weak_gstreamer_webrtc_context->lock();
    if (gstreamer_webrtc_context != nullptr)
    {
        gstreamer_webrtc_context->OnAnswerCreated(promise);
    }
}

static void GstOnIceCandidateAdded(GstPromise *promise, gpointer user_data)
{
    gst_promise_unref(promise);
    auto weak_gstreamer_webrtc_context = static_cast<std::weak_ptr<GStreamerSession> *>(user_data);
    auto gstreamer_webrtc_context = weak_gstreamer_webrtc_context->lock();
    if (gstreamer_webrtc_context != nullptr)
    {
        gstreamer_webrtc_context->OnIceCandidateAdded(promise);
    }
    delete weak_gstreamer_webrtc_context;
}

static void GstOnSessionDescriptionSet(GstPromise *promise, gpointer user_data)
{
    gst_promise_unref(promise);
    auto set_session_description_context = static_cast<GStreamerSession::GstSetSessionDescriptionContext*>(user_data);
    if (!set_session_description_context)
    {
        return;
    }
    auto gstreamer_webrtc_context = set_session_description_context->gstreamer_webrtc_context_.lock();
    if (gstreamer_webrtc_context != nullptr)
    {
        gstreamer_webrtc_context->OnSessionDescriptionSet(*set_session_description_context);
    }
    delete set_session_description_context;
}

static gboolean GstOnBusMessage(GstBus *bus, GstMessage *message, gpointer user_data)
{
    auto weak_gstreamer_webrtc_context = static_cast<std::weak_ptr<GStreamerSession> *>(user_data);
    auto gstreamer_webrtc_context = weak_gstreamer_webrtc_context->lock();
    if (gstreamer_webrtc_context != nullptr)
    {
        gstreamer_webrtc_context->OnBusMessage(bus, message);
    }
    return TRUE;
}

static GstFlowReturn GstOnNewSample(GstAppSink *appsink, gpointer user_data)
{
    auto weak_gstreamer_webrtc_context = static_cast<std::weak_ptr<GStreamerSession> *>(user_data);
    auto gstreamer_webrtc_context = weak_gstreamer_webrtc_context->lock();
    if (gstreamer_webrtc_context != nullptr)
    {
        gstreamer_webrtc_context->OnNewSample(appsink);
    }
    return GST_FLOW_OK;
}

GStreamerSession::GStreamerSession(Logger &logger
    , SessionBuilderCallbacks session_builder_callbacks
    , SessionCallbacks session_callbacks
    , const std::string &whisper_model_path
)   : SessionBuilder(std::move(session_builder_callbacks), whisper_model_path)
    , Session(std::move(session_callbacks), std::move(whisper_model_path))
    , logger_(logger)
    , glib_main_loop_(logger_)
    , pipeline_(gst_pipeline_new("webrtc-audio-pipeline"))
    , webrtc_(gst_element_factory_make("webrtcbin", "webrtc"))
    , decode_queue_(gst_element_factory_make("queue", "decode-queue"))
    , decodebin_(gst_element_factory_make("decodebin", "decodebin"))
    , audioconvert_(gst_element_factory_make("audioconvert", "audioconvert"))
    , audioresample_(gst_element_factory_make("audioresample", "audioresample"))
    , app_queue_(gst_element_factory_make("queue", "app-queue"))
    , appsink_(gst_element_factory_make("appsink", nullptr))
{
    std::stringstream log_message_stream;
    log_message_stream << "creating gstreamer webrtc context 0x" << std::hex << reinterpret_cast<uintptr_t>(this);
    logger_.Log(Logger::Level::Debug, log_message_stream.str());

    // link static elements
    gst_bin_add_many(GST_BIN(pipeline_.get()), webrtc_, decode_queue_, decodebin_, audioconvert_, audioresample_, app_queue_, appsink_, nullptr);
    GstCaps *caps = gst_caps_new_simple("audio/x-raw",
        "format", G_TYPE_STRING, "F32LE",
        "rate", G_TYPE_INT, 16000,
        "channels", G_TYPE_INT, 1,
        NULL);
    gst_app_sink_set_caps(GST_APP_SINK(appsink_), caps);
    gst_caps_unref(caps);
    if (!gst_element_link_many(audioconvert_, audioresample_, app_queue_, appsink_, nullptr))
    {
        throw std::runtime_error("ffailed to link audio processing chain");
    }
    if (!gst_element_link(decode_queue_, decodebin_))
    {
        throw std::runtime_error("failed to link decode-queue to decodebin");
    }

    // add signal callbacks
    auto webrtc_pad_added_callback = TypedGStreamerSignalCallback<GstElement * ,GstPad *>::Create(webrtc_
        , "pad-added"
        , [this](GstElement *element, GstPad *pad) 
        {
            logger_.Log(Logger::Level::Debug, "webrtc pad added");
            if (GST_PAD_DIRECTION(pad) != GST_PAD_SRC)
            {
                logger_.Log(Logger::Level::Error, "webrtc pad is not a source pad");
                return;
            }
        
            GstCapsPtr caps(gst_pad_get_current_caps(pad));
            if (!caps)
            {
                caps.reset(gst_pad_query_caps(pad, nullptr));
            }
            if (!caps)
            {
                logger_.Log(Logger::Level::Error, "failed to to obtain caps for incoming stream");
                return;
            }
            
            GLibPtr<gchar> caps_str(gst_caps_to_string(caps.get()));
            logger_.Log(Logger::Level::Debug, "incoming webrtc stream with caps \"" + std::string(caps_str.get()) + "\"");
        
            const gchar * media_type = nullptr;
            GstStructure * structure = gst_caps_get_structure(caps.get(), 0);
            if (structure)
            {
                media_type = gst_structure_get_string(structure, "media");
            }
        
            if (media_type && g_str_has_prefix(media_type, "audio"))
            {
                GstPad *decode_queue_sink_pad = gst_element_get_static_pad(decode_queue_, "sink");
                GstPadLinkReturn link_result = gst_pad_link(pad, decode_queue_sink_pad);
                gst_object_unref(decode_queue_sink_pad);
        
                if (link_result != GST_PAD_LINK_OK)
                {
                    logger_.Log(Logger::Level::Error, "failed to link webrtc pad to queue: " + std::to_string(link_result));
                    return;
                }
        
                logger_.Log(Logger::Level::Debug, "successfully linked audio stream");
            }
            else
            {
                logger_.Log(Logger::Level::Error, "incoming stream with media type \"" + std::string(media_type ? media_type : "unknown") + "\" is not audio");
            }
        }
        , logger_
    );
    auto webrtc_on_ice_candidate_callback = TypedGStreamerSignalCallback<GstElement * ,guint, gchar *>::Create(webrtc_
        , "on-ice-candidate"
        , [this](GstElement * object, guint mline_index, gchar *candidate) 
        {
            std::stringstream log_message_stream;
            log_message_stream << "webrtc ice candidate: mline_index=" << mline_index << ", candidate=" << candidate;
            logger_.Log(Logger::Level::Debug, log_message_stream.str());
        }
        , logger_
    );
    auto webrtc_signaling_state_notify_callback = TypedGStreamerSignalCallback<GObject *, GParamSpec *>::Create(webrtc_
        , "notify::signaling-state", 
        [this](GObject *object, GParamSpec *parameter) 
        {
            GstWebRTCSignalingState state;
            g_object_get(webrtc_, "signaling-state", &state, NULL);
            OnSignallingStateChanged(state);
        }
        , logger_
    );
    auto decodebin_pad_added_callback = TypedGStreamerSignalCallback<GstElement * ,GstPad *>::Create(decodebin_
        , "pad-added"
        , [this](GstElement * element, GstPad *pad)
        {
            logger_.Log(Logger::Level::Debug, "decodebin pad added");
            if (GST_PAD_DIRECTION(pad) != GST_PAD_SRC)
            {
                logger_.Log(Logger::Level::Error, "decodebin pad is not a source pad");
                return;
            }

            GstPad *audioconvert_sink_pad = gst_element_get_static_pad(audioconvert_, "sink");
            GstPadLinkReturn link_result = gst_pad_link(pad, audioconvert_sink_pad);
            gst_object_unref(audioconvert_sink_pad);
            
            if (link_result != GST_PAD_LINK_OK)
            {
                logger_.Log(Logger::Level::Error, "failed to link decodebin to app-queue: " + std::to_string(link_result));
                return;
            }
            
            logger_.Log(Logger::Level::Debug, "successfully linked decodebin to app-queue");
        }
        , logger_
    );
    gstreamer_signal_callbacks_.emplace_back(webrtc_pad_added_callback);
    gstreamer_signal_callbacks_.emplace_back(webrtc_on_ice_candidate_callback);
    gstreamer_signal_callbacks_.emplace_back(webrtc_signaling_state_notify_callback);
    gstreamer_signal_callbacks_.emplace_back(decodebin_pad_added_callback);
}

GStreamerSession::~GStreamerSession()
{
    std::stringstream log_message_stream;
    log_message_stream << "destroying gstreamer webrtc context 0x" << std::hex << reinterpret_cast<uintptr_t>(this);
    logger_.Log(Logger::Level::Debug, log_message_stream.str());
    SetState(GST_STATE_NULL, pipeline_.get());
    glib_main_loop_.Quit();
}

void GStreamerSession::AddIceCandidate(uint32_t mline_index, const std::string &candidate)
{
    g_signal_emit_by_name(webrtc_, "add-ice-candidate-full", mline_index, candidate.c_str(), gst_promise_new_with_change_func(GstOnIceCandidateAdded, new std::weak_ptr<GStreamerSession>(shared_from_this()), nullptr));
}

void GStreamerSession::OnSignallingStateChanged(GstWebRTCSignalingState state)
{
    const char* state_name = nullptr;
    std::optional<WebrtcSignallingState> webrtc_signalling_state;
    switch (state)
    {
        case GST_WEBRTC_SIGNALING_STATE_STABLE:
            state_name = "stable";
            webrtc_signalling_state = WebrtcSignallingState::Stable;
            break;
        case GST_WEBRTC_SIGNALING_STATE_CLOSED:
            state_name = "closed";
            webrtc_signalling_state = WebrtcSignallingState::Closed;
            break;
        case GST_WEBRTC_SIGNALING_STATE_HAVE_LOCAL_OFFER:
            state_name = "have-local-offer";
            webrtc_signalling_state = WebrtcSignallingState::HaveLocalOffer;
            break;
        case GST_WEBRTC_SIGNALING_STATE_HAVE_REMOTE_OFFER:
            state_name = "have-remote-offer";
            webrtc_signalling_state = WebrtcSignallingState::HaveRemoteOffer;
            break;
        case GST_WEBRTC_SIGNALING_STATE_HAVE_LOCAL_PRANSWER:
            state_name = "have-local-pranswer";
            webrtc_signalling_state = WebrtcSignallingState::HaveLocalPranswer;
            break;
        case GST_WEBRTC_SIGNALING_STATE_HAVE_REMOTE_PRANSWER:
            state_name = "have-remote-pranswer";
            webrtc_signalling_state = WebrtcSignallingState::HaveRemotePranswer;
            break;
        default:
            state_name = "unknown";
            break;
    }
    if (webrtc_signalling_state)
    {
        if (session_builder_callbacks_.on_signalling_state_changed_)
        {
            (*session_builder_callbacks_.on_signalling_state_changed_)(*this, *webrtc_signalling_state);
        }
        if (webrtc_signalling_state == WebrtcSignallingState::Stable)
        {
            SetState(GST_STATE_PLAYING, pipeline_.get());
        }
    }
    logger_.Log(Logger::Level::Debug, "signalling state changed to " + std::string(state_name));
}

GLibMainLoop &GStreamerSession::GetGLibMainLoop()
{
    return glib_main_loop_;
}

GstElement *GStreamerSession::GetPipeline() const
{
    return pipeline_.get();
}

void GStreamerSession::OnAnswerCreated(GstPromise *promise)
{
    try 
    {
        const GstWebRTCSessionDescription *answer = Unwrap<GstWebRTCSessionDescription>(promise, "answer");
        gchar *sdp_text = gst_sdp_message_as_text(answer->sdp);
        g_print("answer: %s\n", sdp_text);
        if (session_builder_callbacks_.on_answer_created_)
        {
            (*session_builder_callbacks_.on_answer_created_)(*this, sdp_text);
        }
        g_free(sdp_text);
    }
    catch (const std::exception &exception)
    {
        logger_.Log(Logger::Level::Error, "error creating answer: " + std::string(exception.what()));
    }
}

void GStreamerSession::OnBusMessage(GstBus *bus, GstMessage *message)
{
    const auto message_type = GST_MESSAGE_TYPE(message);
    const auto *message_src = GST_MESSAGE_SRC(message);
    switch (message_type)
    {
    case GST_MESSAGE_STATE_CHANGED:
        {
            GstState old_state, new_state;
            gst_message_parse_state_changed(message, &old_state, &new_state, nullptr);
            logger_.Log(Logger::Level::Debug, "element " + std::string(GST_OBJECT_NAME(GST_MESSAGE_SRC(message))) + " state changed from " + std::to_string(old_state) + " to " + std::to_string(new_state));
            {
                std::lock_guard<std::mutex> lock(state_change_mutex_);
                element_states_[reinterpret_cast<uintptr_t>(message_src)] = new_state;
            }
            state_change_condition_variable_.notify_all();
        }
        break;
    case GST_MESSAGE_ERROR:
        {
            GError *error_ptr = nullptr;
            gchar *debug_ptr = nullptr;
            gst_message_parse_error(message, &error_ptr, &debug_ptr);
            GLibPtr<gchar> debug(debug_ptr);
            GErrorPtr error(error_ptr);
            if (error->message != nullptr)
            {
                logger_.Log(Logger::Level::Error, "error: " + std::string(error->message));
                if (debug != nullptr)
                {
                    logger_.Log(Logger::Level::Error, "debug: " + std::string(debug.get()));
                }
            }
        }
        break;
    default:
        break;
    }
}

void GStreamerSession::CreateAnswer()
{
    g_signal_emit_by_name(webrtc_, "create-answer", nullptr, gst_promise_new_with_change_func(GstOnAnswerCreated, new std::weak_ptr<GStreamerSession>(shared_from_this()), nullptr));
}

void GStreamerSession::OnIceCandidate(const GstElement *webrtc, guint mline_index, gchar *candidate)
{
    logger_.Log(Logger::Level::Debug, "ice candidate: " + std::string(candidate));
}

void GStreamerSession::OnIceCandidateAdded(GstPromise *promise)
{
    logger_.Log(Logger::Level::Debug, "ice candidate added");
}

void GStreamerSession::OnSessionDescriptionSet(GstSetSessionDescriptionContext &set_session_description_context)
{
    std::stringstream log_message_stream;
    log_message_stream << "applied " 
        << (set_session_description_context.is_remote_ ? "remote" : "local") 
        << " ";
    switch (set_session_description_context.session_description_type_)
    {
    case GST_WEBRTC_SDP_TYPE_OFFER:
        log_message_stream << "offer";
        break;
    case GST_WEBRTC_SDP_TYPE_ANSWER:
        log_message_stream << "answer";
        break;
    case GST_WEBRTC_SDP_TYPE_PRANSWER:
        log_message_stream << "pranswer";
        break;
    case GST_WEBRTC_SDP_TYPE_ROLLBACK:
        log_message_stream << "rollback";
        break;
    default:
        log_message_stream << "unknown session description type";
        break;
    }
    log_message_stream << " " 
        << "0x" << std::hex << reinterpret_cast<uintptr_t>(&set_session_description_context);
    logger_.Log(Logger::Level::Debug, log_message_stream.str());
}

struct GstSdpMessageDeleter
{
    void operator()(GstSDPMessage *sdp_message) const
    {
        gst_sdp_message_free(sdp_message);
    }
};

using GstSdpMessagePtr = std::unique_ptr<GstSDPMessage, GstSdpMessageDeleter>;

void GStreamerSession::SetRemoteOffer(const std::string &remote_offer)
{
    const auto session_description_type = GST_WEBRTC_SDP_TYPE_OFFER;
    GstWebRTCSessionDescriptionPtr remote_offer_description = FromSdpText(remote_offer, session_description_type);
    auto *set_session_description_context = new GstSetSessionDescriptionContext
    {
        .gstreamer_webrtc_context_ = std::weak_ptr<GStreamerSession>(shared_from_this()), 
        .session_description_ = std::move(remote_offer_description),
        .session_description_type_ = session_description_type,
        .is_remote_ = true
    };
    g_signal_emit_by_name(webrtc_
        , "set-remote-description"
        , set_session_description_context->session_description_.get()
        , gst_promise_new_with_change_func(GstOnSessionDescriptionSet, set_session_description_context, nullptr)
    );
}

void GStreamerSession::SetLocalDescription(const std::string &local_description, bool is_answer)
{
    const auto session_description_type = is_answer ? GST_WEBRTC_SDP_TYPE_ANSWER : GST_WEBRTC_SDP_TYPE_OFFER;
    GstWebRTCSessionDescriptionPtr local_description_description = FromSdpText(local_description, session_description_type);
    auto *set_session_description_context = new GstSetSessionDescriptionContext
    {
        .gstreamer_webrtc_context_ = std::weak_ptr<GStreamerSession>(shared_from_this()), 
        .session_description_ = std::move(local_description_description),
        .session_description_type_ = session_description_type,
        .is_remote_ = false
    };
    g_signal_emit_by_name(webrtc_
        , "set-local-description"
        , set_session_description_context->session_description_.get()
        , gst_promise_new_with_change_func(GstOnSessionDescriptionSet, set_session_description_context, nullptr)
    );
}

std::shared_ptr<GStreamerSession> GStreamerSession::FromSessionDescription(Logger &logger
    , SessionBuilderCallbacks session_builder_callbacks
    , SessionCallbacks session_callbacks
    , const std::string &session_description
    , const std::string &whisper_model_path
)
{
    auto gst_context = GStreamerSession::Create(logger
        , std::move(session_builder_callbacks)
        , std::move(session_callbacks)
        , whisper_model_path
    );
    gst_context->Start();
    gst_context->SetRemoteOffer(session_description);
    return gst_context;
}

void GStreamerSession::Start()
{
    SetState(GST_STATE_PLAYING, webrtc_);
}

void GStreamerSession::WaitForState(GstState state, GstElement *element)
{
    std::unique_lock<std::mutex> lock(state_change_mutex_);
    state_change_condition_variable_.wait(lock, [this, state, element] () -> bool
        {
            auto element_state = element_states_.find(reinterpret_cast<uintptr_t>(element));
            if (element_state == element_states_.end())
            {
                return false;
            }
            return element_state->second == state; 
        }
    );
}

std::shared_ptr<GStreamerSession> GStreamerSession::Create(Logger &logger
    , SessionBuilderCallbacks session_builder_callbacks
    , SessionCallbacks session_callbacks
    , std::string whisper_model_path
)
{
    auto gstreamer_webrtc_context = std::shared_ptr<GStreamerSession>(new GStreamerSession(logger
        , std::move(session_builder_callbacks)
        , std::move(session_callbacks)
        , std::move(whisper_model_path)
    ));
    gstreamer_webrtc_context->GetGLibMainLoop().InvokeAndWait([&gstreamer_webrtc_context]() {
        const auto glib_main_context = g_main_context_get_thread_default();
        if (glib_main_context != gstreamer_webrtc_context->GetGLibMainLoop().GetContext())
        {   
            throw std::runtime_error("glib main context is not the same as the glib main loop context");
        }
        GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(gstreamer_webrtc_context->GetPipeline()));
        gst_bus_add_watch(bus, &GstOnBusMessage, new std::weak_ptr<GStreamerSession>(gstreamer_webrtc_context));
        gst_object_unref(bus);
    });

    g_object_set(gstreamer_webrtc_context->appsink_, "emit-signals", FALSE, nullptr);
    g_object_set(gstreamer_webrtc_context->appsink_, "async", FALSE, nullptr);
    g_object_set(gstreamer_webrtc_context->appsink_, "sync", FALSE, nullptr);
    GstAppSinkCallbacks callbacks = {
        .eos = nullptr,
        .new_preroll = nullptr,
        .new_sample = GstOnNewSample
    };
    gst_app_sink_set_callbacks(GST_APP_SINK(gstreamer_webrtc_context->appsink_)
        , &callbacks
        , new std::weak_ptr<GStreamerSession>(gstreamer_webrtc_context)
        , nullptr
    );

    return gstreamer_webrtc_context;
}

void GStreamerSession::SetState(GstState state, GstElement *element)
{
    std::optional<std::runtime_error> error;
    glib_main_loop_.InvokeAndWait([this, &state, &element, &error]() {
        const auto result = gst_element_set_state(element, state);
        if (result != GST_STATE_CHANGE_SUCCESS && result != GST_STATE_CHANGE_ASYNC)
        {
            error = std::runtime_error("failed to change pipeline state to " + std::to_string(state));
        }
    });
    if (error)
    {
        throw *error;
    }
    WaitForState(state, element);
}

void GStreamerSession::OnNewSample(GstAppSink *appsink)
{
    if (!session_callbacks_.on_transcribed_segment_)
    {
        logger_.Log(Logger::Level::Error, "no transcribed segment callback set");
        return;
    }

    // Pull the sample from appsink
    GstSample *sample = gst_app_sink_pull_sample(appsink);
    if (!sample)
    {
        logger_.Log(Logger::Level::Error, "failed to pull sample from appsink");
        return;
    }
    
    // Get the buffer containing the audio data
    GstBuffer *buffer = gst_sample_get_buffer(sample);
    if (buffer)
    {
        // Get caps to know the audio format
        GstCaps *caps = gst_sample_get_caps(sample);
        GLibPtr<gchar> caps_str(gst_caps_to_string(caps));
        
        // Map the buffer to access the raw audio data
        GstMapInfo map;
        if (gst_buffer_map(buffer, &map, GST_MAP_READ))
        {
            // map.data contains the raw audio samples
            // map.size is the size in bytes
            //logger_.Log(Logger::Level::Debug, "received audio sample: " + std::to_string(map.size) + " bytes, caps: " + std::string(caps_str.get()));
            const size_t new_samples = map.size / sizeof(float);
            const size_t existing_samples = audio_samples_.size();
            audio_samples_.resize(existing_samples + new_samples);
            memcpy(audio_samples_.data() + existing_samples, map.data, map.size);
            if (audio_samples_.size() >= 5 * 16000) // 5 seconds of audio
            {
                if (whisper_full(whisper_context_.get()
                    , whisper_full_default_params(WHISPER_SAMPLING_GREEDY)
                    , reinterpret_cast<float*>(audio_samples_.data())
                    , static_cast<int>(audio_samples_.size())
                    ) == -1)
                {
                    logger_.Log(Logger::Level::Error, "failed to transcribe audio");
                    gst_buffer_unmap(buffer, &map);
                    return;
                }

                const int n_segments = whisper_full_n_segments(whisper_context_.get());
                if (n_segments != 0)
                {
                    std::stringstream log_message_stream;
                    log_message_stream << "transcribed "
                        << audio_samples_.size() 
                        << " audio samples to "
                        << n_segments
                        << " segments";
                    logger_.Log(Logger::Level::Debug, log_message_stream.str());
                    for (int i = 0; i < n_segments; ++i)
                    {
                        const char * text = whisper_full_get_segment_text(whisper_context_.get(), i);
                        (*session_callbacks_.on_transcribed_segment_)(text);
                    }                    
                }
                audio_samples_.clear();
            }
            gst_buffer_unmap(buffer, &map);
        }
    }
    else
    {
        logger_.Log(Logger::Level::Error, "failed to get buffer from sample");
    }
    
    gst_sample_unref(sample);
}
