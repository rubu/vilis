#pragma once

#include <optional>
#include <functional>
#include <string>

#include "webrtc_signalling_state.hpp"

class SessionBuilder;

struct SessionBuilderCallbacks
{
    std::optional<std::function<void(SessionBuilder&, const std::string&)>> on_answer_created_;
    std::optional<std::function<void(SessionBuilder&, WebrtcSignallingState)>> on_signalling_state_changed_;
};