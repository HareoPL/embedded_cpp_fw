# Target descriptor: NUCLEO-G474RE (STM32G474RET6 - ARM Cortex-M4F, 170 MHz)
# To port this project to another MCU/board, copy this directory under targets/<new_target>/
# and adapt the variables below without modifying root CMakeLists.txt or app/.

set(TARGET_DIR "${CMAKE_CURRENT_LIST_DIR}")

# Architecture & FPU flags consumed by cmake/compiler_flags.cmake
set(TARGET_CORE_FLAGS "-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16")

# Linker script
set(TARGET_LD_SCRIPT "${TARGET_DIR}/linker/STM32G474RETX_FLASH.ld")

# Preprocessor symbols for CMSIS device headers
set(TARGET_DEFINES
    STM32
    STM32G4
    STM32G474xx
    STM32G474RETx
)

# Startup assembly and Composition Root entry point
set(TARGET_STARTUP_SRCS
    "${TARGET_DIR}/startup/startup_stm32g474retx.s"
)

set(TARGET_MAIN_SRC
    "${TARGET_DIR}/main.cpp"
)

# Target-specific drivers implementing contracts from interfaces/
file(GLOB_RECURSE TARGET_DRIVER_SRCS CONFIGURE_DEPENDS
    "${TARGET_DIR}/drivers/src/*.cpp"
    "${TARGET_DIR}/drivers/src/*.c"
)

# Optional CMSIS system_stm32g4xx.c if present
set(_cmsis_system_src
    "${TARGET_DIR}/cmsis/Device/ST/STM32G4xx/Source/Templates/system_stm32g4xx.c"
)
if(EXISTS "${_cmsis_system_src}")
    list(APPEND TARGET_DRIVER_SRCS "${_cmsis_system_src}")
endif()

# Include paths
set(TARGET_INCLUDE_DIRS
    "${TARGET_DIR}"
    "${TARGET_DIR}/drivers/inc"
    "${TARGET_DIR}/config"
)

set(TARGET_SYSTEM_INCLUDE_DIRS
    "${TARGET_DIR}/cmsis/Device/ST/STM32G4xx/Include"
    "${TARGET_DIR}/cmsis/Include"
)
