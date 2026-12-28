cmake_minimum_required(VERSION 3.22)
project(VisxeurMods VERSION 0.8.2)

# JUCE is fetched at configure time (on the Windows build machine, not vendored)
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

# Theme.h, Glass.h, Forum.h and Account.h come from Visxeur Audio, so the apps share one look and one account
set(VISXEUR ${CMAKE_CURRENT_SOURCE_DIR}/../../banana-mixer/native)

juce_add_gui_app(VisxeurMods PRODUCT_NAME "VX Core" ICON_BIG assets/logo.png ICON_SMALL assets/logo.png)
juce_add_binary_data(ModsData SOURCES assets/logo.png)
target_sources(VisxeurMods PRIVATE Main.cpp MainComponent.cpp Mods.cpp DeskClock.cpp Layered.cpp Media.cpp TopBar.cpp ${VISXEUR}/Crash.cpp)
target_include_directories(VisxeurMods PRIVATE ${VISXEUR})
target_compile_definitions(VisxeurMods PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="VX Core" JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")
# Source files are UTF-8 (accented French labels)
target_compile_options(VisxeurMods PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
if(WIN32)
    target_link_libraries(VisxeurMods PRIVATE windowsapp)  # C++/WinRT: the media controls
    set_source_files_properties(Media.cpp PROPERTIES COMPILE_OPTIONS "/std:c++20")  # C++/WinRT wants real coroutines
endif()
target_link_libraries(VisxeurMods PRIVATE ModsData juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Built by GitHub Actions on every push touching this folder (release mods-v<version>)
