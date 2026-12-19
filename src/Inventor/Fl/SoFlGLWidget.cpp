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
#include "Inventor/Fl/SoFlGLWidget.h"

#include <FL/gl.h>

#include "Inventor/Fl/SoFlGLWidgetP.h"
#include "Inventor/Fl/widgets/SoFlGLArea.h"
#include "sofldefs.h"
#include "Inventor/Fl/SoAny.h"
#include "Inventor/Fl/SoFlInternal.h"

#include <Inventor/errors/SoDebugError.h>

#include <cassert>

SOFL_OBJECT_ABSTRACT_SOURCE(SoFlGLWidget);

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

SoFlGLWidget::SoFlGLWidget(Fl_Window *const parent,
                           const char *const name,
                           const SbBool embed,
                           const int glmodes,
                           const SbBool build)
    : inherited(parent, name, embed),
      waitForExpose(true),
      drawToFrontBuffer(false)
{
    PRIVATE(this) = new SoFlGLWidgetP(this);
    PRIVATE(this)->initGLModes(static_cast<GLModes>(glmodes));

    if (!build) {
        return;
    }

    this->setClassName("SoFlGLWidget");
    Fl_Window *parent_widget = this->getParentWidget();
    Fl_Window *widget = this->buildWidget(parent_widget);
    this->setBaseWidget(widget);
}

SoFlGLWidget::~SoFlGLWidget()
{
    // Registered when the GL area was built, also if the application has
    // deleted it since.
    if (PRIVATE(this)->glcontextregistered)
        SoAny::si()->unregisterGLContext((void *) this);

    // Detach the GL window from this object before the private part
    // goes away: FLTK may keep the GL window alive (it is owned by its
    // parent window) and dispatch draw()/resize()/events afterwards.
    // currentglarea is null if the application deleted its window.
    if (PRIVATE(this)->currentglarea)
        PRIVATE(this)->currentglarea->detachWidget();

    delete PRIVATE(this);
}

void
SoFlGLWidget::setBorder(const SbBool enable)
{
    // FLTK GL windows have no border of their own: the border is
    // emulated with the box of the GL window.
    PRIVATE(this)->borderthickness = enable ? 2 : 0;
    if (PRIVATE(this)->currentglarea) {
        PRIVATE(this)->currentglarea->box(enable ? FL_DOWN_FRAME : FL_NO_BOX);
        PRIVATE(this)->currentglarea->redraw();
    }
}

SbBool
SoFlGLWidget::isBorder() const
{
    return (PRIVATE(this)->borderthickness ? TRUE : FALSE);
}

void
SoFlGLWidget::setQuadBufferStereo(const SbBool enable)
{
    PRIVATE(this)->setGLModeBit(FL_STEREO, enable ? true : false);
}

SbBool
SoFlGLWidget::isQuadBufferStereo() const
{
    return (PRIVATE(this)->gl_attributes & FL_STEREO) ? TRUE : FALSE;
}

void
SoFlGLWidget::setGLSize(const SbVec2s size)
{
    if (size == PRIVATE(this)->glSize) return;
#if SOFL_DEBUG && 0
    SoDebugError::postInfo("SoFlGLWidget::setGLSize",
                           "[invoked (%d, %d)]", size[0], size[1]);
#endif // debug
    PRIVATE(this)->glSize = size;
    PRIVATE(this)->glSizeUnscaled = size;
    SoFlGLArea* area = PRIVATE(this)->currentglarea;
    if (area) {
        // size is in pixels, the window is resized in FLTK units.
        const float scale = SoFlInternal::pixelsPerUnit(area);
        const int w = scale > 0.0f ? static_cast<int>(size[0] / scale + 0.5f) : size[0];
        const int h = scale > 0.0f ? static_cast<int>(size[1] / scale + 0.5f) : size[1];
        PRIVATE(this)->glSizeUnscaled = SbVec2s(static_cast<short>(w), static_cast<short>(h));
        area->size(w, h);
    }
}

SbVec2s
SoFlGLWidget::getGLSize() const
{
    return (PRIVATE(this)->glSize);
}

float
SoFlGLWidget::getGLAspectRatio() const
{
    const SbVec2s size = PRIVATE(this)->glSize;
    if (size[0] <= 0 || size[1] <= 0)
        return (1.0f);
    return (static_cast<float>(size[0]) / static_cast<float>(size[1]));
}

SbBool
SoFlGLWidget::isRGBMode()
{
    return (PRIVATE(this)->gl_attributes & FL_INDEX) ? FALSE : TRUE;
}

void
SoFlGLWidget::glLockNormal()
{
    assert(PRIVATE(this)->currentglarea != nullptr);
    if (PRIVATE(this)->currentglarea)
        PRIVATE(this)->currentglarea->makeCurrent();
}

void
SoFlGLWidget::glUnlockNormal()
{
    // do nothing
}

void
SoFlGLWidget::glLockOverlay()
{
    // Overlay planes are not supported.
}

void
SoFlGLWidget::glUnlockOverlay()
{
    // Overlay planes are not supported.
}

