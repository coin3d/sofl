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
#include <Inventor/Fl/viewers/SoFlFullViewer.h>
#include "Inventor/Fl/viewers/SoFlFullViewerP.h"
#include "Inventor/Fl/widgets/SoFlThumbWheel.h"
#include <Inventor/Fl/widgets/SoFlPopupMenu.h>
#include "Inventor/Fl/SoFlInternal.h"
#include "sofldefs.h"
#include "Inventor/Fl/SoFlP.h"
#include "ButtonIndexValues.h"

#include <Inventor/errors/SoDebugError.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Gl_Window.H>
#include <FL/Fl_Pixmap.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Toggle_Button.H>

// Button icons.
#include <Inventor/Fl/common/pixmaps/pick.xpm>
#include <Inventor/Fl/common/pixmaps/view.xpm>
#include <Inventor/Fl/common/pixmaps/home.xpm>
#include <Inventor/Fl/common/pixmaps/set_home.xpm>
#include <Inventor/Fl/common/pixmaps/view_all.xpm>
#include <Inventor/Fl/common/pixmaps/seek.xpm>

#include <cstring>
#include <initializer_list>

#define PUBLIC(o) (o->pub)
#define PRIVATE(o) (o->pimpl)

SOFL_OBJECT_ABSTRACT_SOURCE(SoFlFullViewer);

namespace {

// The base widget of the full viewer: holds the GL canvas, the
// decorations and the buttons, and lays them out when resized.
class SoFlFullViewerContainer : public Fl_Window {
public:
    SoFlFullViewerContainer(int x, int y, int w, int h, SoFlFullViewerP* viewer)
        : Fl_Window(x, y, w, h), viewer(viewer)
    {
        this->end();
        // The layout is done by SoFlFullViewerP::layout().
        this->resizable(nullptr);
    }

    void resize(int x, int y, int w, int h) override
    {
        const bool sized = (w != this->w() || h != this->h());
        Fl_Window::resize(x, y, w, h);
        if (viewer) viewer->layout();
        // No expose event for subwindows on Wayland: redraw the trims and
        // the wheel labels at the new size.
        if (sized) this->redraw();
    }

    void draw() override
    {
        Fl_Window::draw();
        if (viewer) viewer->drawWheelLabels();
    }

    SoFlFullViewerP* viewer;
};

void onInteractClicked(Fl_Widget *, void *data) {
    auto *pimpl = static_cast<SoFlFullViewerP *>(data);
    if (pimpl) pimpl->interactbuttonClicked();
}

void onViewClicked(Fl_Widget *, void *data) {
    auto *pimpl = static_cast<SoFlFullViewerP *>(data);
    if (pimpl) pimpl->viewbuttonClicked();
}

void onHomeClicked(Fl_Widget *, void *data) {
    auto *pimpl = static_cast<SoFlFullViewerP *>(data);
    if (pimpl) pimpl->homebuttonClicked();
}

void onSetHomeClicked(Fl_Widget *, void *data) {
    auto *pimpl = static_cast<SoFlFullViewerP *>(data);
    if (pimpl) pimpl->sethomebuttonClicked();
}

void onViewAllClicked(Fl_Widget *, void *data) {
    auto *pimpl = static_cast<SoFlFullViewerP *>(data);
    if (pimpl) pimpl->viewallbuttonClicked();
}

void onSeekClicked(Fl_Widget *, void *data) {
    auto *pimpl = static_cast<SoFlFullViewerP *>(data);
    if (pimpl) pimpl->seekbuttonClicked();
}

void
initString(char* & destination, const char* data)
{
    delete [] destination;
    destination = nullptr;
    if (data)
    {
        const auto length = strlen(data) + 1;
        destination = new char[length];
        memcpy(destination, data, length);
    }
}

Fl_Button*
makeButton(Fl_Button* button, Fl_Image* image, Fl_Callback* cb,
           void* data, const char* tooltip)
{
    button->image(image);
    button->label(nullptr);
    button->callback(cb, data);
    button->tooltip(tooltip);
    button->clear_visible_focus();
    return button;
}

} // namespace

