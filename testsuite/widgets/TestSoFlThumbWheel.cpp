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

#include <Inventor/Fl/SoFl.h>
#define protected public
#define private public
#include <Inventor/Fl/viewers/SoFlFullViewer.h>
#include <Inventor/Fl/widgets/SoFlThumbWheel.h>
#undef protected
#undef private
#include <FL/Fl_Window.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Group.H>

namespace
{
    constexpr int THUMBWHEEL_WIDTH = 122;
    constexpr int THUMBWHEEL_HEIGHT = 24;
    constexpr int THUMBWHEEL_PIXMAP_WIDTH = 116;
    constexpr int THUMBWHEEL_PIXMAP_HEIGHT = 12;
    constexpr int WINDOW_WIDTH = 100;
    constexpr int WINDOW_HEIGHT = 100;


}

BOOST_AUTO_TEST_SUITE(TestSoFlThumbWheel)

BOOST_AUTO_TEST_CASE(shouldInitializeTheWheels) {
    auto window = new Fl_Window(WINDOW_WIDTH, WINDOW_HEIGHT,
        "shouldInitializeTheWheels");

    auto viewer =
        new SoFlFullViewer(window,
                           "Test Wheels",
                           FALSE,
                           SoFlFullViewer::BUILD_NONE,
                           SoFlViewer::BROWSER,
                           FALSE);

    viewer->rightWheel = nullptr;
    viewer->leftWheel = nullptr;
    viewer->bottomWheel = nullptr;

    // Test Right Trim
    viewer->buildRightTrim(window);
    BOOST_CHECK(viewer->rightWheel != nullptr);
    BOOST_CHECK(viewer->rightWheelVal == dynamic_cast<SoFlThumbWheel*>(viewer->rightWheel)->value());
    BOOST_CHECK(viewer->leftWheel == nullptr);
    BOOST_CHECK(viewer->bottomWheel == nullptr);

    viewer->rightWheel = nullptr;
    viewer->leftWheel = nullptr;
    viewer->bottomWheel = nullptr;

    // Test Left Trim
    viewer->buildLeftTrim(window);
    BOOST_CHECK(viewer->leftWheel != nullptr);
    BOOST_CHECK(viewer->leftWheelVal == dynamic_cast<SoFlThumbWheel*>(viewer->leftWheel)->value());
    BOOST_CHECK(viewer->rightWheel == nullptr);
    BOOST_CHECK(viewer->bottomWheel == nullptr);

    viewer->rightWheel = nullptr;
    viewer->leftWheel = nullptr;
    viewer->bottomWheel = nullptr;

    // Test Bottom Trim
    viewer->buildBottomTrim(window);
    BOOST_CHECK(viewer->bottomWheel != nullptr);
    BOOST_CHECK(viewer->bottomWheelVal == dynamic_cast<SoFlThumbWheel*>(viewer->bottomWheel)->value());
    BOOST_CHECK(viewer->rightWheel == nullptr);
    BOOST_CHECK(viewer->leftWheel == nullptr);

    delete viewer;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldHaveTheSizeOfAHorizontalWheel)
{
    auto window = new Fl_Window(WINDOW_WIDTH, WINDOW_HEIGHT,
        "test_wheels_size");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Horizontal, SbVec2s(10,10));
    BOOST_CHECK(wheel->sizeHint() == SbVec2s(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT));
    delete wheel;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldHaveTheSizeOfAVerticalWheel)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT, "test_wheels_size");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Vertical, SbVec2s(10,10));
    BOOST_CHECK(wheel->sizeHint() == SbVec2s(THUMBWHEEL_HEIGHT, THUMBWHEEL_WIDTH ));
    delete wheel;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldGetThePositionOfAVerticalWheel)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT, "test_wheels_size");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Vertical, SbVec2s(10,10));
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH,THUMBWHEEL_PIXMAP_HEIGHT);
    BOOST_CHECK(wheel->numPixmaps > 0);
    BOOST_CHECK(wheel->pixmaps != nullptr);
    BOOST_CHECK(wheel->fl_images != nullptr);
    auto rgb_image = wheel->fl_images[0];
    BOOST_CHECK(rgb_image != nullptr);
    auto position = wheel->getPosition(rgb_image);
    BOOST_TEST_MESSAGE("wheel->getPosition: " << position[0]<<','<<position[1]);
    BOOST_CHECK(position == SbVec2s(6, 3 ));
    delete wheel;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldGetThePositionOfAHorizontalWheel)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT, "test_wheels_size");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Horizontal, SbVec2s(10,10));
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH,THUMBWHEEL_PIXMAP_HEIGHT);
    BOOST_CHECK(wheel->numPixmaps > 0);
    BOOST_CHECK(wheel->pixmaps != nullptr);
    BOOST_CHECK(wheel->fl_images != nullptr);
    int a_pixmap = 0;
    auto rgb_image = wheel->fl_images[0];
    BOOST_CHECK(rgb_image != nullptr);
    auto position = wheel->getPosition(rgb_image);
    BOOST_TEST_MESSAGE("wheel->getPosition: " << position[0]<<','<<position[1]);
    BOOST_CHECK(position == SbVec2s(3, 6 ));
    delete wheel;
    delete window;
}



