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
#include "Inventor/Fl/SoFlClipboard.h"
#include "Inventor/Fl/SoFlDirectionalLightEditor.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "Inventor/Fl/SoFlRenderArea.h"

#include <Inventor/SoDB.h>
#include <Inventor/SoPath.h>
#include <Inventor/draggers/SoDirectionalLightDragger.h>
#include <Inventor/manips/SoDirectionalLightManip.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Menu_Item.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Window.H>

#include "TestHold.h"
#include "TestWidgets.h"

#include <string>

// SoFl is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoFlDirectionalLightEditor)

namespace {

    using testwidgets::findWidget;
    using testwidgets::findWindow;
    using testwidgets::moveSlider;
    using testwidgets::processEvents;
    using testwidgets::sameColor;

    // gives the tests access to the protected parts
    class LightEditor : public SoFlDirectionalLightEditor {
    public:
        LightEditor() : SoFlDirectionalLightEditor() {}
        LightEditor(Fl_Widget * parent) : SoFlDirectionalLightEditor(parent) {}
        Fl_Slider * slider() const { return this->intensitySlider; }
        SoDirectionalLightManip * manip() const { return this->dirLightManip; }
        SoFlRenderArea * preview() const { return this->renderArea; }
        Fl_Button * colorButton() const {
            return findWidget<Fl_Button>(this->getBaseWidget(), "Open the color editor");
        }
    };

    int
    sliderValue(const Fl_Slider * slider) {
        return int(slider->value() + 0.5);
    }

    struct Scene {
        SoSeparator * root;
        SoPerspectiveCamera * camera;
        SoDirectionalLight * light;
        SoPath * path;

        Scene() {
            root = new SoSeparator;
            root->ref();
            camera = new SoPerspectiveCamera;
            light = new SoDirectionalLight;
            light->color.setValue(1.0f, 0.5f, 0.25f);
            light->intensity = 0.75f;
            light->direction.setValue(1, 0, 0);
            root->addChild(camera);
            root->addChild(light);
            path = new SoPath(root);
            path->ref();
            path->append(light);
        }
        ~Scene() {
            path->unref();
            root->unref();
        }
    };

    struct CallbackCount {
        int calls;
        float intensity;
        CallbackCount() : calls(0), intensity(-1.0f) {}
    };

    void
    lightChangedCB(void * user, const SoDirectionalLight * light) {
        CallbackCount * count = static_cast<CallbackCount *>(user);
        ++count->calls;
        count->intensity = light->intensity.getValue();
    }

} // namespace

// The editor was a stub: getLight() must give the default light and the
// widget must exist.
BOOST_AUTO_TEST_CASE(shouldBuildWithDefaultLight) {
    LightEditor * editor = new LightEditor;
    BOOST_CHECK(editor->getWidget() != NULL);
    // the class type is registered (SoFlComponent::initClasses)
    BOOST_CHECK(editor->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK(SoFlDirectionalLightEditor::getClassTypeId() != SoType::badType());
    // its own window gets the default title
    BOOST_CHECK_EQUAL(std::string(editor->getTitle()), "Dir Light Editor");
    BOOST_CHECK(editor->slider() != NULL);
    BOOST_CHECK(editor->colorButton() != NULL);
    BOOST_CHECK(!editor->isAttached());
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 1.0f, 1e-4);
    BOOST_CHECK_EQUAL(sliderValue(editor->slider()), int(editor->slider()->maximum()));
    delete editor;
}

