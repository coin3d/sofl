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
#ifndef SOFL_SOFLKEYBOARDP_H
#define SOFL_SOFLKEYBOARDP_H

#ifndef SOFL_INTERNAL
#error this is a private header file
#endif /* !SOFL_INTERNAL */

#include "Inventor/Fl/devices/SoGuiKeyboardP.h"
#include <Inventor/events/SoKeyboardEvent.h>

class SoFlKeyboardP : public SoGuiKeyboardP {
public:
    SoFlKeyboardP() = default;
    ~SoFlKeyboardP();

    struct key1map {
        int from;                // FLTK key (Fl::event_key())
        SoKeyboardEvent::Key to; // Coin key
        char printable;
    };

    // Terminated by an element with from == 0.
    static struct key1map flToSoMapping[];
    static SbDict * translatetable;
    // Builds translatetable (does nothing if it already exists).
    static void make_translation_table(void);
    // Returns the mapping for an FLTK key, or nullptr.
    static const key1map * lookup(int flkey);

    SoKeyboardEvent * flkbdevent{nullptr};
};

#endif //SOFL_SOFLKEYBOARDP_H
