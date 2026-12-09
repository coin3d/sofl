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

#include "Inventor/Fl/SoFlSliderSet.h"
#include "Inventor/Fl/SoFlLightSliderSet.h"
#include "Inventor/Fl/SoFlMaterialSliderSet.h"
#include "Inventor/Fl/SoFlTransformSliderSet.h"
#include "Inventor/Fl/SoFlSlider.h"

#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPointLight.h>
#include <Inventor/nodes/SoSpotLight.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/SoDB.h>
#include <FL/Fl_Window.H>
#include <FL/Fl_Slider.H>
// SoFl is initialized once, in TestSuiteMain.cpp.


namespace {
// A ref'ed node: nodes have a protected destructor, they go away through
// unref() (Coin reference counting).
template <class T>
struct Refed {
    T * node;
    Refed(void) : node(new T) { node->ref(); }
    ~Refed(void) { node->unref(); }
    T * operator->(void) const { return node; }
};
} // namespace


namespace {
// Emulates a user move of the slider: FLTK runs the widget callback, which
// reports the value to the slider (and through it to the slider set), as a
// real mouse move would. getWidget() is the row: [label, Fl_Slider, field].
inline void
userMovesSlider(SoFlSlider * slider, float value) {
    Fl_Group * row = dynamic_cast<Fl_Group *>(slider->getWidget());
    BOOST_REQUIRE(row != NULL);
    BOOST_REQUIRE_EQUAL(row->children(), 3);
    Fl_Slider * w = dynamic_cast<Fl_Slider *>(row->child(1));
    BOOST_REQUIRE(w != NULL);
    // the slider reports 0..1; SoFlSlider maps it onto its range
    float lo, hi;
    slider->getRange(lo, hi);
    w->value((value - lo) / (hi - lo));
    w->do_callback();
}
} // namespace

BOOST_AUTO_TEST_SUITE(TestSoFlSliderSet);
namespace {
// A shown top-level window: the slider set needs a parent to embed into
// (with no parent SoFlComponent opens its own window, which is fine in an
// interactive program but the tests keep everything off-screen).
struct TestWindow {
    Fl_Window * window;
    TestWindow(void) : window(new Fl_Window(400, 300))
    { window->end(); }
    ~TestWindow(void) { delete window; }
};
} // namespace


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

// A node of a type the set does not edit is refused (with a warning).
BOOST_AUTO_TEST_CASE(shouldRefuseForeignNodes) {
    Refed<SoTransform> transform;
    TestWindow testwin;
    SoFlMaterialSliderSet set(testwin.window, NULL, TRUE);
    set.setNode(transform.node);
    BOOST_CHECK(set.getNode() == NULL);
}

// A light slider set follows the type of the light: a directional light
// has direction sliders but no location; a spot light has all of them.
BOOST_AUTO_TEST_CASE(shouldFollowLightType) {
    TestWindow testwin;
    Refed<SoDirectionalLight> directional;
    SoFlLightSliderSet set(testwin.window, NULL, TRUE, directional.node);
    // intensity + 3 color + 3 direction
    BOOST_CHECK_EQUAL(set.getNumSliders(), 7);
    BOOST_CHECK(set.findSlider("Location X") == NULL);
    BOOST_CHECK(set.findSlider("Direction Z") != NULL);

    Refed<SoSpotLight> spot;
    set.setNode(spot.node);
    // intensity + 3 color + 3 location + 3 direction + drop off + cut off
    BOOST_CHECK_EQUAL(set.getNumSliders(), 12);
    BOOST_CHECK(set.findSlider("Location X") != NULL);
    BOOST_CHECK(set.findSlider("Cut Off Angle") != NULL);
}

// The transform slider set edits translation, rotation (euler angles),
// scale and center: four groups of three sliders.
BOOST_AUTO_TEST_CASE(shouldEditTransform) {
    TestWindow testwin;
    Refed<SoTransform> transform;
    SoFlTransformSliderSet set(testwin.window, NULL, TRUE, transform.node);

    BOOST_CHECK_EQUAL(set.getNumSliders(), 12);

    SoFlSlider * tx = set.findSlider("Translation X");
    BOOST_REQUIRE(tx != NULL);
    userMovesSlider(tx, 2.5f);             // as the user would
    BOOST_CHECK_EQUAL(transform.node->translation.getValue()[0], 2.5f);

    // a change of the node elsewhere moves the sliders (the node sensor)
    transform.node->translation.setValue(1.0f, 2.0f, 3.0f);
    BOOST_CHECK_CLOSE(tx->getValue(), 1.0f, 0.001f); // now shows X

    // round trip: rotation decomposition is stable while one angle moves
    SoFlSlider * rx = set.findSlider("Rotation X");
    BOOST_REQUIRE(rx != NULL);
    userMovesSlider(rx, 45.0f);
    BOOST_CHECK_CLOSE(rx->getValue(), 45.0f, 0.001f);
}

BOOST_AUTO_TEST_SUITE_END();
