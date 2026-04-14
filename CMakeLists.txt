cmake_minimum_required(VERSION 4.0)

project(ModPlayerIngrassia)

include_directories(inc)

add_executable(ModPlayer)

set_property(TARGET ModPlayer PROPERTY CXX_STANDARD 23)
set_property(TARGET ModPlayer PROPERTY CXX_STANDARD_REQUIRED TRUE)

target_sources(ModPlayer
    PRIVATE
    src/main.cpp
    src/mod.cpp
)

# Disable AVIF Support
set(SDL3IMAGE_AVIF OFF)

# Enable FetchContent
include(FetchContent)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG origin/main
    OVERRIDE_FIND_PACKAGE
)

FetchContent_MakeAvailable(SDL3)

target_link_libraries(ModPlayer PRIVATE SDL3::SDL3)