#pragma once

#include <memory>

#include <glib.h>

template<typename T>
struct GLibDeleter
{
    void operator()(T *value) const
    {
        g_free(value);
    }
};

struct GLibMainContextDeleter
{
    void operator()(GMainContext *value) const;
};

struct GLibMainLoopDeleter
{
    void operator()(GMainLoop *value) const;
};

template<typename T>
using GLibPtr = std::unique_ptr<T, GLibDeleter<T>>;
using GLibMainContextPtr = std::unique_ptr<GMainContext, GLibMainContextDeleter>;
using GLibMainLoopPtr = std::unique_ptr<GMainLoop, GLibMainLoopDeleter>;