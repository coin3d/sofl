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


// Regression tests for SoFlFullViewer and for the GL area of the viewers
// (they need an OpenGL capable display).

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/viewers/SoFlExaminerViewer.h"
#include "../TestHold.h"

#include <Inventor/SbTime.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Gl_Window.H>
#include <FL/Fl_Window.H>

#include <cmath>
#include <cstring>
#include <string>

namespace {
    class TestViewer : public SoFlExaminerViewer {
    public:
        explicit TestViewer(Fl_Window * parent) : SoFlExaminerViewer(parent) { }
        using SoFlFullViewer::setLeftWheelString;
        using SoFlFullViewer::setBottomWheelString;
        using SoFlFullViewer::setRightWheelString;
        using SoFlFullViewer::getRightWheelString;
        // there is no public getter for these two
        const char * getLeftWheelString() const { return this->leftWheelStr; }
        const char * getBottomWheelString() const { return this->bottomWheelStr; }
    };

    // Processes the pending FLTK events for a while: the GL areas are
    // sized and drawn only when the events are processed.
    void
    pump(double seconds = 0.5) {
        const double end = SbTime::getTimeOfDay().getValue() + seconds;
        while (SbTime::getTimeOfDay().getValue() < end)
            Fl::wait(0.01);
    }

    // The button with the given tooltip, anywhere below group.
    Fl_Button *
    findButton(Fl_Group * group, const char * tooltip) {
        for (int i = 0; i < group->children(); ++i) {
            Fl_Widget * w = group->child(i);
            auto * button = dynamic_cast<Fl_Button *>(w);
            if (button && button->tooltip() && std::strcmp(button->tooltip(), tooltip) == 0)
                return button;
            if (Fl_Group * g = w->as_group())
                if (Fl_Button * found = findButton(g, tooltip)) return found;
        }
        return nullptr;
    }
}

BOOST_AUTO_TEST_SUITE(TestSoFlFullViewer)

BOOST_AUTO_TEST_CASE(shouldSetTheRightWheelLabels) {
    Fl_Window window(400, 300, "viewer");
    window.end();
    auto * viewer = new TestViewer(&window);

    viewer->setLeftWheelString("left");
    viewer->setBottomWheelString("bottom");
    viewer->setRightWheelString("right");
    BOOST_CHECK_EQUAL(std::string(viewer->getLeftWheelString()), "left");
    BOOST_CHECK_EQUAL(std::string(viewer->getBottomWheelString()), "bottom");
    BOOST_CHECK_EQUAL(std::string(viewer->getRightWheelString()), "right");

    delete viewer;
}

// The viewer buttons act on their own viewer.
BOOST_AUTO_TEST_CASE(shouldReactToItsOwnButtons) {
    Fl_Window window(400, 300, "viewer");
    window.end();
    auto * viewer = new TestViewer(&window);

    auto * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    viewer->setSceneGraph(root);
    SoCamera * camera = viewer->getCamera();
    BOOST_REQUIRE(camera != nullptr);
    viewer->saveHomePosition();
    const SbVec3f home = camera->position.getValue();

    camera->position.setValue(home + SbVec3f(10, 0, 0));
    Fl_Button * homebutton = findButton(viewer->getWidget(), "Home");
    BOOST_REQUIRE(homebutton != nullptr);
    homebutton->do_callback();
    BOOST_CHECK(camera->position.getValue() == home);

    // the buttons are part of the viewer: they go with it
    delete viewer;
    BOOST_CHECK(findButton(&window, "Home") == nullptr);
    root->unref();
}

BOOST_AUTO_TEST_SUITE_END()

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
// window: both must be shown (FLTK shares the display lists of its GL
// contexts, so they can share the Coin caches too).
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

    BOOST_CHECK(embedded->getGLWidget()->shown());
    BOOST_CHECK(shelled->getGLWidget()->shown());
    BOOST_CHECK(embedded->getViewportRegion().getWindowSize()[0] > 0);
    BOOST_CHECK(shelled->getViewportRegion().getWindowSize()[0] > 0);

    delete shelled;
    delete embedded;
    delete window;
    cone->unref();
    pump(0.1);
}

BOOST_AUTO_TEST_SUITE_END()
