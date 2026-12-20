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
#include "Inventor/Fl/SoFlComponentP.h"
#include "sofldefs.h"

#include <FL/Fl_RGB_Image.H>

#include <algorithm>

#define PUBLIC(obj) ((obj)->pub)

SoFlComponentP::SoFlComponentP(SoFlComponent *o)
        : SoGuiComponentP(o)
{
}

SoFlComponentP::~SoFlComponentP() = default;

std::map<const void *, std::unique_ptr<Fl_RGB_Image> > &
SoFlComponentP::cursorcache()
{
    static std::map<const void *, std::unique_ptr<Fl_RGB_Image> > cache;
    return cache;
}

// Converts the 1-bit bitmap/mask of a custom cursor into an RGBA image.
// Bits are stored least significant bit first, rows padded to bytes
// (X11 bitmap convention, as for the other SoGui toolkits).
Fl_RGB_Image *
SoFlComponentP::getNativeCursor(const SoFlCursor::CustomCursor *cc)
{
    if (!cc || cc->dim[0] <= 0 || cc->dim[1] <= 0 || !cc->bitmap || !cc->mask)
        return nullptr;

    auto & cache = cursorcache();
    auto it = cache.find(cc);
    if (it != cache.end())
        return it->second.get();

    const int w = cc->dim[0];
    const int h = cc->dim[1];
    const int bytewidth = (w + 7) / 8;
    auto * data = new uchar[w * h * 4];
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const int byte = y * bytewidth + x / 8;
            const int bit = 1 << (x % 8);
            const bool black = (cc->bitmap[byte] & bit) != 0;
            const bool opaque = (cc->mask[byte] & bit) != 0;
            uchar * px = data + (y * w + x) * 4;
            px[0] = px[1] = px[2] = black ? 0 : 255;
            px[3] = opaque ? 255 : 0;
        }
    }
    auto * img = new Fl_RGB_Image(data, w, h, 4);
    img->alloc_array = 1; // the image owns the pixel data
    cache[cc].reset(img);
    return img;
}

void
SoFlComponentP::windowCloseCB(Fl_Widget * w, void * closure)
{
    auto * that = static_cast<SoFlComponentP *>(closure);
    if (that && that->closeCB) {
        that->widgetClosed();
        return;
    }
    // Default FLTK behaviour: hide the window.
    w->hide();
    if (that) that->invokeVisibilityCallbacks(FALSE);
}

void
SoFlComponentP::widgetClosed()
{
    if (this->closeCB) { this->closeCB(this->closeCBdata, PUBLIC(this)); }
}

void
SoFlComponentP::invokeVisibilityCallbacks(SbBool visible)
{
    // Copy: a callback may remove itself.
    const auto cbs = this->visibilitychangeCBs;
    for (const auto & cb : cbs)
        cb.first(cb.second, visible);
}

ShellWindow::~ShellWindow()
{
    if (this->owner) this->owner->shellDestroyed();
}

void
SoFlComponentP::shellDestroyed()
{
    // The base widget is a child of the shell: it goes with it.
    if (this->widget) {
        PUBLIC(this)->unregisterWidget(this->widget);
        this->widget = nullptr;
    }
    this->ownshell = nullptr;
    this->parent = nullptr;
    this->widgetClosed();
}

#undef PUBLIC

void
SoFlComponentP::installCloseCallback(Fl_Widget * shell)
{
    if (!shell) return;
    shell->callback(SoFlComponentP::windowCloseCB, this);
    if (shell != this->closecbwindow) {
        this->closecbwindow = shell;
        this->closecbtracker.reset(new Fl_Widget_Tracker(shell));
    }
}

bool
SoFlComponentP::fillsParent() const
{
    Fl_Widget * parentwidget = this->parentWindow();
    Fl_Group * parent = parentwidget ? parentwidget->as_group() : nullptr;
    return parent && this->widget &&
           parent != this->widget &&
           parent->children() == 1 &&
           parent->child(0) == this->widget;
}

bool
SoFlComponentP::fillsTopLevelParent() const
{
    return this->fillsParent() && this->parentWindow()->parent() == nullptr;
}
