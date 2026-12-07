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
#ifndef SOFL_SOFLFULLVIEWERP_H
#define SOFL_SOFLFULLVIEWERP_H

#ifndef SOFL_INTERNAL
#error this is a private header file
#endif

#include "Inventor/Fl/viewers/SoGuiFullViewerP.h"
#include "Inventor/Fl/viewers/SoFlFullViewer.h"
#include <FL/Fl_Button.H>
#include <FL/Fl_Toggle_Button.H>
#include "WheelFunctions.h"
#include <Inventor/lists/SbPList.h>
#include <vector>

class SoFlFullViewerP : public SoGuiFullViewerP {
public:

    explicit SoFlFullViewerP(SoFlFullViewer *pViewer);
    ~SoFlFullViewerP();

    // Container of the viewer (base widget): it holds the GL canvas,
    // the decorations and the buttons and lays them out on resize.
    Fl_Window * viewerwidget{nullptr};
    Fl_Window * canvas{nullptr};
    Fl_Button * interactbutton{nullptr};
    Fl_Button * viewbutton{nullptr};
    Fl_Button * seekbutton{nullptr};
    SbBool decorations{FALSE};
    SbString menutitle;
    SbBool menuenabled{FALSE};
    std::vector<Fl_Window *> appbuttons;
    // SbPList because SoFlFullViewer::createViewerButtons() (public API) fills it.
    SbPList viewerbuttons;

    WheelFunctions leftWheelFunctions;
    WheelFunctions bottomWheelFunctions;
    WheelFunctions rightWheelFunctions;

    static void setThumbWheelValue(Fl_Window*, float value);
    void showDecorationWidgets(SbBool onOff);

    // Button row.
    void interactbuttonClicked();
    void viewbuttonClicked();
    void homebuttonClicked();
    void sethomebuttonClicked();
    void viewallbuttonClicked();
    void seekbuttonClicked();

    // Keeps the interact/view/seek buttons in sync with the viewer.
    void updateViewerButtons();

    void initThumbWheelEvent();

    // Lays out canvas, decorations and buttons inside viewerwidget.
    void layout();
    // Draws the thumbwheel labels in the decoration area.
    void drawWheelLabels();

    // Sizes of the decoration areas (FLTK units).
    int leftTrimWidth() const;
    int rightTrimWidth() const;
    int bottomTrimHeight() const;
};

#endif //SOFL_SOFLFULLVIEWERP_H
