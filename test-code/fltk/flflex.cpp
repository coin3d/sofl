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

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Flex.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>

int main(int argc, char **argv) {
    // 1. The main window
    Fl_Window *win = new Fl_Window(600, 400, "Fl_Flex example");

    // 2. A horizontal flexible layout (ROW) that fills the window
    Fl_Flex *root_flex = new Fl_Flex(0, 0, 600, 400, Fl_Flex::ROW);

    // A "Side Bar" widget
    Fl_Button *side_bar = new Fl_Button(0, 0, 0, 0, "Side Bar");
    side_bar->box(FL_FLAT_BOX);
    side_bar->color(fl_rgb_color(200, 200, 200));

    // A content area (another Flex, vertical this time)
    Fl_Flex *content_flex = new Fl_Flex(Fl_Flex::COLUMN);

    Fl_Box *top_box = new Fl_Box(0, 0, 0, 0, "Top area (flexible)");
    top_box->box(FL_UP_BOX);

    Fl_Button *bottom_btn = new Fl_Button(0, 0, 0, 0, "Bottom button (fixed)");

    content_flex->end();

    // 3. Sizing
    // The side bar is exactly 150 px wide (it does not shrink)
    root_flex->fixed(side_bar, 150);

    // In content_flex the button is exactly 50 px high
    content_flex->fixed(bottom_btn, 50);

    root_flex->end();

    // The layout resizes with the window
    win->resizable(root_flex);
    win->show(argc, argv);

    return Fl::run();
}