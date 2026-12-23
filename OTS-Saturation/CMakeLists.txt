cmake_minimum_required(VERSION 3.22)
project(OneKnob VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory(JUCE)

juce_add_plugin(OneKnob
    PRODUCT_NAME "OTS-Saturation"
    COMPANY_NAME "OTS"
    PLUGIN_MANUFACTURER_CODE Myco
    PLUGIN_CODE Okn1
    FORMATS VST3 Standalone
    NEEDS_WEBVIEW2 TRUE)

target_sources(OneKnob PRIVATE Source/Plugin.cpp)
juce_add_binary_data(UI SOURCES ui/dist/index.html)

target_compile_definitions(OneKnob PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)

target_link_libraries(OneKnob PRIVATE
    UI juce::juce_audio_utils juce::juce_dsp juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags)
