
cmake_minimum_required(VERSION 3.25)

project(Aether
    VERSION 0.1.0
    DESCRIPTION "Aether 3D Game Engine"
    LANGUAGES CXX
)

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(AETHER_BUILD_SANDBOX "Build the sandbox application" ON)
option(AETHER_ENABLE_VALIDATION "Enable Vulkan validation layers" ON)

# Project-wide settings
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Engine
add_subdirectory(engine)

# Sandbox application
if(AETHER_BUILD_SANDBOX)
    add_subdirectory(sandbox)
endif()
