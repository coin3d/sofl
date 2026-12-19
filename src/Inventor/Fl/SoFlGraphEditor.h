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


#ifndef SOFL_GRAPHEDITOR_H
#define SOFL_GRAPHEDITOR_H

#include <Inventor/Fl/SoFlComponent.h>
#include <Inventor/SbString.h>
#include <FL/Fl_Window.H>

#include <vector>

class SoNode;
class Fl_Group;
class SoField;
class SoFieldSensor;
class SoSensor;
class Fl_Widget;
class Fl_Tree;
class Fl_Tree_Item;
class Fl_Input;
class Fl_Box;

// *************************************************************************

class SOFL_DLL_API SoFlGraphEditor : public SoFlComponent {
SOFL_OBJECT_HEADER(SoFlGraphEditor, SoFlComponent);

public:
    enum BuildFlag {
        MENUBAR =       0x01,
        GRAPHEDITOR =   0x02,
        STATUSBAR =     0x04,
        EVERYTHING =    0x07
    };

    SoFlGraphEditor(Fl_Window* const parent = (Fl_Window *) NULL,
                    const char * const name = (char *) NULL,
                    const SbBool embed = TRUE,
                    const int parts = EVERYTHING);
    ~SoFlGraphEditor(void);

    virtual void setSceneGraph(SoNode * root);
    SoNode * getSceneGraph(void) const;

protected:
    SoFlGraphEditor(Fl_Window* const parent, const char * const name,
                    const SbBool embed, const int parts, const SbBool build);

    Fl_Window* buildWidget(Fl_Window* parent);
    virtual Fl_Window* buildMenuBarWidget(Fl_Group* parent);
    virtual Fl_Window* buildGraphEditorWidget(Fl_Group* parent);
    virtual Fl_Window* buildStatusBarWidget(Fl_Group* parent);
    virtual void sizeChanged(const SbVec2s & size);

    virtual void buildSceneGraphTree(void);
    virtual void clearSceneGraphTree(void);

    virtual void saveSceneGraph(void);
    SbBool writeSceneGraph(const char * filename);

    virtual void setStatusMessage(const char * message);
    const char * getStatusMessage(void) const;

    virtual void nodeSelection(SoNode * node);
    virtual void fieldSelection(SoNode * node, SoField * field);

    SoNode * getSelectedNode(void) const;
    SoField * getSelectedField(void) const;
    SbBool setSelectedFieldValue(const char * value);

    virtual const char * getDefaultWidgetName(void) const;
    virtual const char * getDefaultTitle(void) const;
    virtual const char * getDefaultIconTitle(void) const;

    // The data of a tree item: a node, or a field of a node.
    struct ItemData;

    // The widgets built from BuildFlag (may be NULL when their part was
    // not built): they can outlive the component when embedded.
    Fl_Tree * treeCtrl;             // the scene graph tree (GRAPHEDITOR)
    Fl_Input * fieldvalue;          // value of the selected field
    Fl_Box * statusmessage;         // message line (STATUSBAR)
    Fl_Box * fieldlabel;            // label of the selected field
    Fl_Window* editorbase;          // the Fl_Flex built by buildWidget
    Fl_Window* menubar;             // the "File" menu bar (MENUBAR)
    Fl_Window* grapheditor;         // tree + field editor (GRAPHEDITOR)
    Fl_Window* statusbar;           // status bar (STATUSBAR)

private:
    void constructor(const SbBool build, const int parts);

    void selectItem(Fl_Tree_Item * item);
    void selectField(SoNode * node, SoField * field);
    void updateFieldValue(void);
    static void fieldChangedCB(void * closure, SoSensor * sensor);
    static void treeSelectCB(Fl_Widget * widget, void * closure);
    static void setValueCB(Fl_Widget * widget, void * closure);
    static void menuCB(Fl_Widget * widget, void * closure);

    // Adds \a node below \a parent as a subtree ("[fields]" included).
    // A NULL \a parent means below the hidden root of the tree.
    Fl_Tree_Item* buildSubGraph(Fl_Tree_Item* parent, SoNode* node);

    // Deletes the ItemData of the tree items (they are owned by the editor,
    // not by the tree: the application may delete the tree with its window).
    void freeItemData(void);

    std::vector<ItemData *> itemdata;


    SoNode * scenegraph;

    int buildflags;

    SoNode * selectednode;          // ref'ed
    SoField * selectedfield;        // a field of selectednode, or NULL
    SoFieldSensor * fieldsensor;    // keeps fieldvalue up to date
    SbString statustext;

}; // class SoFlGraphEditor

// *************************************************************************

#endif // ! SOFL_GRAPHEDITOR_H