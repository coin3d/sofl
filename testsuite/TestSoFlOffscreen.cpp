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

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/SoFlOffscreen.h"
#include "Inventor/Fl/SoFlRenderArea.h"

#include <Inventor/SbViewportRegion.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

// SoFl is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoFlOffscreen)

namespace {

    void
    pumpEvents(int rounds) {
        for (int i = 0; i < rounds; i++) {
            Fl::wait(0.01);
            SoDB::getSensorManager()->processTimerQueue();
            SoDB::getSensorManager()->processDelayQueue(TRUE);
        }
    }

    // A red square filling the middle of the view, on black.
    SoSeparator *
    redSquare() {
        SoSeparator * root = new SoSeparator;
        SoOrthographicCamera * camera = new SoOrthographicCamera;
        camera->height = 4.0f;
        camera->position.setValue(0, 0, 5);
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        SoBaseColor * color = new SoBaseColor;
        color->rgb.setValue(1, 0, 0);
        root->addChild(camera);
        root->addChild(model);
        root->addChild(color);
        root->addChild(new SoCube);   // 2x2: half of the view
        return root;
    }

} // namespace

#if defined(__COIN__) && !defined(_WIN32)
BOOST_AUTO_TEST_CASE(shouldBeInstalledByInit) {
    BOOST_CHECK(SoFlOffscreen::isInstalled());
}
#endif

// The install/uninstall hooks must be idempotent and symmetric: a manual
// reinstall over the one done by SoFl::init() changes nothing.
// (On Windows the callbacks are not installed: Coin uses WGL directly.)
#if defined(__COIN__) && !defined(_WIN32)
BOOST_AUTO_TEST_CASE(shouldBeIdempotent) {
    const bool was = SoFlOffscreen::isInstalled();
    SoFlOffscreen::install();
    BOOST_CHECK_EQUAL(SoFlOffscreen::isInstalled(), was);
    SoFlOffscreen::install();
    BOOST_CHECK_EQUAL(SoFlOffscreen::isInstalled(), was);
    // do not uninstall here: done() does it once at the very end.
}
#endif

// SoOffscreenRenderer (used by the material and color editors) must render
// once a FLTK GL window is available: Coin's own software offscreen context
// fails on many systems (see SoFlOffscreen.h).
// (The FLTK callback path is not installed on Windows: Coin uses WGL there.)
#if defined(__COIN__) && !defined(_WIN32)
BOOST_AUTO_TEST_CASE(shouldRenderOffscreen) {
    Fl_Window * frame = new Fl_Window(200, 200, "offscreen");
    SoFlRenderArea * area = new SoFlRenderArea(frame);
    SoSeparator * scene = redSquare();
    scene->ref();
    area->setSceneGraph(scene);
    frame->show();
    pumpEvents(30);

    const short size = 64;
    SoOffscreenRenderer renderer(SbViewportRegion(size, size));
    renderer.setComponents(SoOffscreenRenderer::RGB);
    renderer.setBackgroundColor(SbColor(0, 0, 0));
    const SbBool ok = renderer.render(scene);
    BOOST_REQUIRE(ok);
    const unsigned char * buffer = renderer.getBuffer();
    BOOST_REQUIRE(buffer != NULL);

    int red = 0, black = 0;
    for (int i = 0; i < size * size; i++) {
        const unsigned char * p = buffer + 3 * i;
        if (p[0] > 200 && p[1] < 50 && p[2] < 50) ++red;
        else if (p[0] < 50 && p[1] < 50 && p[2] < 50) ++black;
    }
    // the square covers a quarter of the image (2x2 of a 4x4 view)
    BOOST_CHECK_GT(red, size * size / 8);
    BOOST_CHECK_GT(black, size * size / 4);
    // the center is red, a corner is black
    const unsigned char * center = buffer + 3 * ((size / 2) * size + size / 2);
    BOOST_CHECK_GT(center[0], 200);
    BOOST_CHECK_LT(buffer[0], 50);

    // the render area must still draw after the offscreen rendering
    area->render();
    pumpEvents(5);

    delete area;
    delete frame;
    pumpEvents(5);
    scene->unref();
}
#endif

BOOST_AUTO_TEST_SUITE_END()
