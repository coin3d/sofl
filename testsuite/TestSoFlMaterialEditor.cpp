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
#include "Inventor/Fl/editors/SoFlMaterialEditor.h"
#include "Inventor/Fl/editors/SoFlColorEditor.h"
#include "Inventor/Fl/SoFlDirectionalLightEditor.h"
#include "Inventor/Fl/SoFlGraphEditor.h"
#include "Inventor/Fl/SoFlMaterialList.h"
#include "Inventor/Fl/viewers/SoFlExaminerViewer.h"

#include <Inventor/SbColor.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/VRMLnodes/SoVRMLMaterial.h>

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Window.H>

#include <cstring>
#include <string>
#include <vector>

#include "TestHold.h"
#include "TestWidgets.h"

// SoFl is initialized once, in TestSuiteMain.cpp.

using namespace testwidgets;

namespace {

template <class T>
T *
find(SoFlMaterialEditor * editor, const char * tip) {
    T * w = findWidget<T>(editor->getBaseWidget(), tip);
    BOOST_REQUIRE(w != NULL);
    return w;
}

// the tooltips of the rows start with these words
const char * const DIFFUSE = "Intensity of the diffuse";
const char * const EMISSIVE = "Intensity of the emissive";
const char * const SHININESS = "Shininess";
const char * const TRANSPARENCY = "Transparency";
const char * const AMBIENT = "Intensity of the ambient";

struct CallbackCount {
    int calls = 0;
    float transparency = -1.0f;
};

void
materialChangedCB(void * closure, const SoMaterial * material) {
    CallbackCount * count = static_cast<CallbackCount *>(closure);
    count->calls++;
    count->transparency = material->transparency[0];
}

// two sets of values: the editor works on the second one
SoMaterial *
twoMaterials() {
    SoMaterial * material = new SoMaterial;
    material->diffuseColor.set1Value(0, SbColor(0.8f, 0.1f, 0.1f));
    material->diffuseColor.set1Value(1, SbColor(0.1f, 0.6f, 0.2f));
    material->shininess.set1Value(0, 0.2f);
    material->shininess.set1Value(1, 0.7f);
    material->transparency.set1Value(0, 0.0f);
    material->transparency.set1Value(1, 0.25f);
    return material;
}

} // namespace

BOOST_AUTO_TEST_SUITE(TestSoFlMaterialEditor);

// Without parent the editor opens in its own window, titled "Material
// Editor", with native controls.
BOOST_AUTO_TEST_CASE(shouldBuildInOwnWindow) {
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->isTopLevelShell());
    BOOST_CHECK(editor->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK(!editor->isOfType(SoFlRenderArea::getClassTypeId()));
    BOOST_CHECK(SoFlMaterialEditor::getClassTypeId() != SoType::badType());
    BOOST_CHECK_EQUAL(std::string(editor->getTitle()), "Material Editor");
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoFlMaterialEditor::CONTINUOUS);
    BOOST_CHECK(!editor->isAttached());

    static const char * const rows[] = {AMBIENT, "Intensity of the diffuse", "Intensity of the specular",
                                        EMISSIVE, SHININESS, TRANSPARENCY};
    for (const char * row : rows) {
        BOOST_TEST_CONTEXT(row) {
            BOOST_CHECK(findWidget<Fl_Hor_Slider>(editor->getBaseWidget(), row) != NULL);
            BOOST_CHECK(findWidget<Fl_Spinner>(editor->getBaseWidget(), row) != NULL);
        }
    }
    BOOST_CHECK(find<Fl_Button>(editor, "Open the color editor on the diffuse") != NULL);
    BOOST_CHECK(find<Fl_Check_Button>(editor, "On: the material") != NULL);
    BOOST_CHECK(find<Fl_Button>(editor, "Apply the changes") != NULL);
    // the preview: a window of its own inside the form
    bool preview = false;
    Fl_Group * base = editor->getBaseWidget()->as_group();
    for (int i = 0; i < base->children(); i++) {
        Fl_Widget * w = base->child(i);
        if (w->tooltip() && !std::strncmp(w->tooltip(), "Preview of the material", 23)) preview = true;
    }
    BOOST_CHECK(preview);

    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    Fl_Widget * shell = editor->getShellWidget();
    BOOST_REQUIRE(shell != NULL);
    BOOST_CHECK_EQUAL(std::string(shell->label()), "Material Editor");
    holdForInspection();
    delete editor;
}

// Every button, slider and field explains itself.
BOOST_AUTO_TEST_CASE(shouldHaveTooltips) {
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    std::vector<std::string> missing;
    controlsWithoutTooltip(editor->getBaseWidget(), missing);
    BOOST_CHECK_MESSAGE(missing.empty(), "without tooltip: " << join(missing));
    BOOST_CHECK(find<Fl_Button>(editor, "Apply the changes")->tooltip() != NULL);
    delete editor;
}

