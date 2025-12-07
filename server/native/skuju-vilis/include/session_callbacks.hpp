#pragma once

#include <optional>
#include <functional>
#include <string>

class Session;

struct SessionCallbacks
{
    std::optional<std::function<void(const std::string &, const std::vector<float> &)>> on_transcribed_segment_;
};
