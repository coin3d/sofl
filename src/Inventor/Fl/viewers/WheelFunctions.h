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
#ifndef SOFL_WHEELFUNCTIONS_H
#define SOFL_WHEELFUNCTIONS_H

#ifndef SOFL_INTERNAL
#error this is a private header file
#endif

#include "Inventor/Fl/viewers/SoFlFullViewer.h"
#include "Inventor/Fl/widgets/SoFlThumbWheel.h"

typedef void(SoFlFullViewer:: *VoidFuncNoPar)() ;
typedef void(SoFlFullViewer:: *VoidFuncOnePar)(float) ;

// The viewer methods called by a thumbwheel of the viewer: connect()
// registers them as callbacks of the wheel, disconnect() removes them.
struct WheelFunctions {
    VoidFuncNoPar onPress{nullptr};
    VoidFuncNoPar onRelease{nullptr};
    VoidFuncOnePar onMove{nullptr};
    SoFlFullViewer* fullViewer{nullptr};

    WheelFunctions() = default;

    WheelFunctions(SoFlFullViewer* widget, VoidFuncNoPar o_p, VoidFuncNoPar o_r, VoidFuncOnePar o_m)
    : onPress(o_p)
    , onRelease(o_r)
    , onMove(o_m)
    , fullViewer(widget) {
    }

    // wheel: a decoration of the viewer, nullptr or not a thumbwheel
    // (a subclass may build its own trims) is ignored.
    void connect(Fl_Window * wheel) {
        if (auto * w = dynamic_cast<SoFlThumbWheel *>(wheel)) {
            w->addWheelPressedCallback(pressed, this);
            w->addWheelMovedCallback(moved, this);
            w->addWheelReleasedCallback(released, this);
        }
    }

    void disconnect(Fl_Window * wheel) {
        if (auto * w = dynamic_cast<SoFlThumbWheel *>(wheel)) {
            w->removeWheelPressedCallback(pressed, this);
            w->removeWheelMovedCallback(moved, this);
            w->removeWheelReleasedCallback(released, this);
        }
    }

private:
    static void pressed(void * closure, SoFlThumbWheel *) {
        auto * f = static_cast<WheelFunctions *>(closure);
        if (f->fullViewer && f->onPress) (f->fullViewer->*f->onPress)();
    }
    static void moved(void * closure, SoFlThumbWheel *, float value) {
        auto * f = static_cast<WheelFunctions *>(closure);
        if (f->fullViewer && f->onMove) (f->fullViewer->*f->onMove)(value);
    }
    static void released(void * closure, SoFlThumbWheel *) {
        auto * f = static_cast<WheelFunctions *>(closure);
        if (f->fullViewer && f->onRelease) (f->fullViewer->*f->onRelease)();
    }
};

#endif //SOFL_WHEELFUNCTIONS_H
