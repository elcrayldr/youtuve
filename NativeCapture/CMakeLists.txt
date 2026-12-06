cmake_minimum_required(VERSION 3.22)
project(CrayProcessCapture VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(CrayProcessCapture ProcessLoopbackCapture.cpp)
target_compile_definitions(CrayProcessCapture PRIVATE
    WINVER=0x0A00
    _WIN32_WINNT=0x0A00
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)
target_link_libraries(CrayProcessCapture PRIVATE ole32 mmdevapi uuid)

if(MSVC)
    target_compile_options(CrayProcessCapture PRIVATE /W4 /permissive- /EHsc)
endif()
