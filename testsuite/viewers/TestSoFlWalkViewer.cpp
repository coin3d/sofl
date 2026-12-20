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

// Tests of the walk viewer (they need an OpenGL capable display: walking
// moves the camera at every redraw).

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/viewers/SoFlWalkViewer.h"

#include <Inventor/SbTime.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/events/SoLocation2Event.h>
#include <Inventor/events/SoMouseButtonEvent.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

#include <cmath>
#include <cstring>
#include <string>

namespace {

void pump(double seconds = 0.5) {
    const double end = SbTime::getTimeOfDay().getValue() + seconds;
    while (SbTime::getTimeOfDay().getValue() < end)
        Fl::wait(0.01);
}

// The first widget below group with this label.
Fl_Widget *
findLabel(Fl_Widget * widget, const char * label) {
    Fl_Group * group = widget->as_group();
    for (int i = 0; i < group->children(); i++) {
        Fl_Widget * w = group->child(i);
        if (w->label() && !std::strcmp(w->label(), label)) return w;
        if (Fl_Group * inner = w->as_group())
            if (Fl_Widget * found = findLabel(inner, label)) return found;
    }
    return NULL;
}

// The walk viewer with its protected parts open to the tests: the events
// are given as the GL area would give them.
class WalkViewer : public SoFlWalkViewer {
public:
    explicit WalkViewer(Fl_Widget * parent = NULL) : SoFlWalkViewer(parent) {}
    using SoFlWalkViewer::getGLSize;
    using SoFlWalkViewer::processSoEvent;
    using SoFlWalkViewer::heightWheelMotion;
    using SoFlWalkViewer::getHeightWheelValue;
    using SoFlWalkViewer::rightWheelMotion;
    using SoFlWalkViewer::getRightWheelValue;
    using SoFlWalkViewer::leftWheelMotion;
    using SoFlWalkViewer::getLeftWheelValue;
    const char * leftString() const { return this->leftWheelStr; }
    const char * rightString() const { return this->rightWheelStr; }

    // position in fractions of the GL area (y up, as in the SoEvents)
    SbVec2s at(float x, float y) const {
        const SbVec2s size = this->getGLSize();
        return SbVec2s(short(x * size[0]), short(y * size[1]));
    }
    SbBool button(SoMouseButtonEvent::Button b, bool down, float x, float y,
                  bool ctrl = false) {
        return this->button(b, down, this->at(x, y), ctrl);
    }
    SbBool button(SoMouseButtonEvent::Button b, bool down, const SbVec2s & pos,
                  bool ctrl = false) {
        SoMouseButtonEvent event;
        event.setButton(b);
        event.setState(down ? SoButtonEvent::DOWN : SoButtonEvent::UP);
        event.setPosition(pos);
        event.setCtrlDown(ctrl);
        event.setTime(SbTime::getTimeOfDay());
        return this->processSoEvent(&event);
    }
    SbBool move(float x, float y, bool ctrl = false) {
        return this->move(this->at(x, y), ctrl);
    }
    SbBool move(const SbVec2s & pos, bool ctrl = false) {
        SoLocation2Event event;
        event.setPosition(pos);
        event.setCtrlDown(ctrl);
        event.setTime(SbTime::getTimeOfDay());
        return this->processSoEvent(&event);
    }
};

// The middle button of the mouse (FLTK: button 2)
const SoMouseButtonEvent::Button MIDDLE = SoMouseButtonEvent::BUTTON2;

// A floor of cubes and a cone: a scene about 10 units wide.
SoSeparator *
makeScene() {
    SoSeparator * root = new SoSeparator;
    for (int i = -2; i <= 2; i++) {
        SoSeparator * sep = new SoSeparator;
        SoTranslation * t = new SoTranslation;
        t->translation.setValue(2.0f * i, -1.0f, -5.0f);
        sep->addChild(t);
        sep->addChild(new SoCube);
        root->addChild(sep);
    }
    root->addChild(new SoCone);
    return root;
}

SbVec3f
direction(const SoCamera * camera) {
    SbVec3f dir;
    camera->orientation.getValue().multVec(SbVec3f(0, 0, -1), dir);
    return dir;
}

struct Fixture {
    SoSeparator * root;
    WalkViewer * viewer;
    SoCamera * camera;
    Fixture() {
        root = makeScene();
        root->ref();
        viewer = new WalkViewer;
        viewer->setSceneGraph(root);
        viewer->show();
        pump(0.3);
        camera = viewer->getCamera();
        BOOST_REQUIRE(camera != NULL);
        // at the origin, looking 30 degrees down towards -Z
        camera->position.setValue(0, 0, 10);
        camera->orientation.setValue(SbRotation(SbVec3f(1, 0, 0), float(-M_PI / 6)));
        camera->focalDistance = 10;
    }
    ~Fixture() {
        delete viewer;
        root->unref();
        pump(0.1);
    }
};

} // namespace

