# Headless unit tests of the launcher support (port/launcher_support.cpp): no ROM, no window.
# One command: cmake --build <build> --target run_launcher_support_tests
if (NOT CMAKE_CROSSCOMPILING AND NOT WIN32)
    add_executable(launcher_support_tests EXCLUDE_FROM_ALL
        test_launcher_support.cpp
        ${CMAKE_SOURCE_DIR}/port/launcher_support.cpp
    )
    target_include_directories(launcher_support_tests PRIVATE ${CMAKE_SOURCE_DIR}/port)
    set_target_properties(launcher_support_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

    add_custom_target(run_launcher_support_tests
        COMMAND launcher_support_tests
        DEPENDS launcher_support_tests
        COMMENT "Running the launcher support unit tests"
    )
endif()
