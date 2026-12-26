# Headless unit tests of the portable folder (port/portable_mode.cpp): no ROM, no window. Linux only, like the mode.
# One command: cmake --build <build> --target run_portable_mode_tests
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(portable_mode_tests EXCLUDE_FROM_ALL
        test_portable_mode.cpp
        ${CMAKE_SOURCE_DIR}/port/portable_mode.cpp
    )
    target_include_directories(portable_mode_tests PRIVATE ${CMAKE_SOURCE_DIR}/port)
    set_target_properties(portable_mode_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

    add_custom_target(run_portable_mode_tests
        COMMAND portable_mode_tests
        DEPENDS portable_mode_tests
        COMMENT "Running the portable folder unit tests"
    )
endif()
