juce_add_plugin(AVE_VibeBus
    PRODUCT_NAME              "Vibe Bus"
    COMPANY_NAME              "AdaptiveVibeEngine"
    BUNDLE_ID                 "com.ave.vibebus"
    PLUGIN_MANUFACTURER_CODE  AVEM
    PLUGIN_CODE               AvVb
    FORMATS                   VST3 AU AAX
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE
)

target_sources(AVE_VibeBus
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
)

target_include_directories(AVE_VibeBus
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(AVE_VibeBus
    PRIVATE
        adaptive_engine
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

juce_add_binary_data(AVE_VibeBus_Assets
    SOURCES
        assets/ui_background.svg
)
target_link_libraries(AVE_VibeBus PRIVATE AVE_VibeBus_Assets)