SoFlFullViewer::SoFlFullViewer(Fl_Widget* parent,
                               const char* name,
                               SbBool embed,
                               BuildFlag buildFlag,
                               Type type,
                               SbBool build)
    : inherited(parent,
                name,
                embed,
                type,
                FALSE)
{
    PRIVATE(this) = new SoFlFullViewerP(this);

    this->leftDecoration = nullptr;
    this->bottomDecoration = nullptr;
    this->rightDecoration = nullptr;

    this->leftWheel = nullptr;
    this->leftWheelLabel = nullptr;
    this->leftWheelStr = nullptr;
    this->leftWheelVal = 0.0f;

    this->bottomWheel = nullptr;
    this->bottomWheelLabel = nullptr;
    this->bottomWheelStr = nullptr;
    this->bottomWheelVal = 0.0f;

    this->rightWheel = nullptr;
    this->rightWheelLabel = nullptr;
    this->rightWheelStr = nullptr;
    this->rightWheelVal = 0.0f;

    this->setLeftWheelString("Motion X");
    this->setBottomWheelString("Motion Y");
    this->setRightWheelString("Dolly");

    PRIVATE(this)->menuenabled = (buildFlag & SoFlFullViewer::BUILD_POPUP) ? TRUE : FALSE;
    PRIVATE(this)->decorations = (buildFlag & SoFlFullViewer::BUILD_DECORATION) ? TRUE : FALSE;

    this->prefmenu = nullptr;
    PRIVATE(this)->menutitle = "Viewer Menu";

    if (!build) return;

    this->setClassName("SoFlFullViewer");
    Fl_Widget* viewer = this->buildWidget(this->getParentWidget());
    this->setBaseWidget(viewer);
}

SoFlFullViewer::~SoFlFullViewer()
{
    // The application may have deleted the window of the viewer, and with
    // it the container and its widgets: then there is nothing to detach.
    if (this->getBaseWidget() != nullptr) {
        // The container may outlive the viewer (it belongs to the parent
        // window): detach it from the private data deleted below.
        if (auto* container = dynamic_cast<SoFlFullViewerContainer*>(PRIVATE(this)->viewerwidget))
            container->viewer = nullptr;
        PRIVATE(this)->leftWheelFunctions.disconnect(this->leftWheel);
        PRIVATE(this)->bottomWheelFunctions.disconnect(this->bottomWheel);
        PRIVATE(this)->rightWheelFunctions.disconnect(this->rightWheel);
        // The viewer buttons also belong to the container: their callback
        // closures point at the private data deleted below.
        for (int i = 0; i < PRIVATE(this)->viewerbuttons.getLength(); ++i)
            static_cast<Fl_Button *>(PRIVATE(this)->viewerbuttons[i])->callback(static_cast<Fl_Callback *>(nullptr));
    }

    delete [] this->rightWheelStr;
    delete [] this->leftWheelStr;
    delete [] this->bottomWheelStr;
    delete PRIVATE(this);
    delete this->prefmenu;
}

Fl_Widget*
SoFlFullViewer::buildWidget(Fl_Widget* parent)
{
    // This will build the main view widgets, along with the decorations
    // widgets and popup menu if they are enabled.
    assert(parent != nullptr && "parent can not be null");

    Fl_Group* current = Fl_Group::current();
    Fl_Group::current(nullptr);
    auto* container = new SoFlFullViewerContainer(0, 0, parent->w(), parent->h(),
                                                  PRIVATE(this));
    Fl_Group::current(current);
    SoFlInternal::addToParent(parent, container);
    // Built outside of any group, the window was created as a hidden
    // top-level window: as a subwindow it must be visible to be shown
    // together with its parent.
    container->set_visible();
    PRIVATE(this)->viewerwidget = container;

    this->registerWidget(container);

    // The GL area is a window (Fl_Gl_Window).
    PRIVATE(this)->canvas = inherited::buildWidget(container)->as_window();

    this->buildDecoration(container);
    PRIVATE(this)->showDecorationWidgets(PRIVATE(this)->decorations);

    if (PRIVATE(this)->menuenabled)
        this->buildPopupMenu();

    Fl_Group::current(current);
    return container;
}

void
SoFlFullViewer::setDecoration(const SbBool enable)
{
    if ((enable && this->isDecoration()) ||
        (!enable && !this->isDecoration()))
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlFullViewer::setDecoration",
                                  "decorations already turned %s",
                                  enable ? "on" : "off");
#endif
        return;
    }

    PRIVATE(this)->decorations = enable;
    if (PRIVATE(this)->viewerwidget)
        PRIVATE(this)->showDecorationWidgets(enable);
}

SbBool
SoFlFullViewer::isDecoration() const
{
    return (PRIVATE(this)->decorations);
}

void SoFlFullViewer::setPopupMenuEnabled(const SbBool enable)
{
    if ((enable && this->isPopupMenuEnabled()) ||
        (!enable && !this->isPopupMenuEnabled()))
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlFullViewer::setPopupMenuEnabled",
                                  "popup menu already turned %s",
                                  enable ? "on" : "off");
#endif
        return;
    }
    PRIVATE(this)->menuenabled = enable;
}

SbBool
SoFlFullViewer::isPopupMenuEnabled() const
{
    return (PRIVATE(this)->menuenabled);
}

