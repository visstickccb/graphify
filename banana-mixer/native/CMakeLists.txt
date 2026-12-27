cmake_minimum_required(VERSION 3.22)
project(VisxeurAudio VERSION 2.16.1)

# JUCE is fetched at configure time (on the Windows build machine, not vendored)
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)
# Each time a sound device opens, JUCE asks Windows about 3 to 64 channels in every rate and format: some 5,000 questions, up to
# 1.5 s of frozen window. Visxeur uses two channels
set(WASAPI ${juce_SOURCE_DIR}/modules/juce_audio_devices/native/juce_WASAPI_windows.cpp)
file(READ ${WASAPI} code)
if(NOT code MATCHES "maxNumChannelsToQuery = 2;")
    string(REPLACE "static_cast<int> (AudioChannelSet::maxChannelsOfNamedLayout)" "2" code "${code}")
    if(NOT code MATCHES "maxNumChannelsToQuery = 2;")
        message(FATAL_ERROR "JUCE changed: queryMaxNumChannels is not where it was")
    endif()
    file(WRITE ${WASAPI} "${code}")
endif()

# RNNoise v0.1.1 (Xiph, BSD-3, model weights included) for the antibruit. It has no CMake build and uses C99
# variable-length arrays that MSVC lacks: the five VLAs get a fixed size (largest real length is 1728).
FetchContent_Declare(rnnoise
    GIT_REPOSITORY https://github.com/xiph/rnnoise.git
    GIT_TAG v0.1.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(rnnoise)
set(RN ${rnnoise_SOURCE_DIR})
function(rn_patch file from to)
    file(READ ${RN}/src/${file} code)
    string(REPLACE "${from}" "${to}" code "${code}")
    file(WRITE ${RN}/src/${file} "${code}")
endfunction()
rn_patch(celt_lpc.c "opus_val16 xx[n]" "opus_val16 xx[2048]")
rn_patch(pitch.c "opus_val16 x_lp4[len>>2]" "opus_val16 x_lp4[2048]")
rn_patch(pitch.c "opus_val16 y_lp4[lag>>2]" "opus_val16 y_lp4[2048]")
rn_patch(pitch.c "opus_val32 xcorr[max_pitch>>1]" "opus_val32 xcorr[2048]")
rn_patch(pitch.c "opus_val32 yy_lookup[maxperiod+1]" "opus_val32 yy_lookup[2048]")
add_library(rnnoise STATIC ${RN}/src/celt_lpc.c ${RN}/src/denoise.c ${RN}/src/kiss_fft.c ${RN}/src/pitch.c
                           ${RN}/src/rnn.c ${RN}/src/rnn_data.c ${RN}/src/rnn_reader.c)
target_include_directories(rnnoise PUBLIC ${RN}/include)
target_compile_definitions(rnnoise PRIVATE _USE_MATH_DEFINES)
if(MSVC)
    target_compile_options(rnnoise PRIVATE /wd4244 /wd4305 /wd4996)
endif()

# Logo from web/logo.png: exe and taskbar icon, and drawn in the header (BinaryData::logo_png)
# Who made it and what it is, in the file's own properties: a program that says nothing of itself looks suspicious, to Windows too
juce_add_gui_app(VisxeurAudio PRODUCT_NAME "Visxeur Audio" COMPANY_NAME "Visxeur" COMPANY_COPYRIGHT "Visxeur" COMPANY_WEBSITE "https://visstick-communaute.visstickcb.workers.dev/visxeur/telecharger"
    DESCRIPTION "Visxeur Audio - micro, voix et soundboard" ICON_BIG assets/logo.png ICON_SMALL assets/logo.png)
file(GLOB SONS CONFIGURE_DEPENDS assets/sons/*.ogg ../site/sons/*.ogg)  # ready-made sounds, from assets/sons.py, and the lines of the Soundboard page
juce_add_binary_data(VisxeurData SOURCES assets/logo.png assets/remote.html assets/mots.bin ${SONS})
target_sources(VisxeurAudio PRIVATE Main.cpp MainComponent.cpp Platform.cpp Bubble.cpp Crash.cpp)
target_compile_definitions(VisxeurAudio PRIVATE
    VX_OPTIC_PALETTE=1 VX_ACCENT=0xffff7ac0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_DIRECTSOUND=0  # it always claims one device, "Primary Sound Driver": on a PC with none yet, the app stayed on it for good
    JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_FLAC=1 JUCE_USE_OGGVORBIS=1
    JUCE_APPLICATION_NAME_STRING="Visxeur Audio" JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")
# Source files are UTF-8 (accented French labels)
target_compile_options(VisxeurAudio PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
# The .map file says which function is at which address: it turns a player's crash report into names (visxeur-vision/native/tests/crash.py)
target_link_options(VisxeurAudio PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/MAP>)
target_link_libraries(VisxeurAudio PRIVATE VisxeurData rnnoise
    juce::juce_audio_utils juce::juce_audio_devices juce::juce_audio_formats juce::juce_gui_basics juce::juce_gui_extra juce::juce_core
    juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
if(WIN32)  # the sound of videos; absent from the "N" editions of Windows, so only loaded on first use
    target_link_libraries(VisxeurAudio PRIVATE mfplat mfreadwrite mfuuid delayimp)
    target_link_options(VisxeurAudio PRIVATE /DELAYLOAD:mfplat.dll /DELAYLOAD:mfreadwrite.dll)
endif()