// The editor shows the values at the index of the attached material and
// follows their changes; detached, it keeps its own values.
BOOST_AUTO_TEST_CASE(shouldFollowAttachedMaterial) {
    SoMaterial * material = twoMaterials();
    material->ref();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    editor->attach(material, 1);
    BOOST_CHECK(editor->isAttached());
    BOOST_CHECK(!editor->isAttachedVRML());
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.1f, 0.6f, 0.2f)));
    BOOST_CHECK_CLOSE(find<Fl_Spinner>(editor, TRANSPARENCY)->value(), 0.25, 1e-3);
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, SHININESS)), 700);
    // V of the diffuse color
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, DIFFUSE)), 600);

    material->transparency.set1Value(1, 0.5f);
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, TRANSPARENCY)), 500);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.5f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 0);

    editor->detach();
    BOOST_CHECK(!editor->isAttached());
    material->transparency.set1Value(1, 0.9f);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.5f, 1e-3);
    delete editor;
    material->unref();
}

// A change of the user goes to the values at the index and to the
// callbacks; the other values stay.
BOOST_AUTO_TEST_CASE(shouldChangeMaterialAndInvokeCallbacks) {
    SoMaterial * material = twoMaterials();
    material->ref();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    editor->attach(material, 1);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    typeValue(find<Fl_Spinner>(editor, TRANSPARENCY), 0.75);
    BOOST_CHECK_CLOSE(material->transparency[1], 0.75f, 1e-3);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.0f, 1e-3);
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, TRANSPARENCY)), 750);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_CLOSE(count.transparency, 0.75f, 1e-3);

    // intensity of the diffuse color: hue and saturation stay
    moveSlider(find<Fl_Hor_Slider>(editor, DIFFUSE), 300);
    BOOST_CHECK(sameColor(material->diffuseColor[1], SbColor(0.05f, 0.3f, 0.1f)));
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0.8f, 0.1f, 0.1f)));
    BOOST_CHECK_EQUAL(count.calls, 2);
    // to black and back: the color comes back
    moveSlider(find<Fl_Hor_Slider>(editor, DIFFUSE), 0);
    moveSlider(find<Fl_Hor_Slider>(editor, DIFFUSE), 600);
    BOOST_CHECK(sameColor(material->diffuseColor[1], SbColor(0.1f, 0.6f, 0.2f)));

    moveSlider(find<Fl_Hor_Slider>(editor, EMISSIVE), 500);
    BOOST_CHECK(sameColor(material->emissiveColor[1], SbColor(0.5f, 0.5f, 0.5f)));

    editor->removeMaterialChangedCallback(materialChangedCB, &count);
    const int calls = count.calls;
    moveSlider(find<Fl_Hor_Slider>(editor, SHININESS), 100);
    BOOST_CHECK_CLOSE(material->shininess[1], 0.1f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, calls);

    delete editor;
    material->unref();
}

// setMaterial() changes the editor and the attached material, not the
// callbacks.
BOOST_AUTO_TEST_CASE(shouldSetMaterialWithoutCallbacks) {
    SoMaterial * attached = new SoMaterial;
    attached->ref();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    editor->attach(attached);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    SoMaterial * gold = new SoMaterial;
    gold->ref();
    gold->diffuseColor.setValue(0.75f, 0.6f, 0.2f);
    gold->specularColor.setValue(0.6f, 0.55f, 0.35f);
    gold->shininess = 0.4f;
    editor->setMaterial(*gold);
    BOOST_CHECK(sameColor(attached->diffuseColor[0], SbColor(0.75f, 0.6f, 0.2f)));
    BOOST_CHECK(sameColor(attached->specularColor[0], SbColor(0.6f, 0.55f, 0.35f)));
    BOOST_CHECK_CLOSE(attached->shininess[0], 0.4f, 1e-3);
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, SHININESS)), 400);
    BOOST_CHECK_EQUAL(count.calls, 0);

    delete editor;
    gold->unref();
    attached->unref();
}

