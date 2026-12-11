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


/*!
  \class SoFlMaterialList Inventor/Fl/SoFlMaterialList.h
  \brief The SoFlMaterialList class is a component for selecting a material
  from a list of predefined materials.

  Same API and behaviour as SoXtMaterialList of SGI Open Inventor: the
  materials are grouped in palettes, chosen with the "Palettes" control;
  selecting a material in the list (a single click, or the arrow keys)
  reads it and invokes the callbacks. The material passed to the
  callbacks is valid only during the call: use copyFieldValues() or ref()
  it to keep it.

  The palettes are read from disk (SoAnyMaterialList, as in the other
  Coin SoGui libraries): each subdirectory of <dir>/materials is a palette
  and each file in it an Inventor file with a material. Note that \a dir
  is the directory containing "materials", while in SGI Open Inventor it
  is the materials directory itself. Without \a dir, the first of the
  environment variables SO_MATERIAL_DIR, WALLET and COIN_HOME is used in
  its place, then $OIVHOME/data/materials; if no palette is found there,
  the built-in materials are used. As in SGI Open Inventor, the first
  SoMaterial of a file is used, also when it is not the root node.
*/


#include "Inventor/Fl/SoFlMaterialList.h"
#include "Inventor/Fl/SoAnyMaterialList.h"

#include "sofldefs.h"

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>

#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include "Inventor/Fl/SoFlInternal.h"
#include <FL/Fl_Group.H>
#include <FL/Fl_Browser.H>
#include <FL/Fl_Choice.H>

#include <cstdint>
#include <cstring>
#include <map>

namespace {

    // FLTK callbacks are free functions: each widget carries the component
    // as its user data, so a component deleted before its widgets is never
    // called back.
    void
    fillList(Fl_Browser * list, const SoFlMaterialGroup * group) {
        list->clear();
        if (group == NULL) return;
        for (int i = 0; i < group->numMaterials; i++)
            list->add(group->materials[i]->name);
    }

} // namespace

// *************************************************************************

SOFL_OBJECT_SOURCE(SoFlMaterialList);

// *************************************************************************

/*!
  Constructor. \a dir is the directory containing the "materials"
  directory of the palettes; NULL for the default (see the class
  documentation).
*/
SoFlMaterialList::SoFlMaterialList(Fl_Window* parent,
                                   const char * const name,
                                   SbBool embed,
                                   const char * const dir)
        : inherited(parent, name, embed) {
    this->constructor(dir, TRUE);
}

/*!
  Constructor for subclasses: with \a build FALSE the widget is not built.
*/
SoFlMaterialList::SoFlMaterialList(Fl_Window* parent,
                                   const char * const name,
                                   SbBool embed,
                                   const char * const dir,
                                   SbBool build)
        : inherited(parent, name, embed) {
    this->constructor(dir, build);
}

void
SoFlMaterialList::constructor(const char * const dir,
                              const SbBool build) {
    this->common = new SoAnyMaterialList(dir);
    this->listwidget = NULL;
    this->setClassName("SoFlMaterialList");
    this->setSize(SbVec2s(200, 300));
    if (!build) return;
    Fl_Window* w = this->buildWidget(this->getParentWidget());
    this->setBaseWidget(w);
}

/*!
  Destructor.
*/
SoFlMaterialList::~SoFlMaterialList(void) {
    delete this->common;
}

// *************************************************************************

/*!
  Adds a callback, invoked with the selected material.
*/
void
SoFlMaterialList::addCallback(SoFlMaterialListCB * const callback,
                              void * const closure) {
    this->common->addCallback(callback, closure);
}

/*!
  Removes a callback added with addCallback().
*/
void
SoFlMaterialList::removeCallback(SoFlMaterialListCB * const callback,
                                 void * const closure) {
    this->common->removeCallback(callback, closure);
}

// *************************************************************************

/*!
  Builds the component: the palette control on top and the list of the
  materials of the current palette below.
*/
namespace {

    // The base widget of the component: an Fl_Window holding the palette
    // control and the materials list (as the container of SoFlFullViewer).
    class SoFlMaterialListPanel : public Fl_Window {
    public:
        SoFlMaterialListPanel(int x, int y, int w, int h)
            : Fl_Window(x, y, w, h)
        {
            this->end();
            this->box(FL_FLAT_BOX);
        }
    };

