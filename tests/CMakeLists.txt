find_package(Catch2 3 REQUIRED)
add_executable(ControllerPro_tests
    test_types.cpp
    test_smoothing.cpp
    test_calibration.cpp
    test_config.cpp
    test_engine.cpp
    test_lua.cpp
    test_ringbuffer.cpp
    test_dualsense.cpp)
target_link_libraries(ControllerPro_tests PRIVATE
    ControllerPro_engine Catch2::Catch2WithMain)
target_compile_definitions(ControllerPro_tests PRIVATE
    CP_TEST_DIR="${CMAKE_CURRENT_BINARY_DIR}")
include(Catch)
catch_discover_tests(ControllerPro_tests DISCOVERY_MODE PRE_TEST)
