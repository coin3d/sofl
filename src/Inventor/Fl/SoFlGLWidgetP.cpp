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
#include "Inventor/Fl/SoFlGLWidgetP.h"
#include "Inventor/Fl/SoFlGLWidget.h"
#include "Inventor/Fl/SoFlComponentP.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "Inventor/Fl/widgets/SoFlGLArea.h"
#include "Inventor/Fl/SoAny.h"
#include "Inventor/Fl/SoFlRenderArea.h"
#include <Inventor/SoSceneManager.h>

#include <Inventor/SbTime.h>
#include <Inventor/errors/SoDebugError.h>

#include <FL/gl.h>
#include <cassert>
#include "sofldefs.h"

#define PUBLIC(obj) ((obj)->pub)

SoFlGLWidgetP::SoFlGLWidgetP(SoFlGLWidget *o)
    : SoGuiGLWidgetP(o)
{
}

SoFlGLWidgetP::~SoFlGLWidgetP() = default;

void
SoFlGLWidgetP::initGL()
{
#if SOFL_DEBUG && 0
    SoDebugError::postInfo("SoFlGLWidgetP::initGL", "invoked");
#endif
    PUBLIC(this)->initGraphic();

    // The GL context of the component is now real: the context is made
    // current and the graphics initialized. Invoke the after-realize
    // hook when the component window is realized (shown). Devices
    // registered in the hook (e.g. the Space Navigator, see
    // SoFlRenderArea::afterRealizeHook()) then join the event flow.
    // initGL() runs again when FLTK recreates the context (mode
    // change, new visual): the hook follows the same lifecycle and is
    // invoked again for the new context, as with the other SoGui
    // toolkits.
    // SoFlGLWidgetP is a friend of SoFlGLWidget: the protected hook of
    // the component part is reachable through the widget, not through
    // a base-class pointer (protected members are not accessible via a
    // base pointer even inside a friend of the derived class).
    SoFlGLWidget * widget = this->pub;
    if (widget != nullptr && SoFlComponentP::isRealized(widget)) {
        widget->afterRealizeHook();
    }
}

// Invoked when the GL window has been resized.
void
SoFlGLWidgetP::reshape()
{
    if (!this->currentglarea) return;
    const SbVec2s pixels(static_cast<short>(SoFlInternal::pixelWidth(this->currentglarea)),
                         static_cast<short>(SoFlInternal::pixelHeight(this->currentglarea)));
    this->glSizeUnscaled = SbVec2s(static_cast<short>(this->currentglarea->w()),
                                   static_cast<short>(this->currentglarea->h()));
#if SOFL_DEBUG && 0
    SoDebugError::postInfo("SoFlGLWidgetP::reshape", "<%d, %d>",
                           pixels[0], pixels[1]);
#endif
    if (pixels != this->glSize) {
        this->glSize = pixels;
        this->wasresized = true;
    }
}

void
SoFlGLWidgetP::concreteRedraw()
{
    if (PUBLIC(this)->waitForExpose) {
        // Gets flipped from TRUE on first expose.
        PUBLIC(this)->waitForExpose = false;
        this->reshape();
        this->wasresized = true;
    }
    else {
        // The scale factor can change without a resize (e.g. when the
        // window is moved to another screen).
        this->reshape();
    }

    if (this->wasresized) {
        this->wasresized = false;
        PUBLIC(this)->sizeChanged(this->glSize);
    }

    // Coin schedules redraws with a sensor whose callback renders and swaps
    // at once, outside Fl_Gl_Window::draw(): the swap then shows a back
    // buffer FLTK knows nothing about (an empty or old image, on Wayland
    // also after a resize). Route those redraws through FLTK instead: the
    // callback only damages the GL area, and the scene is rendered here.
    // It is set on every draw because the render area sets its own
    // callback again when the scene manager changes.
    if (auto * ra = dynamic_cast<SoFlRenderArea *>(PUBLIC(this))) {
        if (SoSceneManager * sm = ra->getSceneManager())
            sm->setRenderCallback(SoFlGLWidgetP::sceneManagerRenderCB, this);
    }

    // Render now, inside Fl_Gl_Window::draw(): FLTK swaps the buffers when
    // draw() returns, so a scheduled (deferred) redraw would leave an empty
    // back buffer on screen.
    this->indraw = true;
    PUBLIC(this)->redraw();
    this->indraw = false;
}

void
SoFlGLWidgetP::sceneManagerRenderCB(void * closure, SoSceneManager * /*manager*/)
{
    auto * thisp = static_cast<SoFlGLWidgetP *>(closure);
    if (thisp->currentglarea) thisp->currentglarea->redraw();
}

void
SoFlGLWidgetP::glAreaDeleted()
{
    // A redraw scheduled by Coin (sceneManagerRenderCB) or a call of the
    // application must not reach the deleted window.
    this->currentglarea = nullptr;
    this->currentglwidget = nullptr;
}