    // The callbacks of the component are private static members of
    // SoFlMaterialList (the generated header has no room for FLTK free
    // functions): their member pointer is captured inside a member
    // function of the component and stored here.
    typedef void (* PaletteTrampoline)(Fl_Window*, void *, void *);

    PaletteTrampoline palette_trampoline = NULL;
    PaletteTrampoline selection_trampoline = NULL;

    // FLTK callback of the palette control (exact FLTK signature): the
    // widget pointer is carried as-is and decoded by the component.
    void
    palette_flcb(Fl_Widget * w, void * closure) {
        if (palette_trampoline)
            palette_trampoline(reinterpret_cast<Fl_Window *>(w),
                               closure, NULL);
    }

    // FLTK callback of the materials list: the selected line (1-based,
    // 0 when nothing is selected) becomes the index of the material.
    void
    selection_flcb(Fl_Widget * w, void * closure) {
        const int line = static_cast<Fl_Browser *>(w)->value();
        if (line > 0 && selection_trampoline)
            selection_trampoline(reinterpret_cast<Fl_Window *>(w), closure,
                                 reinterpret_cast<void *>(static_cast<intptr_t>(line - 1)));
    }

} // namespace

// *************************************************************************

/*!
  Builds the component: the palette control on top and the list of the
  materials of the current palette below.
*/
Fl_Window*
SoFlMaterialList::buildWidget(Fl_Window* parent) {
    // As in SoFlFullViewer: the base widget is a subwindow of the parent
    // window holding the palette control and the materials list.
    Fl_Group * current = Fl_Group::current();
    Fl_Group::current(NULL);
    auto * root = new SoFlMaterialListPanel(0, 0, 200, 300);
    SoFlInternal::addToParent(parent ? parent : NULL, root);
    // Built outside of any group, the window was created as a hidden
    // top-level window: as a subwindow it must be visible to be shown
    // together with its parent.
    root->set_visible();
    // the widgets below are children of root
    root->begin();

    root->label("SoFlMaterialList");

    this->listwidget = NULL;
    SoFlMaterialDirectory * dir = this->common->getMaterialDirectory();

    // The palette control row.
    auto * top = new Fl_Group(4, 4, 192, 25);
    top->begin();
    auto * label = new Fl_Box(4, 4, 55, 25, "Palettes:");
    label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    label->tooltip("The palette of materials shown in the list");
    top->end();
    // buildPulldownMenu() adds its Fl_Choice to the group it is given.
    this->buildPulldownMenu(reinterpret_cast<Fl_Window *>(top));

    // The materials of the current palette.
    auto * list = new Fl_Browser(4, 33, 192, 263);
    list->type(FL_HOLD_BROWSER);   // single selection
    list->tooltip("The materials of the palette: click one to apply it");
    // a click or the arrow keys select a material (selection_flcb)
    list->when(FL_WHEN_CHANGED);
    selection_trampoline = &SoFlMaterialList::selection_cb;
    list->callback(selection_flcb, this);
    this->listwidget =
        reinterpret_cast<Fl_Window *>(static_cast<Fl_Widget *>(list));
    if (dir && dir->numGroups > 0)
        fillList(list, dir->groups[dir->current]);

    root->end();
    root->resizable(list);
    Fl_Group::current(current);

    return static_cast<Fl_Window*>(root);
}

/*!
  Builds the control used to choose the palette (an Fl_Choice with the
  palette names; the "Palettes" menu of SoXt).
*/
Fl_Window*
SoFlMaterialList::buildPulldownMenu(Fl_Window* parent) {
    // parent is the group of the palette row (see buildWidget())
    Fl_Group * current = Fl_Group::current();
    Fl_Group::current(NULL);
    Fl_Choice * choice = new Fl_Choice(60, 4, 136, 25);
    if (parent) reinterpret_cast<Fl_Group *>(parent)->add(choice);
    Fl_Group::current(current);
    choice->tooltip("The palette of materials shown in the list");
    SoFlMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (dir) {
        for (int i = 0; i < dir->numGroups; i++) {
            choice->add(dir->groups[i]->name, 0, NULL);
            dir->groups[i]->menuitem = reinterpret_cast<Fl_Window *>(
                static_cast<Fl_Widget *>(choice));
        }
        if (dir->numGroups > 0) choice->value(dir->current);
    }
    // Capture the private static trampoline of the component (this is a
    // member function, so the access is allowed), then register the FLTK
    // callback of the palette control.
    palette_trampoline = &SoFlMaterialList::palette_menu_cb;
    choice->callback(palette_flcb, this);
    return reinterpret_cast<Fl_Window*>(static_cast<Fl_Widget*>(choice));
}


