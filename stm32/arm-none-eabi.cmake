# CMake toolchain file: xPack GNU Arm Embedded GCC, Cortex-M4F (STM32L4S5).
#
# Used automatically by the top-level CMakeLists.txt when -DSTM32=ON.
# The compiler is looked up in ~/.local/xPacks (newest xPack first), then on PATH,
# so builds don't depend on how PATH is set in the current shell.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# --- Find the compiler ---------------------------------------------------------
file(GLOB _xpack_bins "$ENV{HOME}/.local/xPacks/xpack-arm-none-eabi-gcc-*/bin")
list(SORT _xpack_bins ORDER DESCENDING)

find_program(ARM_NONE_EABI_GCC arm-none-eabi-gcc HINTS ${_xpack_bins})
if(NOT ARM_NONE_EABI_GCC)
    message(FATAL_ERROR "arm-none-eabi-gcc not found in ~/.local/xPacks or on PATH")
endif()
get_filename_component(_arm_bin "${ARM_NONE_EABI_GCC}" DIRECTORY)

set(CMAKE_C_COMPILER   "${_arm_bin}/arm-none-eabi-gcc")
set(CMAKE_CXX_COMPILER "${_arm_bin}/arm-none-eabi-g++")
set(CMAKE_ASM_COMPILER "${_arm_bin}/arm-none-eabi-gcc")
set(CMAKE_OBJCOPY      "${_arm_bin}/arm-none-eabi-objcopy" CACHE FILEPATH "")
set(CMAKE_SIZE         "${_arm_bin}/arm-none-eabi-size"    CACHE FILEPATH "")

# No OS to run test executables on: compiler checks build a static library instead.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# --- Flags ---------------------------------------------------------------------
# Cortex-M4 with single-precision FPU, hard-float ABI.
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

set(CMAKE_C_FLAGS_INIT   "${MCU_FLAGS} -ffunction-sections -fdata-sections")
set(CMAKE_CXX_FLAGS_INIT "${MCU_FLAGS} -ffunction-sections -fdata-sections")
set(CMAKE_ASM_FLAGS_INIT "${MCU_FLAGS}")

# nosys.specs: newlib with stub syscalls (_sbrk, _write, _close, ...).
# --no-warn-rwx-segments silences a harmless binutils warning for bare-metal images.
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "${MCU_FLAGS} --specs=nosys.specs -Wl,--gc-sections -Wl,--no-warn-rwx-segments")

# Never search the host system for libraries or headers.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
