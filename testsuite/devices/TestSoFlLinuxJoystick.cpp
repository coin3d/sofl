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

// The Linux joystick without a joystick: a FIFO, given through
// SOFL_JOYSTICK_DEVICE, stands in for /dev/input/js0 and the tests write
// the events of the kernel (struct js_event) into it.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/Fl/devices/SoFlLinuxJoystick.h>
#include <Inventor/SoDB.h>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>
#include <Inventor/nodes/SoEventCallback.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <linux/joystick.h>
#include <sys/stat.h>
#include <unistd.h>

BOOST_AUTO_TEST_SUITE(TestSoFlLinuxJoystick)

namespace {

    void
    processEvents(int rounds = 5, double sleepSeconds = 0.0) {
        for (int i = 0; i < rounds; i++) {
            Fl::wait(sleepSeconds);
            SoDB::getSensorManager()->processTimerQueue();
            SoDB::getSensorManager()->processDelayQueue(TRUE);
        }
    }

    // runs the event loop until done() (2 s at most)
    template <class Done>
    bool
    waitFor(Done done) {
        for (int i = 0; i < 80 && !done(); i++) processEvents(1, 0.025);
        return done();
    }

    const char * const DEVICE_VARIABLE = "SOFL_JOYSTICK_DEVICE";

    // Restores SOFL_JOYSTICK_DEVICE when the test is done.
    struct DeviceVariable {
        bool wasset;
        std::string previous;
        DeviceVariable() {
            const char * value = std::getenv(DEVICE_VARIABLE);
            this->wasset = value != nullptr;
            if (value) this->previous = value;
        }
        ~DeviceVariable() {
            if (this->wasset) setenv(DEVICE_VARIABLE, this->previous.c_str(), 1);
            else unsetenv(DEVICE_VARIABLE);
        }
    };

    // A FIFO that SOFL_JOYSTICK_DEVICE points to.
    struct Fifo {
        DeviceVariable variable;
        std::string dir;
        std::string path;
        int writer = -1;

        Fifo() {
            char tmpl[] = "/tmp/sofljsXXXXXX";
            BOOST_REQUIRE(mkdtemp(tmpl) != nullptr);
            this->dir = tmpl;
            this->path = this->dir + "/js";
            BOOST_REQUIRE_EQUAL(mkfifo(this->path.c_str(), 0600), 0);
            setenv(DEVICE_VARIABLE, this->path.c_str(), 1);
        }
        ~Fifo() {
            if (this->writer >= 0) ::close(this->writer);
            unlink(this->path.c_str());
            rmdir(this->dir.c_str());
        }

        // The open succeeds only while a reader (the device) has the FIFO
        // open.
        bool openWriter() {
            for (int i = 0; i < 80 && this->writer < 0; i++) {
                this->writer = ::open(this->path.c_str(), O_WRONLY | O_NONBLOCK);
                if (this->writer < 0) processEvents(1, 0.025);
            }
            return this->writer >= 0;
        }

        void closeWriter() {
            ::close(this->writer);
            this->writer = -1;
        }

        void send(uint8_t type, uint8_t number, int16_t value) {
            js_event ev{0, value, type, number};
            BOOST_REQUIRE_EQUAL(::write(this->writer, &ev, sizeof(ev)),
                                static_cast<ssize_t>(sizeof(ev)));
        }
    };

    // A scene that records the joystick events it receives.
    struct Scene {
        SoSeparator * root;
        int motions = 0;
        SbVec3f translation;
        std::vector<std::pair<SoSpaceballButtonEvent::Button, SoButtonEvent::State>> buttons;

        Scene() {
            this->root = new SoSeparator;
            this->root->ref();
            SoEventCallback * cb = new SoEventCallback;
            cb->addEventCallback(SoMotion3Event::getClassTypeId(), Scene::eventCB, this);
            cb->addEventCallback(SoSpaceballButtonEvent::getClassTypeId(), Scene::eventCB, this);
            this->root->addChild(cb);
        }
        ~Scene() { this->root->unref(); }

        static void eventCB(void * closure, SoEventCallback * node) {
            Scene * scene = static_cast<Scene *>(closure);
            const SoEvent * ev = node->getEvent();
            if (ev->isOfType(SoMotion3Event::getClassTypeId())) {
                scene->motions++;
                scene->translation = static_cast<const SoMotion3Event *>(ev)->getTranslation();
            }
            else {
                const auto * bev = static_cast<const SoSpaceballButtonEvent *>(ev);
                scene->buttons.emplace_back(bev->getButton(), bev->getState());
            }
            node->setHandled();
        }
    };

    void
    noHandler(Fl_Window *, void *, int, bool *) {}

    // the value of an axis as the device reports it (square response)
    const float SHAPED = static_cast<float>(32767 * 32767 / 0x8000);
}

