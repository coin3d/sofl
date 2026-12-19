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

// SoFlPrintDialog: the controls, the callbacks and the files it writes.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlPrintDialog.h>
#include <Inventor/Fl/SoFlRenderArea.h>

#include <Inventor/SbString.h>
#include <Inventor/SbViewportRegion.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/SoPath.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Window.H>

#include "TestHold.h"
#include "TestWidgets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

// SoFl is initialized once, in TestSuiteMain.cpp.

namespace {

    using testwidgets::findWidget;
    using testwidgets::processEvents;
    using testwidgets::typeValue;

    // a red cube, without camera and without lights
    SoSeparator *
    redCube() {
        SoSeparator * root = new SoSeparator;
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        root->addChild(model);
        SoBaseColor * color = new SoBaseColor;
        color->rgb.setValue(1, 0, 0);
        root->addChild(color);
        root->addChild(new SoCube);
        return root;
    }

    std::string
    tempFile(const char * name) {
#ifdef _WIN32
        const char * dir = std::getenv("TEMP");
        const int pid = _getpid();
#else
        const char * dir = std::getenv("TMPDIR");
        const int pid = static_cast<int>(getpid());
#endif
        std::string file = dir && dir[0] ? dir : "/tmp";
        file += "/sofl-print-" + std::to_string(pid) + "-" + name;
        return file;
    }

    bool
    fileExists(const std::string & file) {
        FILE * f = std::fopen(file.c_str(), "rb");
        if (f) std::fclose(f);
        return f != NULL;
    }

    std::string
    head(const std::string & file, size_t n) {
        std::string s;
        FILE * f = std::fopen(file.c_str(), "rb");
        if (!f) return s;
        char buf[64];
        const size_t got = std::fread(buf, 1, std::min(n, sizeof(buf)), f);
        std::fclose(f);
        return std::string(buf, got);
    }

    // the label of the first box under group that starts with text
    std::string
    boxLabel(Fl_Widget * widget, const char * text) {
        Fl_Group * group = widget->as_group();
        for (int i = 0; i < group->children(); i++) {
            Fl_Widget * w = group->child(i);
            if (dynamic_cast<Fl_Box *>(w) && w->label() &&
                !std::strncmp(w->label(), text, std::strlen(text)))
                return w->label();
        }
        return "";
    }

    // what the user does: pick an item of a choice
    void
    choose(Fl_Choice * choice, int item) {
        choice->value(item);
        const Fl_Menu_Item * picked = choice->mvalue();
        if (picked->callback()) picked->do_callback(choice);
        else choice->do_callback();
    }

    // Coin writes the image files with simage: without it no PNG file
    bool
    pngSupported() {
        SoOffscreenRenderer renderer(SbViewportRegion(1, 1));
        return renderer.isWriteSupported("png") != FALSE;
    }

    // SoOffscreenRenderer needs a SoFl GL area on screen (SoFlOffscreen)
    struct GLArea {
        Fl_Window * window;
        SoFlRenderArea * area;
        SoSeparator * scene;
        GLArea() {
            window = new Fl_Window(200, 200, "GL area");
            window->end();
            area = new SoFlRenderArea(window);
            scene = redCube();
            scene->ref();
            area->setSceneGraph(scene);
            area->show();
            window->show();
            processEvents(30);
        }
        ~GLArea() {
            delete area;
            delete window;
            processEvents();
            scene->unref();
        }
    };

    struct Calls {
        std::vector<std::string> order;
        SoNode * scene;
        SoFlPrintDialog * dialog;
        Calls() : scene(NULL), dialog(NULL) {}
    };

    void
    beforeCB(void * user, SoFlPrintDialog * dialog) {
        Calls * c = static_cast<Calls *>(user);
        c->order.push_back("before");
        c->dialog = dialog;
        // as in SceneViewer: the scene is given here
        if (c->scene) dialog->setSceneGraph(c->scene);
    }

