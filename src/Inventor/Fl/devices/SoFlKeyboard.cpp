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
#include <Inventor/SbTime.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/errors/SoDebugError.h>

#include "Inventor/Fl/devices/SoFlKeyboard.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "SoFlKeyboardP.h"
#include "sofldefs.h"

#include <FL/Fl.H>

#define PRIVATE(p) (p->pimpl)
#define PUBLIC(p) (p->pub)

SoFlKeyboard::SoFlKeyboard(int eventmask) {
    PRIVATE(this) = new SoFlKeyboardP;
    PRIVATE(this)->eventmask = eventmask;
}

SoFlKeyboard::~SoFlKeyboard(void) {
    delete PRIVATE(this);
}

void
SoFlKeyboard::enable(Fl_Window * /*widget*/, SoFlEventHandler * /*handler*/, void * /*closure*/) {
    // Nothing to do: the events are dispatched by SoFlGLArea::handle().
}

void
SoFlKeyboard::disable(Fl_Window * /*widget*/, SoFlEventHandler * /*handler*/, void * /*closure*/) {
    // Nothing to do: the events are dispatched by SoFlGLArea::handle().
}

const SoEvent *
SoFlKeyboard::translateEvent(int event) {
    const bool keypress = (event == FL_KEYDOWN);
    const bool keyrelease = (event == FL_KEYUP);
    if (!keypress && !keyrelease)
        return nullptr;
    if (keypress && !(PRIVATE(this)->eventmask & KEY_PRESS))
        return nullptr;
    if (keyrelease && !(PRIVATE(this)->eventmask & KEY_RELEASE))
        return nullptr;

    const SoFlKeyboardP::key1map * map = SoFlKeyboardP::lookup(Fl::event_key());
    if (!map)
        return nullptr; // Key code / sequence unknown.

    // Allocate system-neutral event object once and reuse.
    if (!PRIVATE(this)->flkbdevent)
        PRIVATE(this)->flkbdevent = new SoKeyboardEvent;
    SoKeyboardEvent * kbdevent = PRIVATE(this)->flkbdevent;

    kbdevent->setKey(map->to);
    char printable = map->printable;
    const char * text = Fl::event_text();
    // The text honours shift and caps lock; control characters (ESC,
    // Tab, Ctrl+letter...) are not printable.
    if (keypress && text && text[0] && !text[1] &&
        static_cast<unsigned char>(text[0]) >= 0x20 &&
        static_cast<unsigned char>(text[0]) < 0x7f)
        printable = text[0];
    kbdevent->setPrintableCharacter(printable);
    kbdevent->setState(keypress ? SoButtonEvent::DOWN : SoButtonEvent::UP);

    kbdevent->setShiftDown(Fl::event_shift() ? TRUE : FALSE);
    kbdevent->setCtrlDown(Fl::event_ctrl() ? TRUE : FALSE);
    kbdevent->setAltDown(Fl::event_alt() ? TRUE : FALSE);

    const float scale = SoFlInternal::eventPixelsPerUnit();
    this->setEventPosition(kbdevent,
                           static_cast<int>(Fl::event_x() * scale),
                           static_cast<int>(Fl::event_y() * scale));
    kbdevent->setTime(SbTime::getTimeOfDay());
    return kbdevent;
}
