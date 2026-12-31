cmake_minimum_required(VERSION 3.21)
project(RedLine LANGUAGES C CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "The Red Line player requires Windows, WGL and Media Foundation")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(jfye "${CMAKE_CURRENT_SOURCE_DIR}/third_party/jfyeng")
file(GLOB lightwave CONFIGURE_DEPENDS "${jfye}/lightwave/lwo/*.c" "${jfye}/lightwave/lws/*.c")
add_library(jfyeng STATIC ${lightwave}
    ${jfye}/platform/os/win32/math.c
    ${jfye}/platform/renderer/gl/matrix.c
    ${jfye}/platform/renderer/gl/lwodraw.c
    ${jfye}/platform/renderer/gl/lwodrawstate.c
    ${jfye}/platform/renderer/gl/lwsdraw.c
    ${jfye}/platform/renderer/gl/lwsdrawcam.c
    ${jfye}/platform/renderer/gl/lwsdrawlight.c)
target_include_directories(jfyeng PUBLIC "${jfye}")
target_compile_definitions(jfyeng PRIVATE _CRT_SECURE_NO_WARNINGS)
target_compile_definitions(jfyeng PUBLIC WIN32 WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(jfyeng PUBLIC opengl32)