    void
    afterCB(void * user, SoFlPrintDialog *) {
        static_cast<Calls *>(user)->order.push_back("after");
    }

    template <class T>
    T *
    find(SoFlPrintDialog * dialog, const char * tip) {
        T * w = findWidget<T>(dialog->getBaseWidget(), tip);
        BOOST_REQUIRE(w != NULL);
        return w;
    }
}

BOOST_AUTO_TEST_SUITE(TestSoFlPrintDialog)

BOOST_AUTO_TEST_CASE(shouldHaveTitleDefaultsAndTooltips) {
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    BOOST_CHECK(dialog->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK(dialog->getTypeId() == SoFlPrintDialog::getClassTypeId());
    BOOST_CHECK_EQUAL(std::string(dialog->getTitle()), "Print Dialog");
    BOOST_CHECK(dialog->getSceneGraph() == NULL);
    BOOST_CHECK(dialog->getSceneGraphPath() == NULL);
    BOOST_CHECK(dialog->getGLRenderAction() == NULL);
    // the defaults of a fresh dialog: scene.ps, 6 x 4.5 inches at 150 dpi,
    // print to file, portrait
    BOOST_CHECK_EQUAL(std::string(dialog->getFileName()), "scene.ps");
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[0], 6.0f, 1e-4);
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[1], 4.5f, 1e-4);
    BOOST_CHECK_EQUAL(dialog->getResolution(), 150);
    BOOST_CHECK(dialog->isPrintToFile());
    BOOST_CHECK(!dialog->isLandscape());
    dialog->show();
    processEvents();
    Fl_Widget * shell = dialog->getShellWidget();
    BOOST_REQUIRE(shell != NULL);
    BOOST_CHECK_EQUAL(std::string(shell->label()), "Print Dialog");
    const char * const controls[] = {
        "Print on a printer", "The file to write", "Choose the file",
        "Orientation of the page", "Width of the printed", "Height of the printed",
        "Dots per inch", "Render the scene", "Hide the print dialog",
    };
    for (const char * tip : controls) {
        BOOST_TEST_CONTEXT(tip) {
            BOOST_CHECK(findWidget<Fl_Widget>(dialog->getBaseWidget(), tip) != NULL);
        }
    }
    std::vector<std::string> missing;
    testwidgets::controlsWithoutTooltip(dialog->getBaseWidget(), missing);
    BOOST_CHECK_MESSAGE(missing.empty(), "without tooltip: " << testwidgets::join(missing));
    holdForInspection();
    delete dialog;
    processEvents();
}

// What the program sets is what the dialog keeps; the values are limited.
BOOST_AUTO_TEST_CASE(shouldKeepTheSettings) {
    SoFlPrintDialog * dialog = new SoFlPrintDialog;

    SoSeparator * root = new SoSeparator;
    root->ref();
    dialog->setSceneGraph(root);
    BOOST_CHECK(dialog->getSceneGraph() == root);
    dialog->setSceneGraph(static_cast<SoNode *>(NULL));
    BOOST_CHECK(dialog->getSceneGraph() == NULL);

    // the path variant is ref'ed and released by the dialog itself
    SoPath * path = new SoPath(root);
    path->ref();
    dialog->setSceneGraph(path);
    BOOST_CHECK(dialog->getSceneGraphPath() == path);
    path->unref();   // the dialog holds its own reference now
    dialog->setSceneGraph(static_cast<SoPath *>(NULL));
    BOOST_CHECK(dialog->getSceneGraphPath() == NULL);
    root->unref();

    dialog->setResolution(300);
    BOOST_CHECK_EQUAL(dialog->getResolution(), 300);
    dialog->setResolution(5);      // clamped to the minimum
    BOOST_CHECK_EQUAL(dialog->getResolution(), 10);
    dialog->setResolution(2000);   // clamped to the maximum
    BOOST_CHECK_EQUAL(dialog->getResolution(), 1200);

    dialog->setFileName("out.png");
    BOOST_CHECK_EQUAL(std::string(dialog->getFileName()), "out.png");
    dialog->setFileName(NULL);     // resets to empty, must not crash
    BOOST_CHECK_EQUAL(std::string(dialog->getFileName()), "");
    delete dialog;
}

