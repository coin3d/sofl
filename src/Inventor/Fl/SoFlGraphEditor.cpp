/**************************************************************************\
 * Copyright (c) Kongsberg Oil & Gas Technologies AS
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/


#if HAVE_CONFIG_H
#include <config.h>
#endif

#include <Inventor/SoOutput.h>
#include <Inventor/SoLists.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/fields/SoField.h>
#include <Inventor/misc/SoChildList.h>
#include <Inventor/nodes/SoNode.h>
#include <Inventor/sensors/SoFieldSensor.h>

#include <sofldefs.h>

#include <Inventor/Fl/SoFlGraphEditor.h>

#include "Inventor/Fl/SoFlInternal.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Flex.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Tree.H>
#include <FL/Fl_Window.H>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

// *************************************************************************

namespace {
    constexpr int kMenubarHeight = 24;
    constexpr int kStatusbarHeight = 22;
    constexpr int kFieldRowHeight = 30;
    constexpr int kFieldLabelWidth = 60;
    constexpr int kSetButtonWidth = 60;

    std::string
    nodeLabel(SoNode * node) {
        std::string label = node->getTypeId().getName().getString();
        const SbName name = node->getName();
        if (name.getLength() > 0) {
            label += " \"";
            label += name.getString();
            label += "\"";
        }
        return label;
    }

    std::string
    fieldName(SoNode * node, SoField * field) {
        SbName name;
        node->getFieldName(field, name);
        return name.getString();
    }

    // The widget built just after "widget" in their common parent (NULL
    // if "widget" is not in a group or is its last child).
    Fl_Widget *
    nextWidgetInParent(Fl_Widget * widget) {
        Fl_Group * parent = widget ? widget->parent() : NULL;
        if (!parent) return NULL;
        const int index = parent->find(widget);
        return (index >= 0 && index + 1 < parent->children())
            ? parent->child(index + 1) : NULL;
    }
} // namespace

// *************************************************************************

// The data of a tree item: a node, or a field of a node.
struct SoFlGraphEditor::ItemData {
    SoNode * node;
    SoField * field;
    ItemData(SoNode * aNode, SoField * aField)
        : node(aNode), field(aField)
    { if (node) node->ref(); }   // keep it alive while shown
    ~ItemData(void)
    { if (node) node->unref(); }
};

// *************************************************************************

SOFL_OBJECT_SOURCE(SoFlGraphEditor);

// *************************************************************************

/*!
  Public constructor. \a parts is a combination of BuildFlag values.
*/
SoFlGraphEditor::SoFlGraphEditor(Fl_Window* const parent,
                                 const char * const name,
                                 const SbBool embed,
                                 const int parts)
        : inherited(parent, name, embed) {
    this->constructor(TRUE, parts);
}

/*!
  Protected constructor: with \a build FALSE the widget is not built.
*/
SoFlGraphEditor::SoFlGraphEditor(Fl_Window* const parent,
                                 const char * const name,
                                 const SbBool embed,
                                 const int parts,
                                 const SbBool build)
        : inherited(parent, name, embed) {
    this->constructor(build, parts);
}

void
SoFlGraphEditor::constructor(const SbBool build,
                             const int parts) {
    this->scenegraph = NULL;
    this->buildflags = parts & EVERYTHING;
    this->treeCtrl = NULL;
    this->fieldvalue = NULL;
    this->statusmessage = NULL;
    this->fieldlabel = NULL;
    this->editorbase = NULL;
    this->menubar = NULL;
    this->grapheditor = NULL;
    this->statusbar = NULL;
    this->selectednode = NULL;
    this->selectedfield = NULL;
    this->fieldsensor = new SoFieldSensor(SoFlGraphEditor::fieldChangedCB, this);

    this->setClassName("SoFlGraphEditor");

    if (! build) return;
    Fl_Window* editor = this->buildWidget(this->getParentWidget());
    this->setBaseWidget(editor);
    this->setSize(SbVec2s(350, 450));
}

