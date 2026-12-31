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

# Extract the original DATAS and soundtrack into the build tree. Never run
# the historical program. Keep the workstation copies in demo-assets intact.
set(archive "${CMAKE_CURRENT_SOURCE_DIR}/demo-releases/condense&mandarine-red_line.zip")
set(playlist "${CMAKE_CURRENT_SOURCE_DIR}/player/playlist.txt")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${archive}" "${playlist}")
file(SHA256 "${archive}" checksum)
if(NOT checksum STREQUAL "14725b2b0cd6984993d6d6c03886d16378c257218df565917536a43ff467be2f")
    message(FATAL_ERROR "Unexpected Red Line release archive")
endif()
set(folder "Condense&Mandarine - Red Line")
set(content "${CMAKE_CURRENT_BINARY_DIR}/assets/${folder}")
file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/assets"
    PATTERNS "${folder}/DATAS/*" "${folder}/REDLINE.MP3")

file(GLOB assets "${content}/DATAS/*")
list(LENGTH assets asset_count)
if(NOT asset_count EQUAL 159)
    message(FATAL_ERROR "Unexpected DATAS contents. Configure in a clean build directory.")
endif()
set(resources "2 RCDATA \"${content}/REDLINE.MP3\"\n")
set(index "")
set(id 100)
foreach(path IN LISTS assets)
    get_filename_component(name "${path}" NAME)
    string(TOLOWER "${name}" key)
    if(key IN_LIST keys)
        message(FATAL_ERROR "Ambiguous resource ${key}")
    endif()
    list(APPEND keys "${key}")
    string(APPEND resources "${id} RCDATA \"${path}\"\n")
    string(APPEND index "{\"${name}\", ${id}},\n")
    math(EXPR id "${id}+1")
endforeach()
file(STRINGS "${playlist}" scenes)
set(sequence "")
foreach(scene IN LISTS scenes)
    if(NOT scene IN_LIST keys)
        message(FATAL_ERROR "Missing playlist entry ${scene}")
    endif()
    string(APPEND sequence "\"${scene}\",\n")
endforeach()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/redline.rc" CONTENT "${resources}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/index.inc" CONTENT "${index}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/playlist.inc" CONTENT "${sequence}")

add_executable(RedLine WIN32 player/main.cpp player/media.cpp player/show.cpp
    player/launcher.cpp player/launcher.rc
    "${CMAKE_CURRENT_BINARY_DIR}/redline.rc")
set_target_properties(RedLine PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
target_include_directories(RedLine PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" player)
target_link_libraries(RedLine PRIVATE jfyeng glu32 windowscodecs winmm comctl32
    ole32 mfplat mfreadwrite mfuuid shlwapi)
if(MSVC)
    target_compile_options(RedLine PRIVATE /W4 /utf-8)
endif()
install(TARGETS RedLine RUNTIME DESTINATION .)
install(FILES LICENSE DESTINATION .)

enable_testing()
add_test(NAME playback COMMAND RedLine --test)
set_tests_properties(playback PROPERTIES TIMEOUT 90)
find_package(Python3 3.9 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME visual COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/visual.py" "$<TARGET_FILE:RedLine>")
    find_program(UPX_EXECUTABLE upx)
    if(UPX_EXECUTABLE)
        add_test(NAME recovery COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/recover.py" --upx "${UPX_EXECUTABLE}")
    endif()
endif()
