cmake_minimum_required(VERSION 3.14)
project(SnakeGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)

set(BUILD_EXAMPLES OFF CACHE INTERNAL "")
set(BUILD_GAMES    OFF CACHE INTERNAL "")

FetchContent_MakeAvailable(raylib)

add_executable(SnakeGUI main.cpp)

if(MINGW)
    target_link_options(SnakeGUI PRIVATE -static)
endif()

target_link_libraries(SnakeGUI PRIVATE raylib)

if(WIN32)
    target_link_libraries(SnakeGUI PRIVATE imm32)
endif()
