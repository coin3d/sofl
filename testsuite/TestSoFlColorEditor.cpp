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
#include "Inventor/Fl/editors/SoFlColorEditor.h"
#include "Inventor/Fl/viewers/SoFlExaminerViewer.h"

#include <Inventor/SbColor.h>
#include <Inventor/fields/SoMFColor.h>
#include <Inventor/fields/SoMFUInt32.h>
#include <Inventor/fields/SoSFColor.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPackedColor.h>

#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Window.H>

#include "TestHold.h"
#include "TestWidgets.h"

#include <vector>

// SoFl is initialized once, in TestSuiteMain.cpp.

using namespace testwidgets;

namespace {

// R, G, B, H, S, V: the sliders in the order of the form
std::vector<Fl_Hor_Slider *>
sliders(Fl_Widget * widget) {
    std::vector<Fl_Hor_Slider *> list;
    Fl_Group * form = widget->as_group();
    for (int i = 0; i < form->children(); i++) {
        Fl_Hor_Slider * slider = dynamic_cast<Fl_Hor_Slider *>(form->child(i));
        if (slider) list.push_back(slider);
    }
    return list;
}

template <class T>
T *
find(SoFlColorEditor * editor, const char * tip) {
    T * w = findWidget<T>(editor->getBaseWidget(), tip);
    BOOST_REQUIRE(w != NULL);
    return w;
}

// the tooltips of the components start with these words
const char * const RED = "Red component";
const char * const GREEN = "Green component";
const char * const BLUE = "Blue component";
const char * const HUE = "Hue of the color";
const char * const VALUE = "Value (brightness)";

struct CallbackCount {
    int calls = 0;
    SbColor color = SbColor(-1, -1, -1);
};

void
colorChangedCB(void * closure, const SbColor * color) {
    CallbackCount * count = static_cast<CallbackCount *>(closure);
    count->calls++;
    count->color = *color;
}

// A ref'ed node (nodes go away through unref()).
template <class T>
struct Refed {
    T * node;
    Refed() : node(new T) { node->ref(); }
    ~Refed() { node->unref(); }
};

} // namespace

BOOST_AUTO_TEST_SUITE(TestSoFlColorEditor);

// Without parent the editor opens in its own window.
BOOST_AUTO_TEST_CASE(shouldBuildInOwnWindow) {
    SoFlColorEditor * editor = new SoFlColorEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoFlColorEditor::CONTINUOUS);
    BOOST_CHECK(editor->isTopLevelShell());
    BOOST_CHECK(editor->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(sliders(editor->getWidget()).size(), 6u);
    BOOST_CHECK(!editor->isAttached());
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    holdForInspection();
    delete editor;
}

// Regression: the user changes the editor embedded next to a viewer (slider,
// numeric field, slider set, WYSIWYG, Continuous) and closes the window;
// then the application deletes the editor and the viewer.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    Fl_Window * window = new Fl_Window(800, 400, "Closed by the user");
    window->end();
    Refed<SoSeparator> root;
    SoBaseColor * color = new SoBaseColor;
    root.node->addChild(color);
    root.node->addChild(new SoCube);
    SoFlExaminerViewer * viewer = new SoFlExaminerViewer(window);
    viewer->setSceneGraph(root.node);
    SoFlColorEditor * editor = new SoFlColorEditor(window);
    editor->attach(&color->rgb, 0);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    window->show();
    viewer->show();
    editor->show();
    processEvents();

    Fl_Widget * form = editor->getBaseWidget();
    BOOST_REQUIRE(form != NULL);
    moveSlider(sliders(form)[0], 400);
    Fl_Choice * choice = find<Fl_Choice>(editor, "The sliders shown");
    for (int set = 0; set <= SoFlColorEditor::RGB_HSV; set++) {
        choice->value(set);
        choice->do_callback();
        processEvents();
    }
    Fl_Check_Button * wysiwyg = find<Fl_Check_Button>(editor, "On: the bar");
    Fl_Check_Button * continuous = find<Fl_Check_Button>(editor, "On: the color");
    for (int value = 0; value < 2; value++) {
        wysiwyg->value(value == 0 ? !wysiwyg->value() : 1);
        wysiwyg->do_callback();
        continuous->value(value == 0 ? !continuous->value() : 1);
        continuous->do_callback();
    }
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoFlColorEditor::RGB_HSV);
    BOOST_CHECK(editor->isWYSIWYG());
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoFlColorEditor::CONTINUOUS);
    typeValue(find<Fl_Spinner>(editor, RED), 0.5);
    BOOST_CHECK_CLOSE(color->rgb[0][0], 0.5f, 1e-3);
    const int calls = count.calls;
    BOOST_CHECK(calls >= 2);

    // the user closes the window: the application deletes it
    // The color typed above scheduled a redraw of the viewer: it must not
    // reach the deleted GL window (use after free, crash on macOS).
    delete window;
    processEvents();
    BOOST_CHECK(editor->getWidget() == NULL);
    BOOST_CHECK(viewer->getGLWidget() == NULL);

    // the field still changes: the editor follows it without widgets
    color->rgb.setValue(0.1f, 0.2f, 0.3f);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.1f, 0.2f, 0.3f)));
    editor->setColor(SbColor(1, 1, 1));
    BOOST_CHECK_EQUAL(count.calls, calls);

    delete editor;
    delete viewer;
    processEvents();
}