namespace
{
    // The value of wheel after a mouse wheel step (dx, dy) over it.
    float valueAfterScroll(SoFlThumbWheel::Orientation orientation, int dx, int dy)
    {
        auto wheel = new SoFlThumbWheel(orientation, SbVec2s(0, 0));
        Fl::e_dx = dx;
        Fl::e_dy = dy;
        wheel->handle(FL_MOUSEWHEEL);
        Fl::e_dx = Fl::e_dy = 0;
        const float value = wheel->value();
        delete wheel;
        return value;
    }
}

// A common mouse has only the vertical scroll: it turns the horizontal
// wheels too (RotY of the examiner viewer), up increasing the value.
BOOST_AUTO_TEST_CASE(shouldTurnEveryWheelWithTheVerticalScroll)
{
    BOOST_CHECK_GT(valueAfterScroll(SoFlThumbWheel::Vertical, 0, -1), 0.0f);
    BOOST_CHECK_LT(valueAfterScroll(SoFlThumbWheel::Vertical, 0, 1), 0.0f);
    BOOST_CHECK_GT(valueAfterScroll(SoFlThumbWheel::Horizontal, 0, -1), 0.0f);
    BOOST_CHECK_LT(valueAfterScroll(SoFlThumbWheel::Horizontal, 0, 1), 0.0f);
}

// The horizontal scroll turns a horizontal wheel, right increasing it, and
// wins over the vertical scroll.
BOOST_AUTO_TEST_CASE(shouldTurnOnlyHorizontalWheelsWithTheHorizontalScroll)
{
    BOOST_CHECK_GT(valueAfterScroll(SoFlThumbWheel::Horizontal, 1, 0), 0.0f);
    BOOST_CHECK_LT(valueAfterScroll(SoFlThumbWheel::Horizontal, -1, 0), 0.0f);
    BOOST_CHECK_GT(valueAfterScroll(SoFlThumbWheel::Horizontal, 1, 1), 0.0f);
}
BOOST_AUTO_TEST_CASE(shouldDrawOpaqueGrayPixels)
{
    // FLTK reads RGBA bytes: the wheel bitmap must be gray (R == G == B)
    // and opaque, otherwise the wheel is drawn with a wrong color.
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT, "test_wheels_colors");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Horizontal, SbVec2s(0,0));
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH, THUMBWHEEL_PIXMAP_HEIGHT);
    BOOST_REQUIRE(wheel->numPixmaps > 0);
    const Fl_RGB_Image* image = wheel->fl_images[0];
    BOOST_REQUIRE(image != nullptr);
    BOOST_CHECK_EQUAL(image->d(), 4);
    const unsigned char* data = image->array;
    const int npixels = image->w() * image->h();
    int wrong = 0;
    bool anylight = false;
    for (int i = 0; i < npixels; i++) {
        const unsigned char* px = data + i * 4;
        if (px[0] != px[1] || px[1] != px[2] || px[3] != 255) wrong++;
        if (px[0] > 128) anylight = true;
    }
    BOOST_CHECK_EQUAL(wrong, 0);
    BOOST_CHECK(anylight);
    delete wheel;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldRebuildThePixmapsWhenTheOrientationChanges)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT, "test_wheels_orientation");
    auto wheel = new SoFlThumbWheel(SbVec2s(0,0));
    BOOST_CHECK(wheel->orientation() == SoFlThumbWheel::Horizontal);
    BOOST_CHECK(wheel->sizeHint() == SbVec2s(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT));
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH, THUMBWHEEL_PIXMAP_HEIGHT);
    BOOST_REQUIRE(wheel->fl_images != nullptr);
    BOOST_CHECK_EQUAL(wheel->fl_images[0]->w(), THUMBWHEEL_PIXMAP_WIDTH);
    wheel->setOrientation(SoFlThumbWheel::Vertical);
    BOOST_CHECK(wheel->fl_images == nullptr);
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH, THUMBWHEEL_PIXMAP_HEIGHT);
    BOOST_REQUIRE(wheel->fl_images != nullptr);
    BOOST_CHECK_EQUAL(wheel->fl_images[0]->h(), THUMBWHEEL_PIXMAP_WIDTH);
    delete wheel;
    delete window;
}

