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

// Checks of SoFlGraphEditor: the controls are driven as the user would
// (tree selection, Enter in the field editor, menu), the scenes are
// attached and replaced and the Inventor file output is verified. SoFl is
// initialized once in TestSuiteMain.cpp.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlComponent.h>
#include <Inventor/Fl/SoFlGraphEditor.h>

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/fields/SoField.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Tree.H>
#include <FL/Fl_Window.H>

#include "TestHold.h"
#include "TestWidgets.h"

#include <cstdio>
#include <cstring>
#include <string>

BOOST_AUTO_TEST_SUITE(TestSoFlGraphEditor)

namespace {

    using testwidgets::findWidget;
    using testwidgets::processEvents;

    // exposes the protected members the checks drive directly
    class GraphEditor : public SoFlGraphEditor {
    public:
        GraphEditor(Fl_Window* parent = NULL, int parts = EVERYTHING)
            : SoFlGraphEditor(parent, NULL, TRUE, parts) {}
        using SoFlGraphEditor::treeCtrl;
        using SoFlGraphEditor::fieldvalue;
        using SoFlGraphEditor::statusmessage;
        using SoFlGraphEditor::getStatusMessage;
        using SoFlGraphEditor::getSelectedNode;
        using SoFlGraphEditor::getSelectedField;
        using SoFlGraphEditor::setSelectedFieldValue;
        using SoFlGraphEditor::writeSceneGraph;
    };

    // depth-first search of an item by label
    Fl_Tree_Item *
    findItem(Fl_Tree_Item * from, const std::string & label) {
        if (from == NULL) return NULL;
        if (from->label() && label == from->label()) return from;
        for (int i = 0; i < from->children(); i++) {
            Fl_Tree_Item * found = findItem(from->child(i), label);
            if (found) return found;
        }
        return NULL;
    }

    Fl_Tree_Item *
    findItem(Fl_Tree * tree, const std::string & label) {
        return findItem(tree->root(), label);
    }

    // what the user does: click on an item of the tree
    void
    click(Fl_Tree * tree, Fl_Tree_Item * item) {
        BOOST_REQUIRE(item != NULL);
        tree->select_only(item, 1);
    }

    // what the user does: type a value and press Enter
    void
    enter(Fl_Input * input, const char * value) {
        input->value(value);
        input->do_callback();
    }

    std::string
    statusText(GraphEditor * editor) {
        return editor->statusmessage->label() ? editor->statusmessage->label() : "";
    }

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

// All the parts, in a window of its own with the default title.
BOOST_AUTO_TEST_CASE(shouldBuildAllParts) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(std::string(editor->getTitle()), "Graph Editor");
    BOOST_CHECK(findWidget<Fl_Menu_Bar>(editor->getWidget(), NULL) != NULL);
    BOOST_CHECK(editor->treeCtrl != NULL);
    BOOST_CHECK(editor->fieldvalue != NULL);
    BOOST_CHECK(editor->statusmessage != NULL);
    BOOST_CHECK(editor->getSceneGraph() == NULL);
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    holdForInspection();
    delete editor;

    // again with a scene attached: released by the destructor. The tree
    // items hold references too (one per node item and per field item),
    // like in SoWx: only the exact release after destruction is asserted.
    editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    BOOST_CHECK_GT(scene.root->getRefCount(), 1);
    delete editor;
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);
}

// Only the parts asked for in the constructor; every combination comes up
// with a base widget and goes away cleanly.
BOOST_AUTO_TEST_CASE(shouldBuildOnlyRequestedParts) {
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
        GraphEditor editor(NULL, combinations[i]);
        BOOST_REQUIRE(editor.getWidget() != NULL);
        const int parts = combinations[i];
        BOOST_CHECK_EQUAL(findWidget<Fl_Menu_Bar>(editor.getWidget(), NULL) != NULL,
                          (parts & SoFlGraphEditor::MENUBAR) != 0);
        BOOST_CHECK_EQUAL(editor.treeCtrl != NULL, (parts & SoFlGraphEditor::GRAPHEDITOR) != 0);
        BOOST_CHECK_EQUAL(editor.statusmessage != NULL, (parts & SoFlGraphEditor::STATUSBAR) != 0);
        editor.setSceneGraph(scene.root);   // without a tree: nothing to build
        BOOST_CHECK(editor.getSceneGraph() == scene.root);
    }
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);

    GraphEditor * tree = new GraphEditor(NULL, SoFlGraphEditor::GRAPHEDITOR);
    tree->setSceneGraph(scene.root);
    click(tree->treeCtrl, findItem(tree->treeCtrl, "Cube \"box\""));
    BOOST_CHECK(tree->getSelectedNode() == scene.cube);
    delete tree;
}