// AFTER_ACCEPT: the attached material and the callbacks wait for Accept.
BOOST_AUTO_TEST_CASE(shouldWaitForAccept) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    editor->attach(material);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    Fl_Check_Button * continuous = find<Fl_Check_Button>(editor, "On: the material");
    Fl_Button * accept = find<Fl_Button>(editor, "Apply the changes");
    BOOST_CHECK(continuous->value());
    BOOST_CHECK(!accept->active());
    continuous->value(0);
    continuous->do_callback();
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoFlMaterialEditor::AFTER_ACCEPT);
    BOOST_CHECK(accept->active());

    moveSlider(find<Fl_Hor_Slider>(editor, TRANSPARENCY), 400);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.4f, 1e-3);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.0f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 0);

    accept->do_callback();
    BOOST_CHECK_CLOSE(material->transparency[0], 0.4f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 1);

    // back to CONTINUOUS: a change not accepted is applied
    moveSlider(find<Fl_Hor_Slider>(editor, TRANSPARENCY), 600);
    editor->setUpdateFrequency(SoFlMaterialEditor::CONTINUOUS);
    BOOST_CHECK(continuous->value());
    BOOST_CHECK_CLOSE(material->transparency[0], 0.6f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 2);

    delete editor;
    material->unref();
}

// "Color..." opens a color editor on that color of the material: its
// changes reach the attached material and the callbacks.
BOOST_AUTO_TEST_CASE(shouldEditColorWithColorEditor) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->specularColor.setValue(0.2f, 0.3f, 0.4f);
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    editor->attach(material);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    find<Fl_Button>(editor, "Open the color editor on the specular")->do_callback();
    Fl_Window * colorShell = findWindow("Specular Color");
    BOOST_REQUIRE(colorShell != NULL);
    // the R slider of the color editor
    Fl_Hor_Slider * red = findWidget<Fl_Hor_Slider>(colorShell, NULL);
    BOOST_REQUIRE(red != NULL);
    BOOST_CHECK_EQUAL(sliderPosition(red), 200);
    moveSlider(red, 900);
    BOOST_CHECK(sameColor(material->specularColor[0], SbColor(0.9f, 0.3f, 0.4f)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_EQUAL(sliderPosition(find<Fl_Hor_Slider>(editor, "Intensity of the specular")), 900);

    // the user closes the color editor, then opens it on another color
    colorShell->do_callback();
    BOOST_CHECK(!colorShell->shown());
    find<Fl_Button>(editor, "Open the color editor on the ambient")->do_callback();
    BOOST_CHECK(findWindow("Ambient Color") != NULL);

    delete editor;
    BOOST_CHECK(findWindow("Ambient Color") == NULL);
    material->unref();
}

// A VRML material: its ambient intensity is a gray ambient color.
BOOST_AUTO_TEST_CASE(shouldEditVRMLMaterial) {
    SoVRMLMaterial * material = new SoVRMLMaterial;
    material->ref();
    material->ambientIntensity = 0.4f;
    material->diffuseColor.setValue(0.1f, 0.2f, 0.9f);
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    editor->attach(material);
    BOOST_CHECK(editor->isAttachedVRML());
    BOOST_CHECK(sameColor(editor->getMaterial().ambientColor[0], SbColor(0.4f, 0.4f, 0.4f)));
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.1f, 0.2f, 0.9f)));
    moveSlider(find<Fl_Hor_Slider>(editor, AMBIENT), 700);
    BOOST_CHECK_CLOSE(material->ambientIntensity.getValue(), 0.7f, 1e-3);
    typeValue(find<Fl_Spinner>(editor, TRANSPARENCY), 0.3);
    BOOST_CHECK_CLOSE(material->transparency.getValue(), 0.3f, 1e-3);
    delete editor;
    material->unref();
}

// getEditor(): the node of sogui, following the update frequency.
BOOST_AUTO_TEST_CASE(shouldKeepEditorNodeInStep) {
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    SoGuiMaterialEditor * node = editor->getEditor();
    BOOST_REQUIRE(node != NULL);
    BOOST_CHECK(editor->getEditor() == node);
    BOOST_CHECK_EQUAL(node->update.getValue(), (int) SoGuiMaterialEditor::CONTINUOUS);
    editor->setUpdateFrequency(SoFlMaterialEditor::AFTER_ACCEPT);
    BOOST_CHECK_EQUAL(node->update.getValue(), (int) SoGuiMaterialEditor::AFTER_ACCEPT);
    delete editor;
}

// Embedded: the editor is a subwindow of the application window, as wide
// as the window, and leaves it when deleted.
BOOST_AUTO_TEST_CASE(shouldEmbedInApplicationWindow) {
    Fl_Window * window = new Fl_Window(700, 300);
    window->end();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor(window);
    Fl_Widget * form = editor->getBaseWidget();
    BOOST_REQUIRE(form != NULL);
    BOOST_CHECK(form->parent() == window);
    BOOST_CHECK_EQUAL(form->w(), 700);
    delete editor;
    BOOST_CHECK_EQUAL(window->children(), 0);
    delete window;
}

