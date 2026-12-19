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


// Regression tests for the translation of FLTK events into Coin events.
// FLTK keeps the data of the current event in public static members of
// class Fl (Fl::e_*): the tests set them as the event loop would.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "config.h" // HAVE_SOMOUSEBUTTONEVENT_BUTTON5

#include <Inventor/Fl/devices/SoFlKeyboard.h>
#include <Inventor/Fl/devices/SoFlInputFocus.h>
#include <Inventor/Fl/devices/SoFlMouse.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/events/SoMouseButtonEvent.h>
#include <Inventor/events/SoLocation2Event.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

#include <cstring>
#include <vector>

BOOST_AUTO_TEST_SUITE(TestSoFlDevices)

namespace {
    char eventtext[8];

    // Sets the FLTK event data for a key event.
    void
    setKey(int keysym, const char * text, int state = 0)
    {
        Fl::e_keysym = keysym;
        std::strncpy(eventtext, text ? text : "", sizeof(eventtext) - 1);
        Fl::e_text = eventtext;
        Fl::e_length = static_cast<int>(std::strlen(eventtext));
        Fl::e_state = state;
    }

    void
    setMouse(int x, int y, int button = 0, int state = 0)
    {
        Fl::e_x = x;
        Fl::e_y = y;
        Fl::e_keysym = button ? FL_Button + button : 0;
        Fl::e_state = state;
        Fl::e_dy = 0;
    }

    const SoMouseButtonEvent *
    asButton(const SoEvent * ev)
    {
        if (!ev || !ev->isOfType(SoMouseButtonEvent::getClassTypeId())) return nullptr;
        return static_cast<const SoMouseButtonEvent *>(ev);
    }
}

BOOST_AUTO_TEST_CASE(shouldTranslateLetters) {
    SoFlKeyboard keyboard;
    keyboard.setWindowSize(SbVec2s(100, 100));

    setKey('s', "s");
    const SoEvent * ev = keyboard.translateEvent(FL_KEYDOWN);
    BOOST_REQUIRE(ev != nullptr);
    BOOST_REQUIRE(ev->isOfType(SoKeyboardEvent::getClassTypeId()));
    const auto * kev = static_cast<const SoKeyboardEvent *>(ev);
    BOOST_CHECK(kev->getKey() == SoKeyboardEvent::S);
    BOOST_CHECK(kev->getState() == SoButtonEvent::DOWN);
    BOOST_CHECK_EQUAL(kev->getPrintableCharacter(), 's');

    // FLTK reports the key symbol in lower case and the text with shift.
    setKey('s', "S", FL_SHIFT);
    kev = static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(FL_KEYDOWN));
    BOOST_REQUIRE(kev != nullptr);
    BOOST_CHECK(kev->wasShiftDown());
    BOOST_CHECK_EQUAL(kev->getPrintableCharacter(), 'S');

    setKey('s', "");
    kev = static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(FL_KEYUP));
    BOOST_REQUIRE(kev != nullptr);
    BOOST_CHECK(kev->getState() == SoButtonEvent::UP);
}

BOOST_AUTO_TEST_CASE(shouldTranslateDigitsPunctuationAndKeypad) {
    SoFlKeyboard keyboard;
    keyboard.setWindowSize(SbVec2s(100, 100));

    struct { int fl; SoKeyboardEvent::Key so; } keys[] = {
        { '7', SoKeyboardEvent::NUMBER_7 },
        { ' ', SoKeyboardEvent::SPACE },
        { ',', SoKeyboardEvent::COMMA },
        { '/', SoKeyboardEvent::SLASH },
        { FL_KP + '5', SoKeyboardEvent::PAD_5 },
        { FL_KP + '+', SoKeyboardEvent::PAD_ADD },
        { FL_Left, SoKeyboardEvent::LEFT_ARROW },
        { FL_Escape, SoKeyboardEvent::ESCAPE },
        { FL_F + 5, SoKeyboardEvent::F5 },
        { FL_Caps_Lock, SoKeyboardEvent::CAPS_LOCK },
    };
    for (const auto & key : keys) {
        setKey(key.fl, "");
        const auto * kev =
            static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(FL_KEYDOWN));
        BOOST_REQUIRE_MESSAGE(kev != nullptr, "no event for key code " << key.fl);
        BOOST_CHECK_MESSAGE(kev->getKey() == key.so, "wrong key for key code " << key.fl);
    }
    setKey(FL_Escape, "\033");
    const auto * kev =
        static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(FL_KEYDOWN));
    BOOST_REQUIRE(kev != nullptr);
    BOOST_CHECK_EQUAL(kev->getPrintableCharacter(), 0);
}