// *************************************************************************

void
SoFlMaterialList::paletteMenuCallback(Fl_Window* w) {
    // the Fl_Window pointers of the generated header carry Fl_Widgets
    // (reinterpret_cast): go back through Fl_Widget, a dynamic_cast from
    // Fl_Window would not find them
    Fl_Choice * choice =
        dynamic_cast<Fl_Choice *>(reinterpret_cast<Fl_Widget *>(w));
    SoFlMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (choice == NULL || dir == NULL) return;
    const int i = choice->value();
    if (i < 0 || i >= dir->numGroups) {
        SoDebugError::postWarning("SoFlMaterialList::paletteMenuCallback",
                                  "invalid palette %d", i);
        return;
    }
    dir->current = (short) i;
    Fl_Browser * list =
        dynamic_cast<Fl_Browser *>(reinterpret_cast<Fl_Widget *>(this->listwidget));
    if (list) fillList(list, dir->groups[i]);
}

void
SoFlMaterialList::palette_menu_cb(Fl_Window* w, void * closure, void *) {
    static_cast<SoFlMaterialList *>(closure)->paletteMenuCallback(w);
}

void
SoFlMaterialList::selectionCallback(int materialid) {
    SoFlMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (dir == NULL || dir->numGroups == 0) return;
    const SoFlMaterialGroup * group = dir->groups[dir->current];
    if (materialid < 0 || materialid >= group->numMaterials) {
        SoDebugError::postWarning("SoFlMaterialList::selectionCallback",
                                  "invalid material %d", materialid);
        return;
    }
    const char * data = group->materials[materialid]->data;

    SoInput reader;
    if (dir->flags & SOFL_BUILTIN_MATERIALS) {
        reader.setBuffer((void *) data, strlen(data));
    } else if (!reader.openFile(data, FALSE)) {
        SoDebugError::postWarning("SoFlMaterialList::selectionCallback",
                                  "could not open file \"%s\"", data);
        return;
    }

    SoSeparator * root = SoDB::readAll(&reader);
    if (root == NULL) {
        SoDebugError::postWarning("SoFlMaterialList::selectionCallback",
                                  "could not read material \"%s\"",
                                  group->materials[materialid]->name);
        return;
    }
    root->ref();
    // as SGI Open Inventor: the first material of the file
    SoSearchAction search;
    search.setType(SoMaterial::getClassTypeId());
    search.setInterest(SoSearchAction::FIRST);
    search.apply(root);
    SoMaterial * material = search.getPath() ?
        static_cast<SoMaterial *>(search.getPath()->getTail()) : NULL;
    if (material) {
        this->common->invokeCallbacks(material);
    } else {
        SoDebugError::postWarning("SoFlMaterialList::selectionCallback",
                                  "no material in \"%s\"",
                                  group->materials[materialid]->name);
    }
    root->unref();
}

void
SoFlMaterialList::selection_cb(Fl_Window*, void * closure, void * data) {
    static_cast<SoFlMaterialList *>(closure)->selectionCallback(
        static_cast<int>(reinterpret_cast<intptr_t>(data)));
}

// *************************************************************************

const char *
SoFlMaterialList::getDefaultWidgetName(void) const {
    static const char defaultWidgetName[] = "SoFlMaterialList";
    return defaultWidgetName;
}

const char *
SoFlMaterialList::getDefaultTitle(void) const {
    static const char defaultTitle[] = "Material List";
    return defaultTitle;
}

const char *
SoFlMaterialList::getDefaultIconTitle(void) const {
    static const char defaultIconTitle[] = "Material List";
    return defaultIconTitle;
}
