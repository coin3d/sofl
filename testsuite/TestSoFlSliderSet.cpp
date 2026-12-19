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
 * IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE ARE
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
#include "Inventor/Fl/SoFlSliderSet.h"
#include "Inventor/Fl/SoFlLightSliderSet.h"
#include "Inventor/Fl/SoFlMaterialSliderSet.h"
#include "Inventor/Fl/SoFlTransformSliderSet.h"
#include "Inventor/Fl/SoFlSlider.h"

#include <Inventor/SbRotation.h>
#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPointLight.h>
#include <Inventor/nodes/SoSpotLight.h>
#include <Inventor/nodes/SoTransform.h>

#include <FL/Fl_Box.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Value_Input.H>
#include <FL/Fl_Window.H>

#include "TestHold.h"
#include "TestWidgets.h"

#include <cmath>
#include <cstring>
#include <string>

// SoFl is initialized once, in TestSuiteMain.cpp.

namespace {

    using testwidgets::findWidget;
    using testwidgets::moveSlider;
    using testwidgets::processEvents;
    using testwidgets::sliderPosition;

    // A ref'ed node: nodes have a protected destructor, they go away
    // through unref() (Coin reference counting).
    template <class T>
    struct Refed {
        T * node;
        Refed(void) : node(new T) { node->ref(); }
        ~Refed(void) { node->unref(); }
        T * operator->(void) const { return node; }
    };

    // A shown top-level window: the slider set needs a parent to embed into
    // when the test must not open the window of the component.
    struct TestWindow {
        Fl_Window * window;
        TestWindow(void) : window(new Fl_Window(400, 300))
        { window->end(); }
        ~TestWindow(void) { delete window; }
    };

    // The slider and the numeric field of the title in a slider set (they
    // have the title as tooltip, the field also its explanation).
    Fl_Slider *
    sliderOf(SoFlSliderSet * set, const std::string & title) {
        return findWidget<Fl_Slider>(set->getBaseWidget(), title.c_str());
    }

    Fl_Value_Input *
    fieldOf(SoFlSliderSet * set, const std::string & title) {
        return findWidget<Fl_Value_Input>(set->getBaseWidget(), title.c_str());
    }

    // what the user does: type a value in the numeric field
    void
    typeIn(Fl_Value_Input * field, double value) {
        field->value(value);
        field->do_callback();
    }

    bool
    hasLabel(Fl_Widget * widget, const char * label) {
        Fl_Group * group = widget->as_group();
        for (int i = 0; i < group->children(); i++) {
            Fl_Widget * w = group->child(i);
            if (dynamic_cast<Fl_Box *>(w) && w->label() && !std::strcmp(w->label(), label))
                return true;
            if (Fl_Group * inner = w->as_group())
                if (hasLabel(inner, label)) return true;
        }
        return false;
    }

    // what the user does: move the slider of a SoFlSlider to a value (the
    // slider reports 0..1, SoFlSlider maps it onto its range)
    // getWidget() is the row: [label, Fl_Slider, field].
    inline void
    userMovesSlider(SoFlSlider * slider, float value) {
        Fl_Group * row = dynamic_cast<Fl_Group *>(slider->getWidget());
        BOOST_REQUIRE(row != NULL);
        BOOST_REQUIRE_EQUAL(row->children(), 3);
        Fl_Slider * w = dynamic_cast<Fl_Slider *>(row->child(1));
        BOOST_REQUIRE(w != NULL);
        float lo, hi;
        slider->getRange(lo, hi);
        w->value((value - lo) / (hi - lo));
        w->do_callback();
    }

    struct SliderCalls {
        int calls;
        std::string title;
        float value;
        SliderCalls() : calls(0), value(0) {}
    };

    void
    sliderCB(void * closure, const char * title, float value) {
        SliderCalls * c = static_cast<SliderCalls *>(closure);
        ++c->calls;
        c->title = title;
        c->value = value;
    }

    SbRotation
    euler(float x, float y, float z) {
        const float r = float(M_PI / 180.0);
        return SbRotation(SbVec3f(1, 0, 0), x * r) *
               SbRotation(SbVec3f(0, 1, 0), y * r) *
               SbRotation(SbVec3f(0, 0, 1), z * r);
    }

