cmake_minimum_required(VERSION 3.20)

set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "")
set(CMAKE_TOOLCHAIN_FILE "conan_toolchain.cmake")

project(devkit LANGUAGES CXX)

if(MSVC)
    add_compile_options(/utf-8)
endif()

file(READ "${CMAKE_SOURCE_DIR}/version/VERSION" VERSION_FILE_CONTENT)
string(STRIP "${VERSION_FILE_CONTENT}" VERSION_FROM_FILE)

string(REPLACE "." ";" VERSION_LIST ${VERSION_FROM_FILE})
list(GET VERSION_LIST 0 PROJECT_VERSION_MAJOR)
list(GET VERSION_LIST 1 PROJECT_VERSION_MINOR)
list(GET VERSION_LIST 2 PROJECT_VERSION_PATCH)
set(PROJECT_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}")
configure_file(
    "${CMAKE_SOURCE_DIR}/version/version.h.in"
    "${CMAKE_BINARY_DIR}/generated/version.h"
)

find_package(inja REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(Catch2 3 REQUIRED)

enable_testing()
include(Catch)

add_library(devkit_core STATIC
    "src/adapters/DotEnvParser.cpp"
    "src/adapters/SystemClock.cpp"
    "src/adapters/YamlEnvironmentParser.cpp"
    "src/args/args.cpp"
    "src/console/Color.cpp"
    "src/menu/MenuState.cpp"
    "src/menu/MenuRunner.cpp"
    "src/menu/MenuLoop.cpp"
    "src/command/CommandExecutor.cpp"
    "src/plan/Planner.cpp"
    "src/processes/ProcessWaiter.cpp"
    "src/action/StartServiceAction.cpp"
    "src/action/StopServiceAction.cpp"
    "src/action/CheckServiceAction.cpp"
    "src/action/RunTaskAction.cpp"
    "src/service/Service.cpp"
    "src/task/Task.cpp"
    "src/Pipeline.cpp"
    "src/ApplicationContext.cpp"
)
target_include_directories(devkit_core PUBLIC
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/libs"
)
target_compile_features(devkit_core PUBLIC cxx_std_20)
target_link_libraries(devkit_core PUBLIC
    pantor::inja
    yaml-cpp::yaml-cpp
)

if(WIN32)
    add_library(devkit_platform_windows STATIC
        "src/platform/WindowsConsole.cpp"
        "src/platform/WinStringUtils.cpp"
        "src/adapters/WindowsShellRunner.cpp"
        "src/adapters/WindowsProcessManager.cpp"
        "src/adapters/WindowsMenuInput.cpp"
        "src/adapters/WindowsRawMode.cpp"
        "src/adapters/PlatformFactory.cpp"
    )
    target_link_libraries(devkit_platform_windows PUBLIC devkit_core)
endif()

add_executable(cli "src/main.cpp")
target_include_directories(cli PRIVATE
    "${CMAKE_BINARY_DIR}/generated"
)
target_link_libraries(cli devkit_core)
if(WIN32)
    configure_file(
        "${CMAKE_SOURCE_DIR}/version/version.rc.in"
        "${CMAKE_BINARY_DIR}/generated/version.rc"
    )
    target_sources(cli PRIVATE ${CMAKE_BINARY_DIR}/generated/version.rc)
    target_link_libraries(cli devkit_platform_windows)
endif()
set_target_properties(cli PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

add_executable(devkit_args_probe "tests/tools/args_probe.cpp")
target_link_libraries(devkit_args_probe PRIVATE devkit_core)

file(GLOB DEVKIT_UNIT_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/tests/unit/*.cpp"
    "${CMAKE_SOURCE_DIR}/tests/fakes/*.cpp"
)
add_executable(devkit_unit_tests ${DEVKIT_UNIT_TEST_SOURCES})
target_include_directories(devkit_unit_tests PRIVATE "${CMAKE_SOURCE_DIR}/tests/fakes")
target_link_libraries(devkit_unit_tests PRIVATE
    devkit_core
    Catch2::Catch2WithMain
)
add_dependencies(devkit_unit_tests devkit_args_probe)
target_compile_definitions(devkit_unit_tests PRIVATE
    DEVKIT_ARGS_PROBE="$<TARGET_FILE:devkit_args_probe>"
)
catch_discover_tests(devkit_unit_tests PROPERTIES LABELS unit)

if(WIN32)
    file(GLOB DEVKIT_PLATFORM_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/platform/*.cpp")
    add_executable(devkit_platform_tests ${DEVKIT_PLATFORM_TEST_SOURCES})
    target_include_directories(devkit_platform_tests PRIVATE "${CMAKE_SOURCE_DIR}/tests/unit")
    target_link_libraries(devkit_platform_tests PRIVATE
        devkit_core
        devkit_platform_windows
        Catch2::Catch2WithMain
    )
    catch_discover_tests(devkit_platform_tests PROPERTIES LABELS platform RUN_SERIAL TRUE)
endif()

add_custom_command(
    TARGET cli POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_CURRENT_BINARY_DIR}/ReleaseZip
    COMMAND ${CMAKE_COMMAND} -E remove_directory $<TARGET_FILE_DIR:cli>/examples

    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/ReleaseZip
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:cli>/examples
    COMMAND ${CMAKE_COMMAND} -E copy_directory 
        ${CMAKE_CURRENT_SOURCE_DIR}/examples 
        $<TARGET_FILE_DIR:cli>/examples
    COMMAND ${CMAKE_COMMAND} -E copy 
        ${CMAKE_CURRENT_SOURCE_DIR}/readme.md
        $<TARGET_FILE_DIR:cli>/readme.md
    COMMAND ${CMAKE_COMMAND} -E tar "cf" 
        ${CMAKE_CURRENT_BINARY_DIR}/ReleaseZip/cli-${PROJECT_VERSION}.zip 
        --format=zip 
        -- 
        "cli${CMAKE_EXECUTABLE_SUFFIX}"
        "examples"
        "readme.md"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:cli>
    COMMENT "Creating release archive cli-${PROJECT_VERSION}.zip"
)