BOOST_AUTO_TEST_SUITE(TestSoFlWalkViewer)

BOOST_AUTO_TEST_CASE(shouldCreateViewerInOwnWindow) {
    WalkViewer * viewer = new WalkViewer;
    BOOST_CHECK(viewer->isOfType(SoFlConstrainedViewer::getClassTypeId()));
    BOOST_CHECK(SoFlWalkViewer::getClassTypeId() != SoType::badType());
    BOOST_CHECK(SoType::fromName("SoFlWalkViewer") == SoFlWalkViewer::getClassTypeId());
    BOOST_CHECK_EQUAL(std::string(viewer->getTitle()), "Walk Viewer");
    BOOST_CHECK(viewer->isViewing());
    BOOST_CHECK(viewer->getUpDirection() == SbVec3f(0, 1, 0));

    Fl_Widget * widget = viewer->getWidget();
    BOOST_REQUIRE(widget != NULL);
    // the "Height" wheel above the "Tilt" wheel
    BOOST_CHECK(findLabel(widget, "height thumb wheel") != NULL);
    BOOST_CHECK_EQUAL(std::string(viewer->leftString()), "Tilt");
    BOOST_CHECK_EQUAL(std::string(viewer->rightString()), "Dolly");

    viewer->show();
    pump(0.2);
    Fl_Widget * shell = viewer->getShellWidget();
    BOOST_REQUIRE(shell != NULL);
    BOOST_CHECK_EQUAL(std::string(shell->label()), "Walk Viewer");
    delete viewer;
    pump(0.1);
}

BOOST_AUTO_TEST_CASE(shouldEmbedInApplicationWindow) {
    Fl_Window * window = new Fl_Window(600, 400, "Embedded walk viewer");
    window->end();
    SoFlWalkViewer * viewer = new SoFlWalkViewer(window);
    BOOST_CHECK(viewer->getParentWidget() == window);
    BOOST_CHECK(!viewer->isTopLevelShell());
    SoCone * cone = new SoCone;
    cone->ref();
    viewer->setSceneGraph(cone);
    window->show();
    viewer->show();
    pump(0.3);
    BOOST_CHECK_EQUAL(std::string(window->label()), "Embedded walk viewer");
    delete viewer;
    delete window;
    cone->unref();
    pump(0.1);
}

// A minimal scene graph: the viewer builds its own camera; setting a new
// camera and changing the type must not disturb the state machine of the
// walk mode.
BOOST_AUTO_TEST_CASE(shouldBuildCameraWithSceneGraph) {
    Fl_Window * window = new Fl_Window(100, 100, "Test WalkViewer Scene");
    window->end();
    SoFlWalkViewer * viewer = new SoFlWalkViewer(window);

    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    viewer->setSceneGraph(root);
    BOOST_CHECK(viewer->getCamera() != NULL);

    viewer->setCamera(new SoPerspectiveCamera);
    BOOST_CHECK(viewer->getCamera() != NULL);
    viewer->setCameraType(SoPerspectiveCamera::getClassTypeId());
    BOOST_CHECK(viewer->getCameraType() == SoPerspectiveCamera::getClassTypeId());

    delete viewer;
    root->unref();
    delete window;
}

