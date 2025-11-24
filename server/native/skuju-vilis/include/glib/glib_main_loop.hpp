#pragma once

#include "logger.hpp"

#include "glib.hpp"

#include <glib.h>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>
#include <memory>

class GLibMainLoop
{
public:
    using Callback = std::function<void()>;

    GLibMainLoop(Logger &logger);
    ~GLibMainLoop();

    void Invoke(Callback callback);
    void InvokeAndWait(Callback callback);
    GMainContext *GetContext() const;
    void Quit();

private:
    // Thread entry point
    void ThreadMain();
    
    // GSource callback for executing queued tasks
    static gboolean OnInvoke(gpointer user_data);

    struct CallbackContext 
    {
        Callback callback;
        Logger &logger_;
        std::mutex* mutex = nullptr;
        std::condition_variable *cv = nullptr;
        bool *done = nullptr;
    };

    Logger &logger_;
    GLibMainContextPtr context_;
    GLibMainLoopPtr loop_;

    std::thread thread_;
    std::atomic<bool> running_;
};