/*!
  Destructor.
*/
SoFlGraphEditor::~SoFlGraphEditor(void) {
    // no more callbacks from the controls (they may outlive the component,
    // unless the application deleted them with their window)
    if (this->getWidget()) {
        if (this->treeCtrl) this->treeCtrl->callback((Fl_Callback *) NULL, NULL);
        if (this->fieldvalue) this->fieldvalue->callback((Fl_Callback *) NULL, NULL);
    }

    // Drop the references of the tree items before the tree goes away:
    // the widgets still exist unless FLTK destroyed them with their
    // window (the component then has no widget). The path still uses
    // the field sensor, so it must outlive it.
    if (this->getWidget() && this->treeCtrl) this->clearSceneGraphTree();
    else this->freeItemData();
    this->fieldsensor->detach();
    delete this->fieldsensor;
    if (this->selectednode) this->selectednode->unref();
    if (this->scenegraph) this->scenegraph->unref();
}

// *************************************************************************

/*!
  Sets the scene graph to show and edit, and rebuilds the tree.
*/
void
SoFlGraphEditor::setSceneGraph(SoNode * root) {
    if (root) root->ref();
    if (this->scenegraph) {
        this->clearSceneGraphTree();
        this->scenegraph->unref();
    }
    this->scenegraph = root;
    if (this->scenegraph) this->buildSceneGraphTree();
}

/*!
  Returns the scene graph shown in the graph editor.
*/
SoNode *
SoFlGraphEditor::getSceneGraph(void) const {
    return this->scenegraph;
}

// *************************************************************************

/*
  Adds \a node below \a parent as a subtree: an item for the node itself,
  a "[fields]" item with an item per field below it, and one subtree per
  child. Returns the item of \a node. A NULL \a parent builds below the
  hidden root of Fl_Tree (the normal case for the scene graph root).
*/
Fl_Tree_Item*
SoFlGraphEditor::buildSubGraph(Fl_Tree_Item* parent, SoNode* node) {
    assert(node != NULL);
    assert(this->treeCtrl != NULL);
    const std::string label = nodeLabel(node);
    Fl_Tree_Item* subtree =
        parent ? this->treeCtrl->add(parent, label.c_str())
               : this->treeCtrl->add(label.c_str());
    assert(subtree != NULL);
    ItemData * nodedata = new ItemData(node, NULL);
    this->itemdata.push_back(nodedata);
    subtree->user_data(nodedata);

    SoFieldList fields;
    if (node->getFields(fields) > 0) {
        Fl_Tree_Item* fieldstree = this->treeCtrl->add(subtree, "[fields]");
        assert(fieldstree != NULL);
        for (int i = 0; i < fields.getLength(); i++) {
            SoField * field = fields[i];
            Fl_Tree_Item* item = this->treeCtrl->add(
                fieldstree, fieldName(node, field).c_str());
            assert(item != NULL);
            ItemData * fielddata = new ItemData(node, field);
            this->itemdata.push_back(fielddata);
            item->user_data(fielddata);
        }
    }

    SoChildList * children = node->getChildren();
    if (children != NULL) {
        for (int i = 0; i < children->getLength(); i++)
            this->buildSubGraph(subtree, (SoNode *) children->get(i));
    }
    return subtree;
}

/*
  Deletes the ItemData of the tree items. The items themselves are freed by
  Fl_Tree::clear() (or with the tree), which does not touch their data.
*/
void
SoFlGraphEditor::freeItemData(void) {
    for (ItemData * data : this->itemdata) delete data;
    this->itemdata.clear();
}

/*!
  Builds the tree of the scene graph: the nodes, each with its fields in
  a "[fields]" item.
*/
void
SoFlGraphEditor::buildSceneGraphTree(void) {
    if (!this->treeCtrl || !this->getWidget() || !this->scenegraph) return;
    freeItemData();
    Fl_Tree_Item* root = this->buildSubGraph(NULL, this->scenegraph);
    assert(root != NULL);
    root->open();
}

/*!
  Empties the tree and the field editor.
*/
void
SoFlGraphEditor::clearSceneGraphTree(void) {
    this->selectField(NULL, NULL);
    // the items refer to the data: clear the tree first
    if (this->treeCtrl && this->getWidget()) this->treeCtrl->clear();
    freeItemData();
    if (this->treeCtrl && this->getWidget()) {
        this->treeCtrl->redraw();
    }
}

