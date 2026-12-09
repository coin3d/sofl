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

#include "Inventor/Fl/viewers/SoFlWalkViewer.h"
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoCone.h>
#include <FL/Fl_Window.H>

BOOST_AUTO_TEST_SUITE(TestSoFlWalkViewer);

// Creation and clean destruction with a minimal scene graph, without
// showing any interactive window.
BOOST_AUTO_TEST_CASE(shouldCreateAndDestroyViewer) {
    Fl_Window* window = new Fl_Window(100, 100, "Test WalkViewer");
    SoFlWalkViewer* viewer = new SoFlWalkViewer(window);

    BOOST_CHECK(viewer != NULL);
    BOOST_CHECK_EQUAL(viewer->getParentWidget(), window);

    delete viewer;
    delete window;
}

// A minimal scene graph: the viewer builds its own camera.
BOOST_AUTO_TEST_CASE(shouldBuildCameraWithSceneGraph) {
    Fl_Window* window = new Fl_Window(100, 100, "Test WalkViewer Scene");
    SoFlWalkViewer* viewer = new SoFlWalkViewer(window);

    SoSeparator* root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    viewer->setSceneGraph(root);
    BOOST_CHECK(viewer->getCamera() != NULL);

    // Setting a new camera and changing the type must not disturb the
    // state machine of the walk mode.
    viewer->setCamera(new SoPerspectiveCamera);
    BOOST_CHECK(viewer->getCamera() != NULL);
    viewer->setCameraType(SoPerspectiveCamera::getClassTypeId());
    BOOST_CHECK(viewer->getCameraType() ==
                SoPerspectiveCamera::getClassTypeId());

    delete viewer;
    root->unref();
    delete window;
}

// The walk viewer derives from SoFlConstrainedViewer: the up direction
// drives the walk plane.
BOOST_AUTO_TEST_CASE(shouldAcceptUpDirection) {
    Fl_Window* window = new Fl_Window(100, 100, "Test WalkViewer Up");
    SoFlWalkViewer* viewer = new SoFlWalkViewer(window);

    viewer->setUpDirection(SbVec3f(0.0f, 1.0f, 0.0f));
    // SbVec3f has no operator<<: check the components.
    BOOST_CHECK_EQUAL(viewer->getUpDirection()[0], 0.0f);
    BOOST_CHECK_EQUAL(viewer->getUpDirection()[1], 1.0f);
    BOOST_CHECK_EQUAL(viewer->getUpDirection()[2], 0.0f);

    delete viewer;
    delete window;
}

// Decoration and popup menu flags of the full viewer must keep working.
BOOST_AUTO_TEST_CASE(shouldHandleDecoration) {
    Fl_Window* window = new Fl_Window(100, 100, "Test WalkViewer Decoration");
    SoFlWalkViewer* viewer = new SoFlWalkViewer(window);

    viewer->setDecoration(TRUE);
    BOOST_CHECK_EQUAL(viewer->isDecoration(), TRUE);

    viewer->setDecoration(FALSE);
    BOOST_CHECK_EQUAL(viewer->isDecoration(), FALSE);

    delete viewer;
    delete window;
}

BOOST_AUTO_TEST_SUITE_END();