    bool
    sameRotation(const SbRotation & a, const SbRotation & b) {
        // q and -q are the same rotation
        return a.equals(b, 1e-4f) || a.equals(SbRotation(-b.getValue()[0], -b.getValue()[1],
                                                         -b.getValue()[2], -b.getValue()[3]), 1e-4f);
    }
} // namespace

BOOST_AUTO_TEST_SUITE(TestSoFlSlider);

BOOST_AUTO_TEST_CASE(shouldKeepValueAndRangeAndCallOnUserChanges) {
    TestWindow testwin;
    SoFlSlider slider("Size");
    BOOST_CHECK_EQUAL(std::string(slider.getTitle()), "Size");
    slider.setRange(0.0f, 2.0f);
    slider.setValue(0.5f);
    BOOST_CHECK_CLOSE(slider.getValue(), 0.5f, 1e-4);

    // a value out of the range widens the range
    slider.setValue(3.0f);
    float lo, hi;
    slider.getRange(lo, hi);
    BOOST_CHECK_CLOSE(hi, 3.0f, 1e-4);
    BOOST_CHECK_CLOSE(lo, 0.0f, 1e-4);
    slider.setRange(0.0f, 2.0f);
    slider.setValue(1.0f);

    SliderCalls calls;
    slider.addCallback(sliderCB, &calls);
    slider.buildWidget(testwin.window);
    BOOST_REQUIRE(slider.getWidget() != NULL);
    Fl_Group * row = dynamic_cast<Fl_Group *>(slider.getWidget());
    Fl_Slider * w = findWidget<Fl_Slider>(row, "Size");
    Fl_Value_Input * field = findWidget<Fl_Value_Input>(row, "Size");
    BOOST_REQUIRE(w != NULL);
    BOOST_REQUIRE(field != NULL);
    BOOST_CHECK_EQUAL(sliderPosition(w), 500);
    BOOST_CHECK_CLOSE(field->value(), 1.0, 1e-4);
    BOOST_CHECK(w->tooltip() != NULL && w->tooltip()[0]);
    BOOST_CHECK(field->tooltip() != NULL && field->tooltip()[0]);

    // setValue() does not call back; the user does
    BOOST_CHECK_EQUAL(calls.calls, 0);
    moveSlider(w, 250);
    BOOST_CHECK_EQUAL(calls.calls, 1);
    BOOST_CHECK_EQUAL(calls.title, "Size");
    BOOST_CHECK_CLOSE(calls.value, 0.5f, 1e-3);
    BOOST_CHECK_CLOSE(field->value(), 0.5, 1e-3);
    typeIn(field, 1.5);
    BOOST_CHECK_EQUAL(calls.calls, 2);
    BOOST_CHECK_CLOSE(slider.getValue(), 1.5f, 1e-4);
    BOOST_CHECK_EQUAL(sliderPosition(w), 750);

    slider.removeCallback(sliderCB, &calls);
    moveSlider(w, 100);
    BOOST_CHECK_EQUAL(calls.calls, 2);
}

BOOST_AUTO_TEST_SUITE_END();

BOOST_AUTO_TEST_SUITE(TestSoFlSliderSet);

BOOST_AUTO_TEST_CASE(shouldHaveDefaultTitlesAndOwnWindows) {
    struct Expected {
        SoFlSliderSet * set;
        const char * title;
    };
    SoMaterial * material = new SoMaterial;
    const Expected sets[] = {
        {new SoFlLightSliderSet(NULL, NULL, TRUE, new SoDirectionalLight), "Light Slider Set"},
        {new SoFlMaterialSliderSet(NULL, NULL, TRUE, material), "Material Slider Set"},
        {new SoFlTransformSliderSet(NULL, NULL, TRUE, new SoTransform), "Transform Slider Set"},
    };
    for (const Expected & e : sets) {
        BOOST_TEST_CONTEXT(e.title) {
            BOOST_CHECK(e.set->isOfType(SoFlSliderSetBase::getClassTypeId()));
            BOOST_CHECK_EQUAL(std::string(e.set->getTitle()), e.title);
            BOOST_CHECK(e.set->getNode() != NULL);
            e.set->show();
            processEvents();
            Fl_Widget * shell = e.set->getShellWidget();
            BOOST_REQUIRE(shell != NULL);
            BOOST_CHECK_EQUAL(std::string(shell->label()), e.title);
            int width = 0, height = 0;
            e.set->getLayoutSize(width, height);
            BOOST_CHECK_GT(width, 100);
            BOOST_CHECK_GT(height, 100);
        }
    }
    BOOST_CHECK_EQUAL(sets[1].set->getNumSliders(), 14);
    BOOST_CHECK_EQUAL(sets[2].set->getNumSliders(), 12);
    holdForInspection();
    // the nodes are ref'ed by the slider sets: still alive
    material->ref();
    for (const Expected & e : sets) delete static_cast<SoFlComponent *>(e.set);
    BOOST_CHECK_EQUAL(material->getRefCount(), 1);
    material->unref();
    processEvents();
}

