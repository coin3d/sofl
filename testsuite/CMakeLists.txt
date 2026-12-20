# Tests of internals link SoFlInternal (static, src/CMakeLists.txt) when SoFl
# is a shared library; a static SoFl already provides the internals.
if(SO${GUI}_BUILD_SHARED_LIBS)
    set(SOFL_INTERNAL_LIBRARY SoFlInternal)
else()
    set(SOFL_INTERNAL_LIBRARY SoFl)
endif()

# The tests use the header-only variant of Boost.Test
# (boost/test/included/unit_test.hpp and BOOST_TEST_NO_LIB), so only the
# Boost headers are required, not the compiled unit_test_framework library.
# CMP0167 OLD: keep the FindBoost module of CMake. It still uses the
# BoostConfig.cmake of Boost when there is one, and it also finds the
# Boost headers without CMake files (Boost older than 1.70), which the NEW
# behavior would not.
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 OLD)
endif()
find_package(Boost 1.48)

# With AddressSanitizer, LeakSanitizer reports also the memory that the
# system libraries (fontconfig, X11, OpenGL drivers) never free: suppress
# them, so that the tests report only the leaks of SoFl. Every add_test()
# is followed by sofl_test_environment(<test>), also in the subdirectories.
# SOFL_JOYSTICK_DEVICE: a joystick plugged into the test machine never takes
# part in the tests (SoFlRenderArea registers it when it is realized).
set(SOFL_TEST_ENVIRONMENT "SOFL_JOYSTICK_DEVICE=/nonexistent/sofl-test-joystick")
if(SO${GUI}_SANITIZE_ADDRESS AND NOT MSVC)
    list(APPEND SOFL_TEST_ENVIRONMENT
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

if(Boost_FOUND)
    # Only here: without Boost, Boost_INCLUDE_DIRS is NOTFOUND and CMake
    # refuses it as an include directory.
    include_directories(${Boost_INCLUDE_DIRS})

    add_subdirectory(devices)
    add_subdirectory(widgets)
    add_subdirectory(viewers)

    set(TEST_NAME test_sofl)
    add_executable(${TEST_NAME} TestSuiteMain.cpp TestSoFl.cpp TestSoFlComponent.cpp
                   TestSoFlOffscreen.cpp TestSoFlClipboard.cpp
                   TestSoFlPrintDialog.cpp TestSoFlGraphEditor.cpp
                   TestSoFlSliderSet.cpp TestSoFlMaterialEditor.cpp
                   TestSoFlColorEditor.cpp TestSoFlMaterialList.cpp
                   TestSoFlDirectionalLightEditor.cpp TestSoFlGLWidget.cpp)
    target_compile_definitions(${TEST_NAME} PRIVATE -DSOFL_INTERNAL=1)
    # the print dialog test reads the PNG files it writes (Fl_PNG_Image)
    target_link_libraries(${TEST_NAME} ${SOFL_INTERNAL_LIBRARY} ${SOFL_FLTK_IMAGES_LIBRARIES})

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    sofl_test_environment(${TEST_NAME})
else()
    message(WARNING "Boost headers not found: only the interactive tests are built. "
                    "Install them (Debian/Ubuntu: libboost-dev) to build test_sofl, "
                    "test_sofl_devices, test_sofl_widgets and test_sofl_viewers.")
endif()

# Interactive viewer checks: they drive the examiner and plane viewers with
# synthetic FLTK events and check the camera. They use only the public API
# (no Boost, so they also run with the MSVC build) and need a display: Xvfb
# on Linux, the runner desktop on Windows (with Mesa llvmpipe) and macOS.
add_executable(test_sofl_interactive interactive/InteractiveViewerCheck.cpp)
target_link_libraries(test_sofl_interactive SoFl)

# On Linux every interactive test runs on its own Xvfb server (xvfb-run):
# on the desktop session the checks are not reliable (on Wayland the EGL
# flush can block waiting for a compositor event, on XWayland the modal
# popup menu keeps the grab). Xvfb has no GPU: Mesa renders in software.
set(SOFL_INTERACTIVE_LAUNCHER "")
set(SOFL_INTERACTIVE_ENVIRONMENT "")
if(UNIX AND NOT APPLE)
    find_program(SOFL_XVFB_RUN_EXECUTABLE xvfb-run)
    find_program(SOFL_XVFB_EXECUTABLE Xvfb)
    find_program(SOFL_XAUTH_EXECUTABLE xauth)
    find_file(SOFL_MESA_SWRAST_DRIVER swrast_dri.so
              PATHS /usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/dri /usr/lib64/dri /usr/lib/dri
              NO_DEFAULT_PATH)
    mark_as_advanced(SOFL_XVFB_RUN_EXECUTABLE SOFL_XVFB_EXECUTABLE
                     SOFL_XAUTH_EXECUTABLE SOFL_MESA_SWRAST_DRIVER)

    set(missing "")
    if(NOT SOFL_XVFB_RUN_EXECUTABLE OR NOT SOFL_XVFB_EXECUTABLE)
        list(APPEND missing "xvfb-run/Xvfb (Debian/Ubuntu: xvfb)")
    endif()
    if(NOT SOFL_XAUTH_EXECUTABLE)
        list(APPEND missing "xauth (Debian/Ubuntu: xauth)")
    endif()
    if(NOT SOFL_MESA_SWRAST_DRIVER)
        list(APPEND missing "Mesa software OpenGL driver swrast_dri.so (Debian/Ubuntu: libgl1-mesa-dri)")
    endif()

    if(missing)
        list(JOIN missing ", " missing)
        message(WARNING "Interactive tests: missing ${missing}. They run on the "
                        "current display instead of Xvfb and can fail or hang, "
                        "above all in a Wayland session.")
    else()
        set(SOFL_INTERACTIVE_LAUNCHER
            ${SOFL_XVFB_RUN_EXECUTABLE} -a
            "--server-args=-screen 0 1280x1024x24 -nolisten tcp")
        list(APPEND SOFL_INTERACTIVE_ENVIRONMENT "LIBGL_ALWAYS_SOFTWARE=1")
    endif()
    # X11 also when Xvfb is not available (XWayland), as CI does.
    list(APPEND SOFL_INTERACTIVE_ENVIRONMENT "FLTK_BACKEND=x11" "WAYLAND_DISPLAY=")
endif()

function(sofl_interactive_test name viewer)
    add_test(NAME ${name}
             COMMAND ${SOFL_INTERACTIVE_LAUNCHER}
                     $<TARGET_FILE:test_sofl_interactive> ${viewer})
    set_tests_properties(${name} PROPERTIES TIMEOUT 120)
    if(SOFL_INTERACTIVE_ENVIRONMENT)
        set_property(TEST ${name} APPEND PROPERTY
                     ENVIRONMENT "${SOFL_INTERACTIVE_ENVIRONMENT}")
    endif()
    sofl_test_environment(${name})
endfunction()

# The documentation example of SoFlClipboard (test-code/docexamples) checks
# itself: copy, paste, exit status 0. Same display as the interactive tests.
if(TARGET doc_clipboard)
    add_test(NAME test_code_doc_clipboard
             COMMAND ${SOFL_INTERACTIVE_LAUNCHER} $<TARGET_FILE:doc_clipboard>)
    set_tests_properties(test_code_doc_clipboard PROPERTIES TIMEOUT 120)
    if(SOFL_INTERACTIVE_ENVIRONMENT)
        set_property(TEST test_code_doc_clipboard APPEND PROPERTY
                     ENVIRONMENT "${SOFL_INTERACTIVE_ENVIRONMENT}")
    endif()
    sofl_test_environment(test_code_doc_clipboard)
endif()

# The GL widget on the X11 display of the interactive tests (Xvfb, Mesa
# software driver): its OpenGL driver lacks some modes (stereo,
# accumulation buffer), so the widget must drop them.
if(TARGET test_sofl)
    add_test(NAME test_sofl_glwidget_x11
             COMMAND ${SOFL_INTERACTIVE_LAUNCHER}
                     $<TARGET_FILE:test_sofl> --run_test=TestSoFlGLWidget)
    set_tests_properties(test_sofl_glwidget_x11 PROPERTIES TIMEOUT 120)
    if(SOFL_INTERACTIVE_ENVIRONMENT)
        set_property(TEST test_sofl_glwidget_x11 APPEND PROPERTY
                     ENVIRONMENT "${SOFL_INTERACTIVE_ENVIRONMENT}")
    endif()
    sofl_test_environment(test_sofl_glwidget_x11)
endif()

foreach(viewer examiner plane examiner-shell)
    sofl_interactive_test(test_sofl_interactive_${viewer} ${viewer})
endforeach()
if(UNIX AND NOT APPLE)
    # HiDPI: FLTK scale factor 2 (on Xvfb the screen is large enough).
    sofl_interactive_test(test_sofl_interactive_examiner_scale2 examiner)
    set_property(TEST test_sofl_interactive_examiner_scale2 APPEND PROPERTY
                 ENVIRONMENT "FLTK_SCALING_FACTOR=2")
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

