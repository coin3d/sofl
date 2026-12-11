# Set CMP0167 to NEW to use Boost Config Mode and suppress deprecation warnings
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

# Find Boost using Config Mode
find_package(Boost COMPONENTS unit_test_framework CONFIG)

# Fallback to module mode if Config Mode fails
if(NOT Boost_FOUND)
    find_package(Boost COMPONENTS unit_test_framework)
endif()


include_directories(
        $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/src>
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src>
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${fltk_INCLUDE_DIRS}
)

if( Boost_UNIT_TEST_FRAMEWORK_FOUND OR Boost_FOUND)

    add_subdirectory(devices)
    add_subdirectory(widgets)
    add_subdirectory(viewers)

    set(TEST_NAME test_sofl)
    add_executable(${TEST_NAME} TestSuiteMain.cpp TestSoFl.cpp
                   TestSoFlClipboard.cpp TestSoFlOffscreen.cpp
                   TestSoFlPrintDialog.cpp TestSoFlGraphEditor.cpp
                   TestSoFlSliderSet.cpp TestSoFlComponent.cpp)
    target_link_libraries(${TEST_NAME}  SoFl )

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
else()
    message(WARNING "Boost Unit Test Framework not found: only the interactive tests are built.")
endif()

# Interactive viewer checks: they drive the examiner and plane viewers with
# synthetic FLTK events and check the camera. They use only the public API
# (no Boost, so they also run with the MSVC build) and need a display: Xvfb
# on Linux, the runner desktop on Windows (with Mesa llvmpipe) and macOS.
add_executable(test_sofl_interactive interactive/InteractiveViewerCheck.cpp)
target_link_libraries(test_sofl_interactive SoFl)
foreach(viewer examiner plane examiner-shell)
    add_test(NAME test_sofl_interactive_${viewer}
             COMMAND test_sofl_interactive ${viewer})
    set_tests_properties(test_sofl_interactive_${viewer} PROPERTIES TIMEOUT 120)
endforeach()
if(UNIX AND NOT APPLE)
    # HiDPI: FLTK scale factor 2 (on Xvfb the screen is large enough).
    add_test(NAME test_sofl_interactive_examiner_scale2
             COMMAND test_sofl_interactive examiner)
    set_tests_properties(test_sofl_interactive_examiner_scale2 PROPERTIES
                         TIMEOUT 120 ENVIRONMENT "FLTK_SCALING_FACTOR=2")
endif()