// Regression: the same with the editor in its own window, closed by the
// user (e.g. the color editor of the directional light editor).
BOOST_AUTO_TEST_CASE(shouldSurviveOwnWindowClosedByUser) {
    Refed<SoMaterial> material;
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&material.node->diffuseColor);
    editor->show();
    processEvents();
    Fl_Widget * shell = editor->getShellWidget();
    BOOST_REQUIRE(shell != NULL);
    // the user closes the window (FLTK hides it) ...
    shell->do_callback();
    processEvents();
    BOOST_CHECK(!shell->visible());
    // ... and the application deletes it
    delete shell;
    processEvents();
    BOOST_CHECK(editor->getWidget() == NULL);

    material.node->diffuseColor.setValue(0.3f, 0.6f, 0.9f);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.3f, 0.6f, 0.9f)));
    editor->setCurrentSliders(SoFlColorEditor::HSV);
    editor->setWYSIWYG(TRUE);
    delete editor;
}

// A parent with its own layout: the size of the window and its resizable
// widget are left to the application.
BOOST_AUTO_TEST_CASE(shouldLeaveParentSizerToApplication) {
    Fl_Window * window = new Fl_Window(500, 300, "Layout");
    Fl_Box * canvas = new Fl_Box(0, 0, 300, 300, "canvas");
    window->resizable(canvas);
    window->end();
    SoFlColorEditor * editor = new SoFlColorEditor(window);
    BOOST_CHECK(window->resizable() == canvas);
    BOOST_CHECK_EQUAL(window->w(), 500);
    BOOST_CHECK_EQUAL(window->h(), 300);
    BOOST_CHECK(editor->getWidget()->parent() == window);
    BOOST_CHECK_EQUAL(window->children(), 2);
    // the application places the editor
    editor->getWidget()->resize(300, 0, 200, 300);
    BOOST_CHECK_EQUAL(editor->getWidget()->x(), 300);
    delete editor;
    BOOST_CHECK_EQUAL(window->children(), 1);
    BOOST_CHECK(window->resizable() == canvas);
    delete window;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldChangeFieldAndInvokeCallbacksFromSlider) {
    Refed<SoMaterial> material;
    material.node->diffuseColor.setValue(0, 0, 0);
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&material.node->diffuseColor);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);

    std::vector<Fl_Hor_Slider *> list = sliders(editor->getWidget());
    moveSlider(list[2], 750);   // blue
    BOOST_CHECK(sameColor(material.node->diffuseColor[0], SbColor(0, 0, 0.75f)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(count.color, SbColor(0, 0, 0.75f)));
    // the V slider follows
    BOOST_CHECK_EQUAL(sliderPosition(list[5]), 750);

    editor->removeColorChangedCallback(colorChangedCB, &count);
    moveSlider(list[0], 500);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(material.node->diffuseColor[0], SbColor(0.5f, 0, 0.75f)));
    delete editor;
}