// The preview is smaller than the default size of a render area: its
// viewport must be the one of the canvas, or the sphere is cut and off
// center.
BOOST_AUTO_TEST_CASE(shouldFitPreviewViewportToCanvas) {
    LightEditor * editor = new LightEditor;
    editor->show();
    SoFlRenderArea * preview = editor->preview();
    BOOST_REQUIRE(preview != NULL);
    Fl_Window * canvas = preview->getGLWidget()->as_window();
    BOOST_REQUIRE(canvas != NULL);
    // the first expose comes from the window system: wait for it (2 s at
    // most)
    for (int i = 0; i < 80; i++) {
        processEvents(1, 0.025);
        const SbVec2s viewport = preview->getViewportRegion().getWindowSize();
        if (viewport[0] != 400 && i > 4) break;
    }
    const float scale = SoFlInternal::pixelsPerUnit(canvas);
    const SbVec2s viewport = preview->getViewportRegion().getWindowSize();
    BOOST_CHECK_EQUAL(viewport[0], (short) (canvas->w() * scale + 0.5f));
    BOOST_CHECK_EQUAL(viewport[1], (short) (canvas->h() * scale + 0.5f));
    BOOST_CHECK(viewport[0] < 400);
    holdForInspection();
    delete editor;
}

// Regression: "Color..." opens a SoFlColorEditor in its own window; moving
// its sliders changes the color of the light.
BOOST_AUTO_TEST_CASE(shouldChangeColorFromColorEditor) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    Fl_Button * colorButton = editor->colorButton();
    BOOST_REQUIRE(colorButton != NULL);
    colorButton->do_callback();
    processEvents();

    // the window of the color editor and its slider of the red component
    Fl_Window * shell = findWindow("Directional Light Color");
    BOOST_REQUIRE(shell != NULL);
    BOOST_CHECK(shell->visible());
    Fl_Hor_Slider * red = findWidget<Fl_Hor_Slider>(shell, "Red component");
    BOOST_REQUIRE(red != NULL);
    // the light is (1, 0.5, 0.25): R to 0.2
    moveSlider(red, 200);
    processEvents();

    BOOST_CHECK(sameColor(scene.light->color.getValue(), SbColor(0.2f, 0.5f, 0.25f)));
    BOOST_CHECK(sameColor(editor->getLight().color.getValue(), SbColor(0.2f, 0.5f, 0.25f)));
    BOOST_CHECK(count.calls >= 1);
    holdForInspection();
    delete editor;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldCopyAttachedLight) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    BOOST_CHECK(editor->isAttached());
    const SoDirectionalLight & light = editor->getLight();
    BOOST_CHECK(sameColor(light.color.getValue(), SbColor(1.0f, 0.5f, 0.25f)));
    BOOST_CHECK_CLOSE(light.intensity.getValue(), 0.75f, 1e-4);
    BOOST_CHECK(light.direction.getValue().equals(SbVec3f(1, 0, 0), 1e-5f));
    BOOST_CHECK_EQUAL(sliderValue(editor->slider()), 75);

    editor->detach();
    BOOST_CHECK(!editor->isAttached());
    delete editor;
}

// An editor deleted while attached lets go of the light: the scene is the
// last owner.
BOOST_AUTO_TEST_CASE(shouldReleaseTheAttachedLightWhenDeleted) {
    Scene scene;
    const int refs = scene.light->getRefCount();
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    BOOST_CHECK(scene.light->getRefCount() > refs);
    delete editor;
    BOOST_CHECK_EQUAL(scene.light->getRefCount(), refs);
}

BOOST_AUTO_TEST_CASE(shouldSetLightAndInvokeCallbacks) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    SoDirectionalLight * values = new SoDirectionalLight;
    values->ref();
    values->intensity = 0.3f;
    values->color.setValue(0, 1, 0);
    editor->setLight(*values);
    values->unref();

    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_CLOSE(count.intensity, 0.3f, 1e-4);
    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.3f, 1e-4);
    BOOST_CHECK(sameColor(scene.light->color.getValue(), SbColor(0, 1, 0)));
    BOOST_CHECK_EQUAL(sliderValue(editor->slider()), 30);

    editor->removeLightChangedCallback(lightChangedCB, &count);
    editor->setLight(*scene.light);
    BOOST_CHECK_EQUAL(count.calls, 1);
    delete editor;
}

