#include "gstreamer/gstreamer.hpp"

void GstElementDeleter::operator()(GstElement *element) const
{
    gst_object_unref(element);
}

void GErrorDeleter::operator()(GError *error) const
{
    g_error_free(error);
}

void GstSDPMessageDeleter::operator()(GstSDPMessage *sdp_message) const
{
    gst_sdp_message_free(sdp_message);
}

void GstWebRTCSessionDescriptionDeleter::operator()(GstWebRTCSessionDescription *session_description) const
{
    gst_webrtc_session_description_free(session_description);
}

void GstCapsDeleter::operator()(GstCaps *caps) const
{
    gst_caps_unref(caps);
}

GstMappedBuffer::GstMappedBuffer(GstBuffer *buffer, GstMapFlags flags) : buffer_(buffer)
{
    if (gst_buffer_map(buffer, &map_info_, flags) == FALSE)
    {
        std::stringstream error_message_stream;
        error_message_stream << "failed to map buffer 0x" << std::hex << buffer << " with flags " << flags;
        throw std::runtime_error(error_message_stream.str());
    }
}

GstMappedBuffer::~GstMappedBuffer()
{
    gst_buffer_unmap(buffer_, &map_info_);
}

GstSDPMessagePtr FromSdpText(const std::string &sdp_text)
{
    GstSDPMessage *sdp_message_ptr = nullptr;
    if (gst_sdp_message_new(&sdp_message_ptr) != GST_SDP_OK)
    {
        throw std::runtime_error("failed to create gst sdp message object");
    }
    GstSDPMessagePtr sdp_message(sdp_message_ptr);
    if (gst_sdp_message_parse_buffer(reinterpret_cast<const guint8*>(sdp_text.c_str()), static_cast<guint>(sdp_text.length()), sdp_message.get()) != GST_SDP_OK)
    {
        throw std::runtime_error("failed to parse sdp text");
    }
    return sdp_message;
}

GstWebRTCSessionDescriptionPtr FromSdpText(const std::string &sdp_text, GstWebRTCSDPType sdp_type)
{
    GstSDPMessagePtr sdp_message = FromSdpText(sdp_text);
    GstWebRTCSessionDescription *session_description = gst_webrtc_session_description_new(sdp_type, sdp_message.release());
    return GstWebRTCSessionDescriptionPtr(session_description);
}

std::string GValueToString(const GValue *value)
{
    if (G_VALUE_TYPE(value) != G_TYPE_STRING)
    {
        throw std::runtime_error("gvalue is not a string");
    }
    const gchar *string = g_value_get_string(value);
    if (string == nullptr)
    {
        throw std::runtime_error("gvalue string is null");
    }
    return std::string(string);
}

void LoadPluginByPath(const std::string &path)
{
    GError *error = nullptr;
    GstPlugin *plugin = gst_plugin_load_file(path.c_str(), &error);

    if (error != nullptr)
    {
        std::string error_message = error->message;
        g_error_free(error);
        throw std::runtime_error("failed to load plugin from " + path + ": " + error_message);
    }

    if (plugin == nullptr)
    {
        throw std::runtime_error("failed to load plugin from " + path + ": unknown error");
    }

    gst_object_unref(plugin);
}

const GstStructure *CheckPromise(GstPromise *promise)
{
    if (gst_promise_wait(promise) != GST_PROMISE_RESULT_REPLIED)
    {
        throw std::runtime_error("promise does not contain a reply");
    }
    const GstStructure *reply = gst_promise_get_reply(promise);
    if (reply == nullptr)
    {
        throw std::runtime_error("invalid reply");
    }
    const GValue *error_value = gst_structure_get_value(reply, "error");
    if (error_value != nullptr)
    {
        const auto error_value_type = G_VALUE_TYPE(error_value);
        if (error_value_type == G_TYPE_STRING)
        {
            const auto error_string = g_value_get_string(error_value);
            throw std::runtime_error(error_string);
        }
        else if (error_value_type == G_TYPE_ERROR)
        {
            GError *error = static_cast<GError *>(g_value_get_boxed(error_value));
            throw std::runtime_error(error->message);
        }
        const auto type_name = g_type_name(error_value_type);
        throw std::runtime_error(std::string("reply contains unknown error type: ") + type_name);
    }
    return reply;
}
