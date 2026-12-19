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
#include "Inventor/Fl/widgets/SoFlGLArea.h"
#include "Inventor/Fl/SoFlGLWidgetP.h"
#include "Inventor/Fl/SoFlInternal.h"
#include <Inventor/errors/SoDebugError.h>

#include <algorithm>
#include <cassert>

namespace {
    std::vector<SoFlGLArea *> & areas() {
        static std::vector<SoFlGLArea *> list;
        return list;
    }
    SoFlGLArea * currentarea = nullptr;
}

const std::vector<SoFlGLArea *> &
SoFlGLArea::instances()
{
    return areas();
}

SoFlGLArea *
SoFlGLArea::currentArea()
{
    return currentarea;
}

void
SoFlGLArea::setCurrentArea(SoFlGLArea * area)
{
    currentarea = area;
}

bool
SoFlGLArea::isRealized() const
{
    auto * self = const_cast<SoFlGLArea *>(this);
    return self->shown() && self->visible_r() && this->w() > 0 && this->h() > 0;
}

#include "sofldefs.h"

SoFlGLArea::SoFlGLArea(Fl_Widget *parent,
                       SoFlGLWidgetP *parentW,
                       Fl_Mode attributes)
    : Fl_Gl_Window(0,
                   0,
                   parent ? parent->w() : 100,
                   parent ? parent->h() : 100)
    , widget_p(parentW)
    , is_gl_initialized(false)
{
    // Fl_Group's constructor makes the new window the current group:
    // nothing else must be added to the GL window.
    this->end();
    mode(attributes);
    areas().push_back(this);
    if (parent) {
        SoFlInternal::addToParent(parent, this);
        // Built outside of any group (the application has already ended
        // its window), the window was created as a hidden top-level
        // window: as a subwindow it must be visible to be shown together
        // with its parent.
        this->set_visible();
    }
}

SoFlGLArea::~SoFlGLArea()
{
    Fl::remove_timeout(SoFlGLArea::deferredRedrawCB, this);
    auto & list = areas();
    list.erase(std::remove(list.begin(), list.end(), this), list.end());
    if (currentarea == this) currentarea = nullptr;
    // Deleted with the window of the application while the GL widget
    // lives on: it must forget this window.
    if (this->widget_p) this->widget_p->glAreaDeleted();
}

void
SoFlGLArea::detachWidget()
{
    // The SoFlGLWidgetP (the private part of the viewer) is going away:
    // drop every link this window has to it. FLTK keeps this window
    // alive until its parent window is destroyed, so draw(), resize()
    // and handle() may still run after the viewer is gone.
    Fl::remove_timeout(SoFlGLArea::deferredRedrawCB, this);
    this->widget_p = nullptr;
}

bool
SoFlGLArea::isGLFeatureAvailable(const Fl_Mode & format, Fl_Mode feature)
{
    return (format & feature) != 0;
}

bool
SoFlGLArea::areEqual(const Fl_Mode & format1, const Fl_Mode & format2)
{
    return format1 == format2;
}

void
SoFlGLArea::draw()
{
    if (!this->widget_p) {
        // The viewer is gone: nothing sensible to render. Draw the box
        // (and any FLTK children) without touching the detached object.
        Fl_Gl_Window::draw();
        return;
    }

    // Fl_Gl_Window::flush() has made the context current.
    currentarea = this;

    if (!valid() || !context_valid()) {
        this->initGL();
    }

    if (widget_p) widget_p->concreteRedraw();

    // FLTK widgets placed inside the GL window are drawn over the scene.
    if (this->children() > 0)
        Fl_Gl_Window::draw();
}

void
SoFlGLArea::resize(int x, int y, int w, int h)
{
    const bool sized = (w != this->w() || h != this->h());
    Fl_Gl_Window::resize(x, y, w, h);
    if (!widget_p) return; // viewer detached: no reshape possible
    widget_p->reshape();
    if (sized) {
        // On Wayland a subwindow gets no expose event after a resize, so
        // redraw explicitly (on X11 the server sends the expose event).
        this->redraw();
        // On Wayland the new size of the EGL surface applies only from the
        // buffer after the next swap: the frame drawn right after the
        // resize can stay on screen with the old size (a smaller canvas
        // and a black or grey area) until something else redraws. Redraw
        // again a couple of frames later.
        Fl::remove_timeout(SoFlGLArea::deferredRedrawCB, this);
        Fl::add_timeout(0.03, SoFlGLArea::deferredRedrawCB, this);
    }
}

void
SoFlGLArea::deferredRedrawCB(void * closure)
{
    auto * area = static_cast<SoFlGLArea *>(closure);
    area->redraw();
    if (Fl_Widget * parent = area->window())
        parent->redraw();
}

int
SoFlGLArea::handle(int event)
{
    if (!this->widget_p) {
        // The viewer is gone: only the base FLTK handling remains.
        return Fl_Gl_Window::handle(event);
    }

    SoFlInternal::setEventWindow(this);
    int ret = 0;
    switch (event) {
    case FL_FOCUS:
    case FL_UNFOCUS:
        // Accept the focus to receive the keyboard events.
        ret = 1;
        break;
    case FL_KEYDOWN:
    case FL_KEYUP:
        if (widget_p) widget_p->onKey(event);
        ret = 1;
        break;
    case FL_PUSH:
        if (Fl::focus() != this)
            this->take_focus();
        if (widget_p) widget_p->onMouse(event);
        ret = 1;
        break;
    case FL_RELEASE:
    case FL_DRAG:
    case FL_MOVE:
    case FL_MOUSEWHEEL:
        if (widget_p) widget_p->onMouse(event);
        ret = 1;
        break;
    case FL_ENTER:
    case FL_LEAVE:
        ret = 1;
        break;
    default:
        ret = Fl_Gl_Window::handle(event);
        break;
    }
    SoFlInternal::setEventWindow(nullptr);
    return ret;
}

void
SoFlGLArea::initGL()
{
    this->make_current();
    if (!is_gl_initialized || !context_valid()) {
        is_gl_initialized = true;
        if (widget_p) widget_p->initGL();
    }
}

void
SoFlGLArea::makeCurrent()
{
    this->make_current();
    currentarea = this;
}
