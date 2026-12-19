
set(TEST_NAME test_sofl_devices)
add_executable(${TEST_NAME} ../TestSuiteMain.cpp TestSoFlKeyboardP.cpp TestSoFlDevices.cpp)
if(HAVE_JOYSTICK_LINUX)
    target_sources(${TEST_NAME} PRIVATE TestSoFlLinuxJoystick.cpp)
endif()
target_compile_definitions(${TEST_NAME} PRIVATE -DSOFL_INTERNAL=1)
target_link_libraries(${TEST_NAME} ${SOFL_INTERNAL_LIBRARY})

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
sofl_test_environment(${TEST_NAME})