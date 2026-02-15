# FindOnnxRuntime.cmake
# Locates the ONNX Runtime library for ML inference.
#
# Usage:
#   find_package(OnnxRuntime REQUIRED)
#
# Sets:
#   OnnxRuntime_FOUND
#   OnnxRuntime_INCLUDE_DIRS
#   OnnxRuntime_LIBRARIES
#
# Respects:
#   ONNXRUNTIME_ROOT  (env or cmake variable)

find_path(OnnxRuntime_INCLUDE_DIR
    NAMES onnxruntime_cxx_api.h
    PATHS
        ${ONNXRUNTIME_ROOT}
        $ENV{ONNXRUNTIME_ROOT}
        /usr/local
        /usr
    PATH_SUFFIXES include include/onnxruntime
)

find_library(OnnxRuntime_LIBRARY
    NAMES onnxruntime
    PATHS
        ${ONNXRUNTIME_ROOT}
        $ENV{ONNXRUNTIME_ROOT}
        /usr/local
        /usr
    PATH_SUFFIXES lib lib64
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(OnnxRuntime
    REQUIRED_VARS OnnxRuntime_LIBRARY OnnxRuntime_INCLUDE_DIR
)

if(OnnxRuntime_FOUND)
    set(OnnxRuntime_INCLUDE_DIRS ${OnnxRuntime_INCLUDE_DIR})
    set(OnnxRuntime_LIBRARIES ${OnnxRuntime_LIBRARY})

    if(NOT TARGET OnnxRuntime::OnnxRuntime)
        add_library(OnnxRuntime::OnnxRuntime UNKNOWN IMPORTED)
        set_target_properties(OnnxRuntime::OnnxRuntime PROPERTIES
            IMPORTED_LOCATION "${OnnxRuntime_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${OnnxRuntime_INCLUDE_DIR}"
        )
    endif()
endif()
