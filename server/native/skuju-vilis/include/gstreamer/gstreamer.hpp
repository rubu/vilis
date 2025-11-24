#pragma once


#include <gst/gst.h>
#define GST_USE_UNSTABLE_API
#include <gst/sdp/sdp.h>
#include <gst/webrtc/webrtc.h>

#include <memory>
#include <sstream>

struct GstElementDeleter 
{
    void operator()(GstElement *element) const;
};

struct GErrorDeleter 
{
    void operator()(GError *error) const;
};

struct GstSDPMessageDeleter
{
    void operator()(GstSDPMessage *sdp_message) const;
};

struct GstWebRTCSessionDescriptionDeleter
{
    void operator()(GstWebRTCSessionDescription *session_description) const;
};

struct GstCapsDeleter
{
    void operator()(GstCaps *caps) const;
};

using GstElementPtr = std::unique_ptr<GstElement, GstElementDeleter>;
using GErrorPtr = std::unique_ptr<GError, GErrorDeleter>;
using GstSDPMessagePtr = std::unique_ptr<GstSDPMessage, GstSDPMessageDeleter>;
using GstWebRTCSessionDescriptionPtr = std::unique_ptr<GstWebRTCSessionDescription, GstWebRTCSessionDescriptionDeleter>;
using GstCapsPtr = std::unique_ptr<GstCaps, GstCapsDeleter>;

std::string GValueToString(const GValue *value);
void LoadPluginByPath(const std::string &path);
GstSDPMessagePtr FromSdpText(const std::string &sdp_text);
GstWebRTCSessionDescriptionPtr FromSdpText(const std::string &sdp_text, GstWebRTCSDPType sdp_type);

template<typename T>
const T *Unwrap(GstPromise *promise, const char *field_name)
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
    const GValue *result = gst_structure_get_value(reply, field_name);
    if (result == nullptr)
    {
        throw std::runtime_error("invalid result");
    }
    return reinterpret_cast<const T *>(g_value_get_boxed(result));
}