// Attached to a color field, the editor shows its value and follows its
// changes; a change of the user goes to the field and to the callbacks.
BOOST_AUTO_TEST_CASE(shouldEditAttachedColorField) {
    Refed<SoBaseColor> base;
    base.node->rgb.setValue(0.2f, 0.4f, 0.6f);
    SoFlColorEditor * editor = new SoFlColorEditor;
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    SoMFColor & rgb = base.node->rgb;
    editor->attach(&rgb, 0, base.node);
    BOOST_CHECK(editor->isAttached());
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.2f, 0.4f, 0.6f)));
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, GREEN)), 400);
    BOOST_CHECK_CLOSE(find<Fl_Spinner>(editor, BLUE)->value(), 0.6, 1e-3);

    // the field changes elsewhere: the editor follows, no callback
    rgb.set1Value(0, SbColor(0.3f, 0.4f, 0.6f));
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, RED)), 300);
    BOOST_CHECK_EQUAL(count.calls, 0);

    moveSlider(find<Fl_Hor_Slider>(editor, RED), 900);
    BOOST_CHECK(sameColor(rgb[0], SbColor(0.9f, 0.4f, 0.6f)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(count.color, SbColor(0.9f, 0.4f, 0.6f)));

    typeValue(find<Fl_Spinner>(editor, BLUE), 0.1);
    BOOST_CHECK(sameColor(rgb[0], SbColor(0.9f, 0.4f, 0.1f)));
    BOOST_CHECK_EQUAL(count.calls, 2);

    // detached: the field and the editor go their own ways
    editor->detach();
    BOOST_CHECK(!editor->isAttached());
    rgb.set1Value(0, SbColor(0, 0, 0));
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.9f, 0.4f, 0.1f)));
    moveSlider(find<Fl_Hor_Slider>(editor, RED), 100);
    BOOST_CHECK(sameColor(rgb[0], SbColor(0, 0, 0)));

    editor->removeColorChangedCallback(colorChangedCB, &count);
    const int calls = count.calls;
    moveSlider(find<Fl_Hor_Slider>(editor, RED), 200);
    BOOST_CHECK_EQUAL(count.calls, calls);
    delete editor;
}

// An element past the first of a multiple-value field, and a single-value
// field.
BOOST_AUTO_TEST_CASE(shouldEditElementOfMultipleValueField) {
    Refed<SoMaterial> material;
    material.node->diffuseColor.set1Value(0, SbColor(1, 0, 0));
    material.node->diffuseColor.set1Value(1, SbColor(0, 1, 0));
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&material.node->diffuseColor, 1, material.node);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0, 1, 0)));
    moveSlider(find<Fl_Hor_Slider>(editor, BLUE), 500);
    BOOST_CHECK(sameColor(material.node->diffuseColor[1], SbColor(0, 1, 0.5f)));
    BOOST_CHECK(sameColor(material.node->diffuseColor[0], SbColor(1, 0, 0)));

    SoSFColor single;
    single.setValue(0.5f, 0.5f, 0.5f);
    editor->attach(&single);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.5f, 0.5f, 0.5f)));
    moveSlider(find<Fl_Hor_Slider>(editor, GREEN), 0);
    BOOST_CHECK(sameColor(single.getValue(), SbColor(0.5f, 0, 0.5f)));
    editor->detach();
    delete editor;
}

// A packed color keeps its alpha.
BOOST_AUTO_TEST_CASE(shouldKeepAlphaOfPackedColor) {
    Refed<SoPackedColor> packed;
    packed.node->orderedRGBA.set1Value(0, 0x11223344);
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&packed.node->orderedRGBA, 0, packed.node);
    BOOST_CHECK_CLOSE(editor->getColor()[0], 0x11 / 255.0f, 1e-3);
    moveSlider(find<Fl_Hor_Slider>(editor, RED), 1000);
    BOOST_CHECK_EQUAL(packed.node->orderedRGBA[0], 0xff223344u);
    delete editor;
}

// setColor() changes the editor and the field, not the callbacks.
BOOST_AUTO_TEST_CASE(shouldSetColorWithoutCallbacks) {
    SoSFColor field;
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&field);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    editor->setColor(SbColor(0.25f, 0.5f, 0.75f));
    BOOST_CHECK(sameColor(field.getValue(), SbColor(0.25f, 0.5f, 0.75f)));
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.25f, 0.5f, 0.75f)));
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, BLUE)), 750);
    BOOST_CHECK_EQUAL(count.calls, 0);
    editor->detach();
    delete editor;
}

// AFTER_ACCEPT: the field and the callbacks wait for Accept; back to
// CONTINUOUS, a change not accepted is applied.
BOOST_AUTO_TEST_CASE(shouldWaitForAccept) {
    SoSFColor field;
    field.setValue(0, 0, 0);
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&field);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);

    Fl_Check_Button * continuous = find<Fl_Check_Button>(editor, "On: the color");
    Fl_Button * accept = find<Fl_Button>(editor, "Apply the changes");
    BOOST_CHECK(continuous->value());
    BOOST_CHECK(!accept->active());
    continuous->value(0);
    continuous->do_callback();
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoFlColorEditor::AFTER_ACCEPT);
    BOOST_CHECK(accept->active());

    moveSlider(find<Fl_Hor_Slider>(editor, RED), 600);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.6f, 0, 0)));
    BOOST_CHECK(sameColor(field.getValue(), SbColor(0, 0, 0)));
    BOOST_CHECK_EQUAL(count.calls, 0);

    accept->do_callback();
    BOOST_CHECK(sameColor(field.getValue(), SbColor(0.6f, 0, 0)));
    BOOST_CHECK_EQUAL(count.calls, 1);

    moveSlider(find<Fl_Hor_Slider>(editor, GREEN), 300);
    editor->setUpdateFrequency(SoFlColorEditor::CONTINUOUS);
    BOOST_CHECK(continuous->value());
    BOOST_CHECK(!accept->active());
    BOOST_CHECK(sameColor(field.getValue(), SbColor(0.6f, 0.3f, 0)));
    BOOST_CHECK_EQUAL(count.calls, 2);
    editor->detach();
    delete editor;
}

