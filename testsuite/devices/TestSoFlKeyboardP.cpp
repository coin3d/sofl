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

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Fl/devices/SoFlKeyboardP.h"
#include <FL/Enumerations.H>

BOOST_AUTO_TEST_SUITE(TestSoFlKeyboardP);

static int counter = 0;
void myData(SbDictKeyType key, void * value) {
    ++counter ;
    // std::clog<<"code::"<<(wxKeyCode)(key)<<std::endl;
}

BOOST_AUTO_TEST_CASE(keyMapTest) {
    BOOST_CHECK_EQUAL(0,counter);
    SoFlKeyboardP::make_translation_table();
    SoFlKeyboardP::translatetable->applyToAll(myData);
    BOOST_CHECK(counter>0);

}

BOOST_AUTO_TEST_CASE(keyMapLookup) {
    // The table is terminated and maps FLTK key codes (not state masks).
    using Map = SoFlKeyboardP::key1map;
    const Map* f1 = SoFlKeyboardP::lookup(FL_F + 1);
    BOOST_REQUIRE(f1 != nullptr);
    BOOST_CHECK(f1->to == SoKeyboardEvent::F1);
    const Map* f12 = SoFlKeyboardP::lookup(FL_F + 12);
    BOOST_REQUIRE(f12 != nullptr);
    BOOST_CHECK(f12->to == SoKeyboardEvent::F12);

    const Map* shift = SoFlKeyboardP::lookup(FL_Shift_L);
    BOOST_REQUIRE(shift != nullptr);
    BOOST_CHECK(shift->to == SoKeyboardEvent::LEFT_SHIFT);
    const Map* rctrl = SoFlKeyboardP::lookup(FL_Control_R);
    BOOST_REQUIRE(rctrl != nullptr);
    BOOST_CHECK(rctrl->to == SoKeyboardEvent::RIGHT_CONTROL);

    const Map* a = SoFlKeyboardP::lookup('a');
    BOOST_REQUIRE(a != nullptr);
    BOOST_CHECK(a->to == SoKeyboardEvent::A);
    BOOST_CHECK_EQUAL(a->printable, 'a');
    const Map* z = SoFlKeyboardP::lookup('z');
    BOOST_REQUIRE(z != nullptr);
    BOOST_CHECK(z->to == SoKeyboardEvent::Z);
    const Map* nine = SoFlKeyboardP::lookup('9');
    BOOST_REQUIRE(nine != nullptr);
    BOOST_CHECK(nine->to == SoKeyboardEvent::NUMBER_9);
    const Map* pad7 = SoFlKeyboardP::lookup(FL_KP + '7');
    BOOST_REQUIRE(pad7 != nullptr);
    BOOST_CHECK(pad7->to == SoKeyboardEvent::PAD_7);
    const Map* esc = SoFlKeyboardP::lookup(FL_Escape);
    BOOST_REQUIRE(esc != nullptr);
    BOOST_CHECK(esc->to == SoKeyboardEvent::ESCAPE);

    // State masks are not key codes.
    BOOST_CHECK(SoFlKeyboardP::lookup(FL_SHIFT) == nullptr);
    BOOST_CHECK(SoFlKeyboardP::lookup(0x12345) == nullptr);
}

BOOST_AUTO_TEST_SUITE_END();
