#pragma once

#include "logger.hpp"

#include <functional>

#include <gst/gst.h>

class GStreamerSignalCallback : public std::enable_shared_from_this<GStreamerSignalCallback>
{
public:
    virtual ~GStreamerSignalCallback()
    {
        std::stringstream log_message_stream;
        log_message_stream << "~GStreamerSignalCallback() (this: 0x"
            << std::hex
            << reinterpret_cast<uintptr_t>(this)
            << ", element: 0x" 
            << std::hex << reinterpret_cast<uintptr_t>(element_)
            << ", signal: \""
            << signal_name_ << "\")";
        logger_.Log(Logger::Level::Debug, log_message_stream.str());
        if (handler_id_)
        {
            g_signal_handler_disconnect(element_, *handler_id_);
        }
    }

    GStreamerSignalCallback(GstElement *element
        , std::string signal_name
        , Logger &logger
    ) : element_(element)
        , signal_name_(signal_name)
        , logger_(logger)
    {
        std::stringstream log_message_stream;
        log_message_stream << "GStreamerSignalCallback() (this: 0x"
            << std::hex
            << reinterpret_cast<uintptr_t>(this)
            << " (element: 0x" 
            << std::hex << reinterpret_cast<uintptr_t>(element)
            << ", signal: \""
            << signal_name << "\")";
        logger_.Log(Logger::Level::Debug, log_message_stream.str());
    }

    GStreamerSignalCallback(const GStreamerSignalCallback&) = delete;
    GStreamerSignalCallback &operator=(const GStreamerSignalCallback&) = delete;

    const std::string &GetSignalName() const
    {
        return signal_name_;
    }

protected:
    GstElement *element_;
    std::string signal_name_;
    std::optional<gulong> handler_id_;
    Logger &logger_;
};

template<typename ... Args>
class TypedGStreamerSignalCallback : public GStreamerSignalCallback
{
private:
    using UserData = std::weak_ptr<GStreamerSignalCallback>*;

public:
    using Callback = std::function<void(Args ...)>;

    static std::shared_ptr<GStreamerSignalCallback> Create(GstElement *element
        , std::string signal_name
        , Callback callback
        , Logger &logger
    )
    {
        auto gstreamer_signal_callback = std::shared_ptr<TypedGStreamerSignalCallback>(new TypedGStreamerSignalCallback(element
                , signal_name
                , callback
                , logger
            )
        );
        gstreamer_signal_callback->weak_gstreamer_signal_callback_ = gstreamer_signal_callback->weak_from_this();
        UserData user_data = &gstreamer_signal_callback->weak_gstreamer_signal_callback_;
        std::stringstream log_message_stream;
        log_message_stream << "connecting to gstreamer signal \"" << signal_name << "\" (this: 0x"
            << std::hex
            << reinterpret_cast<uintptr_t>(gstreamer_signal_callback.get())
            << ", element: 0x" 
            << std::hex << reinterpret_cast<uintptr_t>(element)
            << ", user_data: 0x"
            << std::hex << reinterpret_cast<uintptr_t>(user_data)
            << ")";
        logger.Log(Logger::Level::Debug, log_message_stream.str());
        gstreamer_signal_callback->handler_id_ = g_signal_connect(element
            , signal_name.c_str()
            , G_CALLBACK(TypedGStreamerSignalCallback::GstSignalCallback)
            , user_data
        );
        return gstreamer_signal_callback;
    }

private:
    TypedGStreamerSignalCallback(GstElement *element
        , std::string signal_name
        , Callback callback
        , Logger &logger
    )   : GStreamerSignalCallback(element, std::move(signal_name), logger)
        , callback_(callback)
    {
    }

    static gboolean GstSignalCallback(Args ... args, UserData user_data)
    {
        if (!user_data)
        {
            return FALSE;
        }
        auto gstreamer_signal_callback = user_data->lock();
        if (!gstreamer_signal_callback)
        {
            return FALSE;
        }
        auto typed_gstreamer_signal_callback = std::static_pointer_cast<TypedGStreamerSignalCallback>(gstreamer_signal_callback);
        try
        {
            typed_gstreamer_signal_callback->callback_(args...);
        }
        catch (const std::exception &exception)
        {
            std::stringstream log_message_stream;
            log_message_stream << "caught exception in gstreamer \"" 
                << typed_gstreamer_signal_callback->GetSignalName()
                << "\" signal callback: "
                << exception.what();
            typed_gstreamer_signal_callback->logger_.Log(Logger::Level::Error, log_message_stream.str());
        }
        return TRUE;
    }

private:
    Callback callback_;
    std::weak_ptr<GStreamerSignalCallback> weak_gstreamer_signal_callback_;
};