// The slider set chooses the rows shown; the choice and the switches show
// the settings.
BOOST_AUTO_TEST_CASE(shouldShowTheRowsOfTheSliderSet) {
    SoFlColorEditor * editor = new SoFlColorEditor;
    Fl_Choice * sliders = find<Fl_Choice>(editor, "The sliders shown");
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoFlColorEditor::RGB_V);
    BOOST_CHECK_EQUAL(sliders->value(), (int) SoFlColorEditor::RGB_V);
    BOOST_CHECK(find<Fl_Hor_Slider>(editor, RED)->visible());
    BOOST_CHECK(!find<Fl_Hor_Slider>(editor, HUE)->visible());
    BOOST_CHECK(find<Fl_Hor_Slider>(editor, VALUE)->visible());

    // the user picks HSV
    sliders->value((int) SoFlColorEditor::HSV);
    sliders->do_callback();
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoFlColorEditor::HSV);
    BOOST_CHECK(!find<Fl_Hor_Slider>(editor, RED)->visible());
    BOOST_CHECK(find<Fl_Hor_Slider>(editor, HUE)->visible());

    editor->setCurrentSliders(SoFlColorEditor::NONE);
    BOOST_CHECK_EQUAL(sliders->value(), (int) SoFlColorEditor::NONE);
    BOOST_CHECK(!find<Fl_Hor_Slider>(editor, VALUE)->visible());

    Fl_Check_Button * wysiwyg = find<Fl_Check_Button>(editor, "On: the bar");
    BOOST_CHECK(!editor->isWYSIWYG());
    wysiwyg->value(1);
    wysiwyg->do_callback();
    BOOST_CHECK(editor->isWYSIWYG());
    delete editor;
}

// Brought to black by its value, a color gets its hue and saturation back.
BOOST_AUTO_TEST_CASE(shouldKeepHueAndSaturationThroughBlack) {
    SoFlColorEditor * editor = new SoFlColorEditor(NULL, NULL, TRUE);
    editor->setColor(SbColor(0.8f, 0.2f, 0.2f));
    moveSlider(find<Fl_Hor_Slider>(editor, VALUE), 0);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0, 0, 0)));
    moveSlider(find<Fl_Hor_Slider>(editor, VALUE), 800);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.8f, 0.2f, 0.2f)));
    delete editor;
}

// getEditor(): the node of sogui follows the editor, and a change of its
// color is a change of the user.
BOOST_AUTO_TEST_CASE(shouldKeepEditorNodeInStep) {
    SoSFColor field;
    SoFlColorEditor * editor = new SoFlColorEditor;
    editor->attach(&field);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    SoGuiColorEditor * node = editor->getEditor();
    BOOST_REQUIRE(node != NULL);
    BOOST_CHECK(editor->getEditor() == node);

    editor->setColor(SbColor(0.1f, 0.2f, 0.3f));
    BOOST_CHECK(sameColor(node->color.getValue(), SbColor(0.1f, 0.2f, 0.3f)));
    editor->setCurrentSliders(SoFlColorEditor::HSV);
    BOOST_CHECK_EQUAL(node->sliders.getValue(), (int) SoGuiColorEditor::HSV);

    node->color.setValue(0.7f, 0.6f, 0.5f);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.7f, 0.6f, 0.5f)));
    BOOST_CHECK(sameColor(field.getValue(), SbColor(0.7f, 0.6f, 0.5f)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    editor->detach();
    delete editor;
}

// Embedded: the editor is a subwindow of the application window, as wide
// as the window, and leaves it when deleted.
BOOST_AUTO_TEST_CASE(shouldEmbedInApplicationWindow) {
    Fl_Window * window = new Fl_Window(500, 300);
    window->end();
    SoFlColorEditor * editor = new SoFlColorEditor(window);
    Fl_Widget * form = editor->getBaseWidget();
    BOOST_REQUIRE(form != NULL);
    BOOST_CHECK(form->parent() == window);
    BOOST_CHECK_EQUAL(form->w(), 500);
    delete editor;
    BOOST_CHECK_EQUAL(window->children(), 0);
    delete window;
}

BOOST_AUTO_TEST_SUITE_END()
