cmake_minimum_required(VERSION 3.22)
project(JChoir VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Version minimale de macOS")

# Edition : Full = version normale, sans limitation ; Demo = essai de 14 jours.   Exemple :  cmake -S . -B b -DJCHOIR_EDITION=Demo
set(JCHOIR_EDITION "Full" CACHE STRING "Edition de JChoir : Full ou Demo")
set_property(CACHE JCHOIR_EDITION PROPERTY STRINGS Full Demo)

# formats : VST3 partout ; Audio Unit en plus sur Mac (necessaire pour Logic Pro)
set(JCHOIR_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND JCHOIR_FORMATS AU)
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.14
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(JChoir
    COMPANY_NAME "J'Cael Rk"
    PRODUCT_NAME "JChoir"
    BUNDLE_ID com.jcaelrk.jchoir
    PLUGIN_MANUFACTURER_CODE JcRk
    PLUGIN_CODE Jcho
    FORMATS ${JCHOIR_FORMATS}
    VST3_CATEGORIES Fx
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(JChoir PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(JChoir PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

if(JCHOIR_EDITION STREQUAL "Demo")
    target_compile_definitions(JChoir PUBLIC JCHOIR_DEMO=1)
    message(STATUS "JChoir : edition DEMO (essai de 14 jours)")
else()
    message(STATUS "JChoir : edition normale (sans limitation)")
endif()

target_compile_options(JChoir PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")   # accents dans les textes de l'interface

target_link_libraries(JChoir
    PRIVATE juce::juce_audio_utils
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