// Decoration and popup menu flags of the full viewer must keep working.
BOOST_AUTO_TEST_CASE(shouldHandleDecoration) {
    Fl_Window * window = new Fl_Window(100, 100, "Test WalkViewer Decoration");
    window->end();
    SoFlWalkViewer * viewer = new SoFlWalkViewer(window);

    viewer->setDecoration(TRUE);
    BOOST_CHECK_EQUAL(viewer->isDecoration(), TRUE);
    viewer->setDecoration(FALSE);
    BOOST_CHECK_EQUAL(viewer->isDecoration(), FALSE);

    delete viewer;
    delete window;
}

// Left button, mouse above the anchor: forward on the walk plane, the eye
// height does not change even if the camera looks down.
BOOST_FIXTURE_TEST_CASE(shouldWalkForwardOnTheWalkPlane, Fixture) {
    const SbVec3f start = camera->position.getValue();
    const SbRotation orientation = camera->orientation.getValue();
    BOOST_CHECK(viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f));
    BOOST_CHECK(viewer->move(0.5f, 0.75f));
    pump(0.5);
    const SbVec3f walked = camera->position.getValue();
    BOOST_TEST_MESSAGE("walked from " << start[2] << " to " << walked[2]);
    BOOST_CHECK_LT(walked[2], start[2] - 0.5f);
    BOOST_CHECK_SMALL(walked[1] - start[1], 1e-4f);
    BOOST_CHECK_SMALL(walked[0] - start[0], 1e-4f);
    BOOST_CHECK(camera->orientation.getValue().equals(orientation, 1e-5f));

    // released: it stops
    BOOST_CHECK(viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.5f, 0.75f));
    const SbVec3f stopped = camera->position.getValue();
    pump(0.3);
    BOOST_CHECK(camera->position.getValue() == stopped);

    // below the anchor: backward
    viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f);
    viewer->move(0.5f, 0.25f);
    pump(0.3);
    viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.5f, 0.25f);
    BOOST_CHECK_GT(camera->position.getValue()[2], stopped[2]);
}

// Left button, mouse on the right of the anchor: turn right, around the up
// direction, in place.
BOOST_FIXTURE_TEST_CASE(shouldTurnWhileWalking, Fixture) {
    const SbVec3f start = camera->position.getValue();
    const float height = direction(camera)[1];
    viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f);
    viewer->move(0.75f, 0.5f);
    pump(0.5);
    viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.75f, 0.5f);
    const SbVec3f dir = direction(camera);
    BOOST_CHECK_GT(dir[0], 0.1f);
    // still looking down as before: the turn is around the up direction
    BOOST_CHECK_CLOSE(dir[1], height, 0.1);
    BOOST_CHECK((camera->position.getValue() - start).length() < 1e-4f);
}

// Middle button (or Ctrl + left): the scene follows the mouse, the eye
// moves left/right and along the up direction.
BOOST_FIXTURE_TEST_CASE(shouldTranslateWithMiddleButton, Fixture) {
    const SbVec3f start = camera->position.getValue();
    viewer->button(MIDDLE, true, 0.5f, 0.5f);
    viewer->move(0.6f, 0.6f);
    viewer->button(MIDDLE, false, 0.6f, 0.6f);
    SbVec3f moved = camera->position.getValue();
    BOOST_CHECK_LT(moved[0], start[0] - 0.1f);
    BOOST_CHECK_LT(moved[1], start[1] - 0.1f);
    BOOST_CHECK_SMALL(moved[2] - start[2], 1e-4f);

    // the same move back, in pixels (0.4 and 0.6 of an even size do not
    // round to the same distance from the middle)
    const SbVec2s middle = viewer->at(0.5f, 0.5f);
    const SbVec2s back = middle - (viewer->at(0.6f, 0.6f) - middle);
    viewer->button(SoMouseButtonEvent::BUTTON1, true, middle, true);
    viewer->move(back, true);
    viewer->button(SoMouseButtonEvent::BUTTON1, false, back, true);
    // back to the start, but for the rounding of the positions to pixels
    const float distance = (camera->position.getValue() - start).length();
    BOOST_CHECK_MESSAGE(distance < 0.1f, "distance from the start " << distance << ", GL area "
                        << viewer->getGLSize()[0] << " x " << viewer->getGLSize()[1]);
}

