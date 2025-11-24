cmake_minimum_required(VERSION 3.20)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../../third_party/whisper.cpp whisper)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

set(HEADERS
    include/glib/glib.hpp
    include/glib/glib_main_loop.hpp
    include/gstreamer/gstreamer_session.hpp
    include/gstreamer/gstreamer_signal_callback.hpp
    include/gstreamer/gstreamer.hpp
    include/whisper/whisper.hpp
    include/logger.hpp
    include/session_builder.hpp
    include/session.hpp
    include/stdio_logger.hpp
)

set(SOURCES
    src/glib/glib_main_loop.cpp
    src/glib/glib.cpp
    src/gstreamer/gstreamer_session.cpp
    src/gstreamer/gstreamer.cpp
    src/whisper/whisper.cpp
    src/logger.cpp
    src/session_builder.cpp
    src/session.cpp
    src/stdio_logger.cpp
)

set(GSTREAMER_VERSION 1.26)
find_package(PkgConfig)
pkg_search_module(gstreamer REQUIRED IMPORTED_TARGET gstreamer-1.0>=${GSTREAMER_VERSION})
pkg_search_module(gstreamer-sdp REQUIRED IMPORTED_TARGET gstreamer-sdp-1.0>=${GSTREAMER_VERSION})
pkg_search_module(gstreamer-app REQUIRED IMPORTED_TARGET gstreamer-app-1.0>=${GSTREAMER_VERSION})
pkg_search_module(gstreamer-video REQUIRED IMPORTED_TARGET gstreamer-video-1.0>=${GSTREAMER_VERSION})
pkg_search_module(gstreamer-webrtc REQUIRED IMPORTED_TARGET gstreamer-webrtc-1.0>=${GSTREAMER_VERSION})
pkg_search_module(glib REQUIRED IMPORTED_TARGET glib-2.0)

add_library(skuju-vilis STATIC ${SOURCES} ${HEADERS})
target_include_directories(skuju-vilis PUBLIC include)
target_link_libraries(skuju-vilis PUBLIC 
    PkgConfig::gstreamer 
    PkgConfig::gstreamer-sdp 
    PkgConfig::gstreamer-app 
    PkgConfig::gstreamer-video 
    PkgConfig::gstreamer-webrtc 
    PkgConfig::glib
    Threads::Threads
    whisper
)

add_executable(skuju-vilis-cli cli/main.cpp)
target_link_libraries(skuju-vilis-cli PUBLIC skuju-vilis)