BOOST_AUTO_TEST_CASE(shouldNotExistWithoutADevice) {
    DeviceVariable variable;
    setenv(DEVICE_VARIABLE, "/nonexistent/sofl-js", 1);
    BOOST_CHECK(!SoFlLinuxJoystick::exists());

    Fl_Window window(10, 10);
    window.end();
    SoFlLinuxJoystick js;
    js.enable(&window, noHandler, NULL);
    BOOST_CHECK_EQUAL(js.getNumAxes(), 0);
    BOOST_CHECK_EQUAL(js.getNumButtons(), 0);
    BOOST_CHECK_EQUAL(js.getAxisValue(0), 0.0f);
    BOOST_CHECK(!js.getButtonValue(0));
    // no button event yet, and the FLTK events are not for the joystick
    BOOST_CHECK(js.translateEvent(SOFL_6DOF_BUTTON_PRESS_EVENT) == NULL);
    BOOST_CHECK(js.translateEvent(FL_PUSH) == NULL);
    js.disable(&window, NULL, NULL);
}

BOOST_AUTO_TEST_CASE(shouldDeliverMotionAndButtonsToTheRenderArea) {
    Fifo fifo;
    Scene scene;
    SoFlRenderArea * area = new SoFlRenderArea;
    area->setSceneGraph(scene.root);
    SoFlLinuxJoystick * js = new SoFlLinuxJoystick;
    BOOST_CHECK(SoFlLinuxJoystick::exists());
    area->registerDevice(js);
    BOOST_REQUIRE(fifo.openWriter());

    // the initial state of the kernel: no event
    fifo.send(JS_EVENT_AXIS | JS_EVENT_INIT, 0, 500);
    processEvents(5, 0.025);
    BOOST_CHECK_EQUAL(scene.motions, 0);

    fifo.send(JS_EVENT_AXIS, 0, 32767);
    fifo.send(JS_EVENT_AXIS, 1, -32767);
    BOOST_REQUIRE(waitFor([&scene] { return scene.motions >= 1; }));
    // both axes in one motion event
    BOOST_CHECK_EQUAL(scene.motions, 1);
    const float f = js->getTranslationScaleFactor();
    BOOST_CHECK_CLOSE(scene.translation[0], SHAPED * f, 0.01);
    BOOST_CHECK_CLOSE(scene.translation[1], -SHAPED * f, 0.01);
    BOOST_CHECK_EQUAL(scene.translation[2], 0.0f);
    // the ioctls fail on a FIFO: the axes come with the events
    BOOST_CHECK_EQUAL(js->getNumAxes(), 2);
    BOOST_CHECK_CLOSE(js->getAxisValue(0), SHAPED * f, 0.01);

    fifo.send(JS_EVENT_BUTTON, 2, 1);
    fifo.send(JS_EVENT_BUTTON, 2, 0);
    BOOST_REQUIRE(waitFor([&scene] { return scene.buttons.size() >= 2; }));
    BOOST_REQUIRE_EQUAL(scene.buttons.size(), 2u);
    BOOST_CHECK(scene.buttons[0].first == SoSpaceballButtonEvent::BUTTON3);
    BOOST_CHECK(scene.buttons[0].second == SoButtonEvent::DOWN);
    BOOST_CHECK(scene.buttons[1].first == SoSpaceballButtonEvent::BUTTON3);
    BOOST_CHECK(scene.buttons[1].second == SoButtonEvent::UP);
    BOOST_CHECK_EQUAL(js->getNumButtons(), 3);
    BOOST_CHECK(!js->getButtonValue(2));

    // no write ever reaches a closed reader (SIGPIPE)
    area->unregisterDevice(js);
    delete js;
    fifo.closeWriter();
    delete area;
}

