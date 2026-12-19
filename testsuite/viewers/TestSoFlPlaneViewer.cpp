/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2025, Fabrizio Morciano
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

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/viewers/SoFlExaminerViewer.h"
#include "Inventor/Fl/viewers/SoFlPlaneViewer.h"
#include "../TestHold.h"

#include <Inventor/SbTime.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoCone.h>

#include <FL/Fl.H>
#include <FL/Fl_Gl_Window.H>
#include <FL/Fl_Window.H>

#include <cmath>

// Tests of the plane viewer, and regression tests of the GL area of the
// viewers (they need an OpenGL capable display).

namespace {

// Processes the pending FLTK events for a while: the GL areas are sized and
// drawn only when the events are processed.
void pump(double seconds = 0.5) {
    const double end = SbTime::getTimeOfDay().getValue() + seconds;
    while (SbTime::getTimeOfDay().getValue() < end)
        Fl::wait(0.01);
}

}

BOOST_AUTO_TEST_SUITE(TestSoFlPlaneViewer);

BOOST_AUTO_TEST_CASE(shouldCreateViewer) {
    Fl_Window* window = new Fl_Window(100, 100, "Test PlaneViewer");
    SoFlPlaneViewer* viewer = new SoFlPlaneViewer(window);
    
    BOOST_CHECK(viewer != NULL);
    BOOST_CHECK_EQUAL(viewer->getParentWidget(), window);
    
    delete viewer;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldHandleCameraType) {
    Fl_Window* window = new Fl_Window(100, 100, "Test PlaneViewer Camera");
    SoFlPlaneViewer* viewer = new SoFlPlaneViewer(window);
    
    // Default should be orthographic for PlaneViewer usually, but let's check
    SoType type = viewer->getCameraType();
    // In many Coin3D viewers, default might be perspective unless specified.
    // We just check it's a valid camera type.
    BOOST_CHECK(type.isDerivedFrom(SoCamera::getClassTypeId()));

    delete viewer;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldHandleDecoration) {
    Fl_Window* window = new Fl_Window(100, 100, "Test PlaneViewer Decoration");
    SoFlPlaneViewer* viewer = new SoFlPlaneViewer(window);
    
    viewer->setDecoration(TRUE);
    BOOST_CHECK_EQUAL(viewer->isDecoration(), TRUE);
    
    viewer->setDecoration(FALSE);
    BOOST_CHECK_EQUAL(viewer->isDecoration(), FALSE);
    
    delete viewer;
    delete window;
}

BOOST_AUTO_TEST_SUITE_END();

// *************************************************************************

BOOST_AUTO_TEST_SUITE(TestSoFlViewerGLArea)

// A viewer built without parent (in its own window) must use the size of
// the GL area as viewport, not the one of the whole viewer with its
// decorations (the scene was drawn shifted in SoWx).
BOOST_AUTO_TEST_CASE(shouldMatchTheViewportToTheGLArea) {
    auto * cone = new SoCone;
    cone->ref();
    auto * viewer = new SoFlExaminerViewer();
    viewer->setSceneGraph(cone);
    viewer->show();
    pump();
    holdForInspection();

    auto * gl = dynamic_cast<Fl_Gl_Window *>(viewer->getGLWidget());
    BOOST_REQUIRE(gl != nullptr);
    const float scale = gl->pixels_per_unit();
    const SbVec2s vp = viewer->getViewportRegion().getWindowSize();
    BOOST_TEST_MESSAGE("GL area " << gl->w() << "x" << gl->h()
                       << ", viewport " << vp[0] << "x" << vp[1]);
    BOOST_CHECK(std::abs(vp[0] - std::lround(gl->w() * scale)) <= 1);
    BOOST_CHECK(std::abs(vp[1] - std::lround(gl->h() * scale)) <= 1);
    // the decorations take part of the window
    BOOST_CHECK_LT(gl->w(), viewer->getWidget()->w());

    delete viewer;
    cone->unref();
    pump(0.1);
}

// Two viewers drawing the same scene, one embedded in a window that the
// application has already ended (no current group: the GL area was built
// as a hidden top-level window and never shown) and one in its own
// window: both must be shown and sized. FLTK shares the display lists of
// the GL contexts of a program, so the two viewers may share the Coin
// caches too; the cache context of each is valid.
BOOST_AUTO_TEST_CASE(shouldDrawTwoViewersWithTheSameScene) {
    auto * cone = new SoCone;
    cone->ref();
    auto * window = new Fl_Window(300, 300, "two viewers");
    window->end();
    auto * embedded = new SoFlExaminerViewer(window);
    auto * shelled = new SoFlExaminerViewer();
    embedded->setSceneGraph(cone);
    shelled->setSceneGraph(cone);
    embedded->show();
    shelled->show();
    window->show();
    pump();

    BOOST_CHECK(embedded->getGLWidget()->as_window()->shown());
    BOOST_CHECK(shelled->getGLWidget()->as_window()->shown());
    BOOST_CHECK(embedded->getViewportRegion().getWindowSize()[0] > 0);
    BOOST_CHECK(shelled->getViewportRegion().getWindowSize()[0] > 0);
    BOOST_CHECK_NE(embedded->getGLRenderAction()->getCacheContext(), 0u);
    BOOST_CHECK_NE(shelled->getGLRenderAction()->getCacheContext(), 0u);

    delete shelled;
    delete embedded;
    delete window;
    cone->unref();
    pump(0.1);
}

BOOST_AUTO_TEST_SUITE_END()
