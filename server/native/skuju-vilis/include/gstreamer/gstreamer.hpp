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

struct GstMappedBuffer
{
    GstMappedBuffer(GstBuffer *buffer, GstMapFlags flags);
    ~GstMappedBuffer();

    GstBuffer *buffer_;
    GstMapInfo map_info_;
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

const GstStructure *CheckPromise(GstPromise *promise);

template<typename T>
const T *Unwrap(GstPromise *promise, const char *field_name)
{
    const GstStructure *reply = CheckPromise(promise);
    const GValue *result = gst_structure_get_value(reply, field_name);
    if (result == nullptr)
    {
        throw std::runtime_error("invalid result");
    }
    return reinterpret_cast<const T *>(g_value_get_boxed(result));
}