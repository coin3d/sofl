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
#include "Inventor/Fl/SoFlComponent.h"
#include "Inventor/Fl/SoFlComponentP.h"
#include "Inventor/Fl/SoAny.h"
#include "Inventor/Fl/SoFlGLWidget.h"
#include "Inventor/Fl/SoFlRenderArea.h"
#include "Inventor/Fl/SoFlCursor.h"
#include "Inventor/Fl/SoFlColorEditor.h"
#include "Inventor/Fl/SoFlMaterialEditor.h"
#include "Inventor/Fl/SoFlDirectionalLightEditor.h"
#include "Inventor/Fl/SoFlGraphEditor.h"
#include "Inventor/Fl/SoFlPrintDialog.h"
#include "Inventor/Fl/SoFlMaterialList.h"
#include "Inventor/Fl/SoFlSliderSet.h"
#include "Inventor/Fl/SoFlLightSliderSet.h"
#include "Inventor/Fl/SoFlMaterialSliderSet.h"
#include "Inventor/Fl/SoFlTransformSliderSet.h"

#include "Inventor/Fl/viewers/SoFlViewer.h"
#include "Inventor/Fl/viewers/SoFlFullViewer.h"
#include "Inventor/Fl/viewers/SoFlExaminerViewer.h"
#include "Inventor/Fl/viewers/SoFlPlaneViewer.h"
#include "Inventor/Fl/viewers/SoFlConstrainedViewer.h"
#include "Inventor/Fl/viewers/SoFlFlyViewer.h"
#include "Inventor/Fl/viewers/SoFlWalkViewer.h"

#include "Inventor/Fl/SoFlInternal.h"

#include <Inventor/errors/SoDebugError.h>

#include <FL/Fl_RGB_Image.H>

#include "sofldefs.h"
#include "SoFlP.h"

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

SOFL_OBJECT_ABSTRACT_SOURCE(SoFlComponent);

namespace {
    constexpr int DEFAULT_SHELL_WIDTH = 640;
    constexpr int DEFAULT_SHELL_HEIGHT = 480;
}

SoFlComponent::~SoFlComponent()
{
    if (PRIVATE(this)->widget)
        this->unregisterWidget(PRIVATE(this)->widget);

    // A window that outlives the component must not keep a callback to
    // it (setWindowCloseCallback() on a window of the application).
    Fl_Widget* cbwindow = PRIVATE(this)->closecbwindow;
    if (cbwindow && !PRIVATE(this)->closecbtracker->deleted() &&
        cbwindow->callback() == SoFlComponentP::windowCloseCB &&
        cbwindow->user_data() == PRIVATE(this)) {
        cbwindow->callback(reinterpret_cast<Fl_Callback *>(Fl_Window::default_callback), nullptr);
    }

    ShellWindow* shell = PRIVATE(this)->ownshell;

    // The widgets of the component refer to it: they go with it. The own
    // shell deletes them together with itself; in a window of the
    // application the base widget is taken out and deleted.
    Fl_Widget* widget = PRIVATE(this)->widget;
    if (!shell && widget && widget != PRIVATE(this)->parentWindow() &&
        !PRIVATE(this)->widgettracker->deleted()) {
        if (Fl_Group* group = widget->parent()) {
            if (group->resizable() == widget)
                group->resizable(group); // the default of Fl_Group
            group->remove(widget);
        }
        widget->hide();
        // Deferred: the event loop could still reference the window.
        Fl::delete_widget(widget);
    }

    // iconlabel() does not copy the string owned by the private part.
    Fl_Widget* parentwidget = PRIVATE(this)->parentWindow();
    Fl_Window* parent = parentwidget ? parentwidget->as_window() : nullptr;
    if (parent && parent->iconlabel() == PRIVATE(this)->icontitle.c_str())
        parent->iconlabel(nullptr);

    if (shell) {
        // Deleting the component closes its own window: as in the other
        // SoGui toolkits, the window close callback is invoked.
        shell->owner = nullptr;
        PRIVATE(this)->widgetClosed();
    }

    delete PRIVATE(this);
    if (shell) {
        shell->hide();
        // Deferred: the event loop could still reference the window.
        Fl::delete_widget(shell);
    }
}

