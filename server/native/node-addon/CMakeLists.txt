cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HEADERS
    include/napi/thread_safe_function.hpp
    include/node_logger.hpp
)

set(SOURCES
    src/node_addon.cpp
    src/node_logger.cpp
)

add_library(node-addon SHARED ${SOURCES} ${HEADERS})
target_include_directories(node-addon PUBLIC include ${CMAKE_JS_INC})
target_compile_definitions(node-addon PUBLIC NAPI_VERSION=9 NODE_ADDON_API_CPP_EXCEPTIONS NODE_ADDON_API_CPP_EXCEPTIONS_ALL)
target_link_libraries(node-addon PUBLIC ${CMAKE_JS_LIB} skuju-vilis)

set_target_properties(node-addon PROPERTIES OUTPUT_NAME "node-addon")
set_target_properties(node-addon PROPERTIES PREFIX "")
set_target_properties(node-addon PROPERTIES SUFFIX ".node")

add_custom_target(copy-node-addon ALL COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:node-addon> ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/$<TARGET_FILE_NAME:node-addon>)

install(TARGETS node-addon DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}/../../bin)