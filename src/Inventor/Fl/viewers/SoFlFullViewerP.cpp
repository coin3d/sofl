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
#include "Inventor/Fl/viewers/SoFlFullViewerP.h"
#include "Inventor/Fl/viewers/SoFlFullViewer.h"
#include "Inventor/Fl/widgets/SoFlThumbWheel.h"
#include "ButtonIndexValues.h"
#include "sofldefs.h"
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cassert>

#define PUBLIC(o) (o->pub)
#define PRIVATE(o) (o->pimpl)

namespace {
    constexpr int WHEEL_THICKNESS = 24;
    constexpr int WHEEL_LENGTH = 122;
    constexpr int LABEL_FONT_SIZE = 11;
}

SoFlFullViewerP::SoFlFullViewerP(SoFlFullViewer* pViewer)
    : SoGuiFullViewerP(pViewer)
{
    assert(pViewer);
}

SoFlFullViewerP::~SoFlFullViewerP() = default;

void
SoFlFullViewerP::setThumbWheelValue(Fl_Window* wheel, float val)
{
    auto * thumbwheel = dynamic_cast<SoFlThumbWheel*>(wheel);
    if (thumbwheel)
        thumbwheel->setValue(val);
}

void
SoFlFullViewerP::showDecorationWidgets(SbBool onOff)
{
    Fl_Window* decorations[] = {
        PUBLIC(this)->leftDecoration,
        PUBLIC(this)->bottomDecoration,
        PUBLIC(this)->rightDecoration
    };
    for (Fl_Window* w : decorations) {
        if (!w) continue;
        if (onOff) w->show(); else w->hide();
    }
    this->layout();
}

void
SoFlFullViewerP::initThumbWheelEvent()
{
    this->leftWheelFunctions = WheelFunctions(PUBLIC(this),
                                              &SoFlFullViewer::leftWheelStart,
                                              &SoFlFullViewer::leftWheelFinish,
                                              &SoFlFullViewer::leftWheelMotion);
    this->bottomWheelFunctions = WheelFunctions(PUBLIC(this),
                                                &SoFlFullViewer::bottomWheelStart,
                                                &SoFlFullViewer::bottomWheelFinish,
                                                &SoFlFullViewer::bottomWheelMotion);
    this->rightWheelFunctions = WheelFunctions(PUBLIC(this),
                                               &SoFlFullViewer::rightWheelStart,
                                               &SoFlFullViewer::rightWheelFinish,
                                               &SoFlFullViewer::rightWheelMotion);
    if (PUBLIC(this)->leftWheel)
        PUBLIC(this)->leftWheel->user_data(&this->leftWheelFunctions);
    if (PUBLIC(this)->bottomWheel)
        PUBLIC(this)->bottomWheel->user_data(&this->bottomWheelFunctions);
    if (PUBLIC(this)->rightWheel)
        PUBLIC(this)->rightWheel->user_data(&this->rightWheelFunctions);
}

void
SoFlFullViewerP::homebuttonClicked()
{
    PUBLIC(this)->resetToHomePosition();
}

void
SoFlFullViewerP::sethomebuttonClicked()
{
    PUBLIC(this)->saveHomePosition();
}

void
SoFlFullViewerP::viewallbuttonClicked()
{
    PUBLIC(this)->viewAll();
}

void
SoFlFullViewerP::seekbuttonClicked()
{
    PUBLIC(this)->setSeekMode(PUBLIC(this)->isSeekMode() ? FALSE : TRUE);
}

void
SoFlFullViewerP::interactbuttonClicked()
{
    if (PUBLIC(this)->isViewing())
        PUBLIC(this)->setViewing(FALSE);
    this->updateViewerButtons();
}

void
SoFlFullViewerP::viewbuttonClicked()
{
    if (!PUBLIC(this)->isViewing())
        PUBLIC(this)->setViewing(TRUE);
    this->updateViewerButtons();
}

void
SoFlFullViewerP::updateViewerButtons()
{
    const bool viewing = PUBLIC(this)->isViewing() ? true : false;
    if (this->interactbutton) this->interactbutton->value(viewing ? 0 : 1);
    if (this->viewbutton) this->viewbutton->value(viewing ? 1 : 0);
    if (this->seekbutton) {
        if (viewing) this->seekbutton->activate();
        else this->seekbutton->deactivate();
    }
}

int
SoFlFullViewerP::leftTrimWidth() const
{
    return this->decorations ? WHEEL_THICKNESS : 0;
}