SoFlComponent::SoFlComponent(Fl_Widget* const parent,
                             const char * const name,
                             const SbBool embed)
{
    PRIVATE(this) = new SoFlComponentP(this);

    PRIVATE(this)->realized = false;
    PRIVATE(this)->parent = parent;
    // the application may delete its window before the component
    if (parent) PRIVATE(this)->parenttracker.reset(new Fl_Widget_Tracker(parent));

    this->setClassName("SoFlComponent");

    PRIVATE(this)->widgetname = (name ? name :
                                 this->getDefaultWidgetName());

    if (!parent) {
        // No parent: the component lives in its own top-level window.
        // Keep the current group untouched, the application may be
        // populating its own window.
        Fl_Group* current = Fl_Group::current();
        auto* shell = new ShellWindow(DEFAULT_SHELL_WIDTH, DEFAULT_SHELL_HEIGHT,
                                      PRIVATE(this));
        shell->end();
        Fl_Group::current(current);
        shell->callback(SoFlComponentP::windowCloseCB, PRIVATE(this));
        PRIVATE(this)->ownshell = shell;
        PRIVATE(this)->parent = shell;
        PRIVATE(this)->embedded = false;
        PRIVATE(this)->shelled = true;
    }
    else if (!embed) {
        // The parent is used as the top-level shell of the component.
        PRIVATE(this)->embedded = false;
        PRIVATE(this)->shelled = true;
    }
    else {
        PRIVATE(this)->embedded = true;
        PRIVATE(this)->shelled = false;
    }
}

void
SoFlComponent::initClasses()
{
    // A class is registered after its parent class: its type would
    // otherwise get a bad parent type and isOfType() would fail.
    SoFlComponent::initClass();
    SoFlGLWidget::initClass();
    SoFlRenderArea::initClass();
    SoFlColorEditor::initClass();
    SoFlMaterialEditor::initClass();
    SoFlDirectionalLightEditor::initClass();
    SoFlMaterialList::initClass();
    SoFlGraphEditor::initClass();
    SoFlPrintDialog::initClass();
    SoFlSliderSetBase::initClass();
    SoFlSliderSet::initClass();
    SoFlLightSliderSet::initClass();
    SoFlMaterialSliderSet::initClass();
    SoFlTransformSliderSet::initClass();
    SoFlViewer::initClass();
    SoFlFullViewer::initClass();
    SoFlExaminerViewer::initClass();
    SoFlPlaneViewer::initClass();
    SoFlConstrainedViewer::initClass();
    SoFlFlyViewer::initClass();
    SoFlWalkViewer::initClass();
}

void
SoFlComponent::afterRealizeHook()
{
}

void
SoFlComponent::setClassName(const char * const name)
{
    PRIVATE(this)->classname = name ? name : "";
}

void
SoFlComponent::setBaseWidget(Fl_Widget* w)
{
    assert(w);
#if SOFL_DEBUG
    SoDebugError::postInfo("SoFlComponent::setBaseWidget",
                           "%s",
                           dumpWindowData(w).c_str());
#endif

    if (PRIVATE(this)->widget) {
        this->unregisterWidget(PRIVATE(this)->widget);
    }

    PRIVATE(this)->widget = w;
    PRIVATE(this)->widgettracker.reset(new Fl_Widget_Tracker(w));
    this->registerWidget(PRIVATE(this)->widget);

    // Title and icon title are set only on a shell built by the component:
    // a window given by the application keeps its own label.
    Fl_Window* shell = PRIVATE(this)->ownshell;
    if (shell) {
        const char* label = shell->label();
        if (label == nullptr || label[0] == '\0') {
            this->setTitle(this->getDefaultTitle());
        }
        if (PRIVATE(this)->icontitle.empty()) {
            this->setIconTitle(this->getDefaultIconTitle());
        }
        if (w != shell) {
            // The base widget fills the shell and follows its resize, also
            // when it was already added to the shell while being built
            // (e.g. the container of the full viewer).
            if (w->parent() == nullptr)
                shell->add(w);
            w->resize(0, 0, shell->w(), shell->h());
            shell->resizable(w);
        }
    }
    else if (PRIVATE(this)->fillsParent()) {
        Fl_Group* parent = PRIVATE(this)->parentWindow()->as_group();
        SoFlInternal::fillParent(w, parent);
        parent->resizable(w);
    }
}

