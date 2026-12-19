/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (OF ANY KIND) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
\**************************************************************************/

// Minimal GL scene hold-open test: shows an embedded Examiner Viewer with a
// cone and keeps the window open so the OpenGL context / rendered scene can
// be captured (screenshot / video). The viewer is destroyed after HOLD_S
// seconds to exercise the teardown path while the window is observed.

#include <FL/Fl_Window.H>
#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>
#include <cstdlib>

static const double HOLD_S = 12.0;

static SoFlExaminerViewer* viewer = nullptr;
static SoSeparator* root = nullptr;

static void teardown(void*) {
    printf("glshot: tearing down viewer after %.1f s\n", HOLD_S);
    fflush(stdout);
    if (viewer) delete viewer;
    if (root)   root->unref();
    viewer = nullptr;
    root   = nullptr;
    SoFl::exitMainLoop();
}


int main(int argc, char** argv) {
    Fl_Window* top = SoFl::init(argc, argv, "glshot");
    if (!top) return 2;
    top->resize(0, 0, 640, 480);
    top->label("glshot: examiner viewer + cone");

    viewer = new SoFlExaminerViewer(top);
    root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    viewer->setSceneGraph(root);

    // A clearly visible, non-default background so the GL surface is obvious.
    viewer->setBackgroundColor(SbColor(0.10f, 0.25f, 0.45f));

    viewer->show();
    SoFl::show(top);
    printf("glshot: scene up, holding %.1f s\n", HOLD_S);
    fflush(stdout);

    Fl::add_timeout(HOLD_S, teardown);
    SoFl::mainLoop();

    printf("glshot: done\n");
    return 0;
}
