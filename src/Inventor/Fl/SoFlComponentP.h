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
#ifndef SOFL_SOFLCOMPONENTP_H
#define SOFL_SOFLCOMPONENTP_H

#include "Inventor/Fl/SoGuiComponentP.h"
#include "Inventor/Fl/SoFlComponent.h"
#include <Inventor/Fl/SoFlCursor.h>
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Enumerations.H>

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Fl_RGB_Image;

// The top-level window built by a component without parent. It tells the
// component when it is deleted.
class ShellWindow : public Fl_Window {
public:
    ShellWindow(int w, int h, class SoFlComponentP * owner)
        : Fl_Window(w, h), owner(owner) {}
    ~ShellWindow() override;
    class SoFlComponentP * owner;
};

class SoFlComponentP : public SoGuiComponentP {
public:
    explicit SoFlComponentP(SoFlComponent * publ);
    ~SoFlComponentP();

    // Returns a cursor image for a custom cursor; the image is cached
    // and owned by SoFlComponentP.
    static Fl_RGB_Image * getNativeCursor(const SoFlCursor::CustomCursor * cc);

    static void windowCloseCB(Fl_Widget * w, void * closure);
    // TRUE once show() has run for the component.
    static SbBool isRealized(const SoFlComponent * component);

    // TRUE when the base widget is the only child of the window given by
    // the application (as embedded widget, or with the window as shell
    // when embed == FALSE): the widget then fills the window and follows
    // its resize, as with a layout in SoQt/SoWx. The window can be a
    // top-level one (e.g. the one SoFl::init() returns) or a container in
    // a layout (e.g. a cell of an Fl_Grid).
    bool fillsParent() const;
    // fillsParent() with a top-level window: setSize() then resizes the
    // window. A container in a layout gets its size from the layout.
    bool fillsTopLevelParent() const;

    void widgetClosed();
    // The own shell has been deleted (by the application, or by FLTK
    // with its parent): the component has no window anymore.
    void shellDestroyed();
    // Sets windowCloseCB as callback of the shell window.
    void installCloseCallback(Fl_Window * shell);
    void invokeVisibilityCallbacks(SbBool visible);

    // Variables.
    Fl_Window * parent{};
    // Tells whether the window given by the application is still alive.
    std::unique_ptr<Fl_Widget_Tracker> parenttracker;
    // The window of the application, or its own shell; nullptr once the
    // application has deleted it.
    Fl_Window * parentWindow() const {
        return (parent && parenttracker && parenttracker->deleted()) ? nullptr : parent;
    }
    Fl_Window * widget{};
    // Tells whether the base widget is still alive: it is deleted with the
    // component, unless the application has already deleted it (e.g.
    // with the window that contains it).
    std::unique_ptr<Fl_Widget_Tracker> widgettracker;
    // Shell window built by the component itself (when no parent was
    // given); deleted with the component, unless the application has
    // already deleted it (then shellDestroyed() resets it).
    class ShellWindow * ownshell{};
    // Window whose callback was set to windowCloseCB by
    // setWindowCloseCallback(): reset when the component is deleted, so
    // that a window of the application does not call a deleted component.
    Fl_Window * closecbwindow{};
    std::unique_ptr<Fl_Widget_Tracker> closecbtracker;
    SbBool embedded{}, shelled{};
    std::string classname, widgetname, icontitle;
    SoFlComponentCB * closeCB{};
    void * closeCBdata{};
    std::vector<std::pair<SoFlComponentVisibilityCB *, void *> > visibilitychangeCBs;
    SbBool realized{};
    SbVec2s storesize{-1, -1};
    SbBool fullscreen{};

private:
    static std::map<const void *, std::unique_ptr<Fl_RGB_Image> > & cursorcache();
};

#endif //SOFL_SOFLCOMPONENTP_H