/*!
  Asks for a file name and writes the scene graph to it.
*/
void
SoFlGraphEditor::saveSceneGraph(void) {
    if (!this->scenegraph) {
        this->setStatusMessage("No scene to save.");
        return;
    }
    Fl_Native_File_Chooser chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
    chooser.title("Save scene graph");
    chooser.preset_file("scene.iv");
    chooser.filter("Open Inventor files\t*.iv\tAll files\t*");
    if (chooser.show() != 0) return; // cancelled or error
    this->writeSceneGraph(chooser.filename());
}

/*!
  Writes the scene graph to \a filename as an Inventor file. Returns FALSE
  (and shows the error in the status bar) if it cannot be written.
*/
SbBool
SoFlGraphEditor::writeSceneGraph(const char * filename) {
    if (!this->scenegraph) {
        this->setStatusMessage("No scene to save.");
        return FALSE;
    }
    SoOutput output;
    if (!output.openFile(filename)) {
        SbString msg;
        msg.sprintf("Cannot open \"%s\" for writing.", filename);
        this->setStatusMessage(msg.getString());
        return FALSE;
    }
    SoWriteAction writer(&output);
    writer.apply(this->scenegraph);
    output.closeFile();
    SbString msg;
    msg.sprintf("Scene saved to \"%s\".", filename);
    this->setStatusMessage(msg.getString());
    return TRUE;
}

// *************************************************************************

/*!
  Builds the component: the parts chosen in the constructor, top to
  bottom. The base widget is an Fl_Flex column: a fixed-height menu bar,
  the graph editor taking all remaining space and a fixed-height status
  bar.
*/
Fl_Window*
SoFlGraphEditor::buildWidget(Fl_Window* parent) {
    Fl_Group* current = Fl_Group::current();
    Fl_Group::current(NULL);
    Fl_Flex* base = new Fl_Flex(0, 0, parent->w(), parent->h(), Fl_Flex::COLUMN);
    base->begin();
    if (this->buildflags & MENUBAR) {
        this->buildMenuBarWidget(base);
        if (this->menubar) base->fixed(this->menubar, kMenubarHeight);
    }
    if (this->buildflags & GRAPHEDITOR) {
        this->buildGraphEditorWidget(base);
        // the graph editor takes all the remaining space
    }
    if (this->buildflags & STATUSBAR) {
        this->buildStatusBarWidget(base);
        if (this->statusbar) base->fixed(this->statusbar, kStatusbarHeight);
    }
    base->end();
    Fl_Group::current(current);
    SoFlInternal::addToParent(parent, base);
    base->set_visible();
    this->editorbase = (Fl_Window *) base;
    return this->editorbase;
}

/*!
  Builds the menu bar: a "File" menu with "Save..." and "Close".
*/
Fl_Window*
SoFlGraphEditor::buildMenuBarWidget(Fl_Group* parent) {
    Fl_Menu_Bar* bar = new Fl_Menu_Bar(0, 0, parent->w(), kMenubarHeight);
    bar->add("File/Save...", FL_CTRL + 's', SoFlGraphEditor::menuCB, this);
    bar->add("File/Close", FL_CTRL + 'q', SoFlGraphEditor::menuCB, this);
    this->menubar = (Fl_Window *) bar;
    return this->menubar;
}

