juce_add_plugin(AVE_VibeTrack
    PRODUCT_NAME              "Vibe Track"
    COMPANY_NAME              "AdaptiveVibeEngine"
    BUNDLE_ID                 "com.ave.vibetrack"
    PLUGIN_MANUFACTURER_CODE  AVET
    PLUGIN_CODE               AvVt
    FORMATS                   VST3 AU AAX
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE
)

target_sources(AVE_VibeTrack
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
)

target_include_directories(AVE_VibeTrack
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(AVE_VibeTrack
    PRIVATE
        adaptive_engine
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

juce_add_binary_data(AVE_VibeTrack_Assets
    SOURCES
        assets/ui_background.svg
)
target_link_libraries(AVE_VibeTrack PRIVATE AVE_VibeTrack_Assets)
