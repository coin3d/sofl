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

// A vertical toolbar of image buttons using the viewer pixmaps, laid
// out like the button column of the SoFl full viewer. Each button keeps
// its natural size when the window is resized.

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Flex.H>
#include <FL/Fl_Pixmap.H>

#include <Inventor/Fl/common/pixmaps/pick.xpm>
#include <Inventor/Fl/common/pixmaps/view.xpm>
#include <Inventor/Fl/common/pixmaps/home.xpm>
#include <Inventor/Fl/common/pixmaps/set_home.xpm>
#include <Inventor/Fl/common/pixmaps/view_all.xpm>
#include <Inventor/Fl/common/pixmaps/seek.xpm>

int main(int argc, char **argv) {
    Fl_Double_Window *win = new Fl_Double_Window(120, 220, "Toolbar XPM");

    Fl_Flex *column = new Fl_Flex(10, 10, 30, 200, Fl_Flex::COLUMN);
    column->gap(2);

    const char *const *icons[] = {pick_xpm, view_xpm, home_xpm,
                                  set_home_xpm, view_all_xpm, seek_xpm};
    for (const char *const *xpm : icons) {
        Fl_Pixmap *image = new Fl_Pixmap(const_cast<char **>(xpm));
        Fl_Button *btn = new Fl_Button(0, 0, 30, 30);
        btn->image(image);
        btn->tooltip(xpm[0]);
        column->fixed(btn, 30);
    }

    column->end();
    win->end();
    win->show(argc, argv);

    return Fl::run();
}
