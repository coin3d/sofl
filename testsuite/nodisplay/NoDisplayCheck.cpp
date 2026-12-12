/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/


// SoFl without a display (X11 and Wayland only, skipped elsewhere): FLTK
// cannot open the display when the first window is shown and stops the
// program with Fl::fatal() ("Can't open display", exit code 1). The test
// checks that SoFl gets there cleanly: no crash before (SoFl::init()
// builds the main window without opening the display) and no crash in
// the components.
//
// Usage: test_sofl_nodisplay [init|viewer]
//   init:   SoFl::init() only, then shows the main window
//   viewer: an examiner viewer in the main window, then shows it
// The display is removed from the environment by the program itself;
// ctest checks the output and the exit code.

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/nodes/SoCone.h>

#include <FL/Fl_Window.H>

#include <cstdio>
#include <cstdlib>
#include <cstring>

int
main(int argc, char ** argv)
{
#if defined(_WIN32) || defined(__APPLE__)
    std::printf("SKIP: only X11 and Wayland need a display\n");
    return 77;
#else
    const bool viewer = argc > 1 && std::strcmp(argv[1], "viewer") == 0;

    // No X11 and no Wayland display (libwayland falls back to wayland-0
    // in XDG_RUNTIME_DIR when WAYLAND_DISPLAY is not set).
    unsetenv("DISPLAY");
    unsetenv("WAYLAND_DISPLAY");
    unsetenv("XDG_RUNTIME_DIR");

    int ac = 1;
    char * av[] = { argv[0], nullptr };
    Fl_Window * window = SoFl::init(ac, av, argv[0]);
    if (!window) {
        std::printf("FAIL: SoFl::init() returned no window\n");
        return 2;
    }
    std::printf("OK: SoFl::init() without a display\n");
    std::fflush(stdout);

    if (viewer) {
        auto * cone = new SoCone;
        cone->ref();
        auto * examiner = new SoFlExaminerViewer(window);
        examiner->setSceneGraph(cone);
        std::printf("OK: viewer built without a display\n");
        std::fflush(stdout);
        examiner->show();
    }
    // Fl::fatal(): FLTK exits here.
    SoFl::show(window);
    std::printf("FAIL: the window was shown without a display\n");
    return 2;
#endif
}
