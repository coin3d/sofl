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

// Builds the thumbwheel trims of a full viewer on their own and lays
// them out with an Fl_Grid: left and right wheels beside a center
// area, bottom wheel spanning the full width.
// Usage: trims [left|right|bottom|all]   (default: all)

#include <cstdio>
#include <cstring>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/viewers/SoFlFullViewer.h>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Grid.H>
#include <FL/Fl_Window.H>

// Gives access to the protected constructor and trim builders.
class TrimViewer : public SoFlFullViewer {
public:
    explicit TrimViewer(Fl_Widget * parent)
        : SoFlFullViewer(parent, "Trims", FALSE,
                         SoFlFullViewer::BUILD_ALL, SoFlViewer::BROWSER,
                         FALSE) {}
    using SoFlFullViewer::buildLeftTrim;
    using SoFlFullViewer::buildRightTrim;
    using SoFlFullViewer::buildBottomTrim;
};

int
main(int argc, char ** argv)
{
    const char * mode = argc > 1 ? argv[1] : "all";
    const bool all = std::strcmp(mode, "all") == 0;
    const bool left = all || std::strcmp(mode, "left") == 0;
    const bool right = all || std::strcmp(mode, "right") == 0;
    const bool bottom = all || std::strcmp(mode, "bottom") == 0;
    if (!left && !right && !bottom) {
        std::fprintf(stderr, "Usage: %s [left|right|bottom|all]\n", argv[0]);
        return 1;
    }

    Fl_Window * window = SoFl::init(argv[0])->as_window();
    window->size(400, 400);
    window->begin();
    Fl_Grid * grid = new Fl_Grid(0, 0, 400, 400);
    grid->layout(2, 3);
    grid->end();
    window->resizable(grid);
    window->end();

    TrimViewer * viewer = new TrimViewer(nullptr);

    // The trims are created as children of the grid (the current group)
    // and then assigned to their cells.
    grid->begin();
    if (left) {
        Fl_Widget * w = viewer->buildLeftTrim(nullptr);
        grid->widget(w, 0, 0, FL_GRID_FILL);
    }
    Fl_Box * center = new Fl_Box(0, 0, 10, 10, mode);
    center->box(FL_FLAT_BOX);
    center->color(fl_rgb_color(0, 160, 0));
    grid->widget(center, 0, 1, FL_GRID_FILL);
    if (right) {
        Fl_Widget * w = viewer->buildRightTrim(nullptr);
        grid->widget(w, 0, 2, FL_GRID_FILL);
    }
    if (bottom) {
        Fl_Widget * w = viewer->buildBottomTrim(nullptr);
        grid->widget(w, 1, 0, 1, 3, FL_GRID_FILL);
    }
    grid->end();

    grid->col_width(0, left ? 24 : 0);
    grid->col_width(2, right ? 24 : 0);
    grid->row_height(1, bottom ? 24 : 0);
    grid->col_weight(0, 0);
    grid->col_weight(2, 0);
    grid->row_weight(1, 0);

    window->show();
    SoFl::mainLoop();

    delete viewer;
    return 0;
}
