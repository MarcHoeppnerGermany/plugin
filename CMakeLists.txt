cmake_minimum_required(VERSION 3.22)
project(AdaptiveVibeEngine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# Options
# ==============================================================================
option(AVE_ENABLE_ONNX "Enable ONNX Runtime for ML inference" OFF)

# ==============================================================================
# JUCE (via FetchContent)
# ==============================================================================
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ==============================================================================
# ONNX Runtime (optional)
# ==============================================================================
if(AVE_ENABLE_ONNX)
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
    find_package(OnnxRuntime REQUIRED)
    add_compile_definitions(AVE_ENABLE_ONNX=1)
else()
    add_compile_definitions(AVE_ENABLE_ONNX=0)
endif()

# ==============================================================================
# Shared Engine Library
# ==============================================================================
add_subdirectory(modules/adaptive_engine)

# ==============================================================================
# Plugin Targets
# ==============================================================================
add_subdirectory(plugins/VibeBus)
add_subdirectory(plugins/VibeTrack)
