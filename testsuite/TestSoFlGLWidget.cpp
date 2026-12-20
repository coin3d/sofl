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

// The GL widget as a subclass of the application sees it: building, the
// OpenGL modes (only those the driver supports are kept), the size in
// pixels, the border and the overlay planes (not supported).

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/SoFlGLWidget.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "Inventor/Fl/SoFlRenderArea.h"

#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoCallback.h>
#include <Inventor/nodes/SoSeparator.h>

#include <FL/Fl.H>
#include <FL/Fl_Gl_Window.H>
#include <FL/Fl_Window.H>

#include "TestHold.h"
#include "TestWidgets.h"

#include <cmath>
#include <cstdlib>

// SoFl is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoFlGLWidget)

namespace {

    using testwidgets::processEvents;

    // gives the tests access to the protected parts
    class GLWidget : public SoFlGLWidget {
    public:
        explicit GLWidget(SbBool build)
            : SoFlGLWidget(NULL, "TestGLWidget", TRUE,
                           SO_GL_RGB | SO_GL_DOUBLE | SO_GL_ZBUFFER, build) {}
        void build() { this->setBaseWidget(this->buildWidget(this->getParentWidget())); }
        Fl_Gl_Window * area() const { return dynamic_cast<Fl_Gl_Window *>(this->getGLWidget()); }
        int redraws = 0;

        using SoFlGLWidget::setGLSize;
        using SoFlGLWidget::getGLSize;
        using SoFlGLWidget::getGLAspectRatio;
        using SoFlGLWidget::buildWidget;
        using SoFlGLWidget::glScheduleRedraw;
        using SoFlGLWidget::isRGBMode;
        using SoFlGLWidget::glLockOverlay;
        using SoFlGLWidget::glUnlockOverlay;
        using SoFlGLWidget::redrawOverlay;
        using SoFlGLWidget::initOverlayGraphic;
        using SoFlGLWidget::processEvent;

    protected:
        void redraw() override { ++this->redraws; }
    };

    // runs the event loop until done() (2 s at most)
    template <class Done>
    bool
    waitFor(Done done) {
        for (int i = 0; i < 80 && !done(); i++) processEvents(1, 0.025);
        return done();
    }

    // shows w and runs the event loop until it has drawn (2 s at most)
    bool
    showAndDraw(GLWidget & w) {
        w.show();
        return waitFor([&w] { return w.redraws > 0; });
    }

    // the mode of the GL window of a shown widget
    int
    modeOf(const GLWidget & w) {
        return w.area()->mode();
    }
}

BOOST_AUTO_TEST_CASE(shouldBuildAndDrawASubclass) {
    GLWidget w(TRUE);
    BOOST_REQUIRE(showAndDraw(w));
    holdForInspection();

    BOOST_CHECK(w.getGLWidget() != NULL);
    BOOST_CHECK(w.getNormalWidget() == w.getGLWidget());
    BOOST_CHECK(w.hasNormalGLArea());
    BOOST_CHECK(w.isRGBMode());
    // only the render area schedules redraws
    BOOST_CHECK(w.glScheduleRedraw() == FALSE);

    // the GL widget itself does nothing with the events
    const int redraws = w.redraws;
    w.processEvent(FL_PUSH);
    BOOST_CHECK_EQUAL(w.redraws, redraws);
}

BOOST_AUTO_TEST_CASE(shouldHaveNoOverlay) {
    GLWidget w(TRUE);
    BOOST_REQUIRE(showAndDraw(w));

    w.setOverlayRender(TRUE);
    BOOST_CHECK(!w.isOverlayRender());
    BOOST_CHECK(w.getOverlayWidget() == NULL);
    BOOST_CHECK(!w.hasOverlayGLArea());
    BOOST_CHECK_EQUAL(w.getOverlayTransparentPixel(), 0ul);

    const int redraws = w.redraws;
    w.glLockOverlay();
    w.glUnlockOverlay();
    w.redrawOverlay();
    w.initOverlayGraphic();
    BOOST_CHECK_EQUAL(w.redraws, redraws);
}

