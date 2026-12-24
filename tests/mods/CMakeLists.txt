# Headless unit tests of the mod search (port/mods/ModDiscovery.cpp): no ROM, no window, no archive.
# One command: cmake --build <build> --target run_mod_discovery_tests
add_executable(mod_discovery_tests EXCLUDE_FROM_ALL
    test_mod_discovery.cpp
    ${CMAKE_SOURCE_DIR}/port/mods/ModDiscovery.cpp
)
target_include_directories(mod_discovery_tests PRIVATE ${CMAKE_SOURCE_DIR}/port)
set_target_properties(mod_discovery_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

add_custom_target(run_mod_discovery_tests
    COMMAND mod_discovery_tests
    DEPENDS mod_discovery_tests
    COMMENT "Running the mod search unit tests"
)