// Moving the intensity slider changes the attached light.
BOOST_AUTO_TEST_CASE(shouldChangeIntensityFromSlider) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    Fl_Slider * slider = editor->slider();
    slider->value(25);
    slider->do_callback();

    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.25f, 1e-4);
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 0.25f, 1e-4);
    BOOST_CHECK_EQUAL(count.calls, 1);
    delete editor;
}

// Dragging the arrow (the rotation of the dragger) changes the direction of
// the attached light.
BOOST_AUTO_TEST_CASE(shouldChangeDirectionFromDragger) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    SoDirectionalLightDragger * dragger =
        static_cast<SoDirectionalLightDragger *>(editor->manip()->getDragger());
    // the default direction (0,0,-1) turned to (0,-1,0)
    dragger->rotation.setValue(SbRotation(SbVec3f(0, 0, -1), SbVec3f(0, -1, 0)));
    processEvents();

    BOOST_CHECK(scene.light->direction.getValue().equals(SbVec3f(0, -1, 0), 1e-4f));
    BOOST_CHECK(count.calls >= 1);
    delete editor;
}

// While the editor is visible, a change of the light made by someone else
// updates the editor.
BOOST_AUTO_TEST_CASE(shouldFollowExternalChangesWhenVisible) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();
    if (!editor->isVisible()) {
        BOOST_TEST_MESSAGE("editor not shown on screen: test skipped");
        delete editor;
        return;
    }

    scene.light->intensity = 0.4f;
    processEvents();
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 0.4f, 1e-4);
    BOOST_CHECK_EQUAL(sliderValue(editor->slider()), 40);

    // detached: no more updates
    editor->detach();
    scene.light->intensity = 0.9f;
    processEvents();
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 0.4f, 1e-4);

    editor->hide();
    delete editor;
}

// Embedded in a window of the application: deleting the component takes
// its widgets out of the window, and a window that outlives it does not
// call it.
BOOST_AUTO_TEST_CASE(shouldRemoveItsWidgetsWhenDeletedEmbedded) {
    Scene scene;
    Fl_Window * window = new Fl_Window(300, 300, "DLE embedded");
    window->end();
    LightEditor * editor = new LightEditor(window);
    BOOST_CHECK(editor->getWidget()->parent() == window);
    editor->attach(scene.path);
    window->show();
    processEvents();

    delete editor;
    processEvents();

    // the form was taken out of the application window
    BOOST_CHECK_EQUAL(window->children(), 0);
    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.75f, 1e-4);
    delete window;
    processEvents();
}

// The application deletes its window (and with it the form of the editor)
// before the editor: the editor must stay deletable.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowDeletedByApplication) {
    Scene scene;
    Fl_Window * window = new Fl_Window(300, 300, "DLE embedded");
    window->end();
    LightEditor * editor = new LightEditor(window);
    editor->attach(scene.path);
    window->show();
    processEvents();

    delete window;
    processEvents();
    // no widgets any more: the editor keeps working on its local light
    editor->setLight(*scene.light);
    delete editor;
    processEvents();
}

// The user closes the window of the color editor: the next "Color..." shows
// it again, working.
BOOST_AUTO_TEST_CASE(shouldReopenColorEditorAfterWindowClosed) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();

    Fl_Button * colorButton = editor->colorButton();
    BOOST_REQUIRE(colorButton != NULL);
    colorButton->do_callback();
    processEvents();
    Fl_Window * firstShell = findWindow("Directional Light Color");
    BOOST_REQUIRE(firstShell != NULL);
    BOOST_CHECK(firstShell->visible());

    // the user closes the window of the color editor
    firstShell->do_callback();
    processEvents();
    BOOST_CHECK(!firstShell->visible());

    // the next click shows it again
    colorButton->do_callback();
    processEvents();
    Fl_Window * secondShell = findWindow("Directional Light Color");
    BOOST_REQUIRE(secondShell != NULL);
    BOOST_CHECK(secondShell->visible());
    Fl_Hor_Slider * green = findWidget<Fl_Hor_Slider>(secondShell, "Green component");
    BOOST_REQUIRE(green != NULL);
    moveSlider(green, 900);
    BOOST_CHECK(sameColor(scene.light->color.getValue(), SbColor(1.0f, 0.9f, 0.25f)));

    delete editor;
    processEvents();
}

