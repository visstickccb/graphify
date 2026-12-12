cmake_minimum_required(VERSION 3.22)
project(VisxeurCross VERSION 0.1.0)

# JUCE is fetched at configure time (on the Windows build machine, not vendored)
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

# Theme.h, Glass.h, Forum.h and Account.h come from Visxeur Audio, so the apps share one look and one account
set(VISXEUR ${CMAKE_CURRENT_SOURCE_DIR}/../../banana-mixer/native)

juce_add_gui_app(VisxeurCross PRODUCT_NAME "VX Cross" ICON_BIG assets/logo.png ICON_SMALL assets/logo.png)
juce_add_binary_data(CrossData SOURCES assets/logo.png)
target_sources(VisxeurCross PRIVATE Main.cpp MainComponent.cpp Display.cpp)
target_include_directories(VisxeurCross PRIVATE ${VISXEUR})
target_compile_definitions(VisxeurCross PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="VX Cross" JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")
# Source files are UTF-8 (accented French labels)
target_compile_options(VisxeurCross PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
target_link_libraries(VisxeurCross PRIVATE CrossData juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Built by GitHub Actions on every push touching this folder (release cross-v<version>)
