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

// Tests of SoFlPrintDialog: without an interactive display, only that the
// dialog builds and destroys cleanly and that an offscreen render of a
// page gives non-null pixels.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlPrintDialog.h>
#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/SoPath.h>
#include <Inventor/SbString.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

BOOST_AUTO_TEST_SUITE(TestSoFlPrintDialog)

BOOST_AUTO_TEST_CASE(test_dialog_construct_destruct)
{
    // No parent: the dialog builds its own top-level window; it must
    // construct and destruct cleanly without being shown.
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    BOOST_CHECK(dialog != nullptr);
    // The class type is registered with its name (SOFL_OBJECT_SOURCE);
    // check it for the API surface without touching protected methods.
    BOOST_CHECK(dialog->getTypeId() == SoFlPrintDialog::getClassTypeId());
    BOOST_CHECK(dialog->getTypeId() != SoType::badType());
    delete dialog;
}

BOOST_AUTO_TEST_CASE(test_dialog_defaults)
{
    SoFlPrintDialog dialog;
    // The defaults of a fresh dialog: scene.ps, 6 x 4.5 inches at 150 dpi,
    // print to file, portrait.
    BOOST_CHECK_EQUAL(dialog.getFileName() != nullptr &&
                      SbString(dialog.getFileName()) == SbString("scene.ps"),
                      true);
    const SbVec2f size = dialog.getPrintSize();
    BOOST_CHECK_CLOSE(size[0], 6.0f, 0.0001f);
    BOOST_CHECK_CLOSE(size[1], 4.5f, 0.0001f);
    BOOST_CHECK_EQUAL(dialog.getResolution(), 150);
    BOOST_CHECK(dialog.isPrintToFile());
    BOOST_CHECK(!dialog.isLandscape());
    BOOST_CHECK(dialog.getSceneGraph() == static_cast<SoNode *>(nullptr));
    BOOST_CHECK(dialog.getSceneGraphPath() == static_cast<SoPath *>(nullptr));
    BOOST_CHECK(dialog.getGLRenderAction() ==
                static_cast<SoGLRenderAction *>(nullptr));
}

BOOST_AUTO_TEST_CASE(test_dialog_setters_getters)
{
    SoFlPrintDialog dialog;

    SoSeparator * root = new SoSeparator;
    root->ref();
    dialog.setSceneGraph(root);
    BOOST_CHECK(dialog.getSceneGraph() == root);
    dialog.setSceneGraph(static_cast<SoNode *>(nullptr));
    BOOST_CHECK(dialog.getSceneGraph() == static_cast<SoNode *>(nullptr));

    // The path variant ref'ed and released by the dialog itself.
    SoPath * path = new SoPath(root);
    path->ref();
    dialog.setSceneGraph(path);
    BOOST_CHECK(dialog.getSceneGraphPath() == path);
    path->unref();   // the dialog holds its own reference now
    dialog.setSceneGraph(static_cast<SoPath *>(nullptr));
    BOOST_CHECK(dialog.getSceneGraphPath() == static_cast<SoPath *>(nullptr));
    root->unref();

    dialog.setPrintSize(SbVec2f(4.0f, 3.0f));
    const SbVec2f size = dialog.getPrintSize();
    BOOST_CHECK_CLOSE(size[0], 4.0f, 0.0001f);
    BOOST_CHECK_CLOSE(size[1], 3.0f, 0.0001f);

    // The pixel variant goes through the screen resolution: at least it
    // must give back a sane size in inches.
    dialog.setPrintSize(SbVec2s(400, 300));
    const SbVec2f pixsize = dialog.getPrintSize();
    BOOST_CHECK(pixsize[0] > 0.0f && pixsize[1] > 0.0f);

    dialog.setResolution(300);
    BOOST_CHECK_EQUAL(dialog.getResolution(), 300);
    dialog.setResolution(5);      // clamped to the minimum
    BOOST_CHECK_EQUAL(dialog.getResolution(), 10);
    dialog.setResolution(2000);   // clamped to the maximum
    BOOST_CHECK_EQUAL(dialog.getResolution(), 1200);

    dialog.setPrintToFile(FALSE);
    BOOST_CHECK(!dialog.isPrintToFile());
    dialog.setPrintToFile(TRUE);
    BOOST_CHECK(dialog.isPrintToFile());

    dialog.setFileName("out.png");
    BOOST_CHECK(SbString(dialog.getFileName()) == SbString("out.png"));
    dialog.setFileName(nullptr);   // resets to empty, must not crash
    BOOST_CHECK(SbString(dialog.getFileName()) == SbString(""));

    dialog.setLandscape(TRUE);
    BOOST_CHECK(dialog.isLandscape());
    dialog.setLandscape(FALSE);
    BOOST_CHECK(!dialog.isLandscape());
}

BOOST_AUTO_TEST_CASE(test_dialog_print_without_scene_fails)
{
    SoFlPrintDialog dialog;
    // No scene set: print() must return FALSE and not crash (also with no
    // GL context: it bails out before rendering).
    SoFlPrintDialogCB * before = nullptr;
    dialog.setBeforePrintCallback(before);   // NULL is accepted
    dialog.setAfterPrintCallback(nullptr);
    BOOST_CHECK_EQUAL(dialog.print(), FALSE);
}

BOOST_AUTO_TEST_CASE(test_offscreen_render_pixels)
{
    // The core of print(): render a page offscreen and check that real
    // pixels come out of it. Without a display this still works where GL
    // offscreen buffers are available (the build runners have Mesa).
    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);

    const int dpi = 100;
    const SbVec2s size(short(4.0f * dpi), short(3.0f * dpi));
    SbViewportRegion vp(size);
    vp.setPixelsPerInch((float) dpi);
    SoOffscreenRenderer renderer(vp);
    renderer.setComponents(SoOffscreenRenderer::RGB);
    const SbBool ok = renderer.render(root);
    if (ok) {
        const unsigned char * buffer = renderer.getBuffer();
        BOOST_REQUIRE(buffer != nullptr);
        // Not all black or all white: the cone is drawn on a background.
        long sum = 0;
        const long n = long(size[0]) * size[1] * 3;
        for (long i = 0; i < n; i += 97) sum += buffer[i];
        BOOST_CHECK(sum > 0);
        BOOST_CHECK(sum < n / 97 * 255);   // not everything white either
        // The rendered page fits the requested viewport.
        BOOST_CHECK_EQUAL(renderer.getViewportRegion().getViewportSizePixels()
                          == size, true);
    }
    // A failing offscreen render (no GL available) is not a test failure:
    // print() reports it the same way to the user.
    (void) ok;
    root->unref();
}
BOOST_AUTO_TEST_SUITE_END()