// The tree: nodes with type and name, fields under "[fields]".
BOOST_AUTO_TEST_CASE(shouldShowSceneGraphAsTree) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    Fl_Tree * tree = editor->treeCtrl;
    BOOST_CHECK(findItem(tree, "Separator \"root\"") != NULL);
    BOOST_CHECK(findItem(tree, "Material") != NULL);
    Fl_Tree_Item * cube = findItem(tree, "Cube \"box\"");
    BOOST_REQUIRE(cube != NULL);
    Fl_Tree_Item * fields = findItem(cube, "[fields]");
    BOOST_REQUIRE(fields != NULL);
    BOOST_CHECK(findItem(fields, "width") != NULL);
    BOOST_CHECK(findItem(fields, "height") != NULL);
    BOOST_CHECK(findItem(fields, "depth") != NULL);
    delete editor;
}

// Selecting a node: status bar with its type, name and children.
BOOST_AUTO_TEST_CASE(shouldShowSelectedNodeInStatusBar) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    click(editor->treeCtrl, findItem(editor->treeCtrl, "Separator \"root\""));
    BOOST_CHECK(editor->getSelectedNode() == scene.root);
    BOOST_CHECK(editor->getSelectedField() == NULL);
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()),
                      "Separator \"root\", 2 children");
    BOOST_CHECK_EQUAL(statusText(editor), editor->getStatusMessage());
    BOOST_CHECK(!editor->fieldvalue->active());
    delete editor;
}

// Selecting a field shows its value; Enter sets it (SoField::set()).
BOOST_AUTO_TEST_CASE(shouldEditSelectedField) {
    Scene scene;
    scene.cube->width = 3.0f;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    Fl_Tree * tree = editor->treeCtrl;
    Fl_Tree_Item * cube = findItem(tree, "Cube \"box\"");
    click(tree, findItem(cube, "width"));
    BOOST_CHECK(editor->getSelectedField() == &scene.cube->width);
    BOOST_CHECK(editor->fieldvalue->active());
    BOOST_CHECK_EQUAL(std::string(editor->fieldvalue->value()), "3");
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()), "width (SFFloat)");

    enter(editor->fieldvalue, "5.5");
    BOOST_CHECK_CLOSE(scene.cube->width.getValue(), 5.5f, 1e-4);
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()), "width set.");

    // an invalid value: refused, the field and the editor unchanged
    BOOST_CHECK(!editor->setSelectedFieldValue("not a number"));
    BOOST_CHECK_CLOSE(scene.cube->width.getValue(), 5.5f, 1e-4);
    BOOST_CHECK_EQUAL(std::string(editor->fieldvalue->value()), "5.5");
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()),
                      "Invalid value for width (SFFloat).");

    // a multiple field
    click(tree, findItem(findItem(tree, "Material"), "diffuseColor"));
    BOOST_CHECK(editor->setSelectedFieldValue("[1 0 0, 0 1 0]"));
    BOOST_CHECK_EQUAL(scene.material->diffuseColor.getNum(), 2);
    BOOST_CHECK(scene.material->diffuseColor[1] == SbColor(0, 1, 0));
    delete editor;
}

// The editor follows the changes made to the field by the application.
BOOST_AUTO_TEST_CASE(shouldFollowFieldChanges) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    Fl_Tree * tree = editor->treeCtrl;
    click(tree, findItem(findItem(tree, "Cube \"box\""), "height"));
    scene.cube->height = 7.0f;
    processEvents();
    BOOST_CHECK_EQUAL(std::string(editor->fieldvalue->value()), "7");
    delete editor;
}

