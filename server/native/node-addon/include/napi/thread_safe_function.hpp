#pragma once

#include <napi.h>

#include <functional>
#include <memory>

template<typename ... Args>
class ThreadSafeFunction : public std::enable_shared_from_this<ThreadSafeFunction<Args...>>
{
public:
    using Callback = std::function<void(const Napi::Env&, const Napi::Function&, Args ...)>;

    ThreadSafeFunction(const Napi::Env &env,
        const Napi::Function &js_callback,
        const char *name,
        Callback callback
    ) : callback_(std::move(callback)),
        thread_safe_function_(Napi::ThreadSafeFunction::New(env, js_callback, name, 0, 1))
    {
    }

    virtual ~ThreadSafeFunction()
    {
    }

    template<typename ... FwdArgs>
    void Invoke(FwdArgs && ... args)
    {
        auto instance = this->shared_from_this();
        auto main_thread_callback = [... args = std::forward<Args>(args), instance](Napi::Env env, Napi::Function js_callback)
        {
            instance->callback_(env, js_callback, args...);
        };
        const auto result = thread_safe_function_.NonBlockingCall(main_thread_callback);
    }

private:
    Napi::ThreadSafeFunction thread_safe_function_;
    Callback callback_;
};


template<typename ... Args>
auto CreateThreadSafeFunction(const Napi::Env &env,
    const Napi::Function &js_callback,
    const char *name,
    typename ThreadSafeFunction<Args ...>::Callback callback
)
{
    return std::make_shared<ThreadSafeFunction<Args...>>(env, js_callback, name, std::move(callback));
}