void
SoFlComponent::show()
{
    Fl_Widget* widget = this->getBaseWidget();
    if (!widget) {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlComponent::show",
                                  "Called while no base widget has been set.");
#endif
        return;
    }

    const SbVec2s storesize = PRIVATE(this)->storesize;
    // A widget that fills a parent inside a layout (e.g. a grid cell)
    // takes the parent's size: the stored size would break the fill.
    const bool fillsInnerParent = PRIVATE(this)->fillsParent() &&
                                  !PRIVATE(this)->fillsTopLevelParent();
    if (storesize[0] > 0 && storesize[1] > 0 && !fillsInnerParent) {
        Fl_Widget* target = (PRIVATE(this)->embedded &&
                             !PRIVATE(this)->fillsTopLevelParent())
                            ? widget : PRIVATE(this)->parentWindow();
        SoFl::setWidgetSize(target ? target : widget, storesize);
    }

    if (!PRIVATE(this)->embedded && PRIVATE(this)->shelled && PRIVATE(this)->parentWindow()) {
        PRIVATE(this)->parentWindow()->show();
    }
    Fl_Window* top = widget->top_window();
    if (widget->parent() && top && top != widget && !top->shown()) {
        // A subwindow of a window not shown yet is created when its
        // top-level window is shown. Showing it now does not work on
        // Wayland when it is nested in another subwindow: it is never
        // mapped.
        widget->set_visible();
    }
    else {
        widget->show();
    }

    PRIVATE(this)->realized = true;
    this->sizeChanged(SbVec2s(static_cast<short>(widget->w()),
                              static_cast<short>(widget->h())));
    PRIVATE(this)->invokeVisibilityCallbacks(TRUE);
}

void
SoFlComponent::hide()
{
    Fl_Widget* widget = this->getBaseWidget();
    if (!widget)
        return;
    if (!PRIVATE(this)->embedded && PRIVATE(this)->ownshell)
        PRIVATE(this)->ownshell->hide();
    else
        widget->hide();
    PRIVATE(this)->invokeVisibilityCallbacks(FALSE);
}

void
SoFlComponent::setComponentCursor(const SoFlCursor & cursor)
{
    SoFlComponent::setWidgetCursor(this->getWidget(), cursor);
}

void
SoFlComponent::setWidgetCursor(Fl_Widget* widget, const SoFlCursor & cursor)
{
    // FLTK sets the cursor of a whole window.
    Fl_Window* w = SoFlInternal::windowOf(widget);
    if (!w) {
        return;
    }

    if (cursor.getShape() == SoFlCursor::CUSTOM_BITMAP) {
        const SoFlCursor::CustomCursor * cc = &cursor.getCustomCursor();
        Fl_RGB_Image * image = SoFlComponentP::getNativeCursor(cc);
        if (image) {
            w->cursor(image, cc->hotspot[0], cc->hotspot[1]);
            return;
        }
        w->cursor(FL_CURSOR_DEFAULT);
        return;
    }

    switch (cursor.getShape()) {
    case SoFlCursor::BUSY:
        w->cursor(FL_CURSOR_WAIT);
        break;
    case SoFlCursor::CROSSHAIR:
        w->cursor(FL_CURSOR_CROSS);
        break;
    case SoFlCursor::UPARROW:
        w->cursor(FL_CURSOR_N);
        break;
    case SoFlCursor::DEFAULT:
    default:
        w->cursor(FL_CURSOR_DEFAULT);
        break;
    }
}

SbBool
SoFlComponent::isFullScreen() const
{
    return (PRIVATE(this)->fullscreen);
}

SbBool
SoFlComponent::setFullScreen(const SbBool onoff)
{
    Fl_Widget * widget = this->getShellWidget();
    if (widget == nullptr) widget = this->getParentWidget();
    if (widget == nullptr) widget = this->getWidget();
    if (!widget) { return FALSE; }
    // Only a top-level window can go full screen.
    Fl_Window * w = widget->top_window();
    if (!w) w = widget->as_window();
    if (!w) { return FALSE; }

    if (onoff)
        w->fullscreen();
    else
        w->fullscreen_off();

    PRIVATE(this)->fullscreen = onoff;
    return TRUE;
}

SbBool
SoFlComponent::isVisible()
{
    Fl_Widget* w = this->getBaseWidget();
    return (w && w->visible_r()) ? TRUE : FALSE;
}

SbBool
SoFlComponentP::isRealized(const SoFlComponent * component)
{
    return PRIVATE(component)->realized;
}

SbBool
SoFlComponent::isTopLevelShell() const
{
    return PRIVATE(this)->embedded ? FALSE : TRUE;
}

Fl_Widget*
SoFlComponent::getWidget() const
{
    return this->getBaseWidget();
}

Fl_Widget*
SoFlComponent::getBaseWidget() const
{
    // The application may have deleted the widget (with its window): it is
    // gone, as when the component never had one.
    if (PRIVATE(this)->widget && PRIVATE(this)->widgettracker->deleted())
        return nullptr;
    return PRIVATE(this)->widget;
}