// Save: the scene graph written as an Inventor file.
BOOST_AUTO_TEST_CASE(shouldWriteSceneGraph) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;

    // no scene yet: refused with a status message
    BOOST_CHECK(!editor->writeSceneGraph("unused.iv"));
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()), "No scene to save.");

    editor->setSceneGraph(scene.root);

#if defined(_WIN32)
    const char * file = "soflgraphtest.iv";
#else
    const char * file = "/tmp/soflgraphtest.iv";
#endif
    std::remove(file);
    BOOST_REQUIRE(editor->writeSceneGraph(file));

    SoInput in;
    BOOST_REQUIRE(in.openFile(file));
    SoSeparator * read = SoDB::readAll(&in);
    BOOST_REQUIRE(read != NULL);
    read->ref();
    BOOST_CHECK(SoNode::getByName("box") != NULL);
    // the file has one Separator "root", which readAll() returns
    BOOST_CHECK(read->getName() == SbName("root"));
    BOOST_CHECK_EQUAL(read->getNumChildren(), 2);
    read->unref();
    in.closeFile();  // Windows cannot remove an open file
    std::remove(file);

    // a path that cannot be opened: refused with a status message
#if defined(_WIN32)
    BOOST_CHECK(!editor->writeSceneGraph("Z:\\nonexistent-dir\\scene.iv"));
#else
    BOOST_CHECK(!editor->writeSceneGraph("/nonexistent-dir/scene.iv"));
#endif
    BOOST_CHECK(std::string(editor->getStatusMessage()).find("Cannot open") == 0);
    delete editor;
}

// A new scene replaces the tree; the old one is released.
BOOST_AUTO_TEST_CASE(shouldReplaceSceneGraph) {
    Scene first, second;
    second.root->setName("second");
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(first.root);
    click(editor->treeCtrl, findItem(editor->treeCtrl, "Cube \"box\""));
    BOOST_CHECK_GT(first.root->getRefCount(), 1);

    editor->setSceneGraph(second.root);
    BOOST_CHECK_EQUAL(first.root->getRefCount(), 1);  // released by the editor
    BOOST_CHECK_EQUAL(first.cube->getRefCount(), 1);  // only its parent
    BOOST_CHECK(editor->getSelectedNode() == NULL);
    BOOST_CHECK(editor->getSceneGraph() == second.root);
    BOOST_CHECK(findItem(editor->treeCtrl, "Separator \"second\"") != NULL);
    BOOST_CHECK(findItem(editor->treeCtrl, "Separator \"root\"") == NULL);

    editor->setSceneGraph(NULL);
    BOOST_CHECK_EQUAL(second.root->getRefCount(), 1);
    BOOST_CHECK(findItem(editor->treeCtrl, "Separator \"second\"") == NULL);
    delete editor;
}

// File > Close hides the editor.
BOOST_AUTO_TEST_CASE(shouldCloseFromMenu) {
    GraphEditor * editor = new GraphEditor;
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    Fl_Menu_Bar * menu = findWidget<Fl_Menu_Bar>(editor->getWidget(), NULL);
    BOOST_REQUIRE(menu != NULL);
    const Fl_Menu_Item * close = menu->find_item("File/Close");
    BOOST_REQUIRE(close != NULL);
    menu->picked(close);
    processEvents();
    BOOST_CHECK(!editor->isVisible());
    delete editor;
}

// Embedded in a window of the application, closed by the user before the
// editor is deleted: the scene is released.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    Scene scene;
    Fl_Window * window = new Fl_Window(350, 450, "Graph editor");
    window->end();
    GraphEditor * editor = new GraphEditor(window);
    BOOST_CHECK(!editor->isTopLevelShell());
    editor->setSceneGraph(scene.root);
    window->show();
    editor->show();
    processEvents();
    click(editor->treeCtrl, findItem(editor->treeCtrl, "Material"));

    // the user closes the window: the application deletes it
    delete window;
    processEvents();
    BOOST_CHECK(editor->getWidget() == NULL);
    editor->setSceneGraph(NULL);     // no widgets to touch anymore
    delete editor;
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);
}

BOOST_AUTO_TEST_SUITE_END()
