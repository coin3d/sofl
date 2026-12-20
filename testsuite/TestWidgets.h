/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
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

#ifndef SOFL_TESTWIDGETS_H
#define SOFL_TESTWIDGETS_H

// Helpers of the tests of the components made of FLTK widgets: find a
// widget by type and tooltip, and act on it as the user would (FLTK runs
// the callback of the widget).

#include <Inventor/SbColor.h>
#include <Inventor/SoDB.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl.H>
#include <FL/Fl_Browser_.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input_.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Valuator.H>
#include <FL/Fl_Window.H>

#include <cmath>
#include <cstring>
#include <string>
#include <typeinfo>
#include <vector>

namespace testwidgets {

// The FLTK event loop and the sensors of Coin: what happens between the
// actions of the user.
inline void
processEvents(int rounds = 5, double sleepSeconds = 0.0) {
    for (int i = 0; i < rounds; i++) {
        Fl::wait(sleepSeconds);
        SoDB::getSensorManager()->processTimerQueue();
        SoDB::getSensorManager()->processDelayQueue(TRUE);
    }
}

// The first window of the application (FLTK list of windows) with this
// label, or NULL.
inline Fl_Window *
findWindow(const char * label) {
    for (Fl_Window * w = Fl::first_window(); w; w = Fl::next_window(w)) {
        if (w->label() && !std::strcmp(w->label(), label)) return w;
    }
    return NULL;
}

// The first widget of type T under group whose tooltip starts with tip
// (any tooltip with tip NULL).
template <class T>
T *
findWidget(Fl_Widget * widget, const char * tip) {
    Fl_Group * group = widget ? widget->as_group() : NULL;
    if (group == NULL) return NULL;
    for (int i = 0; i < group->children(); i++) {
        Fl_Widget * w = group->child(i);
        T * t = dynamic_cast<T *>(w);
        if (t && (tip == NULL ||
                  (w->tooltip() && !std::strncmp(w->tooltip(), tip, std::strlen(tip)))))
            return t;
        if (Fl_Group * inner = w->as_group()) {
            if (T * found = findWidget<T>(inner, tip)) return found;
        }
    }
    return NULL;
}

// The controls under group that the user acts on and that have no tooltip
// (the inner parts of a spinner or a choice are not looked at).
inline void
controlsWithoutTooltip(Fl_Widget * widget, std::vector<std::string> & missing) {
    Fl_Group * group = widget ? widget->as_group() : NULL;
    if (group == NULL) return;
    for (int i = 0; i < group->children(); i++) {
        Fl_Widget * w = group->child(i);
        // the scrollbars of a list or a tree are not controls of the editor
        if (dynamic_cast<Fl_Scrollbar *>(w)) continue;
        const bool control =
            dynamic_cast<Fl_Button *>(w) || dynamic_cast<Fl_Valuator *>(w) ||
            dynamic_cast<Fl_Spinner *>(w) || dynamic_cast<Fl_Choice *>(w) ||
            dynamic_cast<Fl_Browser_ *>(w) || dynamic_cast<Fl_Input_ *>(w);
        if (control) {
            if (w->tooltip() == NULL || w->tooltip()[0] == '\0') {
                std::string label = typeid(*w).name();
                if (w->label() && w->label()[0]) label += std::string(" \"") + w->label() + "\"";
                missing.push_back(label);
            }
            continue;
        }
        if (Fl_Group * inner = w->as_group()) controlsWithoutTooltip(inner, missing);
    }
}

inline std::string
join(const std::vector<std::string> & list) {
    std::string s;
    for (const std::string & item : list) s += item + "; ";
    return s;
}

// a user move of a 0..1 valuator to position / 1000
inline void
moveSlider(Fl_Valuator * slider, int position) {
    slider->value(position / 1000.0);
    slider->do_callback();
}

inline int
sliderPosition(const Fl_Valuator * slider) {
    return static_cast<int>(std::floor(slider->value() * 1000.0 + 0.5));
}

// a value typed in a numeric field
inline void
typeValue(Fl_Spinner * spin, double value) {
    spin->value(value);
    spin->do_callback();
}

inline bool
sameColor(const SbColor & a, const SbColor & b) {
    return (a - b).length() < 2e-3f;
}

} // namespace testwidgets

#endif // SOFL_TESTWIDGETS_H