Fl_Widget*
SoFlComponent::getParentWidget() const
{
    return PRIVATE(this)->parentWindow();
}

void
SoFlComponent::setSize(const SbVec2s size)
{
    if ((size[0] <= 0) || (size[1] <= 0)) {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlComponent::setSize",
                                  "Invalid size setting: <%d, %d>.",
                                  size[0], size[1]);
#endif // SOFL_DEBUG
        return;
    }

    if (PRIVATE(this)->fillsTopLevelParent()) {
        // The widget follows the window (it is its resizable).
        SoFl::setWidgetSize(PRIVATE(this)->parentWindow(), size);
    }
    else if (PRIVATE(this)->fillsParent()) {
        // The parent is inside a layout, which decides its size: the
        // widget keeps filling it and reports its actual size.
        PRIVATE(this)->storesize = size;
        Fl_Widget* widget = this->getBaseWidget();
        this->sizeChanged(SbVec2s(static_cast<short>(widget->w()),
                                  static_cast<short>(widget->h())));
        return;
    }
    else if (PRIVATE(this)->embedded) {
        SoFl::setWidgetSize(this->getBaseWidget(), size);
    }
    else {
        Fl_Widget* shell = PRIVATE(this)->parentWindow();
        SoFl::setWidgetSize(shell ? shell : this->getBaseWidget(), size);
    }
    PRIVATE(this)->storesize = size;
    this->sizeChanged(size);
}

// The actual size of the base widget once built (it follows the layout
// and the user resizing the window); before, the size set with setSize().
SbVec2s
SoFlComponent::getSize() const
{
    const Fl_Widget* widget = this->getBaseWidget();
    if (widget != NULL)
        return SbVec2s(static_cast<short>(widget->w()),
                       static_cast<short>(widget->h()));
    return (PRIVATE(this)->storesize);
}

void
SoFlComponent::setTitle(const char * const title)
{
    Fl_Widget* shell = this->getShellWidget();
    if (!shell) shell = PRIVATE(this)->parentWindow();
    if (shell)
        shell->copy_label(title ? title : "");
#if SOFL_DEBUG
    else
        SoDebugError::postWarning("SoFlComponent::setTitle",
                                  "No shell widget for %p",
                                  this->getWidget());
#endif
}

const char *
SoFlComponent::getTitle() const
{
    Fl_Widget* shell = this->getShellWidget();
    if (!shell) shell = PRIVATE(this)->parentWindow();
    const char* label = shell ? shell->label() : nullptr;
    return (label ? label : "");
}

void
SoFlComponent::setIconTitle(const char * const title)
{
    PRIVATE(this)->icontitle = title ? title : "";
    Fl_Widget* shellwidget = this->getShellWidget();
    if (!shellwidget) shellwidget = PRIVATE(this)->parentWindow();
    Fl_Window* shell = shellwidget ? shellwidget->as_window() : nullptr;
    if (shell)
        shell->iconlabel(PRIVATE(this)->icontitle.c_str());
}

const char *
SoFlComponent::getIconTitle() const
{
    return (PRIVATE(this)->icontitle.c_str());
}

const char *
SoFlComponent::getWidgetName() const
{
    return (PRIVATE(this)->widgetname.c_str());
}

const char *
SoFlComponent::getClassName() const
{
    return (PRIVATE(this)->classname.c_str());
}

void
SoFlComponent::setWindowCloseCallback(SoFlComponentCB * const func,
                                      void * const user)
{
    PRIVATE(this)->closeCB = func;
    PRIVATE(this)->closeCBdata = user;

    Fl_Widget* shell = this->getShellWidget();
    if (!shell) shell = PRIVATE(this)->parentWindow();
    PRIVATE(this)->installCloseCallback(shell);
}

void
SoFlComponent::sizeChanged(const SbVec2s & /*size*/)
{
    // The default implementation does nothing.
}

void
SoFlComponent::addVisibilityChangeCallback(SoFlComponentVisibilityCB * const func,
                                           void * const user)
{
    PRIVATE(this)->visibilitychangeCBs.emplace_back(func, user);
}

void
SoFlComponent::removeVisibilityChangeCallback(SoFlComponentVisibilityCB * const func,
                                              void * const user)
{
    auto & cbs = PRIVATE(this)->visibilitychangeCBs;
    for (auto it = cbs.begin(); it != cbs.end(); ++it) {
        if (it->first == func && it->second == user) {
            cbs.erase(it);
            return;
        }
    }
}

#undef PUBLIC
#undef PRIVATE