Fl_Widget*
SoFlFullViewer::getAppPushButtonParent() const
{
    return (PRIVATE(this)->viewerwidget);
}

void
SoFlFullViewer::addAppPushButton(Fl_Widget* newButton)
{
    this->insertAppPushButton(newButton, this->lengthAppPushButton());
}

void
SoFlFullViewer::insertAppPushButton(Fl_Widget* newButton, int index)
{
    if (!newButton) return;
    auto & buttons = PRIVATE(this)->appbuttons;
    if (index < 0 || index > static_cast<int>(buttons.size()))
        index = static_cast<int>(buttons.size());
    buttons.insert(buttons.begin() + index, newButton);
    if (PRIVATE(this)->viewerwidget) {
        PRIVATE(this)->viewerwidget->add(newButton);
        PRIVATE(this)->layout();
    }
}

void
SoFlFullViewer::removeAppPushButton(Fl_Widget* oldButton)
{
    auto & buttons = PRIVATE(this)->appbuttons;
    for (auto it = buttons.begin(); it != buttons.end(); ++it) {
        if (*it == oldButton) {
            buttons.erase(it);
            if (PRIVATE(this)->viewerwidget) {
                PRIVATE(this)->viewerwidget->remove(oldButton);
                PRIVATE(this)->layout();
            }
            return;
        }
    }
}

int
SoFlFullViewer::findAppPushButton(Fl_Widget* oldButton) const
{
    const auto & buttons = PRIVATE(this)->appbuttons;
    for (size_t i = 0; i < buttons.size(); ++i)
        if (buttons[i] == oldButton) return static_cast<int>(i);
    return (-1);
}

int
SoFlFullViewer::lengthAppPushButton() const
{
    return static_cast<int>(PRIVATE(this)->appbuttons.size());
}

Fl_Widget*
SoFlFullViewer::getRenderAreaWidget() const
{
    return (PRIVATE(this)->canvas);
}

void
SoFlFullViewer::setViewing(SbBool enable)
{
    if ((enable && this->isViewing()) ||
        (!enable && !this->isViewing()))
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlFullViewer::setViewing",
                                  "view mode already %s", enable ? "on" : "off");
#endif
        return;
    }

    inherited::setViewing(enable);
    PRIVATE(this)->updateViewerButtons();
}

void
SoFlFullViewer::buildDecoration(Fl_Widget* parent) {

    this->leftDecoration = this->buildLeftTrim(parent);
    this->bottomDecoration = this->buildBottomTrim(parent);
    this->rightDecoration = this->buildRightTrim(parent);

    this->buildViewerButtons(parent);
    PRIVATE(this)->initThumbWheelEvent();
}

Fl_Widget*
SoFlFullViewer::buildLeftTrim(Fl_Widget* parent)
{
    auto t = new SoFlThumbWheel(SoFlThumbWheel::Vertical, SbVec2s(0,0));
    t->setRangeBoundaryHandling(SoFlThumbWheel::ACCUMULATE);
    if (parent) SoFlInternal::addToParent(parent, t);
    this->leftWheelVal = t->value();
    this->leftWheel = t;
    return t;
}

Fl_Widget*
SoFlFullViewer::buildBottomTrim(Fl_Widget* parent)
{
    auto t = new SoFlThumbWheel(SoFlThumbWheel::Horizontal, SbVec2s(0,0));
    t->setRangeBoundaryHandling(SoFlThumbWheel::ACCUMULATE);
    if (parent) SoFlInternal::addToParent(parent, t);
    this->bottomWheelVal = t->value();
    this->bottomWheel = t;
    return t;
}

Fl_Widget*
SoFlFullViewer::buildRightTrim(Fl_Widget* parent)
{
    auto t = new SoFlThumbWheel(SoFlThumbWheel::Vertical, SbVec2s(0,0));
    t->setRangeBoundaryHandling(SoFlThumbWheel::ACCUMULATE);
    if (parent) SoFlInternal::addToParent(parent, t);
    this->rightWheelVal = t->value();
    this->rightWheel = t;
    return t;
}

Fl_Widget*
SoFlFullViewer::buildAppButtons(Fl_Widget* parent)
{
    // The application buttons are laid out in the left trim of the
    // viewer container (see SoFlFullViewerP::layout()).
    return (parent);
}

Fl_Widget*
SoFlFullViewer::buildViewerButtons(Fl_Widget* parent)
{
    if (!parent) return nullptr;

    Fl_Group* group = parent->as_group();
    if (!group) return nullptr;

    Fl_Group* current = Fl_Group::current();
    group->begin();
    this->createViewerButtons(parent, &PRIVATE(this)->viewerbuttons);
    group->end();
    Fl_Group::current(current);

    PRIVATE(this)->updateViewerButtons();
    PRIVATE(this)->layout();
    return parent;
}

