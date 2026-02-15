juce_add_plugin(ASE_MixBus
    PRODUCT_NAME              "ASE MixBus"
    COMPANY_NAME              "AdaptiveStyleEngine"
    BUNDLE_ID                 "com.ase.mixbus"
    PLUGIN_MANUFACTURER_CODE  ASEM
    PLUGIN_CODE               AsMb
    FORMATS                   VST3 AU
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE
)

target_sources(ASE_MixBus
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
)

target_include_directories(ASE_MixBus
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ASE_MixBus
    PRIVATE
        adaptive_engine
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Embed SVG assets as binary data
juce_add_binary_data(ASE_MixBus_Assets
    SOURCES
        assets/ui_background.svg
)
target_link_libraries(ASE_MixBus PRIVATE ASE_MixBus_Assets)
