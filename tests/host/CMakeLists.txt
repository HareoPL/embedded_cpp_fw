# Helper function to register a host-native GoogleTest + GoogleMock test binary
function(add_host_gtest target_name)
    add_executable(${target_name} ${ARGN})

    target_include_directories(${target_name} PRIVATE
        "${CMAKE_SOURCE_DIR}/app/inc"
        "${CMAKE_SOURCE_DIR}/interfaces"
        "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    target_include_directories(${target_name} SYSTEM PRIVATE
        "${CMAKE_SOURCE_DIR}/third_party/etl/include"
    )

    target_compile_definitions(${target_name} PRIVATE UNIT_TEST)

    target_compile_options(${target_name} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
        $<$<BOOL:${ENABLE_WERROR}>:-Werror>
    )

    target_link_libraries(${target_name} PRIVATE
        GTest::gtest_main
        GTest::gmock
    )

    gtest_discover_tests(${target_name})
endfunction()

# Starter template demonstrating TEST, TEST_F, and GoogleMock (MOCK_METHOD)
add_host_gtest(template_gtest
    template_gtest.cpp
)

add_host_gtest(blinker_gtest
    blinker_gtest.cpp
    "${CMAKE_SOURCE_DIR}/app/src/blinker.cpp"
)