// The window of the color editor is deleted by the application: the stale
// component is rebuilt at the next "Color...".
BOOST_AUTO_TEST_CASE(shouldRebuildColorEditorAfterWindowDeleted) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();

    Fl_Button * colorButton = editor->colorButton();
    BOOST_REQUIRE(colorButton != NULL);
    colorButton->do_callback();
    processEvents();
    Fl_Window * firstShell = findWindow("Directional Light Color");
    BOOST_REQUIRE(firstShell != NULL);

    delete firstShell;
    processEvents();
    BOOST_CHECK(findWindow("Directional Light Color") == NULL);

    colorButton->do_callback();
    processEvents();
    Fl_Window * secondShell = findWindow("Directional Light Color");
    BOOST_REQUIRE(secondShell != NULL);
    BOOST_CHECK(secondShell->visible());
    Fl_Hor_Slider * red = findWidget<Fl_Hor_Slider>(secondShell, "Red component");
    BOOST_REQUIRE(red != NULL);
    moveSlider(red, 100);
    BOOST_CHECK(sameColor(scene.light->color.getValue(), SbColor(0.1f, 0.5f, 0.25f)));

    delete editor;
    processEvents();
}

namespace {
    // picks an item of the Edit menu, as the user does
    void
    pickEdit(SoFlDirectionalLightEditor * editor, const char * item) {
        Fl_Menu_Button * menu =
            findWidget<Fl_Menu_Button>(editor->getBaseWidget(), "Copy the light");
        BOOST_REQUIRE(menu != NULL);
        const Fl_Menu_Item * entry = menu->find_item(item);
        BOOST_REQUIRE(entry != NULL);
        menu->picked(entry);
    }
}

// Edit > Copy in one editor, Edit > Paste in another: the second one (and
// its attached light) gets the values of the first.
BOOST_AUTO_TEST_CASE(shouldCopyAndPasteTheLightWithTheEditMenu) {
    Scene scene;
    LightEditor * source = new LightEditor;
    source->attach(scene.path);
    pickEdit(source, "Copy");

    SoDirectionalLight * target = new SoDirectionalLight;
    target->ref();
    SoPath * path = new SoPath(target);
    path->ref();
    LightEditor * editor = new LightEditor;
    editor->attach(path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);
    pickEdit(editor, "Paste");

    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(target->color.getValue(), SbColor(1.0f, 0.5f, 0.25f)));
    BOOST_CHECK_CLOSE(target->intensity.getValue(), 0.75f, 1e-4);
    BOOST_CHECK(target->direction.getValue().equals(SbVec3f(1, 0, 0), 1e-5f));
    BOOST_CHECK_EQUAL(sliderValue(editor->slider()), 75);

    delete editor;
    delete source;
    path->unref();
    target->unref();
    processEvents();
}

// Pasted data without a directional light leaves the light as it is.
BOOST_AUTO_TEST_CASE(shouldIgnorePasteWithoutALight) {
    SoSeparator * other = new SoSeparator;
    other->ref();
    other->addChild(new SoPerspectiveCamera);
    SoFlClipboard clipboard;
    clipboard.copy(other);
    other->unref();

    LightEditor * editor = new LightEditor;
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);
    pickEdit(editor, "Paste");
    BOOST_CHECK_EQUAL(count.calls, 0);
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 1.0f, 1e-4);
    delete editor;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()
