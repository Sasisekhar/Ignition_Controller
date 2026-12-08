
if(ESP_PLATFORM)
    idf_component_register( SRCS "main.cpp"
                            REQUIRES esp_driver_gptimer driver esp_driver_gpio
                            INCLUDE_DIRS "." "include" $ENV{CADMIUM})

    target_compile_options(${COMPONENT_LIB} PUBLIC -std=gnu++2b)
    target_compile_options(${COMPONENT_LIB} PRIVATE "-Wno-format")
    target_compile_options(${COMPONENT_LIB} PRIVATE "-frtti")
    target_compile_options(${COMPONENT_LIB} PRIVATE "-fexceptions")
    target_compile_options(${COMPONENT_LIB} PRIVATE "-DNO_LOGGING")
    # target_compile_options(${COMPONENT_LIB} PRIVATE "-DNO_LOG_STATE")
    # target_compile_options(${COMPONENT_LIB} PRIVATE "-DDEBUG_DELAY")

elseif(STM32)

    add_executable(${projectName}
        main.cpp
        ${cmsis_l4_SOURCE_DIR}/Source/Templates/gcc/startup_stm32l4s5xx.s
        ${cmsis_l4_SOURCE_DIR}/Source/Templates/system_stm32l4xx.c
        ${CMAKE_SOURCE_DIR}/stm32/syscalls.c
        ${CMAKE_SOURCE_DIR}/stm32/clock_config.c)

    set_target_properties(${projectName} PROPERTIES
        SUFFIX ".elf"
        LINK_DEPENDS ${STM32_LINKER_SCRIPT})   # relink when the linker script changes

    target_include_directories(${projectName} PRIVATE
        "." "include" $ENV{CADMIUM}
        ${CMAKE_SOURCE_DIR}/stm32
        ${cmsis_core_SOURCE_DIR}/CMSIS/Core/Include
        ${cmsis_l4_SOURCE_DIR}/Include)

    target_compile_definitions(${projectName} PRIVATE STM32L4S5xx STM32_PLATFORM)
    target_compile_definitions(${projectName} PRIVATE NO_LOGGING)
    # target_compile_definitions(${projectName} PRIVATE DEBUG_DELAY)

    # C++-only options (the target also has a C file and an assembly file).
    target_compile_options(${projectName} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++2b>
        $<$<COMPILE_LANGUAGE:CXX>:-frtti>
        $<$<COMPILE_LANGUAGE:CXX>:-fexceptions>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-format>)

    target_link_options(${projectName} PRIVATE
        -T${STM32_LINKER_SCRIPT}
        -Wl,-Map=${CMAKE_BINARY_DIR}/${projectName}.map
        -Wl,--print-memory-usage)

    # Raw binary alongside the .elf, and a size summary after every build.
    add_custom_command(TARGET ${projectName} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${projectName}> ${CMAKE_BINARY_DIR}/${projectName}.bin
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${projectName}>
        VERBATIM)

else()

    # Regular CMake project setup for non-ESP32
    add_executable(${projectName} main.cpp)

    # Add required libraries and include directories
    target_include_directories(${projectName} PRIVATE "." "include" $ENV{CADMIUM})

    # Non-ESP32 specific compile options
    target_compile_options(${projectName} PUBLIC -std=gnu++2b)
endif()
