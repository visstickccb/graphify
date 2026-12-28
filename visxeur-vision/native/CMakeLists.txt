cmake_minimum_required(VERSION 3.22)
project(VisxeurVision VERSION 1.28.0)

# JUCE is fetched at configure time (on the Windows build machine, not vendored)
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

# AMD's headers for the overclocking page, pinned to one commit (nothing of it is built or linked)
if(WIN32)
    FetchContent_Declare(adlx
        GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/ADLX.git
        GIT_TAG 58f816d5e2d362cdd8ab6962bda0d16d0705d79f)
    FetchContent_MakeAvailable(adlx)
endif()

# Theme.h and Glass.h come from Visxeur Audio, so both apps share one look
set(VISXEUR ${CMAKE_CURRENT_SOURCE_DIR}/../../banana-mixer/native)

# Who made it and what it is, in the file's own properties: a program that says nothing of itself looks suspicious, to Windows too
juce_add_gui_app(VisxeurVision PRODUCT_NAME "VX Optic" COMPANY_NAME "Visxeur" COMPANY_COPYRIGHT "Visxeur" COMPANY_WEBSITE "https://visstick-communaute.visstickcb.workers.dev/visxeur/telecharger"
    DESCRIPTION "VX Optic - filtre de couleurs pour les jeux" ICON_BIG assets/logo.png ICON_SMALL assets/logo.png)
juce_add_binary_data(VisionData SOURCES ${VISXEUR}/assets/mots.bin assets/logo.png assets/rust_nuit.jpg assets/rust_jour.jpg assets/rust_tunnel.jpg)
target_sources(VisxeurVision PRIVATE Main.cpp MainComponent.cpp Checkup.cpp Culprit.cpp Display.cpp DriverColour.cpp Clips.cpp FpsMeter.cpp Live.cpp Macros.cpp Mouse.cpp Ping.cpp Pointer.cpp Tuning.cpp Wheel.cpp CrossDisplay.cpp ${VISXEUR}/Bubble.cpp ${VISXEUR}/Crash.cpp)
target_include_directories(VisxeurVision PRIVATE ${VISXEUR})
target_compile_definitions(VisxeurVision PRIVATE
    VX_OPTIC_PALETTE=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="VX Optic" JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")
# Source files are UTF-8 (accented French labels)
target_compile_options(VisxeurVision PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
# The .map file says which function is at which address: it turns a player's crash report into names (tests/crash.py)
target_link_options(VisxeurVision PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/MAP>)
target_link_libraries(VisxeurVision PRIVATE VisionData juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(WIN32)
    target_include_directories(VisxeurVision PRIVATE ${adlx_SOURCE_DIR})
    # Media Foundation is missing on the "N" editions of Windows: loaded on first use, so the app still starts there
    target_link_libraries(VisxeurVision PRIVATE d3d11 dxgi dwmapi d3dcompiler winmm ws2_32 iphlpapi pdh version hid setupapi mfplat mfreadwrite mfuuid delayimp)
    target_link_options(VisxeurVision PRIVATE /DELAYLOAD:mfplat.dll /DELAYLOAD:mfreadwrite.dll /DELAYLOAD:d3dcompiler_47.dll)
endif()

# Built by GitHub Actions on every push touching this folder (release optic-v<version>)
