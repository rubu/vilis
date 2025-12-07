#include "session_builder.hpp"
#include "glib/glib_main_loop.hpp"
#include "stdio_logger.hpp"
#include "gstreamer/gstreamer.hpp"

#include <iostream>

const char *test_sdp = "v=0\r\n"
"o=- 7127199998088725069 2 IN IP4 127.0.0.1\r\n"
"s=-\r\n"
"t=0 0\r\n"
"a=group:BUNDLE 0\r\n"
"a=extmap-allow-mixed\r\n"
"a=msid-semantic: WMS fac0fdb3-fa48-42d3-b0c3-43848ee32352\r\n"
"m=audio 9 UDP/TLS/RTP/SAVPF 111 63 9 0 8 13 110 126\r\n"
"c=IN IP4 0.0.0.0\r\n"
"a=rtcp:9 IN IP4 0.0.0.0\r\n"
"a=ice-ufrag:TaFl\r\n"
"a=ice-pwd:tYVB6Epy/jr0rEZHrjeO+EQj\r\n"
"a=ice-options:trickle\r\n"
"a=fingerprint:sha-256 BE:36:27:2F:5D:04:24:A4:DA:84:48:CB:D3:70:31:61:F7:F0:C5:9B:D4:7E:26:BA:98:8F:61:5D:33:71:C9:D0\r\n"
"a=setup:actpass\r\n"
"a=mid:0\r\n"
"a=extmap:1 urn:ietf:params:rtp-hdrext:ssrc-audio-level\r\n"
"a=extmap:2 http://www.webrtc.org/experiments/rtp-hdrext/abs-send-time\r\n"
"a=extmap:3 http://www.ietf.org/id/draft-holmer-rmcat-transport-wide-cc-extensions-01\r\n"
"a=extmap:4 urn:ietf:params:rtp-hdrext:sdes:mid\r\n"
"a=sendrecv\r\n"
"a=msid:fac0fdb3-fa48-42d3-b0c3-43848ee32352 37561913-ae5d-40bf-9762-81cedb03baac\r\n"
"a=rtcp-mux\r\n"
"a=rtcp-rsize\r\n"
"a=rtpmap:111 opus/48000/2\r\n"
"a=rtcp-fb:111 transport-cc\r\n"
"a=fmtp:111 minptime=10;useinbandfec=1\r\n"
"a=rtpmap:63 red/48000/2\r\n"
"a=fmtp:63 111/111\r\n"
"a=rtpmap:9 G722/8000\r\n"
"a=rtpmap:0 PCMU/8000\r\n"
"a=rtpmap:8 PCMA/8000\r\n"
"a=rtpmap:13 CN/8000\r\n"
"a=rtpmap:110 telephone-event/48000\r\n"
"a=rtpmap:126 telephone-event/8000\r\n"
"a=ssrc:332313466 cname:WC+K1jsB5Qx8E8Du\r\n"
"a=ssrc:332313466 msid:fac0fdb3-fa48-42d3-b0c3-43848ee32352 37561913-ae5d-40bf-9762-81cedb03baac\r\n"
"\r\n";

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage: skuju-vilis-cli <whisper model path>" << std::endl;
        return EXIT_FAILURE;
    }
    StdioLogger logger(Logger::Level::Debug);
    GLibMainLoop glib_main_loop(logger);
    try
    {
        gst_init(nullptr, nullptr);
        logger.Log(Logger::Level::Info, "using gstreamer " + std::string(gst_version_string()));

        std::condition_variable session_created_condition_variable;
        std::mutex session_created_mutex;
        std::unique_lock<std::mutex> lock(session_created_mutex);
        bool session_created = false;

        auto session_builder = SessionBuilder::Create(SessionBuilder::SessionBuilderType::GStreamer
            , logger
            , SessionBuilderCallbacks
            { 
                .on_answer_created_ = [&logger](SessionBuilder &session_builder, const std::string &answer)
                {
                    logger.Log(Logger::Level::Info, "answer created: " + answer);
                    session_builder.SetLocalDescription(answer, true);
                    session_builder.AddIceCandidate(0, "3572216972 1 tcp 1518280447 192.168.1.100 53228 typ host generation 0 network-id 1 network-cost 10"); // ufrag: TaFl
                },
                .on_signalling_state_changed_ = [&logger, &session_created_condition_variable, &session_created_mutex, &session_created](SessionBuilder &session_builder, WebrtcSignallingState state)
                {
                    if (state == WebrtcSignallingState::HaveRemoteOffer)
                    {
                        session_builder.CreateAnswer();
                    }
                    else if (state == WebrtcSignallingState::Stable)
                    {
                        std::lock_guard<std::mutex> lock(session_created_mutex);
                        session_created = true;
                        session_created_condition_variable.notify_one();
                    }
                }
            }
            , {}
            , argv[1]
            , argv[2]
        );
        session_builder->SetRemoteOffer(test_sdp);
        session_created_condition_variable.wait(lock, [&session_created] () -> bool
            {
                return session_created;
            }
        );
    } 
    catch (const std::exception &exception)
    {
        logger.Log(Logger::Level::Error, exception.what());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
