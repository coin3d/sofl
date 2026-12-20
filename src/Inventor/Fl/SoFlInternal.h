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
#ifndef SOFL_SOFLINTERNAL_H
#define SOFL_SOFLINTERNAL_H

#include <FL/Fl.H>
#include <string>

class Fl_Group;
class Fl_Widget;
class Fl_Window;

namespace SoFlInternal {

// Adds a widget built by SoFl to its parent. Following the FLTK
// convention, if the current group is the parent or one of its
// descendants (e.g. an Fl_Tile or Fl_Flex the application is filling),
// the widget is added to the current group instead.
// The current group is left unchanged. A parent that is not a group can
// not hold children: the widget is then left where it is.
void addToParent(Fl_Widget* parent, Fl_Widget* widget);

// Window showing a widget: the widget itself when it is a window,
// otherwise the window that contains it (nullptr if none).
Fl_Window* windowOf(Fl_Widget* widget);

// Places a widget over the whole area of its parent. The children of a
// window are positioned relative to it, those of any other group in the
// coordinates of the enclosing window.
void fillParent(Fl_Widget* widget, Fl_Widget* parent);

// Window that is dispatching the current event to SoFl (set by
// SoFlGLArea::handle()), used to convert FLTK units to pixels.
void setEventWindow(Fl_Window* window);
Fl_Window* getEventWindow();
// Number of pixels per FLTK unit of the event window (1 if none).
float eventPixelsPerUnit();

// Number of pixels per FLTK unit of a window; 1 until the window is
// shown (FLTK can not tell the screen before).
float pixelsPerUnit(Fl_Window* window);
// Size of a window in pixels.
int pixelWidth(Fl_Window* window);
int pixelHeight(Fl_Window* window);

} // namespace SoFlInternal

std::string dumpWindowData(const Fl_Widget* window);
std::string dumpWidgetData(const Fl_Widget* widget);

#endif //SOFL_SOFLINTERNAL_H
