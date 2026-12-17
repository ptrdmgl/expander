cmake_minimum_required(VERSION 3.22)
project(DownwardExpander VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Use a local JUCE checkout (-DJUCE_PATH=...) or download it.
if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                         GIT_TAG 9.0.7 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(DownwardExpander
    PRODUCT_NAME "Downward Expander"
    COMPANY_NAME "MyAudio"
    PLUGIN_MANUFACTURER_CODE Myau
    PLUGIN_CODE Dexp
    FORMATS VST3
    VST3_CATEGORIES Fx Dynamics)

target_sources(DownwardExpander PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(DownwardExpander PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DownwardExpander
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

add_executable(dsp_test tests/dsp_test.cpp)

enable_testing()
add_test(NAME dsp_test COMMAND dsp_test)
