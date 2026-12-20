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
#include "Inventor/Fl/SoFlInternal.h"

#include <sstream>
#include <FL/Fl_Group.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Gl_Window.H>

namespace {
    Fl_Window* eventwindow = nullptr;

    bool isInside(const Fl_Widget* w, const Fl_Group* ancestor)
    {
        for (; w; w = w->parent())
            if (w == ancestor) return true;
        return false;
    }
}

void
SoFlInternal::addToParent(Fl_Widget* parentwidget, Fl_Widget* widget)
{
    Fl_Group* parent = parentwidget ? parentwidget->as_group() : nullptr;
    if (!widget || !parent) return;
    Fl_Group* current = Fl_Group::current();
    Fl_Group* target = parent;
    if (current && current != widget && isInside(current, parent) &&
        !isInside(current, widget->as_group()))
        target = current;
    if (target && widget->parent() != target) {
        // The widget is placed relative to its parent; the children of a
        // group that is not a window use the coordinates of the window.
        if (!target->as_window())
            widget->position(widget->x() + target->x(), widget->y() + target->y());
        target->add(widget);
    }
    Fl_Group::current(current);
}

Fl_Window*
SoFlInternal::windowOf(Fl_Widget* widget)
{
    if (!widget) return nullptr;
    Fl_Window* window = widget->as_window();
    return window ? window : widget->window();
}

void
SoFlInternal::fillParent(Fl_Widget* widget, Fl_Widget* parent)
{
    if (!widget || !parent) return;
    if (parent->as_window())
        widget->resize(0, 0, parent->w(), parent->h());
    else
        widget->resize(parent->x(), parent->y(), parent->w(), parent->h());
}

void
SoFlInternal::setEventWindow(Fl_Window* window)
{
    eventwindow = window;
}

Fl_Window*
SoFlInternal::getEventWindow()
{
    return eventwindow;
}

float
SoFlInternal::eventPixelsPerUnit()
{
    return pixelsPerUnit(eventwindow);
}

float
SoFlInternal::pixelsPerUnit(Fl_Window* window)
{
    if (!window || !window->shown()) return 1.0f;
    auto* glwindow = dynamic_cast<Fl_Gl_Window*>(window);
    const float s = glwindow ? glwindow->pixels_per_unit()
                             : Fl::screen_scale(window->screen_num());
    return s > 0.0f ? s : 1.0f;
}

int
SoFlInternal::pixelWidth(Fl_Window* window)
{
    if (!window) return 0;
    return static_cast<int>(window->w() * pixelsPerUnit(window) + 0.5f);
}

int
SoFlInternal::pixelHeight(Fl_Window* window)
{
    if (!window) return 0;
    return static_cast<int>(window->h() * pixelsPerUnit(window) + 0.5f);
}

std::string
dumpWindowData(const Fl_Widget* window) {
    return dumpWidgetData(window);
}

std::string
dumpWidgetData(const Fl_Widget* widget) {
    if(widget == nullptr) return "null widget!!!";
    std::ostringstream oss;
    oss<<"title:"<<(widget->label() ? widget->label() : "none")<<","
       <<"x:"<<widget->x()<<","
       <<"y:"<<widget->y()<<","
       <<"w:"<<widget->w()<<","
       <<"h:"<<widget->h();
    return oss.str();
}
