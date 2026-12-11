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


# With AddressSanitizer, LeakSanitizer reports also the memory that the
# system libraries (fontconfig, X11, OpenGL drivers) never free: suppress
# them, so that the tests report only the leaks of SoFl. Every add_test()
# is followed by sofl_test_environment(<test>), also in the subdirectories.
set(SOFL_TEST_ENVIRONMENT "")
if(SO${GUI}_SANITIZE_ADDRESS AND NOT MSVC)
    set(SOFL_TEST_ENVIRONMENT
        "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan.supp:print_suppressions=0")
endif()
function(sofl_test_environment test)
    if(SOFL_TEST_ENVIRONMENT)
        # APPEND: keeps the environment set by the test itself (scale factor)
        set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "${SOFL_TEST_ENVIRONMENT}")
    endif()
endfunction()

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
    add_executable(${TEST_NAME} TestSuiteMain.cpp TestSoFl.cpp TestSoFlComponent.cpp
                   TestSoFlOffscreen.cpp TestSoFlClipboard.cpp
                   TestSoFlPrintDialog.cpp TestSoFlGraphEditor.cpp
                   TestSoFlSliderSet.cpp)
    target_compile_definitions(${TEST_NAME} PRIVATE -DSOFL_INTERNAL=1)
    target_link_libraries(${TEST_NAME}  SoFl )

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    sofl_test_environment(${TEST_NAME})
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
    sofl_test_environment(test_sofl_interactive_${viewer})
endforeach()
if(UNIX AND NOT APPLE)
    # HiDPI: FLTK scale factor 2 (on Xvfb the screen is large enough).
    add_test(NAME test_sofl_interactive_examiner_scale2
             COMMAND test_sofl_interactive examiner)
    set_tests_properties(test_sofl_interactive_examiner_scale2 PROPERTIES
                         TIMEOUT 120 ENVIRONMENT "FLTK_SCALING_FACTOR=2")
    sofl_test_environment(test_sofl_interactive_examiner_scale2)
endif()


# SoFl without a display (X11 and Wayland only): FLTK stops the program
# cleanly with "Can't open display" and exit code 1 when the first window
# is shown; SoFl must get there without crashing.
if(UNIX AND NOT APPLE)
    add_executable(test_sofl_nodisplay nodisplay/NoDisplayCheck.cpp)
    target_link_libraries(test_sofl_nodisplay SoFl)
    foreach(mode init viewer)
        add_test(NAME test_sofl_nodisplay_${mode} COMMAND test_sofl_nodisplay ${mode})
        # The message of Fl::fatal() is printed only if SoFl did not crash
        # before; the exit code (1) is not checked.
        set_tests_properties(test_sofl_nodisplay_${mode} PROPERTIES
                             TIMEOUT 60
                             PASS_REGULAR_EXPRESSION "Can't open display"
                             FAIL_REGULAR_EXPRESSION "FAIL:")
        sofl_test_environment(test_sofl_nodisplay_${mode})
    endforeach()
endif()

