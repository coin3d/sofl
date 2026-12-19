set(TEST_NAME test_sofl_widgets)
add_executable(${TEST_NAME}
        ../TestSuiteMain.cpp
        TestSoFlGLWidgetP.cpp
        TestSoFlThumbWheel.cpp
        TestFlNativePopupMenu.cpp)
target_compile_definitions(${TEST_NAME} PRIVATE -DSOFL_INTERNAL=1)
target_link_libraries(${TEST_NAME} PRIVATE ${SOFL_INTERNAL_LIBRARY})

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
sofl_test_environment(${TEST_NAME})