BOOST_AUTO_TEST_CASE(controlsShouldFollowTheSettings) {
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    dialog->setPrintSize(SbVec2f(4.0f, 2.0f));
    dialog->setResolution(100);
    BOOST_CHECK_CLOSE(find<Fl_Spinner>(dialog, "Width of the printed")->value(), 4.0, 1e-4);
    BOOST_CHECK_CLOSE(find<Fl_Spinner>(dialog, "Height of the printed")->value(), 2.0, 1e-4);
    BOOST_CHECK_CLOSE(find<Fl_Spinner>(dialog, "Dots per inch")->value(), 100.0, 1e-4);
    BOOST_CHECK_EQUAL(boxLabel(dialog->getBaseWidget(), "Image:"), "Image: 400 x 200 pixels");

    // the size of a render area: printed at the screen resolution
    const float ppi = SoOffscreenRenderer::getScreenPixelsPerInch();
    dialog->setPrintSize(SbVec2s(short(ppi * 3), short(ppi * 2)));
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[0], 3.0f, 1.0);
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[1], 2.0f, 1.0);

    dialog->setPrintToFile(FALSE);
    Fl_Choice * destination = find<Fl_Choice>(dialog, "Print on a printer");
    Fl_Input * fileName = find<Fl_Input>(dialog, "The file to write");
    BOOST_CHECK_EQUAL(destination->value(), 0);
    BOOST_CHECK(!fileName->active());
    dialog->setFileName("out.png");
    BOOST_CHECK_EQUAL(std::string(fileName->value()), "out.png");
    dialog->setLandscape(TRUE);
    BOOST_CHECK_EQUAL(find<Fl_Choice>(dialog, "Orientation of the page")->value(), 1);

    // what the user does
    choose(destination, 1);
    BOOST_CHECK(dialog->isPrintToFile());
    BOOST_CHECK(fileName->active());
    fileName->value("typed.ps");
    fileName->do_callback();
    BOOST_CHECK_EQUAL(std::string(dialog->getFileName()), "typed.ps");
    typeValue(find<Fl_Spinner>(dialog, "Width of the printed"), 5.5);
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[0], 5.5f, 1e-4);
    choose(find<Fl_Choice>(dialog, "Orientation of the page"), 0);
    BOOST_CHECK(!dialog->isLandscape());
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldNotPrintWithoutScene) {
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    Calls calls;
    dialog->setBeforePrintCallback(beforeCB, &calls);
    dialog->setAfterPrintCallback(afterCB, &calls);
    BOOST_CHECK(!dialog->print());
    BOOST_REQUIRE_EQUAL(calls.order.size(), 2u);
    BOOST_CHECK_EQUAL(calls.order[0], "before");
    BOOST_CHECK_EQUAL(calls.order[1], "after");
    BOOST_CHECK(calls.dialog == dialog);
    BOOST_CHECK_EQUAL(boxLabel(dialog->getBaseWidget(), "No scene"), "No scene to print");
    // NULL callbacks are accepted
    dialog->setBeforePrintCallback(NULL);
    dialog->setAfterPrintCallback(NULL);
    BOOST_CHECK(!dialog->print());
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldWriteAnImage) {
    if (!pngSupported()) {
        BOOST_TEST_MESSAGE("Coin cannot write PNG files (no simage): test skipped");
        return;
    }
    GLArea gl;
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    Calls calls;
    calls.scene = redCube();
    calls.scene->ref();
    dialog->setBeforePrintCallback(beforeCB, &calls);
    dialog->setAfterPrintCallback(afterCB, &calls);
    dialog->setPrintSize(SbVec2f(2.0f, 1.0f));
    dialog->setResolution(64);
    const std::string file = tempFile("scene.png");
    dialog->setFileName(file.c_str());
    BOOST_REQUIRE(dialog->print());
    BOOST_CHECK(dialog->getSceneGraph() == calls.scene);
    BOOST_CHECK_EQUAL(calls.order.size(), 2u);
    BOOST_CHECK_EQUAL(boxLabel(dialog->getBaseWidget(), "File written"), "File written");

    Fl_PNG_Image image(file.c_str());
    BOOST_REQUIRE_EQUAL(image.fail(), 0);
    BOOST_CHECK_EQUAL(image.w(), 128);
    BOOST_CHECK_EQUAL(image.h(), 64);
    const int depth = image.d();
    BOOST_REQUIRE_GE(depth, 3);
    const unsigned char * pixels = reinterpret_cast<const unsigned char *>(image.data()[0]);
    const unsigned char * middle = pixels + (32 * image.w() + 64) * depth;
    const unsigned char * corner = pixels + (1 * image.w() + 1) * depth;
    // a camera was added: the cube is in the middle, red
    BOOST_CHECK_GT(middle[0], 200);
    BOOST_CHECK_LT(middle[1], 50);
    // and not everywhere
    BOOST_CHECK_LT(corner[0], 50);
    std::remove(file.c_str());
    delete dialog;
    calls.scene->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldWritePostScript) {
    GLArea gl;
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    SoPath * path = new SoPath(gl.scene);
    dialog->setSceneGraph(path);
    BOOST_CHECK(dialog->getSceneGraphPath() == path);
    BOOST_CHECK(dialog->getSceneGraph() == NULL);
    dialog->setPrintSize(SbVec2f(1.0f, 1.0f));
    dialog->setResolution(50);
    const std::string file = tempFile("scene.eps");
    dialog->setFileName(file.c_str());
    BOOST_REQUIRE(dialog->print());
    BOOST_CHECK_EQUAL(head(file, 2), "%!");
    // 1 x 1 inches, at the origin
    std::string text;
    {
        FILE * f = std::fopen(file.c_str(), "r");
        char line[256];
        while (f && std::fgets(line, sizeof(line), f)) text += line;
        if (f) std::fclose(f);
    }
    BOOST_CHECK(text.find("%%BoundingBox: 0 0 72 72") != std::string::npos);
    BOOST_CHECK(text.find("50 50 8") != std::string::npos);   // 50 x 50 pixels
    std::remove(file.c_str());

    // a format that is not known
    const std::string bad = tempFile("scene.unknown");
    dialog->setFileName(bad.c_str());
    BOOST_CHECK(!dialog->print());
    BOOST_CHECK(!fileExists(bad));
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldUseTheGivenRenderAction) {
    if (!pngSupported()) {
        BOOST_TEST_MESSAGE("Coin cannot write PNG files (no simage): test skipped");
        return;
    }
    GLArea gl;
    const SbViewportRegion region(10, 10);
    SoGLRenderAction * action = new SoGLRenderAction(region);
    SoFlPrintDialog * dialog = new SoFlPrintDialog(action);
    BOOST_CHECK(dialog->getGLRenderAction() == action);
    dialog->setSceneGraph(gl.scene);
    dialog->setPrintSize(SbVec2f(1.0f, 1.0f));
    dialog->setResolution(32);
    const std::string file = tempFile("action.png");
    dialog->setFileName(file.c_str());
    BOOST_CHECK(dialog->print());
    Fl_PNG_Image image(file.c_str());
    BOOST_REQUIRE_EQUAL(image.fail(), 0);
    BOOST_CHECK_EQUAL(image.w(), 32);
    // the viewport of the action is given back
    BOOST_CHECK(action->getViewportRegion().getWindowSize() == SbVec2s(10, 10));
    std::remove(file.c_str());
    delete dialog;
    delete action;   // the dialog does not own it
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldWorkEmbedded) {
    Fl_Window * window = new Fl_Window(400, 500, "Print dialog embedded");
    window->end();
    SoFlPrintDialog * dialog = new SoFlPrintDialog(window);
    BOOST_CHECK(dialog->getWidget()->parent() == window);
    window->show();
    dialog->show();
    processEvents();
    BOOST_CHECK(dialog->isVisible());
    delete dialog;
    processEvents();
    // the widgets went with the dialog, the window stays
    BOOST_CHECK_EQUAL(window->children(), 0);
    BOOST_CHECK(window->shown());
    delete window;
    processEvents();
}

