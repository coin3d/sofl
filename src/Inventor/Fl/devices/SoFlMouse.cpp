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
#ifdef HAVE_CONFIG_H
#include <config.h>
#endif // HAVE_CONFIG_H

#include <Inventor/SbTime.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/events/SoLocation2Event.h>
#include <Inventor/events/SoMouseButtonEvent.h>

#include <Inventor/Fl/devices/SoFlMouse.h>
#include "Inventor/Fl/devices/SoGuiMouseP.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "sofldefs.h"

#include <FL/Fl.H>

#define PRIVATE(p) (p->pimpl)
#define PUBLIC(p) (p->pub)

class SoFlMouseP : public SoGuiMouseP {
public:
    explicit SoFlMouseP(SoFlMouse *p) : SoGuiMouseP(p) {
    }
};

namespace {
    SoMouseButtonEvent::Button
    toCoinButton(int flbutton)
    {
        switch (flbutton) {
        case FL_LEFT_MOUSE:   return SoMouseButtonEvent::BUTTON1;
        case FL_RIGHT_MOUSE:  return SoMouseButtonEvent::BUTTON2;
        case FL_MIDDLE_MOUSE: return SoMouseButtonEvent::BUTTON3;
        default:              return SoMouseButtonEvent::ANY;
        }
    }
}

SoFlMouse::SoFlMouse(int mask) {
    PRIVATE(this) = new SoFlMouseP(this);
    PRIVATE(this)->eventmask = mask;
}

SoFlMouse::~SoFlMouse(void) {
    delete PRIVATE(this);
}

void SoFlMouse::enable(Fl_Window * /*widget*/, SoFlEventHandler * /*handler*/, void * /*closure*/) {
    // Nothing to do: the events are dispatched by SoFlGLArea::handle().
}

void SoFlMouse::disable(Fl_Window * /*widget*/, SoFlEventHandler * /*handler*/, void * /*closure*/) {
    // Nothing to do: the events are dispatched by SoFlGLArea::handle().
}

const SoEvent *SoFlMouse::translateEvent(int event) {
    SoEvent *conv = nullptr;
    const int mask = PRIVATE(this)->eventmask;

    // Note that mousebutton doubleclick events are handled by
    // converting them to two press/release events. In other words:
    // it's the user's responsibility to translate pairs of singleclicks
    // to doubleclicks, if doubleclicks have a special meaning in the
    // application.

    switch (event) {
    case FL_PUSH:
        if (mask & BUTTON_PRESS) {
            PRIVATE(this)->buttonevent->setState(SoButtonEvent::DOWN);
            PRIVATE(this)->buttonevent->setButton(toCoinButton(Fl::event_button()));
            conv = PRIVATE(this)->buttonevent;
        }
        break;
    case FL_RELEASE:
        if (mask & BUTTON_RELEASE) {
            PRIVATE(this)->buttonevent->setState(SoButtonEvent::UP);
            PRIVATE(this)->buttonevent->setButton(toCoinButton(Fl::event_button()));
            conv = PRIVATE(this)->buttonevent;
        }
        break;
    case FL_DRAG:
        if (mask & (BUTTON_MOTION | POINTER_MOTION))
            conv = PRIVATE(this)->locationevent;
        break;
    case FL_MOVE:
        if (mask & POINTER_MOTION)
            conv = PRIVATE(this)->locationevent;
        break;
#ifdef HAVE_SOMOUSEBUTTONEVENT_BUTTON5
    case FL_MOUSEWHEEL:
        // Wheel events are converted to button 4 (up) and 5 (down)
        // presses, as in the other SoGui toolkits.
        if ((mask & BUTTON_PRESS) && Fl::event_dy() != 0) {
            PRIVATE(this)->buttonevent->setButton(Fl::event_dy() < 0
                                                  ? SoMouseButtonEvent::BUTTON4
                                                  : SoMouseButtonEvent::BUTTON5);
            PRIVATE(this)->buttonevent->setState(SoButtonEvent::DOWN);
            conv = PRIVATE(this)->buttonevent;
        }
        break;
#endif // HAVE_SOMOUSEBUTTONEVENT_BUTTON5
    default:
        break;
    }

    // Common settings for SoEvent superclass.
    if (conv) {
        conv->setShiftDown(Fl::event_shift() ? TRUE : FALSE);
        conv->setCtrlDown(Fl::event_ctrl() ? TRUE : FALSE);
        conv->setAltDown(Fl::event_alt() ? TRUE : FALSE);
        // FLTK coordinates are in FLTK units, Coin expects pixels.
        const float scale = SoFlInternal::eventPixelsPerUnit();
        this->setEventPosition(conv,
                               static_cast<int>(Fl::event_x() * scale),
                               static_cast<int>(Fl::event_y() * scale));
        conv->setTime(SbTime::getTimeOfDay());
    }

    return (conv);
}
