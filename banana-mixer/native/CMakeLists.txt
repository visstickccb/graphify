cmake_minimum_required(VERSION 3.22)
project(VisxeurAudio VERSION 0.5.0)

# JUCE is fetched at configure time (on the Windows build machine, not vendored)
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

# Logo from web/logo.png: exe and taskbar icon, and drawn in the header (BinaryData::logo_png)
juce_add_gui_app(VisxeurAudio PRODUCT_NAME "Visxeur Audio" ICON_BIG assets/logo.png ICON_SMALL assets/logo.png)
juce_add_binary_data(VisxeurData SOURCES assets/logo.png)
target_sources(VisxeurAudio PRIVATE Main.cpp MainComponent.cpp Platform.cpp)
target_compile_definitions(VisxeurAudio PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_FLAC=1 JUCE_USE_OGGVORBIS=1
    JUCE_APPLICATION_NAME_STRING="Visxeur Audio" JUCE_APPLICATION_VERSION_STRING="0.5.0")
# Source files are UTF-8 (accented French labels)
target_compile_options(VisxeurAudio PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
target_link_libraries(VisxeurAudio PRIVATE VisxeurData
    juce::juce_audio_utils juce::juce_audio_devices juce::juce_audio_formats juce::juce_gui_basics juce::juce_core
    juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
