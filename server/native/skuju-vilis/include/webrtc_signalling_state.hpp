#pragma once

enum class WebrtcSignallingState
{
    Stable = 0,
    Closed = 1,
    HaveLocalOffer = 2,
    HaveRemoteOffer = 3,
    HaveLocalPranswer = 4,
    HaveRemotePranswer = 5,
};