// A material slider set edits a material: one slider per color component
// (4 colors x 3) plus shininess and transparency.
BOOST_AUTO_TEST_CASE(shouldBuildMaterialSliders) {
    TestWindow testwin;
    Refed<SoMaterial> material;
    SoFlMaterialSliderSet set(testwin.window, NULL, TRUE, material.node);

    BOOST_CHECK(set.getNode() == material.node);
    BOOST_CHECK_EQUAL(set.getNumSliders(), 14); // 4x3 color + 2 surface

    // each slider reads its value from the node
    SoFlSlider * red = set.findSlider("Diffuse Red");
    BOOST_REQUIRE(red != NULL);
    BOOST_CHECK_CLOSE(red->getValue(), 0.8f, 0.001f); // the default diffuse red

    // setting through a slider changes the node at once
    SoFlSlider * shininess = set.findSlider("Shininess");
    BOOST_REQUIRE(shininess != NULL);
    userMovesSlider(shininess, 0.5f);      // as the user would
    BOOST_CHECK_EQUAL(material.node->shininess[0], 0.5f);

    set.setNode(NULL);
    BOOST_CHECK(set.getNode() == NULL);
    BOOST_CHECK_EQUAL(set.getNumSliders(), 0);
}

// A light slider set follows the type of the light: a directional light
// has direction sliders but no location; a spot light has all of them.
BOOST_AUTO_TEST_CASE(lightSlidersShouldFollowTheTypeOfLight) {
    TestWindow testwin;
    SoFlLightSliderSet * set = new SoFlLightSliderSet(testwin.window);
    set->setNode(new SoDirectionalLight);
    // intensity + 3 color + 3 direction
    BOOST_CHECK_EQUAL(set->getNumSliders(), 7);
    BOOST_CHECK(set->findSlider("Intensity") != NULL);
    BOOST_CHECK(set->findSlider("Blue") != NULL);
    BOOST_CHECK(set->findSlider("Direction Z") != NULL);
    BOOST_CHECK(set->findSlider("Location X") == NULL);

    set->setNode(new SoPointLight);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 7);
    BOOST_CHECK(set->findSlider("Location X") != NULL);
    BOOST_CHECK(set->findSlider("Direction Z") == NULL);
    // the old widgets are gone
    BOOST_CHECK(sliderOf(set, "Direction Z") == NULL);
    BOOST_CHECK(sliderOf(set, "Location X") != NULL);

    SoSpotLight * spot = new SoSpotLight;
    spot->cutOffAngle = float(M_PI / 6.0);
    set->setNode(spot);
    // intensity + 3 color + 3 location + 3 direction + drop off + cut off
    BOOST_CHECK_EQUAL(set->getNumSliders(), 12);
    BOOST_REQUIRE(set->findSlider("Cut Off Angle") != NULL);
    BOOST_CHECK_CLOSE(set->findSlider("Cut Off Angle")->getValue(), 30.0f, 1e-3);
    moveSlider(sliderOf(set, "Cut Off Angle"), 500);   // 45 degrees
    BOOST_CHECK_CLOSE(spot->cutOffAngle.getValue(), float(M_PI / 4.0), 1e-3);
    delete set;
    processEvents();
}