BOOST_AUTO_TEST_CASE(shouldIgnoreNonKeyEvents) {
    SoFlKeyboard keyboard;
    setKey('a', "a");
    BOOST_CHECK(keyboard.translateEvent(FL_PUSH) == nullptr);
    setKey(0, "");
    BOOST_CHECK(keyboard.translateEvent(FL_KEYDOWN) == nullptr);
}

BOOST_AUTO_TEST_CASE(shouldHonourTheKeyboardEventMask) {
    SoFlKeyboard pressonly(SoFlKeyboard::KEY_PRESS);
    setKey('a', "a");
    BOOST_CHECK(pressonly.translateEvent(FL_KEYDOWN) != nullptr);
    BOOST_CHECK(pressonly.translateEvent(FL_KEYUP) == nullptr);
}

// FLTK gives the position of the pointer also with key events.
BOOST_AUTO_TEST_CASE(shouldTakeTheKeyPositionFromTheEvent) {
    SoFlKeyboard keyboard;
    keyboard.setWindowSize(SbVec2s(100, 100));
    setMouse(30, 40);
    setKey('a', "a");
    const SoEvent * ev = keyboard.translateEvent(FL_KEYDOWN);
    BOOST_REQUIRE(ev != nullptr);
    BOOST_CHECK_EQUAL(ev->getPosition()[0], 30);
    BOOST_CHECK_EQUAL(ev->getPosition()[1], 100 - 40 - 1);
}

BOOST_AUTO_TEST_CASE(shouldTranslateMouseButtons) {
    SoFlMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));

    setMouse(10, 10, FL_MIDDLE_MOUSE);
    const SoMouseButtonEvent * bev = asButton(mouse.translateEvent(FL_PUSH));
    BOOST_REQUIRE(bev != nullptr);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON3);
    BOOST_CHECK(bev->getState() == SoButtonEvent::DOWN);

    setMouse(10, 10, FL_LEFT_MOUSE, FL_CTRL);
    bev = asButton(mouse.translateEvent(FL_PUSH));
    BOOST_REQUIRE(bev != nullptr);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON1);
    BOOST_CHECK(bev->wasCtrlDown());

    setMouse(10, 10, FL_RIGHT_MOUSE);
    bev = asButton(mouse.translateEvent(FL_RELEASE));
    BOOST_REQUIRE(bev != nullptr);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON2);
    BOOST_CHECK(bev->getState() == SoButtonEvent::UP);
}

BOOST_AUTO_TEST_CASE(shouldTranslateMotionAndPosition) {
    SoFlMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));

    setMouse(10, 20);
    const SoEvent * ev = mouse.translateEvent(FL_MOVE);
    BOOST_REQUIRE(ev != nullptr);
    BOOST_CHECK(ev->isOfType(SoLocation2Event::getClassTypeId()));
    // Coin's origin is the lower left corner
    BOOST_CHECK_EQUAL(ev->getPosition()[0], 10);
    BOOST_CHECK_EQUAL(ev->getPosition()[1], 100 - 20 - 1);

    setMouse(15, 25, FL_LEFT_MOUSE);
    ev = mouse.translateEvent(FL_DRAG);
    BOOST_REQUIRE(ev != nullptr);
    BOOST_CHECK(ev->isOfType(SoLocation2Event::getClassTypeId()));

    // without POINTER_MOTION only the drag is reported
    SoFlMouse buttonsonly(SoFlMouse::BUTTON_PRESS | SoFlMouse::BUTTON_MOTION);
    BOOST_CHECK(buttonsonly.translateEvent(FL_MOVE) == nullptr);
    BOOST_CHECK(buttonsonly.translateEvent(FL_DRAG) != nullptr);
    BOOST_CHECK(buttonsonly.translateEvent(FL_RELEASE) == nullptr);
}

