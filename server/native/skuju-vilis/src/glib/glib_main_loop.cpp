#include "glib/glib_main_loop.hpp"

#include <condition_variable>
#include <iostream>

GLibMainLoop::GLibMainLoop(Logger &logger) : logger_(logger)
    , context_(g_main_context_new())
    , loop_(g_main_loop_new(context_.get(), FALSE))
    , thread_([this]() { ThreadMain(); })
{
}

GLibMainLoop::~GLibMainLoop()
{
    Quit();
    if (thread_.joinable()) 
    {
        thread_.join();
    }
}

void GLibMainLoop::ThreadMain()
{
    g_main_context_push_thread_default(context_.get());
    logger_.Log(Logger::Level::Debug, "glib main loop thread started");
    g_main_loop_run(loop_.get());
    logger_.Log(Logger::Level::Debug, "glib main loop thread stopped");
    g_main_context_pop_thread_default(context_.get());
}

GMainContext *GLibMainLoop::GetContext() const
{
    return context_.get();
}

gboolean GLibMainLoop::OnInvoke(gpointer user_data)
{
    auto* callback_context = static_cast<CallbackContext*>(user_data);
    try
    {
        if (callback_context->callback) 
        {
            callback_context->callback();
        }
    }
    catch (const std::exception &e)
    {
        callback_context->logger_.Log(Logger::Level::Error, "caught exception in glib main loop thread during callback execution: " + std::string(e.what()));
    }

    if (callback_context->mutex && callback_context->cv && callback_context->done) 
    {
        std::lock_guard<std::mutex> lock(*callback_context->mutex);
        *callback_context->done = true;
        callback_context->cv->notify_one();
    }
    
    delete callback_context;
    return G_SOURCE_REMOVE; // One-shot callback
}

void GLibMainLoop::Invoke(Callback callback)
{
    auto* callback_context = new CallbackContext{callback, logger_};
    GSource* source = g_idle_source_new();
    g_source_set_callback(source, OnInvoke, callback_context, nullptr);
    g_source_attach(source, context_.get());
    g_source_unref(source);
}

void GLibMainLoop::InvokeAndWait(Callback callback)
{
    if (std::this_thread::get_id() == thread_.get_id()) 
    {
        callback();
        return;
    }
    
    std::mutex mutex;
    std::condition_variable cv;
    bool done = false;
    
    auto* callback_context = new CallbackContext{callback, logger_, &mutex, &cv, &done};
    
    // Create an idle source and attach it to our context
    GSource* source = g_idle_source_new();
    g_source_set_callback(source, OnInvoke, callback_context, nullptr);
    g_source_attach(source, context_.get());
    g_source_unref(source);
    
    // Wait for completion
    std::unique_lock<std::mutex> lock(mutex);
    cv.wait(lock, [&done] { return done; });
}

void GLibMainLoop::Quit()
{
    g_main_loop_quit(loop_.get());
}