// A node of a type the set does not edit is refused (with a warning).
BOOST_AUTO_TEST_CASE(shouldRefuseNodesOfOtherTypes) {
    TestWindow testwin;
    SoFlMaterialSliderSet * set = new SoFlMaterialSliderSet(testwin.window);
    BOOST_CHECK(set->getNode() == NULL);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 0);
    BOOST_CHECK(hasLabel(set->getBaseWidget(), "No node to edit"));
    SoCube * cube = new SoCube;
    cube->ref();
    set->setNode(cube);   // a warning
    BOOST_CHECK(set->getNode() == NULL);
    BOOST_CHECK_EQUAL(cube->getRefCount(), 1);
    cube->unref();

    SoMaterial * material = new SoMaterial;
    set->setNode(material);
    BOOST_CHECK(set->getNode() == material);
    BOOST_CHECK(!hasLabel(set->getBaseWidget(), "No node to edit"));
    set->setNode(NULL);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 0);
    BOOST_CHECK(hasLabel(set->getBaseWidget(), "No node to edit"));
    delete set;
    processEvents();
}

BOOST_AUTO_TEST_CASE(slidersShouldChangeTheMaterial) {
    TestWindow testwin;
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->diffuseColor.setValue(0.8f, 0.2f, 0.1f);
    SoFlMaterialSliderSet * set =
        new SoFlMaterialSliderSet(testwin.window, NULL, TRUE, material);
    BOOST_CHECK_CLOSE(set->findSlider("Diffuse Red")->getValue(), 0.8f, 1e-4);

    moveSlider(sliderOf(set, "Diffuse Green"), 500);
    BOOST_CHECK_CLOSE(material->diffuseColor[0][1], 0.5f, 1e-3);
    BOOST_CHECK_CLOSE(material->diffuseColor[0][0], 0.8f, 1e-4);
    typeIn(fieldOf(set, "Transparency"), 0.25);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.25f, 1e-4);
    moveSlider(sliderOf(set, "Emissive Blue"), 1000);
    BOOST_CHECK_CLOSE(material->emissiveColor[0][2], 1.0f, 1e-4);
    delete set;
    material->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(slidersShouldFollowTheNode) {
    TestWindow testwin;
    SoDirectionalLight * light = new SoDirectionalLight;
    light->ref();
    SoFlLightSliderSet * set = new SoFlLightSliderSet(testwin.window, NULL, TRUE, light);
    light->intensity = 0.3f;
    light->direction.setValue(0.0f, -1.0f, 0.0f);
    processEvents();
    BOOST_CHECK_CLOSE(set->findSlider("Intensity")->getValue(), 0.3f, 1e-4);
    BOOST_CHECK_CLOSE(fieldOf(set, "Intensity")->value(), 0.3, 1e-3);
    BOOST_CHECK_EQUAL(sliderPosition(sliderOf(set, "Intensity")), 300);
    BOOST_CHECK_CLOSE(set->findSlider("Direction Y")->getValue(), -1.0f, 1e-4);
    delete set;
    // no sensor left on the node
    light->intensity = 0.5f;
    processEvents();
    light->unref();
}

// A node of a type the set does not edit is refused (with a warning).
BOOST_AUTO_TEST_CASE(shouldRefuseForeignNodes) {
    Refed<SoTransform> transform;
    TestWindow testwin;
    SoFlMaterialSliderSet set(testwin.window, NULL, TRUE);
    set.setNode(transform.node);
    BOOST_CHECK(set.getNode() == NULL);
}

