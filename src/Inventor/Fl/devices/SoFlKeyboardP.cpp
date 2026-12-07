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
#include "SoFlKeyboardP.h"
#include <FL/Enumerations.H>
#include <Inventor/SbDict.h>

SbDict * SoFlKeyboardP::translatetable = nullptr;

#define KEYMAP(fl, so, ch) {fl, SoKeyboardEvent::so, ch}

struct SoFlKeyboardP::key1map SoFlKeyboardP::flToSoMapping[] = {
    KEYMAP(FL_Escape, ESCAPE, 0),
    KEYMAP(FL_Tab, TAB, '\t'),
    KEYMAP(FL_BackSpace, BACKSPACE, 0),
    KEYMAP(FL_Enter, RETURN, '\r'),
    KEYMAP(FL_KP_Enter, PAD_ENTER, '\r'),
    KEYMAP(FL_Insert, INSERT, 0),
    KEYMAP(FL_Delete, KEY_DELETE, 0),
    KEYMAP(FL_Pause, PAUSE, 0),
    KEYMAP(FL_Print, PRINT, 0),
    KEYMAP(FL_Home, HOME, 0),
    KEYMAP(FL_End, END, 0),
    KEYMAP(FL_Left, LEFT_ARROW, 0),
    KEYMAP(FL_Up, UP_ARROW, 0),
    KEYMAP(FL_Right, RIGHT_ARROW, 0),
    KEYMAP(FL_Down, DOWN_ARROW, 0),
    KEYMAP(FL_Page_Up, PAGE_UP, 0),
    KEYMAP(FL_Page_Down, PAGE_DOWN, 0),

    KEYMAP(FL_Shift_L, LEFT_SHIFT, 0),
    KEYMAP(FL_Shift_R, RIGHT_SHIFT, 0),
    KEYMAP(FL_Control_L, LEFT_CONTROL, 0),
    KEYMAP(FL_Control_R, RIGHT_CONTROL, 0),
    KEYMAP(FL_Alt_L, LEFT_ALT, 0),
    KEYMAP(FL_Alt_R, RIGHT_ALT, 0),
    KEYMAP(FL_Caps_Lock, CAPS_LOCK, 0),
    KEYMAP(FL_Num_Lock, NUM_LOCK, 0),
    KEYMAP(FL_Scroll_Lock, SCROLL_LOCK, 0),

    KEYMAP(FL_F + 1, F1, 0),
    KEYMAP(FL_F + 2, F2, 0),
    KEYMAP(FL_F + 3, F3, 0),
    KEYMAP(FL_F + 4, F4, 0),
    KEYMAP(FL_F + 5, F5, 0),
    KEYMAP(FL_F + 6, F6, 0),
    KEYMAP(FL_F + 7, F7, 0),
    KEYMAP(FL_F + 8, F8, 0),
    KEYMAP(FL_F + 9, F9, 0),
    KEYMAP(FL_F + 10, F10, 0),
    KEYMAP(FL_F + 11, F11, 0),
    KEYMAP(FL_F + 12, F12, 0),

    KEYMAP(FL_KP + '0', PAD_0, '0'),
    KEYMAP(FL_KP + '1', PAD_1, '1'),
    KEYMAP(FL_KP + '2', PAD_2, '2'),
    KEYMAP(FL_KP + '3', PAD_3, '3'),
    KEYMAP(FL_KP + '4', PAD_4, '4'),
    KEYMAP(FL_KP + '5', PAD_5, '5'),
    KEYMAP(FL_KP + '6', PAD_6, '6'),
    KEYMAP(FL_KP + '7', PAD_7, '7'),
    KEYMAP(FL_KP + '8', PAD_8, '8'),
    KEYMAP(FL_KP + '9', PAD_9, '9'),
    KEYMAP(FL_KP + '+', PAD_ADD, '+'),
    KEYMAP(FL_KP + '-', PAD_SUBTRACT, '-'),
    KEYMAP(FL_KP + '*', PAD_MULTIPLY, '*'),
    KEYMAP(FL_KP + '/', PAD_DIVIDE, '/'),
    KEYMAP(FL_KP + '.', PAD_PERIOD, '.'),

    KEYMAP(' ', SPACE, ' '),
    KEYMAP('\'', APOSTROPHE, '\''),
    KEYMAP(',', COMMA, ','),
    KEYMAP('-', MINUS, '-'),
    KEYMAP('.', PERIOD, '.'),
    KEYMAP('/', SLASH, '/'),
    KEYMAP(';', SEMICOLON, ';'),
    KEYMAP('=', EQUAL, '='),
    KEYMAP('[', BRACKETLEFT, '['),
    KEYMAP('\\', BACKSLASH, '\\'),
    KEYMAP(']', BRACKETRIGHT, ']'),
    KEYMAP('`', GRAVE, '`'),

    KEYMAP('0', NUMBER_0, '0'), KEYMAP('1', NUMBER_1, '1'),
    KEYMAP('2', NUMBER_2, '2'), KEYMAP('3', NUMBER_3, '3'),
    KEYMAP('4', NUMBER_4, '4'), KEYMAP('5', NUMBER_5, '5'),
    KEYMAP('6', NUMBER_6, '6'), KEYMAP('7', NUMBER_7, '7'),
    KEYMAP('8', NUMBER_8, '8'), KEYMAP('9', NUMBER_9, '9'),

    // FLTK reports letter keys as lowercase ASCII.
    KEYMAP('a', A, 'a'), KEYMAP('b', B, 'b'), KEYMAP('c', C, 'c'),
    KEYMAP('d', D, 'd'), KEYMAP('e', E, 'e'), KEYMAP('f', F, 'f'),
    KEYMAP('g', G, 'g'), KEYMAP('h', H, 'h'), KEYMAP('i', I, 'i'),
    KEYMAP('j', J, 'j'), KEYMAP('k', K, 'k'), KEYMAP('l', L, 'l'),
    KEYMAP('m', M, 'm'), KEYMAP('n', N, 'n'), KEYMAP('o', O, 'o'),
    KEYMAP('p', P, 'p'), KEYMAP('q', Q, 'q'), KEYMAP('r', R, 'r'),
    KEYMAP('s', S, 's'), KEYMAP('t', T, 't'), KEYMAP('u', U, 'u'),
    KEYMAP('v', V, 'v'), KEYMAP('w', W, 'w'), KEYMAP('x', X, 'x'),
    KEYMAP('y', Y, 'y'), KEYMAP('z', Z, 'z'),

    {0, SoKeyboardEvent::ANY, 0} // terminator
};

#undef KEYMAP

SoFlKeyboardP::~SoFlKeyboardP()
{
    delete this->flkbdevent;
}

void
SoFlKeyboardP::make_translation_table(void)
{
    if (SoFlKeyboardP::translatetable)
        return;
    SoFlKeyboardP::translatetable = new SbDict;

    for (int i = 0; SoFlKeyboardP::flToSoMapping[i].from != 0; i++) {
        SoFlKeyboardP::translatetable->enter(
            static_cast<SbDict::Key>(SoFlKeyboardP::flToSoMapping[i].from),
            static_cast<void *>(&SoFlKeyboardP::flToSoMapping[i]));
    }
}

const SoFlKeyboardP::key1map *
SoFlKeyboardP::lookup(int flkey)
{
    make_translation_table();
    void * entry = nullptr;
    if (!SoFlKeyboardP::translatetable->find(static_cast<SbDict::Key>(flkey), entry))
        return nullptr;
    return static_cast<const key1map *>(entry);
}