/*!
  Builds the graph editor: the tree of the scene graph and, below it, the
  editor of the selected field.
*/
Fl_Window*
SoFlGraphEditor::buildGraphEditorWidget(Fl_Group* parent) {
    Fl_Flex* panel = new Fl_Flex(0, 0, parent->w(), parent->h(), Fl_Flex::COLUMN);
    panel->begin();

    this->treeCtrl = new Fl_Tree(0, 0, parent->w(), parent->h());
    this->treeCtrl->selectmode(FL_TREE_SELECT_SINGLE);
    this->treeCtrl->showroot(1);
    this->treeCtrl->callback(SoFlGraphEditor::treeSelectCB, this);
    this->treeCtrl->when(FL_WHEN_CHANGED);
    this->treeCtrl->tooltip("The scene graph: select a node to see it in the status bar, "
                            "a field to edit its value");
    panel->fixed(this->treeCtrl, panel->h() - kFieldRowHeight);

    Fl_Flex* row = new Fl_Flex(0, 0, parent->w(), kFieldRowHeight, Fl_Flex::ROW);
    row->begin();
    this->fieldlabel = new Fl_Box(0, 0, kFieldLabelWidth, kFieldRowHeight, "Field:");
    this->fieldlabel->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    row->fixed(this->fieldlabel, kFieldLabelWidth);
    this->fieldvalue = new Fl_Input(kFieldLabelWidth, 0,
                                    parent->w() - kFieldLabelWidth - kSetButtonWidth,
                                    kFieldRowHeight);
    this->fieldvalue->when(FL_WHEN_ENTER_KEY_ALWAYS);
    this->fieldvalue->callback(SoFlGraphEditor::setValueCB, this);
    this->fieldvalue->tooltip("The value of the selected field, as in an Inventor file: "
                              "press Enter to set it");
    row->fixed(this->fieldvalue,
               parent->w() - kFieldLabelWidth - kSetButtonWidth - 10);
    Fl_Button* set = new Fl_Button(0, 0, kSetButtonWidth, kFieldRowHeight, "Set");
    set->callback(SoFlGraphEditor::setValueCB, this);
    set->tooltip("Set the selected field to the value written on the left");
    row->fixed(set, kSetButtonWidth);
    row->end();
    panel->fixed(row, kFieldRowHeight);

    panel->end();
    this->fieldvalue->deactivate();
    set->deactivate();
    this->grapheditor = (Fl_Window *) panel;
    return this->grapheditor;
}

/*!
  Builds the status bar.
*/
Fl_Window*
SoFlGraphEditor::buildStatusBarWidget(Fl_Group* parent) {
    Fl_Box* bar = new Fl_Box(FL_FLAT_BOX, 0, 0, parent->w(), kStatusbarHeight, "");
    bar->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    this->statusmessage = bar;
    this->statusbar = (Fl_Window *) bar;
    return this->statusbar;
}

// *************************************************************************

void
SoFlGraphEditor::treeSelectCB(Fl_Widget * widget, void * closure) {
    Fl_Tree* tree = dynamic_cast<Fl_Tree*>(widget);
    if (!tree || !closure) return;
    static_cast<SoFlGraphEditor *>(closure)->selectItem(tree->callback_item());
}

void
SoFlGraphEditor::setValueCB(Fl_Widget * /*widget*/, void * closure) {
    SoFlGraphEditor * editor = static_cast<SoFlGraphEditor *>(closure);
    if (!editor || !editor->fieldvalue) return;
    // both Enter in the field editor and the Set button end here
    editor->setSelectedFieldValue(editor->fieldvalue->value());
}

void
SoFlGraphEditor::menuCB(Fl_Widget * widget, void * closure) {
    (void) widget;
    SoFlGraphEditor * editor = static_cast<SoFlGraphEditor *>(closure);
    if (!editor) return;
    Fl_Menu_ * menu = dynamic_cast<Fl_Menu_ *>(widget);
    if (!menu) return;
    const Fl_Menu_Item * item = menu->mvalue();
    if (!item) return;
    const char * label = item->label();
    if (label && std::strcmp(label, "Save...") == 0) editor->saveSceneGraph();
    else if (label && std::strcmp(label, "Close") == 0) editor->hide();
}

void
SoFlGraphEditor::selectItem(Fl_Tree_Item * item) {
    if (!item || !this->treeCtrl) return;
    ItemData * data = static_cast<ItemData *>(item->user_data());
    if (data == NULL) return; // the "[fields]" items
    if (data->field) {
        this->selectField(data->node, data->field);
        this->fieldSelection(data->node, data->field);
    } else {
        this->selectField(data->node, NULL);
        this->nodeSelection(data->node);
    }
}