SoFlGLArea *
SoFlGLWidgetP::buildGLWidget()
{
#if SOFL_DEBUG && 0
    SoDebugError::postInfo("SoFlGLWidgetP::buildGLWidget",
                           "%s, %s",
                           PUBLIC(this)->isDoubleBuffer() ? "double" : "single",
                           PUBLIC(this)->isQuadBufferStereo() ? "stereo" : "mono");
#endif

    if (this->currentglarea) {
        // FLTK can change the visual of an existing GL window, so there is
        // no need to rebuild it: just apply the current mode.
        this->applyGLMode();
        return this->currentglarea;
    }

    this->dropUnsupportedModes();
    this->currentglarea = new SoFlGLArea(this->glparent, this, this->gl_attributes);
    this->currentglwidget = this->currentglarea;
    // Fl_Gl_Window has no box by default: a border requested before the
    // GL area was built is applied now.
    if (this->borderthickness)
        this->currentglarea->box(FL_DOWN_FRAME);
    if (!this->glcontextregistered) {
        SoAny::si()->registerGLContext(PUBLIC(this), nullptr, nullptr);
        this->glcontextregistered = true;
    }

    // Reset to avoid unnecessary scenegraph redraws.
    PUBLIC(this)->waitForExpose = true;

    // We've changed to a new widget, so notify subclasses through this
    // virtual method.
    PUBLIC(this)->widgetChanged(this->currentglwidget);
    return (this->currentglarea);
}

// The optional modes that the GL widget gives up, in this order, when the
// driver does not support the requested visual. FL_DOUBLE, FL_DEPTH and
// FL_RGB8 are never dropped.
void
SoFlGLWidgetP::dropUnsupportedModes()
{
    if (Fl_Gl_Window::can_do(this->gl_attributes))
        return;
    const Fl_Mode requested = this->gl_attributes;
    static const int optional[] = { FL_STEREO, FL_ACCUM, FL_MULTISAMPLE, FL_STENCIL, FL_ALPHA };
    for (const int bit : optional) {
        if (!(this->gl_attributes & bit))
            continue;
        this->gl_attributes = static_cast<Fl_Mode>(this->gl_attributes & ~bit);
        if (Fl_Gl_Window::can_do(this->gl_attributes))
            break;
    }
    SoDebugError::postWarning("SoFlGLWidgetP::buildGLWidget",
                              "the requested OpenGL visual (mode 0x%x) "
                              "is not supported by the OpenGL driver: "
                              "using mode 0x%x",
                              static_cast<unsigned int>(requested),
                              static_cast<unsigned int>(this->gl_attributes));
}

SbBool
SoFlGLWidgetP::isDirectRendering()
{
    // FLTK does not expose this information; assume direct rendering.
    return (TRUE);
}

/**
 * Convert from Open Inventor SO_<mode> to fltk Fl_Mode (Enumeration.H)
 * @param glModes Open Inventor GLModes
 */
void
SoFlGLWidgetP::initGLModes(GLModes glModes)
{
    int modes = FL_RGB8;
    if (glModes & SO_GL_DOUBLE) {
        modes |= FL_DOUBLE;
    }
    if (glModes & SO_GL_ZBUFFER) {
        modes |= FL_DEPTH;
    }
    if (glModes & SO_GL_STEREO) {
        modes |= FL_STEREO;
    }
    gl_attributes = static_cast<Fl_Mode>(modes);
}

void
SoFlGLWidgetP::setGLModeBit(int bit, bool enable)
{
    const Fl_Mode previous = this->gl_attributes;
    int modes = previous;
    if (enable)
        modes |= bit;
    else
        modes &= ~bit;
    if (modes == static_cast<int>(previous))
        return;
    this->gl_attributes = static_cast<Fl_Mode>(modes);
    // Without a GL area the mode is checked when the area is built.
    if (!this->currentglarea)
        return;
    if (!Fl_Gl_Window::can_do(this->gl_attributes)) {
        SoDebugError::postWarning("SoFlGLWidgetP::setGLModeBit",
                                  "the OpenGL visual (mode 0x%x) is not "
                                  "supported by the OpenGL driver: "
                                  "the mode stays 0x%x",
                                  static_cast<unsigned int>(this->gl_attributes),
                                  static_cast<unsigned int>(previous));
        this->gl_attributes = previous;
        return;
    }
    this->applyGLMode();
}

void
SoFlGLWidgetP::applyGLMode()
{
    assert(this->currentglarea != nullptr);
    if (this->currentglarea->mode() != static_cast<int>(this->gl_attributes)) {
        this->currentglarea->mode(this->gl_attributes);
        PUBLIC(this)->widgetChanged(this->currentglwidget);
    }
}

void
SoFlGLWidgetP::eventHandler(Fl_Widget * /*widget*/, void *closure, int event, bool *)
{
    // closure: the render area (a SoFlGLWidget) given to
    // SoFlDevice::enable() by SoFlRenderArea::registerDevice() and
    // buildWidget().
    assert(closure != nullptr);
    static_cast<SoFlGLWidget *>(closure)->processEvent(event);
}

void
SoFlGLWidgetP::onMouse(int event)
{
    PUBLIC(this)->processEvent(event);
}

void
SoFlGLWidgetP::onKey(int event)
{
    PUBLIC(this)->processEvent(event);
}

#undef PUBLIC
