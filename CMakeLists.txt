cmake_minimum_required(VERSION 3.20)
project(japanese-study LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(imgui CONFIG REQUIRED)
find_package(Boost REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json REQUIRED)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../edge-tts-cpp" "${CMAKE_CURRENT_BINARY_DIR}/edge-tts-cpp")

add_executable(japanese-study WIN32 src/main.cpp)

target_link_libraries(japanese-study PRIVATE
    imgui::imgui
    d3d11
    d3dcompiler
    dxgi
    ole32
    edge_tts
)

target_compile_definitions(japanese-study PRIVATE
    UNICODE
    _UNICODE
    _WIN32_WINNT=0x0601
)

if(MSVC)
    target_compile_options(japanese-study PRIVATE /utf-8)
endif()

add_custom_command(TARGET japanese-study POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/fonts"
        "$<TARGET_FILE_DIR:japanese-study>/fonts"
)