BOOST_AUTO_TEST_CASE(shouldSizeTheGLAreaInPixels) {
    {
        GLWidget u(FALSE);
        BOOST_CHECK_EQUAL(u.getGLAspectRatio(), 1.0f);
        u.setGLSize(SbVec2s(120, 60));
        BOOST_CHECK(u.getGLSize() == SbVec2s(120, 60));
    }

    GLWidget w(TRUE);
    BOOST_REQUIRE(showAndDraw(w));
    w.setGLSize(SbVec2s(200, 100));
    processEvents();
    const float scale = SoFlInternal::pixelsPerUnit(w.area());
    BOOST_CHECK_EQUAL(w.area()->w(), static_cast<int>(200 / scale + 0.5f));
    BOOST_CHECK_EQUAL(w.area()->h(), static_cast<int>(100 / scale + 0.5f));
    // rounding at fractional scale factors
    BOOST_CHECK_LE(std::abs(w.getGLSize()[0] - 200), 1);
    BOOST_CHECK_LE(std::abs(w.getGLSize()[1] - 100), 1);
    BOOST_CHECK_LE(std::fabs(w.getGLAspectRatio() - 2.0f), 0.03f);
}

BOOST_AUTO_TEST_CASE(shouldDrawTheBorder) {
    {
        GLWidget w(TRUE);
        w.setBorder(TRUE);
        BOOST_CHECK(w.isBorder());
        BOOST_CHECK_EQUAL(w.area()->box(), FL_DOWN_FRAME);
        w.setBorder(FALSE);
        BOOST_CHECK(!w.isBorder());
        BOOST_CHECK_EQUAL(w.area()->box(), FL_NO_BOX);
    }

    // a border requested before the GL area is built
    GLWidget u(FALSE);
    u.setBorder(TRUE);
    u.build();
    BOOST_REQUIRE(u.area() != NULL);
    BOOST_CHECK_EQUAL(u.area()->box(), FL_DOWN_FRAME);
}

BOOST_AUTO_TEST_CASE(shouldKeepOnlyTheModesTheDriverSupports) {
    GLWidget w(TRUE);
    BOOST_REQUIRE(showAndDraw(w));

    struct Mode {
        const char * name;
        void (SoFlGLWidget::*set)(const SbBool);
        SbBool (SoFlGLWidget::*get)() const;
        int bit;
    };
    const Mode modes[] = {
        { "stereo", &SoFlGLWidget::setQuadBufferStereo, &SoFlGLWidget::isQuadBufferStereo, FL_STEREO },
        { "accumulation", &SoFlGLWidget::setAccumulationBuffer, &SoFlGLWidget::getAccumulationBuffer, FL_ACCUM },
        { "stencil", &SoFlGLWidget::setStencilBuffer, &SoFlGLWidget::getStencilBuffer, FL_STENCIL },
        { "alpha", &SoFlGLWidget::setAlphaChannel, &SoFlGLWidget::getAlphaChannel, FL_ALPHA },
    };
    for (const Mode & mode : modes) {
        const bool expected = Fl_Gl_Window::can_do(modeOf(w) | mode.bit) != 0;
        BOOST_TEST_MESSAGE(mode.name << (expected ? ": supported" : ": not supported"));
        (w.*mode.set)(TRUE);
        processEvents();
        BOOST_CHECK_MESSAGE(((w.*mode.get)() != FALSE) == expected, mode.name);
        BOOST_CHECK_MESSAGE(((modeOf(w) & mode.bit) != 0) == expected, mode.name);
        (w.*mode.set)(FALSE);
        processEvents();
        BOOST_CHECK_MESSAGE(!(w.*mode.get)(), mode.name);
        BOOST_CHECK_MESSAGE(!(modeOf(w) & mode.bit), mode.name);
    }

    // double buffer
    {
        const bool expected = Fl_Gl_Window::can_do(modeOf(w) & ~FL_DOUBLE) != 0;
        w.setDoubleBuffer(FALSE);
        processEvents();
        BOOST_CHECK_EQUAL(w.isDoubleBuffer() != FALSE, !expected);
        const int redraws = w.redraws;
        const int before = modeOf(w);
        w.setDoubleBuffer(TRUE);
        BOOST_CHECK(w.isDoubleBuffer());
        // the new mode is applied to the GL window, which is drawn again
        if (modeOf(w) != before)
            BOOST_CHECK(waitFor([&] { return w.redraws > redraws; }));
    }

    // sample buffers: FLTK cannot choose the number of samples
    {
        const bool expected = Fl_Gl_Window::can_do(modeOf(w) | FL_MULTISAMPLE) != 0;
        w.setSampleBuffers(4);
        processEvents();
        BOOST_CHECK_EQUAL(w.getSampleBuffers(), expected ? 4 : 0);
        w.setSampleBuffers(1);
        processEvents();
        BOOST_CHECK_EQUAL(w.getSampleBuffers(), 0);
        w.setSampleBuffers(0);
        BOOST_CHECK_EQUAL(w.getSampleBuffers(), 0);
    }
}

