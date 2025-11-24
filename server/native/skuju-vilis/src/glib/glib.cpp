#include "glib/glib.hpp"

void GLibMainContextDeleter::operator()(GMainContext *value) const
{
    g_main_context_unref(value);
}

void GLibMainLoopDeleter::operator()(GMainLoop *value) const
{
    g_main_loop_unref(value);
}