// The transform slider set edits translation, rotation (euler angles),
// scale and center: four groups of three sliders; the angles are in degrees.
BOOST_AUTO_TEST_CASE(transformShouldUseAnglesInDegrees) {
    TestWindow testwin;
    SoTransform * xf = new SoTransform;
    xf->ref();
    SoFlTransformSliderSet * set =
        new SoFlTransformSliderSet(testwin.window, NULL, TRUE, xf);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 12);
    BOOST_REQUIRE(set->findSlider("Rotation X") != NULL);

    SoFlSlider * tx = set->findSlider("Translation X");
    BOOST_REQUIRE(tx != NULL);
    userMovesSlider(tx, 2.5f);
    BOOST_CHECK_EQUAL(xf->translation.getValue()[0], 2.5f);
    // a change of the node elsewhere moves the sliders (the node sensor)
    xf->translation.setValue(1.0f, 2.0f, 3.0f);
    BOOST_CHECK_CLOSE(tx->getValue(), 1.0f, 0.001f);

    // the sliders build Rx * Ry * Rz
    typeIn(fieldOf(set, "Rotation X"), 30.0);
    typeIn(fieldOf(set, "Rotation Y"), 45.0);
    typeIn(fieldOf(set, "Rotation Z"), 60.0);
    BOOST_CHECK(sameRotation(xf->rotation.getValue(), euler(30, 45, 60)));
    // the angles stay as typed
    BOOST_CHECK_CLOSE(set->findSlider("Rotation X")->getValue(), 30.0f, 1e-3);
    BOOST_CHECK_CLOSE(set->findSlider("Rotation Y")->getValue(), 45.0f, 1e-3);
    BOOST_CHECK_CLOSE(set->findSlider("Rotation Z")->getValue(), 60.0f, 1e-3);

    // a rotation set elsewhere: angles that give it back
    const SbRotation r = euler(-20, 70, 110);
    xf->rotation = r;
    processEvents();
    const float x = set->findSlider("Rotation X")->getValue();
    const float y = set->findSlider("Rotation Y")->getValue();
    const float z = set->findSlider("Rotation Z")->getValue();
    BOOST_CHECK(sameRotation(euler(x, y, z), r));
    BOOST_CHECK_CLOSE(y, 70.0f, 1e-2);

    // translation out of the range of the slider: the range widens
    typeIn(fieldOf(set, "Translation Y"), 25.0);
    BOOST_CHECK_CLOSE(xf->translation.getValue()[1], 25.0f, 1e-4);
    float lo, hi;
    set->findSlider("Translation Y")->getRange(lo, hi);
    BOOST_CHECK_CLOSE(hi, 25.0f, 1e-4);
    moveSlider(sliderOf(set, "Scale X"), 1000);
    BOOST_CHECK_CLOSE(xf->scaleFactor.getValue()[0], 10.0f, 1e-3);
    delete set;
    xf->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldWorkEmbedded) {
    Fl_Window * window = new Fl_Window(500, 700, "Slider set embedded");
    window->end();
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoFlMaterialSliderSet * set = new SoFlMaterialSliderSet(window, NULL, TRUE, material);
    BOOST_CHECK(set->getParentWidget() == window);
    BOOST_CHECK(set->getWidget()->parent() == window);
    window->show();
    set->show();
    processEvents();
    BOOST_CHECK(set->isVisible());
    BOOST_CHECK(SoFl::getShellWidget(set->getWidget()) == window);
    moveSlider(sliderOf(set, "Shininess"), 750);
    BOOST_CHECK_CLOSE(material->shininess[0], 0.75f, 1e-3);
    holdForInspection();

    delete set;
    processEvents();
    // the panel went with the slider set
    BOOST_CHECK_EQUAL(window->children(), 0);
    delete window;
    processEvents();
    BOOST_CHECK_EQUAL(material->getRefCount(), 1);
    material->unref();
}

// The application deletes the window first: the slider set keeps following
// its node without widgets.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowDeletedByApplication) {
    Fl_Window * window = new Fl_Window(500, 700, "Slider set embedded");
    window->end();
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoFlMaterialSliderSet * set = new SoFlMaterialSliderSet(window, NULL, TRUE, material);
    window->show();
    set->show();
    processEvents();
    delete window;
    processEvents();

    material->shininess = 0.9f;           // the sliders follow: no widgets
    BOOST_CHECK_CLOSE(set->findSlider("Shininess")->getValue(), 0.9f, 1e-3);
    set->setNode(NULL);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 0);
    set->setNode(material);
    delete set;
    BOOST_CHECK_EQUAL(material->getRefCount(), 1);
    material->unref();
}

BOOST_AUTO_TEST_CASE(slidersShouldHaveTooltips) {
    SoFlTransformSliderSet * set =
        new SoFlTransformSliderSet(NULL, NULL, TRUE, new SoTransform);
    for (int i = 0; i < set->getNumSliders(); i++) {
        const std::string title = set->getSlider(i)->getTitle();
        BOOST_TEST_CONTEXT(title) {
            Fl_Slider * s = sliderOf(set, title);
            Fl_Value_Input * f = fieldOf(set, title);
            BOOST_REQUIRE(s != NULL);
            BOOST_REQUIRE(f != NULL);
            BOOST_CHECK(s->tooltip() != NULL && s->tooltip()[0]);
            BOOST_CHECK(f->tooltip() != NULL && f->tooltip()[0]);
        }
    }
    BOOST_CHECK(set->getSlider(-1) == NULL);
    BOOST_CHECK(set->getSlider(set->getNumSliders()) == NULL);
    BOOST_CHECK(set->findSlider("none") == NULL);
    delete set;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END();