BOOST_AUTO_TEST_CASE(shouldDropUnsupportedModesBeforeBuilding) {
    GLWidget u(FALSE);
    u.setQuadBufferStereo(TRUE);
    u.setAccumulationBuffer(TRUE);
    // the requests are kept until the GL area is built
    BOOST_CHECK(u.isQuadBufferStereo() && u.getAccumulationBuffer());

    const bool both =
        Fl_Gl_Window::can_do(FL_RGB8 | FL_DOUBLE | FL_DEPTH | FL_STEREO | FL_ACCUM) != 0;
    u.build();
    BOOST_REQUIRE(u.area() != NULL);
    const int mode = modeOf(u);
    BOOST_CHECK_EQUAL(u.isQuadBufferStereo() != FALSE, (mode & FL_STEREO) != 0);
    BOOST_CHECK_EQUAL(u.getAccumulationBuffer() != FALSE, (mode & FL_ACCUM) != 0);
    if (both)
        BOOST_CHECK(u.isQuadBufferStereo() && u.getAccumulationBuffer());
    else
        BOOST_CHECK(Fl_Gl_Window::can_do(mode));
}

BOOST_AUTO_TEST_CASE(shouldReuseTheGLAreaWhenBuiltAgain) {
    GLWidget w(TRUE);
    Fl_Widget * first = w.getGLWidget();
    BOOST_REQUIRE(first != NULL);
    BOOST_CHECK(w.buildWidget(w.getParentWidget()) == first);
    BOOST_CHECK(w.getGLWidget() == first);
}

namespace {
    void
    countRender(void * closure, SoAction * action)
    {
        if (action->isOfType(SoGLRenderAction::getClassTypeId()))
            ++*static_cast<int *>(closure);
    }
}

// single buffer: the render area flushes instead of swapping
BOOST_AUTO_TEST_CASE(shouldRenderInSingleBufferMode) {
    int count = 0;
    SoSeparator * root = new SoSeparator;
    root->ref();
    SoCallback * callback = new SoCallback;
    callback->setCallback(countRender, &count);
    root->addChild(callback);

    SoFlRenderArea * area = new SoFlRenderArea;
    area->setSceneGraph(root);
    area->setDoubleBuffer(FALSE);
    if (area->isDoubleBuffer()) {
        BOOST_TEST_MESSAGE("the OpenGL driver has no single buffer visual");
    }
    else {
        area->show();
        BOOST_CHECK(waitFor([&count] { return count > 0; }));
        const int drawn = count;
        area->scheduleRedraw();
        BOOST_CHECK(waitFor([&] { return count > drawn; }));
    }
    delete area;
    root->unref();
}

// Kept for the API: the render area renders and flushes instead of
// swapping (FLTK swaps after draw() anyway, so the picture is shown).
BOOST_AUTO_TEST_CASE(shouldKeepRenderingWithTheFrontBufferFlag) {
    int count = 0;
    SoSeparator * root = new SoSeparator;
    root->ref();
    SoCallback * callback = new SoCallback;
    callback->setCallback(countRender, &count);
    root->addChild(callback);

    SoFlRenderArea * area = new SoFlRenderArea;
    area->setSceneGraph(root);
    BOOST_CHECK(!area->isDrawToFrontBufferEnable());
    area->setDrawToFrontBufferEnable(TRUE);
    BOOST_CHECK(area->isDrawToFrontBufferEnable());
    area->show();
    BOOST_CHECK(waitFor([&count] { return count > 0; }));
    const int drawn = count;
    area->scheduleRedraw();
    BOOST_CHECK(waitFor([&] { return count > drawn; }));
    area->setDrawToFrontBufferEnable(FALSE);
    BOOST_CHECK(!area->isDrawToFrontBufferEnable());
    delete area;
    root->unref();
}

BOOST_AUTO_TEST_SUITE_END()