// Ctrl + middle button: look up and down.
BOOST_FIXTURE_TEST_CASE(shouldTiltWithCtrlMiddleButton, Fixture) {
    const SbVec3f start = camera->position.getValue();
    const float height = direction(camera)[1];
    viewer->button(MIDDLE, true, 0.5f, 0.5f, true);
    viewer->move(0.5f, 0.6f, true);
    viewer->button(MIDDLE, false, 0.5f, 0.6f, true);
    BOOST_CHECK_GT(direction(camera)[1], height + 0.1f);
    BOOST_CHECK(camera->position.getValue() == start);
}

// The "Height" wheel moves the eye along the up direction, the "Dolly"
// wheel on the walk plane.
BOOST_FIXTURE_TEST_CASE(shouldMoveWithTheWheels, Fixture) {
    const SbVec3f start = camera->position.getValue();
    viewer->heightWheelMotion(viewer->getHeightWheelValue() + 0.5f);
    SbVec3f moved = camera->position.getValue();
    BOOST_CHECK_GT(moved[1], start[1] + 0.1f);
    BOOST_CHECK_SMALL(moved[0] - start[0], 1e-4f);
    BOOST_CHECK_SMALL(moved[2] - start[2], 1e-4f);

    viewer->rightWheelMotion(viewer->getRightWheelValue() + 0.5f);
    const SbVec3f dollied = camera->position.getValue();
    BOOST_CHECK_LT(dollied[2], moved[2] - 0.1f);
    BOOST_CHECK_SMALL(dollied[1] - moved[1], 1e-4f);
}

// Another up direction: the walk keeps the eye on the plane perpendicular
// to it.
BOOST_FIXTURE_TEST_CASE(shouldWalkOnThePlaneOfTheUpDirection, Fixture) {
    viewer->setUpDirection(SbVec3f(0, 0, 1));
    camera->position.setValue(0, -10, 0);
    camera->orientation.setValue(SbRotation(SbVec3f(1, 0, 0), float(M_PI / 2 - M_PI / 6)));
    const SbVec3f start = camera->position.getValue();
    viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f);
    viewer->move(0.5f, 0.8f);
    pump(0.4);
    viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.5f, 0.8f);
    const SbVec3f walked = camera->position.getValue();
    BOOST_CHECK_GT(walked[1], start[1] + 0.3f);
    BOOST_CHECK_SMALL(walked[2] - start[2], 1e-3f);
}

// Interact mode: the events go to the scene, the camera stays.
BOOST_FIXTURE_TEST_CASE(shouldIgnoreTheMouseInInteractMode, Fixture) {
    viewer->setViewing(FALSE);
    const SbVec3f start = camera->position.getValue();
    viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f);
    viewer->move(0.5f, 0.9f);
    pump(0.3);
    viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.5f, 0.9f);
    BOOST_CHECK(camera->position.getValue() == start);
    viewer->setViewing(TRUE);
}

// U, then a click on the scene: the up direction is the normal there.
BOOST_FIXTURE_TEST_CASE(shouldPickTheUpDirection, Fixture) {
    camera->position.setValue(0, 0, 5);
    camera->orientation.setValue(SbRotation::identity());
    viewer->setUpDirection(SbVec3f(1, 0, 0));
    pump(0.2);
    SoKeyboardEvent key;
    key.setKey(SoKeyboardEvent::U);
    key.setState(SoButtonEvent::DOWN);
    BOOST_CHECK(viewer->processSoEvent(&key));
    // the click on the cone, in front of the camera
    BOOST_CHECK(viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f));
    viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.5f, 0.5f);
    const SbVec3f up = viewer->getUpDirection();
    BOOST_TEST_MESSAGE("up " << up[0] << " " << up[1] << " " << up[2]);
    BOOST_CHECK_GT(up[2], 0.5f);
    // back to walking: the next click walks
    const SbVec3f start = camera->position.getValue();
    viewer->button(SoMouseButtonEvent::BUTTON1, true, 0.5f, 0.5f);
    viewer->move(0.5f, 0.7f);
    pump(0.3);
    viewer->button(SoMouseButtonEvent::BUTTON1, false, 0.5f, 0.7f);
    BOOST_CHECK(camera->position.getValue() != start);
}

BOOST_AUTO_TEST_SUITE_END()