int
SoFlFullViewerP::rightTrimWidth() const
{
    return this->decorations
        ? (std::max)(WHEEL_THICKNESS, XPM_BUTTON_SIZE) + 2 * XPM_BUTTON_PADDING
        : 0;
}

int
SoFlFullViewerP::bottomTrimHeight() const
{
    return this->decorations ? WHEEL_THICKNESS : 0;
}

void
SoFlFullViewerP::layout()
{
    Fl_Window* container = this->viewerwidget;
    if (!container) return;

    const int W = container->w();
    const int H = container->h();
    const int lw = this->leftTrimWidth();
    const int rw = this->rightTrimWidth();
    const int bh = this->bottomTrimHeight();

    if (this->canvas) {
        this->canvas->resize(lw, 0,
                             (std::max)(1, W - lw - rw),
                             (std::max)(1, H - bh));
    }

    // Application buttons: top of the left trim.
    int y = XPM_BUTTON_PADDING;
    for (Fl_Window* b : this->appbuttons) {
        b->resize(0, y, lw, lw);
        if (this->decorations) b->show(); else b->hide();
        y += lw + XPM_BUTTON_PADDING;
    }

    // Viewer buttons: top of the right trim.
    {
        const int bx = W - rw + (rw - XPM_BUTTON_SIZE) / 2;
        y = XPM_BUTTON_PADDING;
        for (int i = 0; i < this->viewerbuttons.getLength(); ++i) {
            auto* w = static_cast<Fl_Widget*>(this->viewerbuttons[i]);
            if (!w) continue;
            w->resize(bx, y, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE);
            if (this->decorations) w->show(); else w->hide();
            y += XPM_BUTTON_SIZE + XPM_BUTTON_PADDING;
        }
    }

    if (this->decorations) {
        const int wheellength = (std::max)(1, (std::min)(WHEEL_LENGTH, H - bh - y));
        if (Fl_Window* left = PUBLIC(this)->leftWheel) {
            left->resize(0, H - bh - wheellength, WHEEL_THICKNESS, wheellength);
        }
        if (Fl_Window* right = PUBLIC(this)->rightWheel) {
            right->resize(W - rw + (rw - WHEEL_THICKNESS) / 2, H - bh - wheellength,
                          WHEEL_THICKNESS, wheellength);
        }
        if (Fl_Window* bottom = PUBLIC(this)->bottomWheel) {
            // Leave room on the left for the labels of the left and
            // bottom wheels.
            fl_font(FL_HELVETICA, LABEL_FONT_SIZE);
            const char* lstr = PUBLIC(this)->leftWheelStr;
            const char* bstr = PUBLIC(this)->bottomWheelStr;
            const int lsw = lstr ? static_cast<int>(fl_width(lstr)) : 0;
            const int bsw = bstr ? static_cast<int>(fl_width(bstr)) : 0;
            const int bx = (std::max)(lw, lsw + bsw + 16);
            const int length = (std::max)(1, (std::min)(WHEEL_LENGTH, W - bx - rw));
            bottom->resize(bx, H - bh, length, WHEEL_THICKNESS);
        }
    }
    container->redraw();
}

void
SoFlFullViewerP::drawWheelLabels()
{
    Fl_Window* container = this->viewerwidget;
    if (!container || !this->decorations) return;

    const int W = container->w();
    const int H = container->h();
    const int bh = this->bottomTrimHeight();

    fl_font(FL_HELVETICA, LABEL_FONT_SIZE);
    fl_color(FL_FOREGROUND_COLOR);
    const int baseline = H - (bh - LABEL_FONT_SIZE) / 2 - fl_descent();

    int x = 2;
    if (const char* s = PUBLIC(this)->leftWheelStr) {
        fl_draw(s, x, baseline);
        x += static_cast<int>(fl_width(s)) + 8;
    }
    if (const char* s = PUBLIC(this)->bottomWheelStr) {
        Fl_Window* bottom = PUBLIC(this)->bottomWheel;
        const int bx = bottom ? bottom->x() - static_cast<int>(fl_width(s)) - 4 : x;
        fl_draw(s, (std::max)(x, bx), baseline);
    }
    if (const char* s = PUBLIC(this)->rightWheelStr) {
        fl_draw(s, W - static_cast<int>(fl_width(s)) - 2, baseline);
    }
}

#undef PUBLIC
#undef PRIVATE