// Regression: the user changes the editor embedded next to a viewer and
// closes the window; then the application deletes the editor and the
// viewer.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    Fl_Window * window = new Fl_Window(1000, 420, "Closed by the user");
    window->end();
    SoSeparator * root = new SoSeparator;
    root->ref();
    SoMaterial * material = new SoMaterial;
    root->addChild(material);
    root->addChild(new SoCube);
    SoFlExaminerViewer * viewer = new SoFlExaminerViewer(window);
    viewer->setSceneGraph(root);
    SoFlMaterialEditor * editor = new SoFlMaterialEditor(window);
    editor->attach(material);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);
    window->show();
    viewer->show();
    editor->show();
    processEvents();

    moveSlider(find<Fl_Hor_Slider>(editor, DIFFUSE), 400);
    Fl_Check_Button * continuous = find<Fl_Check_Button>(editor, "On: the material");
    continuous->value(0);
    continuous->do_callback();
    continuous->value(1);
    continuous->do_callback();
    find<Fl_Button>(editor, "Open the color editor on the diffuse")->do_callback();
    processEvents();
    const int calls = count.calls;
    BOOST_CHECK(calls >= 1);

    // the user closes the window: the application deletes it
    delete window;
    processEvents();
    BOOST_CHECK(editor->getWidget() == NULL);

    // the material still changes: the editor follows it without widgets
    material->transparency.setValue(0.2f);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.2f, 1e-3);
    editor->setMaterial(*material);
    editor->setUpdateFrequency(SoFlMaterialEditor::AFTER_ACCEPT);
    BOOST_CHECK_EQUAL(count.calls, calls);

    delete editor;
    delete viewer;
    root->unref();
    processEvents();
}

// The same with the editor in its own window, closed by the user.
BOOST_AUTO_TEST_CASE(shouldSurviveOwnWindowClosedByUser) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor;
    editor->attach(material);
    editor->show();
    processEvents();
    Fl_Widget * shell = editor->getShellWidget();
    BOOST_REQUIRE(shell != NULL);
    shell->do_callback();
    processEvents();
    BOOST_CHECK(!shell->visible());
    delete shell;
    processEvents();
    BOOST_CHECK(editor->getWidget() == NULL);

    material->diffuseColor.setValue(0.3f, 0.6f, 0.9f);
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.3f, 0.6f, 0.9f)));
    delete editor;
    material->unref();
}

// A parent with its own layout: the size of the window and its resizable
// widget are left to the application.
BOOST_AUTO_TEST_CASE(shouldLeaveParentSizerToApplication) {
    Fl_Window * window = new Fl_Window(900, 300, "Layout");
    Fl_Box * canvas = new Fl_Box(0, 0, 300, 300, "canvas");
    window->resizable(canvas);
    window->end();
    SoFlMaterialEditor * editor = new SoFlMaterialEditor(window);
    BOOST_CHECK(window->resizable() == canvas);
    BOOST_CHECK_EQUAL(window->w(), 900);
    BOOST_CHECK_EQUAL(window->h(), 300);
    BOOST_CHECK(editor->getWidget()->parent() == window);
    BOOST_CHECK_EQUAL(window->children(), 2);
    delete editor;
    BOOST_CHECK_EQUAL(window->children(), 1);
    BOOST_CHECK(window->resizable() == canvas);
    delete window;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()

// *************************************************************************

// The title of every editor in its own window, and the tooltips of its
// controls.
BOOST_AUTO_TEST_SUITE(TestSoFlEditors);

BOOST_AUTO_TEST_CASE(shouldHaveTitlesAndTooltips) {
    struct Expected {
        SoFlComponent * editor;
        const char * title;
    };
    const Expected editors[] = {
        {new SoFlColorEditor, "Color Editor"},
        {new SoFlMaterialEditor, "Material Editor"},
        {new SoFlDirectionalLightEditor, "Dir Light Editor"},
        {new SoFlMaterialList, "Material List"},
        {new SoFlGraphEditor, "Graph Editor"},
    };
    for (const Expected & e : editors) {
        BOOST_TEST_CONTEXT(e.title) {
            BOOST_CHECK_EQUAL(std::string(e.editor->getTitle()), e.title);
            e.editor->show();
            processEvents();
            Fl_Widget * shell = e.editor->getShellWidget();
            BOOST_REQUIRE(shell != NULL);
            BOOST_CHECK_EQUAL(std::string(shell->label()), e.title);
            std::vector<std::string> missing;
            controlsWithoutTooltip(e.editor->getBaseWidget(), missing);
            BOOST_CHECK_MESSAGE(missing.empty(), "without tooltip: " << join(missing));
        }
    }
    for (const Expected & e : editors) delete e.editor;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()
