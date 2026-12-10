# Generic bare-metal C++20 compiler and linker configuration.
# Target-specific CORE_FLAGS and LD_SCRIPT are supplied by targets/<TARGET>/target.cmake.

if(NOT DEFINED TARGET_CORE_FLAGS OR NOT TARGET_CORE_FLAGS)
    message(FATAL_ERROR "TARGET_CORE_FLAGS must be defined by targets/${TARGET}/target.cmake")
endif()

if(NOT DEFINED TARGET_LD_SCRIPT OR NOT EXISTS "${TARGET_LD_SCRIPT}")
    message(FATAL_ERROR "TARGET_LD_SCRIPT must point to an existing linker script (got: '${TARGET_LD_SCRIPT}')")
endif()

set(CORE_FLAGS "${TARGET_CORE_FLAGS}")
set(LD_SCRIPT "${TARGET_LD_SCRIPT}")

# Build-type optimization and debug info
set(CMAKE_C_FLAGS_DEBUG "-Og -g3")
set(CMAKE_CXX_FLAGS_DEBUG "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE "-O2")
set(CMAKE_CXX_FLAGS_RELEASE "-O2")
set(CMAKE_C_FLAGS_MINSIZEREL "-Os")
set(CMAKE_CXX_FLAGS_MINSIZEREL "-Os")
set(CMAKE_C_FLAGS_RELWITHDEBINFO "-O2 -g3")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g3")

# C++20 bare-metal flags (no exceptions, no RTTI, no static guard mutexes, no atexit)
set(CXX_FLAGS
    "-std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -ffunction-sections -fdata-sections -fverbose-asm"
)

# C11 flags (for CMSIS / vendor C helpers)
set(C_FLAGS
    "-std=c11 -ffunction-sections -fdata-sections -fverbose-asm"
)

# Assembler flags
set(ASM_FLAGS "-x assembler-with-cpp")

# Warning flags
set(CXX_WARNINGS "-Wall -Wextra -Wpedantic -Wconversion -Wshadow")
set(C_WARNINGS "-Wall -Wextra")

if(ENABLE_WERROR)
    set(CXX_WARNINGS "${CXX_WARNINGS} -Werror")
    set(C_WARNINGS "${C_WARNINGS} -Werror")
endif()

# Linker flags (newlib-nano + nosys for pure bare-metal, section GC, memory usage summary)
set(LD_FLAGS
    "--specs=nano.specs --specs=nosys.specs -T\"${LD_SCRIPT}\" -Wl,--gc-sections -Wl,--no-warn-rwx-segment -Wl,--print-memory-usage"
)

set(CMAKE_CXX_FLAGS "${CORE_FLAGS} ${CXX_FLAGS} ${CXX_WARNINGS}")
set(CMAKE_C_FLAGS "${CORE_FLAGS} ${C_FLAGS} ${C_WARNINGS}")
set(CMAKE_ASM_FLAGS "${CORE_FLAGS} ${ASM_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS "${CORE_FLAGS} ${LD_FLAGS}")

function(add_arm_executable target_name)
    set(elf_file "${target_name}.elf")
    set(map_file "${target_name}.map")
    set(hex_file "${target_name}.hex")
    set(bin_file "${target_name}.bin")
    set(lss_file "${target_name}.lss")
    set(dmp_file "${target_name}.dmp")

    if(PRJ_PRINT_COMPILE_FILE_LIST)
        foreach(src_file IN LISTS ARGN)
            message(STATUS "compile list: ${src_file}")
        endforeach()
    endif()

    add_executable(${elf_file} ${ARGN})

    # Always link with arm-none-eabi-g++ so C++ runtime rules apply consistently
    set_target_properties(${elf_file} PROPERTIES LINKER_LANGUAGE CXX)
    target_link_options(${elf_file} PRIVATE
        "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${map_file},--cref"
    )

    # Print Berkeley Flash/RAM size report after linking
    add_custom_command(
        TARGET ${elf_file}
        POST_BUILD
        COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${elf_file}>
        COMMENT "Firmware size summary (${elf_file})"
    )

    # Generate Intel HEX
    add_custom_command(
        OUTPUT ${hex_file}
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${elf_file}> ${hex_file}
        DEPENDS ${elf_file}
    )

    # Generate raw BIN
    add_custom_command(
        OUTPUT ${bin_file}
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${elf_file}> ${bin_file}
        DEPENDS ${elf_file}
    )

    # Generate extended disassembly listing
    add_custom_command(
        OUTPUT ${lss_file}
        COMMAND ${CMAKE_OBJDUMP} -h -S $<TARGET_FILE:${elf_file}> > ${lss_file}
        DEPENDS ${elf_file}
    )

    # Generate symbol dump
    add_custom_command(
        OUTPUT ${dmp_file}
        COMMAND ${CMAKE_OBJDUMP} -x --syms $<TARGET_FILE:${elf_file}> > ${dmp_file}
        DEPENDS ${elf_file}
    )

    # Top-level target generating ELF + HEX + BIN + LSS + DMP
    add_custom_target(
        ${target_name}
        ALL
        DEPENDS ${hex_file} ${bin_file} ${lss_file} ${dmp_file}
    )
endfunction()

function(arm_link_libraries target_name)
    if(ARGN)
        target_link_libraries(${target_name}.elf PRIVATE ${ARGN})
    endif()
endfunction()
