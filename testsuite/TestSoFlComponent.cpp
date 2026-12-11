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
 * 2. Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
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

// Regression tests of SoFlComponent::getSize(): it returns the actual size
// of the built widget, not (-1, -1) when setSize() was never called.

#include <boost/test/unit_test.hpp>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlPrintDialog.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <FL/Fl_Window.H>

namespace {
    SbVec2s widgetSize(const SoFlComponent & component) {
        const Fl_Window * widget = component.getBaseWidget();
        return SbVec2s(short(widget->w()), short(widget->h()));
    }
}

BOOST_AUTO_TEST_SUITE(TestSoFlComponent)

BOOST_AUTO_TEST_CASE(shouldReturnWidgetSizeWhenNeverSized) {
    Fl_Window * frame = new Fl_Window(200, 150, "getSize");
    SoFlRenderArea * area = new SoFlRenderArea(frame);
    frame->end();
    BOOST_REQUIRE(area->getBaseWidget() != nullptr);

    const SbVec2s size = area->getSize();
    BOOST_CHECK(size[0] > 0 && size[1] > 0);
    BOOST_CHECK(size == widgetSize(*area));

    delete area;
    delete frame;
}

BOOST_AUTO_TEST_CASE(shouldFollowParentResize) {
    Fl_Window * frame = new Fl_Window(200, 150, "getSize resize");
    SoFlRenderArea * area = new SoFlRenderArea(frame);
    frame->end();

    frame->size(320, 240);
    // Whatever the layout gives the widget, getSize() reports it.
    BOOST_CHECK(area->getSize() == widgetSize(*area));

    delete area;
    delete frame;
}

BOOST_AUTO_TEST_CASE(shouldMatchWidgetAfterSetSize) {
    Fl_Window * frame = new Fl_Window(200, 150, "getSize setSize");
    SoFlRenderArea * area = new SoFlRenderArea(frame);
    frame->end();

    area->setSize(SbVec2s(120, 90));
    BOOST_CHECK(area->getSize() == widgetSize(*area));
    // An invalid size is ignored: the size does not change.
    const SbVec2s before = area->getSize();
    area->setSize(SbVec2s(-1, -1));
    BOOST_CHECK(area->getSize() == before);

    delete area;
    delete frame;
}

BOOST_AUTO_TEST_CASE(shouldGivePrintSizeFromRenderArea) {
    // The use of printdialog.cpp: the print size from the render area size.
    Fl_Window * frame = new Fl_Window(200, 150, "getSize print");
    SoFlRenderArea * area = new SoFlRenderArea(frame);
    frame->end();

    SoFlPrintDialog dialog;
    dialog.setPrintSize(area->getSize());
    const SbVec2f inches = dialog.getPrintSize();
    // Not the 0.1 minimum the (-1, -1) of a never sized component gave.
    BOOST_CHECK(inches[0] > 0.1f && inches[1] > 0.1f);

    delete area;
    delete frame;
}

BOOST_AUTO_TEST_CASE(shouldKeepPrintSizeForUnsetPixels) {
    SoFlPrintDialog dialog;
    dialog.setPrintSize(SbVec2f(4.0f, 3.0f));
    dialog.setPrintSize(SbVec2s(-1, -1));
    dialog.setPrintSize(SbVec2s(0, 300));
    const SbVec2f inches = dialog.getPrintSize();
    BOOST_CHECK_CLOSE(inches[0], 4.0f, 0.0001f);
    BOOST_CHECK_CLOSE(inches[1], 3.0f, 0.0001f);
}

BOOST_AUTO_TEST_SUITE_END()
