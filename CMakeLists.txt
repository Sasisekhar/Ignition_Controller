# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(projectName "ignition_control_unit")

# Define options
option(SIM "Build for simulation" OFF)
option(STM32 "Build for the STM32L4S5 (B-L4S5I-IOT01A)" OFF)

# A cross toolchain must be chosen before project().
if(STM32 AND NOT ESP_PLATFORM AND NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/stm32/arm-none-eabi.cmake)
endif()

if(ESP_PLATFORM)
    message(STATUS "Building with ESP32")
    include($ENV{IDF_PATH}/tools/cmake/project.cmake)
    project(${projectName})

elseif(STM32)
    message(STATUS "Building for STM32L4S5")
    if(SIM)
        message(FATAL_ERROR "SIM and STM32 cannot both be ON")
    endif()

    # Optimized, with debug info for probe-rs / gdb.
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
    endif()

    project(${projectName} C CXX ASM)

    # CMSIS headers, startup code and SystemInit, downloaded at configure time.
    # SOURCE_SUBDIR points at a folder that doesn't exist, so the repos are only
    # downloaded, never added as CMake subprojects.
    include(FetchContent)
    FetchContent_Declare(cmsis_core
        GIT_REPOSITORY https://github.com/ARM-software/CMSIS_6.git
        GIT_TAG v6.4.0
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR _no_cmake)
    FetchContent_Declare(cmsis_l4
        GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis-device-l4.git
        GIT_TAG v1.7.5
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR _no_cmake)
    FetchContent_MakeAvailable(cmsis_core cmsis_l4)

    set(STM32_LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/stm32/STM32L4S5VITX_FLASH.ld)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
    add_subdirectory(main)

else()
    message(STATUS "Building without ESP32")
    if(SIM)
        message(STATUS "Building for simulation")
        add_definitions(-DSIM_TIME)
    endif()
    project(${projectName})
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
    add_subdirectory(main)
endif()