void
SoFlGLWidget::glSwapBuffers()
{
    // Inside draw() FLTK swaps the buffers when draw() returns: swapping
    // here as well would show the old back buffer (an empty window).
    if (PRIVATE(this)->currentglarea && !PRIVATE(this)->indraw)
        PRIVATE(this)->currentglarea->swap_buffers();
}

void
SoFlGLWidget::glFlushBuffer()
{
    glFlush();
}

SbBool
SoFlGLWidget::glScheduleRedraw()
{
    // Not handled here: SoFlRenderArea overrides it.
    return (FALSE);
}

void
SoFlGLWidget::setDoubleBuffer(const SbBool enable)
{
    PRIVATE(this)->setGLModeBit(FL_DOUBLE, enable ? true : false);
}

SbBool
SoFlGLWidget::isDoubleBuffer() const
{
    return (PRIVATE(this)->gl_attributes & FL_DOUBLE) ? TRUE : FALSE;
}

void
SoFlGLWidget::setDrawToFrontBufferEnable(const SbBool enable)
{
    // Kept for the API: FLTK swaps the buffers after draw() and EGL window
    // surfaces have no front buffer, so with a double buffer what is drawn
    // in the front buffer is not shown.
    drawToFrontBuffer = enable;
}

SbBool
SoFlGLWidget::isDrawToFrontBufferEnable() const
{
    return (drawToFrontBuffer);
}

void
SoFlGLWidget::setAccumulationBuffer(const SbBool enable)
{
    PRIVATE(this)->setGLModeBit(FL_ACCUM, enable ? true : false);
}

SbBool
SoFlGLWidget::getAccumulationBuffer() const
{
    return (PRIVATE(this)->gl_attributes & FL_ACCUM) ? TRUE : FALSE;
}

void
SoFlGLWidget::setStencilBuffer(const SbBool enable)
{
    PRIVATE(this)->setGLModeBit(FL_STENCIL, enable ? true : false);
}

SbBool
SoFlGLWidget::getStencilBuffer() const
{
    return (PRIVATE(this)->gl_attributes & FL_STENCIL) ? TRUE : FALSE;
}

void
SoFlGLWidget::setAlphaChannel(const SbBool enable)
{
    PRIVATE(this)->setGLModeBit(FL_ALPHA, enable ? true : false);
}

SbBool
SoFlGLWidget::getAlphaChannel() const
{
    return (PRIVATE(this)->gl_attributes & FL_ALPHA) ? TRUE : FALSE;
}

void
SoFlGLWidget::setOverlayRender(const SbBool /*onoff*/)
{
    // Overlay planes are not supported by SoFl.
}

SbBool
SoFlGLWidget::isOverlayRender() const
{
    return (FALSE);
}

void
SoFlGLWidget::setSampleBuffers(const int numsamples)
{
    // FLTK only allows to turn multisampling on or off.
    PRIVATE(this)->numsamples = numsamples > 1 ? numsamples : 0;
    PRIVATE(this)->setGLModeBit(FL_MULTISAMPLE, numsamples > 1);
}

int
SoFlGLWidget::getSampleBuffers() const
{
    // FLTK cannot choose the number of samples: the requested number while
    // multisampling is on.
    return (PRIVATE(this)->gl_attributes & FL_MULTISAMPLE) ? PRIVATE(this)->numsamples : 0;
}

Fl_Window *
SoFlGLWidget::getGLWidget() const
{
    return (PRIVATE(this)->currentglwidget);
}

Fl_Window *
SoFlGLWidget::getNormalWidget() const
{
    return (PRIVATE(this)->currentglwidget);
}

Fl_Window *
SoFlGLWidget::getOverlayWidget() const
{
    return (nullptr);
}

SbBool
SoFlGLWidget::hasOverlayGLArea() const
{
    return (FALSE);
}

SbBool
SoFlGLWidget::hasNormalGLArea() const
{
    SoFlGLArea* area = PRIVATE(this)->currentglarea;
    return (area && area->context() != nullptr) ? TRUE : FALSE;
}

unsigned long
SoFlGLWidget::getOverlayTransparentPixel()
{
    return (0);
}

void
SoFlGLWidget::processEvent(int /*event*/)
{
    // Nothing is done here for the SoFlGLWidget: realize, resize and
    // expose events are handled by SoFlGLArea.
}

Fl_Window *
SoFlGLWidget::buildWidget(Fl_Window *parent)
{
    assert(parent != nullptr && "parent can not be null");
    PRIVATE(this)->glparent = parent;
    return (PRIVATE(this)->buildGLWidget());
}

void
SoFlGLWidget::redrawOverlay()
{
    // Overlay planes are not supported.
}

void
SoFlGLWidget::initGraphic()
{
    this->glLockNormal();
    // Need to set this explicitly when running on top of Open Inventor,
    // as it seems to have been forgotten there.
    // This code should be invoked from SoFlRenderArea::initGraphics()
    glEnable(GL_DEPTH_TEST);
    this->glUnlockNormal();
}

void
SoFlGLWidget::initOverlayGraphic()
{
    // Overlay planes are not supported.
}

void
SoFlGLWidget::sizeChanged(const SbVec2s & /*size*/)
{
    // Do nothing
}

void
SoFlGLWidget::widgetChanged(Fl_Window *w)
{
    if (w) w->redraw();
}

#undef PRIVATE
#undef PUBLIC