void
SoFlGraphEditor::selectField(SoNode * node, SoField * field) {
    if (node) node->ref();
    if (this->selectednode) this->selectednode->unref();
    this->selectednode = node;
    this->selectedfield = field;
    this->fieldsensor->detach();
    if (field) this->fieldsensor->attach(field);

    if (!this->fieldvalue || !this->getWidget()) return;
    Fl_Widget* next = nextWidgetInParent(this->fieldvalue);
    Fl_Button* set = next ? dynamic_cast<Fl_Button *>(next) : NULL;
    if (field) { this->fieldvalue->activate(); if (set) set->activate(); }
    else { this->fieldvalue->deactivate(); if (set) set->deactivate(); }
    if (field) {
        std::string label = fieldName(node, field) + ":";
        this->fieldlabel->copy_label(label.c_str());
    } else {
        this->fieldlabel->copy_label("Field:");
    }
    this->updateFieldValue();
    this->fieldlabel->parent()->redraw();
}

void
SoFlGraphEditor::updateFieldValue(void) {
    if (!this->fieldvalue || !this->getWidget()) return;
    SbString value;
    if (this->selectedfield) this->selectedfield->get(value);
    this->fieldvalue->value(value.getString());
}

void
SoFlGraphEditor::fieldChangedCB(void * closure, SoSensor *) {
    static_cast<SoFlGraphEditor *>(closure)->updateFieldValue();
}

/*!
  Returns the node selected in the tree (also when a field of it is
  selected), or NULL.
*/
SoNode *
SoFlGraphEditor::getSelectedNode(void) const {
    return this->selectednode;
}

/*!
  Returns the field selected in the tree, or NULL.
*/
SoField *
SoFlGraphEditor::getSelectedField(void) const {
    return this->selectedfield;
}

/*!
  Sets the selected field from \a value, in the Inventor file syntax
  (SoField::set()), as when the user presses Enter in the field editor.
  Returns FALSE if no field is selected or the value is not valid.
*/
SbBool
SoFlGraphEditor::setSelectedFieldValue(const char * value) {
    if (!this->selectedfield) return FALSE;
    const std::string name = fieldName(this->selectednode, this->selectedfield);
    SbString msg;
    const SbBool ok = this->selectedfield->set(value);
    if (ok) {
        msg.sprintf("%s set.", name.c_str());
    } else {
        msg.sprintf("Invalid value for %s (%s).", name.c_str(),
                    this->selectedfield->getTypeId().getName().getString());
    }
    this->setStatusMessage(msg.getString());
    this->updateFieldValue();
    return ok;
}

// *************************************************************************

/*!
  Called when a node is selected in the tree: shows its type, name and
  number of children in the status bar.
*/
void
SoFlGraphEditor::nodeSelection(SoNode * node) {
    std::string msg = nodeLabel(node);
    SoChildList * children = node->getChildren();
    if (children) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), ", %d children", children->getLength());
        msg += buf;
    }
    this->setStatusMessage(msg.c_str());
}

/*!
  Called when a field is selected in the tree: shows its name and type in
  the status bar; its value is in the field editor.
*/
void
SoFlGraphEditor::fieldSelection(SoNode * node, SoField * field) {
    std::string msg = fieldName(node, field);
    msg += " (";
    msg += field->getTypeId().getName().getString();
    msg += ")";
    this->setStatusMessage(msg.c_str());
}

// *************************************************************************

// doc in super
void
SoFlGraphEditor::sizeChanged(const SbVec2s & /*size*/) {
}

/*!
  Shows \a message in the status bar.
*/
void
SoFlGraphEditor::setStatusMessage(const char * message) {
    this->statustext = message ? message : "";
    if (this->statusmessage && this->getWidget()) {
        this->statusmessage->copy_label(this->statustext.getString());
        this->statusmessage->redraw();
    }
}

/*!
  Returns the last message of the status bar.
*/
const char *
SoFlGraphEditor::getStatusMessage(void) const {
    return this->statustext.getString();
}

// *************************************************************************

const char *
SoFlGraphEditor::getDefaultWidgetName(void) const {
    static const char defaultWidgetName[] = "SoFlGraphEditor";
    return defaultWidgetName;
}

const char *
SoFlGraphEditor::getDefaultTitle(void) const {
    static const char defaultTitle[] = "Graph Editor";
    return defaultTitle;
}

const char *
SoFlGraphEditor::getDefaultIconTitle(void) const {
    static const char defaultIconTitle[] = "Graph Editor";
    return defaultIconTitle;
}

// *************************************************************************
