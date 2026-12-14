cmake_minimum_required(VERSION 3.22)
project(NOCTURNE_EQ VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(NOCTURNE_EQ
    COMPANY_NAME "NOCTURNE FX"
    BUNDLE_ID "com.offthecuffreviews.nocturneeq"
    PLUGIN_MANUFACTURER_CODE OTCF
    PLUGIN_CODE Nqeq
    PRODUCT_NAME "NOCTURNE EQ"
    VST3_CATEGORIES Fx EQ Stereo
    FORMATS AU VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    # The Intel VST3 cannot be loaded by the ARM64 build host for manifest generation.
    # VST3 moduleinfo.json is optional; hosts can scan the plugin bundle directly.
    VST3_AUTO_MANIFEST FALSE
)

juce_add_binary_data(NOCTURNEBranding SOURCES Assets/logo2.png Assets/knob_on.png Assets/knob_off.png Assets/nocturne_header.jpg Assets/a_dark_gothic_futuristic_fantasy_sci_fi_backgrou.png Assets/nocturne_button.svg Assets/nocturne_dropdown.svg)

juce_generate_juce_header(NOCTURNE_EQ)

target_sources(NOCTURNE_EQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(NOCTURNE_EQ PRIVATE cxx_std_17)
target_compile_definitions(NOCTURNE_EQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(NOCTURNE_EQ PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    NOCTURNEBranding
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