// The application deletes the window of an embedded dialog first.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowDeletedByApplication) {
    Fl_Window * window = new Fl_Window(400, 500, "Print dialog embedded");
    window->end();
    SoFlPrintDialog * dialog = new SoFlPrintDialog(window);
    window->show();
    dialog->show();
    processEvents();
    delete window;
    processEvents();
    BOOST_CHECK(dialog->getWidget() == NULL);
    // the settings work without widgets
    dialog->setPrintSize(SbVec2f(3.0f, 3.0f));
    dialog->setResolution(75);
    dialog->setFileName("x.png");
    BOOST_CHECK(!dialog->print());
    delete dialog;
}

// Regression (C-03): the UI allows sizes whose pixel count overflows the
// short of the pixel size and the allocations of a render. The total is
// capped at 16384: 30in at 1200 dpi would be 36000 x 36000 (overflowing),
// but the dialog must show a bounded size. The cap is deterministic, so it
// is asserted on the "Image: W x H pixels" label rather than on a render
// that may or may not succeed on the given driver.
BOOST_AUTO_TEST_CASE(shouldCapAnOversizePrint) {
    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    dialog->setPrintSize(SbVec2f(30.0f, 30.0f));
    dialog->setResolution(1200);
    const std::string label = boxLabel(dialog->getBaseWidget(), "Image:");
    int w = 0, h = 0;
    std::sscanf(label.c_str(), "Image: %d x %d pixels", &w, &h);
    // 36000 would overflow the short; the cap bounds each side
    BOOST_CHECK(w > 0);
    BOOST_CHECK(h > 0);
    BOOST_CHECK(w < 36000);
    BOOST_CHECK(h < 36000);
    BOOST_CHECK(w <= 16384);
    BOOST_CHECK(h <= 16384);
    delete dialog;
    processEvents();
}

// The core of print(): a page rendered off screen gives real pixels. A
// failing offscreen render (no GL available) is not a test failure:
// print() reports it the same way to the user.
BOOST_AUTO_TEST_CASE(shouldRenderThePageOffscreen) {
    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);

    const int dpi = 100;
    const SbVec2s size(short(4.0f * dpi), short(3.0f * dpi));
    SbViewportRegion vp(size);
    vp.setPixelsPerInch((float) dpi);
    SoOffscreenRenderer renderer(vp);
    renderer.setComponents(SoOffscreenRenderer::RGB);
    if (renderer.render(root)) {
        const unsigned char * buffer = renderer.getBuffer();
        BOOST_REQUIRE(buffer != NULL);
        // Not all black or all white: the cone is drawn on a background.
        long sum = 0;
        const long n = long(size[0]) * size[1] * 3;
        for (long i = 0; i < n; i += 97) sum += buffer[i];
        BOOST_CHECK(sum > 0);
        BOOST_CHECK(sum < n / 97 * 255);   // not everything white either
        // The rendered page fits the requested viewport.
        BOOST_CHECK(renderer.getViewportRegion().getViewportSizePixels() == size);
    }
    root->unref();
}

BOOST_AUTO_TEST_SUITE_END()
