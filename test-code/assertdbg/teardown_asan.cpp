/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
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
 * contributors may be used to endorse or promote products derived from this
 * software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/

// ASan teardown check: create and destroy viewers repeatedly while the
// event loop is pumping (expose/draw events may arrive between the
// destruction of one viewer and the next). The exit code is the number
// of failures. Run under ASan: any use-after-free of a detached viewer
// (the GL window drawing after its viewer went away) aborts the process.

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/SbTime.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

#include <cstdio>
#include <cstdlib>

static int failures = 0;

static void check(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "OK  " : "FAIL", what);
    if (!ok) ++failures;
}

static void pump(double t) {
    const double end = SbTime::getTimeOfDay().getValue() + t;
    while (SbTime::getTimeOfDay().getValue() < end) Fl::wait(0.005);
}

static const int CYCLES = 20;
static int onlySection = 0; // 0 = all; 1..3 = run that section only

static void run(void*) {
    Fl_Window* top = Fl::first_window();
    check(top != nullptr, "main window from SoFl::init");

    // 1) Repeated create/show/destroy of an embedded viewer while the
    if (onlySection == 0 || onlySection == 1) {
    for (int i = 0; i < CYCLES; ++i) {
        SoFlExaminerViewer* viewer = new SoFlExaminerViewer(top);
        SoSeparator* root = new SoSeparator;
        root->ref();
        root->addChild(new SoCone);
        viewer->setSceneGraph(root);
        viewer->show();
        pump(0.05); // some exposes/draws while everything is alive
        delete viewer;
        root->unref();
        pump(0.05); // pending draws/events must find the detached area
    }
    check(true, "embedded viewer create/destroy cycles");
    }
    if (onlySection == 0 || onlySection == 2) {
    // 2) Same with a render area.
    for (int i = 0; i < CYCLES; ++i) {
        SoFlRenderArea* area = new SoFlRenderArea(top);
        SoSeparator* root = new SoSeparator;
        root->ref();
        root->addChild(new SoCone);
        area->setSceneGraph(root);
        area->show();
        pump(0.05);
        delete area;
        root->unref();
        pump(0.05);
    }
    }
    if (onlySection == 0 || onlySection == 3) {

    // Viewer destroyed while a deferred redraw is scheduled: resize,
    // delete, then pump over the deferred-redraw timeout window.
    for (int i = 0; i < CYCLES; ++i) {
        SoFlExaminerViewer* viewer = new SoFlExaminerViewer(top);
        SoSeparator* root = new SoSeparator;
        root->ref();
        root->addChild(new SoCone);
        viewer->setSceneGraph(root);
        viewer->show();
        pump(0.04);
        top->size(top->w() + 8, top->h()); // triggers the deferred redraw path
        delete viewer;                     // detach must remove the FLTK timeout
        root->unref();
        pump(0.08);                        // deferred timeout window
    }
    check(true, "viewer destroy with pending deferred redraw");
    }

    printf("RESULT teardown-asan: %d failures\n", failures);
    SoFl::exitMainLoop();
}

int main(int argc, char** argv) {
    Fl_Window* top = SoFl::init(argc, argv, "teardown-asan");
    if (!top) return 2;
    SoFl::show(top);   // a visible window is required for Fl::run()
    if (const char* env = std::getenv("TEARDOWN_ONLY")) onlySection = atoi(env);
    Fl::add_timeout(0.5, run);
    Fl::add_timeout(120.0, [](void*) {
        printf("FAIL  watchdog: checks not completed in 120 s\n");
        fflush(stdout);
        std::exit(2);
    });
    SoFl::mainLoop();
    printf("done\n");
    return failures ? 1 : 0;
}
