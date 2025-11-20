cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    src/native_addon.cpp
    src/session_builder.cpp
)

find_package(PkgConfig)
pkg_check_modules(FFMPEG REQUIRED libavformat libavcodec libavutil)

add_library(native-addon SHARED ${SOURCES})
target_include_directories(native-addon PUBLIC include ${CMAKE_JS_INC})
target_include_directories(native-addon PRIVATE ${FFMPEG_INCLUDE_DIRS})
target_compile_definitions(native-addon PUBLIC NAPI_VERSION=9 NODE_ADDON_API_CPP_EXCEPTIONS NODE_ADDON_API_CPP_EXCEPTIONS_ALL)
target_link_libraries(native-addon PUBLIC ${CMAKE_JS_LIB} ${FFMPEG_LIBRARIES})

set_target_properties(native-addon PROPERTIES OUTPUT_NAME "native-addon")
set_target_properties(native-addon PROPERTIES PREFIX "")
set_target_properties(native-addon PROPERTIES SUFFIX ".node")

add_custom_target(copy-native-addon ALL COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:native-addon> ${CMAKE_CURRENT_SOURCE_DIR}/../bin/$<TARGET_FILE_NAME:native-addon>)

install(TARGETS native-addon DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}/../bin)