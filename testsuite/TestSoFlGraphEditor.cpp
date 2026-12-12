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

// Checks of SoFlGraphEditor without any interactive window: the component
// is constructed and destroyed, scenes are attached and replaced and the
// Inventor file output is verified. SoFl is initialized once in
// TestSuiteMain.cpp.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include <Inventor/Fl/SoFlComponent.h>
#include <Inventor/Fl/SoFlGraphEditor.h>

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>

#include <cstdio>
#include <string>

BOOST_AUTO_TEST_SUITE(TestSoFlGraphEditor)

namespace {

    // exposes the protected members the checks drive directly
    class TestableGraphEditor : public SoFlGraphEditor {
    public:
        TestableGraphEditor(Fl_Window* parent, int parts)
            : SoFlGraphEditor(parent, NULL, TRUE, parts) {}
        using SoFlGraphEditor::writeSceneGraph;
    };

    // a scene: Separator "root" { Material, Cube "box" }
    struct Scene {
        SoSeparator * root;
        SoMaterial * material;
        SoCube * cube;
        Scene(void) {
            root = new SoSeparator;
            root->ref();
            root->setName("root");
            material = new SoMaterial;
            cube = new SoCube;
            cube->setName("box");
            root->addChild(material);
            root->addChild(cube);
        }
        ~Scene(void) { root->unref(); }
    };

} // namespace

// Construction and destruction of the component without showing it.
BOOST_AUTO_TEST_CASE(shouldConstructAndDestruct) {
    Scene scene;
    SoFlGraphEditor * editor = new SoFlGraphEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK(editor->getSceneGraph() == NULL);
    delete editor;

    // again with a scene attached: released by the destructor. The tree
    // items hold references too (one per node item and per field item),
    // like in SoWx: only the exact release after destruction is asserted.
    editor = new SoFlGraphEditor;
    editor->setSceneGraph(scene.root);
    BOOST_CHECK_GT(scene.root->getRefCount(), 1);
    delete editor;
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);
}

// The parts argument controls what is built; every combination must come
// up with a base widget and go away cleanly.
BOOST_AUTO_TEST_CASE(shouldBuildRequestedParts) {
    Scene scene;
    const int combinations[] = {
        0,
        SoFlGraphEditor::MENUBAR,
        SoFlGraphEditor::GRAPHEDITOR,
        SoFlGraphEditor::STATUSBAR,
        SoFlGraphEditor::MENUBAR | SoFlGraphEditor::GRAPHEDITOR,
        SoFlGraphEditor::EVERYTHING
    };
    for (int i = 0; i < (int)(sizeof(combinations)/sizeof(combinations[0])); i++) {
        SoFlGraphEditor editor(NULL, NULL, TRUE, combinations[i]);
        BOOST_REQUIRE(editor.getWidget() != NULL);
        editor.setSceneGraph(scene.root);
        BOOST_CHECK(editor.getSceneGraph() == scene.root);
    }
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);
}

// Attaching a scene keeps a reference; detaching (NULL) releases it.
BOOST_AUTO_TEST_CASE(shouldAttachAndDetachSceneGraph) {
    Scene scene;
    SoFlGraphEditor editor(NULL, NULL, TRUE, SoFlGraphEditor::EVERYTHING);
    BOOST_CHECK(editor.getSceneGraph() == NULL);

    editor.setSceneGraph(scene.root);
    BOOST_CHECK(editor.getSceneGraph() == scene.root);
    BOOST_CHECK_GT(scene.root->getRefCount(), 1); // tree items hold refs too

    editor.setSceneGraph(NULL);
    BOOST_CHECK(editor.getSceneGraph() == NULL);
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);
}

// A new scene replaces the previous one; the old one is released.
BOOST_AUTO_TEST_CASE(shouldReplaceSceneGraph) {
    Scene first, second;
    second.root->setName("second");
    SoFlGraphEditor editor(NULL, NULL, TRUE, SoFlGraphEditor::EVERYTHING);

    editor.setSceneGraph(first.root);
    BOOST_CHECK_GT(first.root->getRefCount(), 1);

    editor.setSceneGraph(second.root);
    BOOST_CHECK_EQUAL(first.root->getRefCount(), 1); // released by the editor
    BOOST_CHECK_EQUAL(first.cube->getRefCount(), 1); // only its parent
    BOOST_CHECK(editor.getSceneGraph() == second.root);
    BOOST_CHECK_GT(second.root->getRefCount(), 1);
}

// Save: the scene graph written as an Inventor file.
BOOST_AUTO_TEST_CASE(shouldWriteSceneGraph) {
    Scene scene;
    TestableGraphEditor editor(NULL, SoFlGraphEditor::EVERYTHING);

    // no scene yet: refused with a status message
    BOOST_CHECK(!editor.writeSceneGraph("unused.iv"));

    editor.setSceneGraph(scene.root);

#if defined(_WIN32)
    const char * file = "soflgraphtest.iv";
#else
    const char * file = "/tmp/soflgraphtest.iv";
#endif
    std::remove(file);
    BOOST_REQUIRE(editor.writeSceneGraph(file));

    SoInput in;
    BOOST_REQUIRE(in.openFile(file));
    SoSeparator * read = SoDB::readAll(&in);
    BOOST_REQUIRE(read != NULL);
    read->ref();
    // the file has one Separator "root", which readAll() returns
    BOOST_CHECK(read->getName() == SbName("root"));
    BOOST_CHECK(SoNode::getByName("box") != NULL);
    read->unref();

    // a path that cannot be opened: refused with a status message
#if defined(_WIN32)
    BOOST_CHECK(!editor.writeSceneGraph("Z:\\nonexistent-dir\\scene.iv"));
#else
    BOOST_CHECK(!editor.writeSceneGraph("/nonexistent-dir/scene.iv"));
#endif

    std::remove(file);
}

BOOST_AUTO_TEST_SUITE_END()