BOOST_AUTO_TEST_CASE(shouldMapTheAxesAndButtons) {
    Fifo fifo;
    Fl_Window window(10, 10);
    window.end();
    SoFlLinuxJoystick js;
    js.enable(&window, noHandler, NULL);
    BOOST_REQUIRE(fifo.openWriter());

    // full stroke: one radian
    js.setTranslationScaleFactor(1.0f);
    js.setRotationScaleFactor(1.0f / SHAPED);
    BOOST_CHECK_EQUAL(js.getTranslationScaleFactor(), 1.0f);
    BOOST_CHECK_EQUAL(js.getRotationScaleFactor(), 1.0f / SHAPED);

    // axis 2 is -z, axis 5 the rotation around -z
    fifo.send(JS_EVENT_AXIS, 2, 32767);
    fifo.send(JS_EVENT_AXIS, 5, 32767);
    BOOST_REQUIRE(waitFor([&js] { return js.getNumAxes() == 6; }));
    const auto * motion =
        static_cast<const SoMotion3Event *>(js.translateEvent(SOFL_6DOF_MOTION_EVENT));
    BOOST_REQUIRE(motion != NULL);
    BOOST_CHECK_CLOSE(motion->getTranslation()[2], -SHAPED, 0.01);
    SbVec3f axis;
    float angle = 0.0f;
    motion->getRotation().getValue(axis, angle);
    BOOST_CHECK_CLOSE(angle, 1.0f, 0.1);
    BOOST_CHECK_CLOSE(axis[2], -1.0f, 0.1);

    // buttons 0..7: BUTTON1..8, 8: PICK, any other: ANY
    const struct { uint8_t number; SoSpaceballButtonEvent::Button button; } map[] = {
        { 0, SoSpaceballButtonEvent::BUTTON1 },
        { 7, SoSpaceballButtonEvent::BUTTON8 },
        { 8, SoSpaceballButtonEvent::PICK },
        { 9, SoSpaceballButtonEvent::ANY },
    };
    for (const auto & entry : map) {
        fifo.send(JS_EVENT_BUTTON, entry.number, 1);
        BOOST_REQUIRE(waitFor([&] {
            return js.getNumButtons() > entry.number && js.getButtonValue(entry.number);
        }));
        const auto * bev = static_cast<const SoSpaceballButtonEvent *>(
            js.translateEvent(SOFL_6DOF_BUTTON_PRESS_EVENT));
        BOOST_REQUIRE(bev != NULL);
        BOOST_CHECK_MESSAGE(bev->getButton() == entry.button, "button " << int(entry.number));
        BOOST_CHECK(bev->getState() == SoButtonEvent::DOWN);
    }
    BOOST_CHECK(js.translateEvent(FL_PUSH) == NULL);

    js.disable(&window, noHandler, NULL);
}

BOOST_AUTO_TEST_CASE(shouldDeliverOnlyToTheFocusedWindowWhenAsked) {
    Fifo fifo;
    Scene scene;
    SoFlRenderArea * area = new SoFlRenderArea;
    area->setSceneGraph(scene.root);
    SoFlLinuxJoystick * js = new SoFlLinuxJoystick;
    area->registerDevice(js);
    BOOST_REQUIRE(fifo.openWriter());

    js->setFocusToWindow(TRUE);
    BOOST_CHECK(js->isFocusToWindow());
    Fl::focus(nullptr);
    fifo.send(JS_EVENT_AXIS, 0, 1000);
    processEvents(5, 0.025);
    BOOST_CHECK_EQUAL(scene.motions, 0);

    Fl::focus(area->getGLWidget());
    BOOST_REQUIRE(Fl::focus() == area->getGLWidget());
    fifo.send(JS_EVENT_AXIS, 0, 2000);
    BOOST_CHECK(waitFor([&scene] { return scene.motions >= 1; }));
    BOOST_CHECK_EQUAL(scene.motions, 1);

    Fl::focus(nullptr);
    area->unregisterDevice(js);
    delete js;
    fifo.closeWriter();
    delete area;
}

// The device closes at the end of file (the joystick unplugged): FLTK does
// not call it again and again for a dead descriptor.
BOOST_AUTO_TEST_CASE(shouldCloseTheDeviceAtEndOfFile) {
    Fifo fifo;
    Fl_Window window(10, 10);
    window.end();
    SoFlLinuxJoystick js;
    js.enable(&window, noHandler, NULL);
    BOOST_REQUIRE(fifo.openWriter());
    fifo.closeWriter();
    processEvents(5, 0.025);
    // no reader is left
    const int writer = ::open(fifo.path.c_str(), O_WRONLY | O_NONBLOCK);
    const int error = errno;
    BOOST_CHECK_EQUAL(writer, -1);
    BOOST_CHECK_EQUAL(error, ENXIO);
    if (writer >= 0) ::close(writer);
    js.disable(&window, NULL, NULL);
}

// SoFlRenderArea::afterRealizeHook() registers a joystick when the device
// exists.
BOOST_AUTO_TEST_CASE(shouldRegisterItselfWhenTheRenderAreaIsRealized) {
    Fifo fifo;
    Scene scene;
    SoFlRenderArea * area = new SoFlRenderArea;
    area->setSceneGraph(scene.root);
    area->show();
    // the open succeeds once the render area has opened the device
    BOOST_REQUIRE(fifo.openWriter());
    fifo.send(JS_EVENT_AXIS, 1, 3000);
    BOOST_CHECK(waitFor([&scene] { return scene.motions >= 1; }));
    BOOST_CHECK_EQUAL(scene.motions, 1);
    // the render area deletes the device, the reader goes first
    delete area;
    fifo.closeWriter();
}

BOOST_AUTO_TEST_SUITE_END()
