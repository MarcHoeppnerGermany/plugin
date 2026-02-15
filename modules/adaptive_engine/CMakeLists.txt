add_library(adaptive_engine STATIC
    src/InputStage.cpp
    src/FeatureExtractor.cpp
    src/SectionDetector.cpp
    src/StyleController.cpp
    src/ParameterMorpher.cpp
    src/AutoGain.cpp
    src/SaturationProcessor.cpp
    src/GlueCompressor.cpp
    src/TiltEQ.cpp
    src/StereoProcessor.cpp
    src/MLInference.cpp
)

target_include_directories(adaptive_engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(adaptive_engine
    PUBLIC
        juce::juce_audio_basics
        juce::juce_dsp
    PRIVATE
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

if(ASE_ENABLE_ONNX)
    target_link_libraries(adaptive_engine PUBLIC OnnxRuntime::OnnxRuntime)
endif()
