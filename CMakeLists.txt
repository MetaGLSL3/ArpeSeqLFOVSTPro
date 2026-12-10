cmake_minimum_required(VERSION 3.22)
project(ArpeSeqLFOVSTPro VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(NOT WIN32)
    message(FATAL_ERROR "ArpeSeqLFOVST Pro builds on Windows only")
endif()

add_compile_options(/utf-8)

option(ASL_SANITIZE_ADDRESS "Build with AddressSanitizer" OFF)
if(ASL_SANITIZE_ADDRESS)
    add_compile_options(/fsanitize=address /Zi)
    add_link_options(/INCREMENTAL:NO /DEBUG)
    foreach(flags CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS_DEBUG)
        string(REPLACE "/RTC1" "" ${flags} "${${flags}}")
    endforeach()
endif()

include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS Source/Core/*.cpp)
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS Source/Plugin/*.cpp Source/Ui/*.cpp)
file(GLOB ASSET_FILES CONFIGURE_DEPENDS Assets/Png/*.png Assets/Svg/*.svg LICENSE NOTICE)

add_library(ASLCore STATIC ${CORE_SOURCES})
target_include_directories(ASLCore PUBLIC Source)

juce_add_binary_data(ASLAssets NAMESPACE ASLAssets SOURCES ${ASSET_FILES})

juce_add_plugin(ArpeSeqLFOVSTPro
    PRODUCT_NAME "ArpeSeqLFOVST Pro"
    COMPANY_NAME "MetaGLSL"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Installer/Art/icon.png"
    COMPANY_COPYRIGHT "Copyright (c) 2026 Patrick JAILLET - MetaGLSL"
    BUNDLE_ID com.metaglsl.ASLvstpro
    PLUGIN_MANUFACTURER_CODE Mgls
    PLUGIN_CODE ASLP
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Fx Delay Modulation
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(ArpeSeqLFOVSTPro PRIVATE ${APP_SOURCES})

target_compile_definitions(ArpeSeqLFOVSTPro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_WASAPI=1
    JUCE_DIRECTSOUND=1
    JUCE_ASIO=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ArpeSeqLFOVSTPro
    PRIVATE
        ASLCore
        ASLAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

set(ASL_WARNINGS /W4 /WX)
target_compile_options(ASLCore PRIVATE ${ASL_WARNINGS})
set_source_files_properties(${APP_SOURCES} PROPERTIES COMPILE_OPTIONS "${ASL_WARNINGS}")

option(ASL_BUILD_TESTS "Build tests" ON)
if(ASL_BUILD_TESTS)
    FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.16.1 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Catch2)
    enable_testing()
    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS Tests/*.cpp)
    add_executable(ASLTests ${TEST_SOURCES})
    target_link_libraries(ASLTests PRIVATE ArpeSeqLFOVSTPro ASLCore Catch2::Catch2WithMain)
    target_include_directories(ASLTests PRIVATE Source $<TARGET_PROPERTY:ArpeSeqLFOVSTPro,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ASLTests PRIVATE $<TARGET_PROPERTY:ArpeSeqLFOVSTPro,COMPILE_DEFINITIONS>)
    if(ASL_SANITIZE_ADDRESS)
        get_filename_component(ASL_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        set(ASL_ASAN_RUNTIME "${ASL_COMPILER_DIR}/clang_rt.asan_dynamic-x86_64.dll")
        if(NOT EXISTS "${ASL_ASAN_RUNTIME}")
            message(FATAL_ERROR "AddressSanitizer runtime not found: ${ASL_ASAN_RUNTIME}")
        endif()
        add_custom_command(TARGET ASLTests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ASL_ASAN_RUNTIME}" "$<TARGET_FILE_DIR:ASLTests>")
    endif()
    include(${catch2_SOURCE_DIR}/extras/Catch.cmake)
    catch_discover_tests(ASLTests ADD_TAGS_AS_LABELS)
endif()