#ifdef HAVE_SOMOUSEBUTTONEVENT_BUTTON5
BOOST_AUTO_TEST_CASE(shouldTranslateOnlyVerticalWheel) {
    SoFlMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));

    setMouse(10, 10);
    Fl::e_dy = -1;
    const SoMouseButtonEvent * bev = asButton(mouse.translateEvent(FL_MOUSEWHEEL));
    BOOST_REQUIRE(bev != nullptr);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON4);

    Fl::e_dy = 1;
    bev = asButton(mouse.translateEvent(FL_MOUSEWHEEL));
    BOOST_REQUIRE(bev != nullptr);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON5);

    // horizontal wheel: dx only
    Fl::e_dy = 0;
    BOOST_CHECK(mouse.translateEvent(FL_MOUSEWHEEL) == nullptr);
}
#endif // HAVE_SOMOUSEBUTTONEVENT_BUTTON5

// A device made by the application dispatches the events to the handlers
// registered with addEventHandler() through invokeHandlers(), which was
// declared but not defined (the subclass did not link).
namespace {
    class MyDevice : public SoFlDevice {
    public:
        void enable(Fl_Window * w, SoFlEventHandler * h, void * c) override {
            this->addEventHandler(w, h, c);
            this->lasthandler = h;
            this->lastclosure = c;
        }
        // handler NULL: the last registration (SoFlRenderArea::unregisterDevice())
        void disable(Fl_Window * w, SoFlEventHandler * h, void * c) override {
            if (h == nullptr) {
                h = this->lasthandler;
                c = this->lastclosure;
            }
            this->removeEventHandler(w, h, c);
        }
        const SoEvent * translateEvent(int) override { return nullptr; }
        void dispatch(int event) { this->invokeHandlers(event); }
    private:
        SoFlEventHandler * lasthandler = nullptr;
        void * lastclosure = nullptr;
    };

    std::vector<int> received;
    Fl_Window * receivedwindow = nullptr;

    void
    handler(Fl_Window * w, void * closure, int event, bool *)
    {
        received.push_back(event + *static_cast<int *>(closure));
        receivedwindow = w;
    }
}

// Coin has no focus event: entering or leaving a window gives no event to
// the scene, whatever the mask.
BOOST_AUTO_TEST_CASE(shouldGiveNoEventForFocusChanges) {
    SoFlInputFocus focus;
    BOOST_CHECK(focus.isOfType(SoFlDevice::getClassTypeId()));
    Fl_Window window(10, 10);
    focus.enable(&window, NULL, NULL);
    BOOST_CHECK(focus.translateEvent(FL_ENTER) == NULL);
    BOOST_CHECK(focus.translateEvent(FL_LEAVE) == NULL);
    focus.disable(&window, NULL, NULL);
}

BOOST_AUTO_TEST_CASE(shouldInvokeTheRegisteredHandlers) {
    Fl_Window window(10, 10);
    window.end();
    MyDevice device;
    int first = 0, second = 1000;
    device.enable(&window, handler, &first);
    device.enable(&window, handler, &second);
    device.dispatch(FL_PUSH);
    BOOST_REQUIRE_EQUAL(received.size(), 2u);
    BOOST_CHECK_EQUAL(received[0], FL_PUSH);
    BOOST_CHECK_EQUAL(received[1], FL_PUSH + 1000);
    BOOST_CHECK(receivedwindow == &window);

    device.disable(&window, handler, &second);
    received.clear();
    device.dispatch(FL_RELEASE);
    BOOST_REQUIRE_EQUAL(received.size(), 1u);
    BOOST_CHECK_EQUAL(received[0], FL_RELEASE);
    device.disable(&window, handler, &first);
}

// The render area registers its devices with itself (a SoFlGLWidget) as
// closure: an event dispatched by a device reaches the event callback of
// the render area.
namespace {
    SbBool
    storeEvent(void * closure, int event)
    {
        *static_cast<int *>(closure) = event;
        return TRUE;
    }
}

BOOST_AUTO_TEST_CASE(shouldDeliverDeviceEventsToTheRenderArea) {
    SoFlRenderArea * area = new SoFlRenderArea;
    int got = 0;
    area->setEventCallback(storeEvent, &got);
    MyDevice device;
    area->registerDevice(&device);
    device.dispatch(0x10002);
    BOOST_CHECK_EQUAL(got, 0x10002);
    // the device is on the stack: the render area deletes the devices
    // still registered
    area->unregisterDevice(&device);
    delete area;
}

BOOST_AUTO_TEST_SUITE_END()