void
SoFlFullViewer::createViewerButtons(Fl_Widget* parent,
                                    SbPList* button_list)
{
    if (!parent || !button_list) return;

    static Fl_Pixmap pick_pixmap(const_cast<char**>(pick_xpm));
    static Fl_Pixmap view_pixmap(const_cast<char**>(view_xpm));
    static Fl_Pixmap home_pixmap(const_cast<char**>(home_xpm));
    static Fl_Pixmap set_home_pixmap(const_cast<char**>(set_home_xpm));
    static Fl_Pixmap view_all_pixmap(const_cast<char**>(view_all_xpm));
    static Fl_Pixmap seek_pixmap(const_cast<char**>(seek_xpm));

    // interact and view are mutually exclusive.
    auto *interact = makeButton(new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE),
                                &pick_pixmap, &onInteractClicked, PRIVATE(this),
                                "Interact");
    interact->type(FL_RADIO_BUTTON);
    PRIVATE(this)->interactbutton = interact;
    button_list->append(interact);

    auto *view = makeButton(new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE),
                            &view_pixmap, &onViewClicked, PRIVATE(this),
                            "View");
    view->type(FL_RADIO_BUTTON);
    PRIVATE(this)->viewbutton = view;
    button_list->append(view);

    button_list->append(makeButton(new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE),
                                   &home_pixmap, &onHomeClicked, PRIVATE(this),
                                   "Home"));
    button_list->append(makeButton(new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE),
                                   &set_home_pixmap, &onSetHomeClicked, PRIVATE(this),
                                   "Set home"));
    button_list->append(makeButton(new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE),
                                   &view_all_pixmap, &onViewAllClicked, PRIVATE(this),
                                   "View all"));
    auto *seek = makeButton(new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE),
                            &seek_pixmap, &onSeekClicked, PRIVATE(this),
                            "Seek");
    PRIVATE(this)->seekbutton = seek;
    button_list->append(seek);

    PRIVATE(this)->updateViewerButtons();
}

void
SoFlFullViewer::buildPopupMenu()
{
    this->prefmenu = PRIVATE(this)->setupStandardPopupMenu();
}

void
SoFlFullViewer::openPopupMenu(const SbVec2s position)
{
    if (!this->isPopupMenuEnabled()) return;
    if (this->prefmenu == nullptr)
        this->buildPopupMenu();

    // position is in pixels with origin in the lower left corner of
    // the GL canvas; FLTK wants units relative to the window.
    Fl_Widget* gl = this->getGLWidget();
    const float scale = SoFlInternal::pixelsPerUnit(SoFlInternal::windowOf(gl));
    const int height = gl ? gl->h() : static_cast<int>(this->getGLSize()[1] / scale);
    const int x = static_cast<int>(position[0] / scale);
    const int y = height - static_cast<int>(position[1] / scale) - 1;

    PRIVATE(this)->prepareMenu(this->prefmenu);
    this->prefmenu->popUp(gl, x, y);
}

void
SoFlFullViewer::setLeftWheelString(const char* const name)
{
    initString(this->leftWheelStr, name);
    if (PRIVATE(this) && PRIVATE(this)->viewerwidget)
        PRIVATE(this)->layout();
}

void
SoFlFullViewer::setBottomWheelString(const char* const name)
{
    initString(this->bottomWheelStr, name);
    if (PRIVATE(this) && PRIVATE(this)->viewerwidget)
        PRIVATE(this)->layout();
}

void
SoFlFullViewer::setRightWheelString(const char* const name)
{
    initString(this->rightWheelStr, name);
    if (PRIVATE(this) && PRIVATE(this)->viewerwidget)
        PRIVATE(this)->layout();
}

void
SoFlFullViewer::sizeChanged(const SbVec2s& size)
{
    // The layout of the decorations is done by the container when it is
    // resized: here only the size of the GL canvas (in pixels) matters.
    SbVec2s glsize(size);
    if (PRIVATE(this)->canvas) {
        Fl_Window* canvas = PRIVATE(this)->canvas;
        glsize = SbVec2s(static_cast<short>(SoFlInternal::pixelWidth(canvas)),
                         static_cast<short>(SoFlInternal::pixelHeight(canvas)));
    }
    if (glsize[0] <= 0 || glsize[1] <= 0) return;

#if SOFL_DEBUG && 0
    SoDebugError::postInfo("SoFlFullViewer::sizeChanged", "(%d, %d)",
                           glsize[0], glsize[1]);
#endif
    inherited::sizeChanged(glsize);
}

const char*
SoFlFullViewer::getRightWheelString() const
{
    return (this->rightWheelStr);
}

#undef PUBLIC
#undef PRIVATE
