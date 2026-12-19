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

#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

#include <FL/Fl_Button.H>
#include <FL/Fl_Window.H>

#include <cstring>
#include <string>

namespace {
    class TestViewer : public SoFlExaminerViewer {
    public:
        explicit TestViewer(Fl_Widget * parent) : SoFlExaminerViewer(parent) { }
        using SoFlFullViewer::setLeftWheelString;
        using SoFlFullViewer::setBottomWheelString;
        using SoFlFullViewer::setRightWheelString;
        using SoFlFullViewer::getRightWheelString;
        // there is no public getter for these two
        const char * getLeftWheelString() const { return this->leftWheelStr; }
        const char * getBottomWheelString() const { return this->bottomWheelStr; }
    };

    // The button with the given tooltip, anywhere below group.
    Fl_Button *
    findButton(Fl_Widget * widget, const char * tooltip) {
        Fl_Group * group = widget->as_group();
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

// Any FLTK widget can be an application button, not only a window.
BOOST_AUTO_TEST_CASE(shouldAcceptAPlainButtonAsAppPushButton) {
    Fl_Window window(400, 300, "viewer");
    window.end();
    auto * viewer = new TestViewer(&window);

    auto * button = new Fl_Button(0, 0, 30, 30, "A");
    viewer->addAppPushButton(button);
    BOOST_CHECK_EQUAL(viewer->lengthAppPushButton(), 1);
    BOOST_CHECK_EQUAL(viewer->findAppPushButton(button), 0);
    BOOST_CHECK(button->parent() == viewer->getWidget());

    viewer->removeAppPushButton(button);
    BOOST_CHECK_EQUAL(viewer->lengthAppPushButton(), 0);
    BOOST_CHECK(button->parent() == nullptr);
    delete button;
    delete viewer;
}

// A group that is not a window can be the parent: the viewer fills it,
// in the coordinates of the enclosing window.
BOOST_AUTO_TEST_CASE(shouldFillAGroupParent) {
    Fl_Window window(400, 300, "viewer");
    Fl_Group group(50, 40, 200, 150);
    group.end();
    window.end();
    auto * viewer = new TestViewer(&group);

    Fl_Widget * base = viewer->getWidget();
    BOOST_REQUIRE(base != nullptr);
    BOOST_CHECK(base->parent() == &group);
    BOOST_CHECK_EQUAL(base->x(), 50);
    BOOST_CHECK_EQUAL(base->y(), 40);
    BOOST_CHECK_EQUAL(base->w(), 200);
    BOOST_CHECK_EQUAL(base->h(), 150);
    delete viewer;
}

BOOST_AUTO_TEST_SUITE_END()