BOOST_AUTO_TEST_CASE(shouldKeepValueAndBoundaryHandling)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT, "test_wheels_value");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Horizontal, SbVec2s(0,0));
    wheel->setValue(1.5f);
    BOOST_CHECK_EQUAL(wheel->value(), 1.5f);
    for (auto h : {SoFlThumbWheel::CLAMP, SoFlThumbWheel::MODULATE, SoFlThumbWheel::ACCUMULATE}) {
        wheel->setRangeBoundaryHandling(h);
        BOOST_CHECK(wheel->getRangeBoundaryHandling() == h);
    }
    wheel->setEnabled(false);
    BOOST_CHECK(!wheel->isEnabled());
    wheel->setEnabled(true);
    BOOST_CHECK(wheel->isEnabled());
    delete wheel;
    delete window;
}


// The mouse wheel over a wheel must behave as a drag: a press, a move and
// a release on the bound SoFlFullViewer callbacks, with the value changed
// towards the scrolling direction. Sent as FL_MOUSEWHEEL through handle().
BOOST_AUTO_TEST_CASE(shouldTurnWithTheMouseWheel)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT,
                                "test_wheels_mouse_wheel");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Vertical, SbVec2s(0,0));
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH, THUMBWHEEL_PIXMAP_HEIGHT);

    const float start = wheel->value();
    const float delta = 0.5f;

    // Deliver FL_MOUSEWHEEL through the widget's own event handling: this
    // is the path a real mouse wheel takes through the FLTK event loop.
    Fl::e_dy = 1;                      // one step: wheel scrolled down
    const int handled = wheel->handle(FL_MOUSEWHEEL);
    BOOST_CHECK(handled != 0);         // the wheel claims the event

    // The value must have changed, in the direction of the scroll (down:
    // value decreases, as a drag of a few pixels towards the middle).
    const float after_down = wheel->value();
    BOOST_CHECK(after_down != start);
    BOOST_CHECK_LT(after_down, start);

    // Scrolling up moves the value back up.
    Fl::e_dy = -1;
    BOOST_CHECK(wheel->handle(FL_MOUSEWHEEL) != 0);
    const float after_up = wheel->value();
    BOOST_CHECK_GT(after_up, after_down);

    // A zero-length scroll (dy == 0) is a no-op for the value.
    const float before_zero = wheel->value();
    Fl::e_dy = 0;
    BOOST_CHECK(wheel->handle(FL_MOUSEWHEEL) != 0);   // consumed, nothing happens
    BOOST_CHECK_EQUAL(wheel->value(), before_zero);

    (void)delta;
    delete wheel;
    delete window;
}

// The horizontal wheel follows the horizontal wheel deltas.
BOOST_AUTO_TEST_CASE(shouldTurnWithTheHorizontalMouseWheel)
{
    auto window = new Fl_Window(THUMBWHEEL_WIDTH, THUMBWHEEL_HEIGHT,
                                "test_wheels_mouse_wheel_h");
    auto wheel = new SoFlThumbWheel(SoFlThumbWheel::Horizontal, SbVec2s(0,0));
    wheel->initWheel(THUMBWHEEL_PIXMAP_WIDTH, THUMBWHEEL_PIXMAP_HEIGHT);

    const float start = wheel->value();
    Fl::e_dx = 1;   // horizontal delta: value increases (drag to the right)
    BOOST_CHECK(wheel->handle(FL_MOUSEWHEEL) != 0);
    BOOST_CHECK_GT(wheel->value(), start);

    // While dragging (state != Idle) a wheel event is ignored.
    Fl::e_dy = 1;
    wheel->handle(FL_PUSH);            // enters Dragging
    const float dragging_value = wheel->value();
    BOOST_CHECK(wheel->handle(FL_MOUSEWHEEL) != 0); // consumed but no-op
    BOOST_CHECK_EQUAL(wheel->value(), dragging_value);
    wheel->handle(FL_RELEASE);         // back to Idle

    delete wheel;
    delete window;
}

BOOST_AUTO_TEST_SUITE_END()
