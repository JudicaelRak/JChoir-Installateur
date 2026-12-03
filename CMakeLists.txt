cmake_minimum_required(VERSION 3.22)
project(JChoir VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Version minimale de macOS")

# JChoir fonctionne desormais avec un essai gratuit de 14 jours et une activation
# perpetuelle 100 % hors ligne (aucun serveur, aucune requete HTTP).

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
    COMPANY_NAME "J'Caël Rk"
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
    Source/PluginEditor.cpp
    Source/LicenseManager.cpp
    Source/TrialManager.cpp)

target_compile_definitions(JChoir PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_compile_options(JChoir PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")   # accents dans les textes de l'interface

target_link_libraries(JChoir
    PRIVATE juce::juce_audio_utils
            juce::juce_cryptography
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

# -----------------------------------------------------------------------------
# KeyGenTool : petite application graphique pour creer les cles de licence.
#   cmake --build b --config Release --target KeyGenTool
# -----------------------------------------------------------------------------
juce_add_gui_app(KeyGenTool
    COMPANY_NAME "J'Caël Rk"
    PRODUCT_NAME "KeyGenTool"
    BUNDLE_ID com.jcaelrk.jchoir.keygen
    ICON_BIG tools/KeyGenIcon.png
    ICON_SMALL tools/KeyGenIcon.png
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(KeyGenTool PRIVATE tools/KeyGenTool.cpp)

target_compile_definitions(KeyGenTool PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:KeyGenTool,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:KeyGenTool,JUCE_VERSION>")

target_compile_options(KeyGenTool PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

target_link_libraries(KeyGenTool
    PRIVATE juce::juce_gui_extra
            juce::juce_cryptography
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
