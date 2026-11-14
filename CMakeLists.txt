cmake_minimum_required(VERSION 3.22)
project(LCXL3Mapper VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "")

# JUCE location: pass -DJUCE_DIR=/path/to/JUCE to override.
set(JUCE_DIR "$ENV{HOME}/Developer/JUCE" CACHE PATH "Path to the JUCE framework")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_DIR}. Pass -DJUCE_DIR=<path>.")
endif()
add_subdirectory("${JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)

set(MAPPER_DEFINITIONS
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0)

set(MAPPER_LIBS
    juce::juce_audio_processors_headless
    juce::juce_audio_devices
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# Core logic (pure transforms + mapping persistence), shared by the app and the tests.
set(CORE_SOURCES
    src/core/ValueTransform.cpp
    src/core/MappingStore.cpp)

juce_add_console_app(lcxl3map PRODUCT_NAME "lcxl3map")
target_sources(lcxl3map PRIVATE
    src/Main.cpp
    ${CORE_SOURCES}
    src/host/PluginHost.cpp
    src/host/MappingEngine.cpp
    src/host/ControllerInput.cpp
    src/cli/Commands.cpp)
target_include_directories(lcxl3map PRIVATE src)
target_compile_definitions(lcxl3map PRIVATE ${MAPPER_DEFINITIONS})
target_link_libraries(lcxl3map PRIVATE ${MAPPER_LIBS})

juce_add_console_app(lcxl3map_tests PRODUCT_NAME "lcxl3map_tests")
target_sources(lcxl3map_tests PRIVATE
    tests/TestMain.cpp
    tests/ValueTransformTests.cpp
    tests/MappingStoreTests.cpp
    ${CORE_SOURCES})
target_include_directories(lcxl3map_tests PRIVATE src)
target_compile_definitions(lcxl3map_tests PRIVATE ${MAPPER_DEFINITIONS})
target_link_libraries(lcxl3map_tests PRIVATE ${MAPPER_LIBS})

enable_testing()
add_test(NAME unit COMMAND lcxl3map_tests)
