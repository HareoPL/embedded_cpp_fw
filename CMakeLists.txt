cmake_minimum_required(VERSION 3.20)

set(TARGET "nucleo_g474re" CACHE STRING "Target board folder under targets/")
option(BUILD_HOST_TESTS "Build host-native GoogleTest unit tests instead of ARM firmware" OFF)
option(BUILD_HW_TESTS "Build on-target bare-metal MCU tests instead of main app" OFF)
option(ENABLE_WERROR "Treat compiler warnings as errors" OFF)

if(BUILD_HOST_TESTS AND BUILD_HW_TESTS)
    message(FATAL_ERROR "BUILD_HOST_TESTS and BUILD_HW_TESTS are mutually exclusive.")
endif()

if(NOT BUILD_HOST_TESTS AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/toolchain-arm-gcc.cmake")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(embedded_cpp_fw LANGUAGES C CXX ASM)

if(BUILD_HOST_TESTS)
    enable_testing()
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    add_subdirectory(tests)
    return()
endif()

# Load selected target hardware descriptor
set(TARGET_CMAKE "${CMAKE_CURRENT_SOURCE_DIR}/targets/${TARGET}/target.cmake")
if(NOT EXISTS "${TARGET_CMAKE}")
    message(FATAL_ERROR "Unknown TARGET='${TARGET}'. Expected descriptor: ${TARGET_CMAKE}")
endif()
include("${TARGET_CMAKE}")

include(cmake/compiler_flags.cmake)

set(PRJ_PRINT_COMPILE_FILE_LIST FALSE)

# Portable application & interface includes + selected target includes
set(PROJECT_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/app/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/interfaces"
    ${TARGET_INCLUDE_DIRS}
)

# Vendor / third-party headers included as SYSTEM to keep project warnings strict
set(SYSTEM_INCLUDE_DIRS
    ${TARGET_SYSTEM_INCLUDE_DIRS}
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/etl/include"
)

# Hardware-independent domain sources
file(GLOB_RECURSE APP_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/app/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/app/src/*.c"
)

set(SRCS
    ${APP_SRCS}
    ${TARGET_DRIVER_SRCS}
)

if(BUILD_HW_TESTS)
    set(ARTIFACT_NAME hw_tests)
    file(GLOB_RECURSE HW_TEST_SRCS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/hw/*.cpp"
    )
    list(APPEND SRCS ${HW_TEST_SRCS})
    list(APPEND PROJECT_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/tests/hw")
else()
    set(ARTIFACT_NAME ${CMAKE_PROJECT_NAME})
    list(APPEND SRCS ${TARGET_MAIN_SRC})
endif()

set(LINKED_LIBS
)

add_arm_executable(${ARTIFACT_NAME} ${SRCS} ${TARGET_STARTUP_SRCS})

target_include_directories(${ARTIFACT_NAME}.elf PRIVATE
    ${PROJECT_INCLUDE_DIRS}
)

target_include_directories(${ARTIFACT_NAME}.elf SYSTEM PRIVATE
    ${SYSTEM_INCLUDE_DIRS}
)

target_compile_definitions(${ARTIFACT_NAME}.elf PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    $<$<BOOL:${BUILD_HW_TESTS}>:HW_TEST>
    ${TARGET_DEFINES}
)

arm_link_libraries(${ARTIFACT_NAME} ${LINKED_LIBS})
