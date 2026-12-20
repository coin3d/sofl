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
#ifndef SOFL_SOFLGLWIDGETP_H
#define SOFL_SOFLGLWIDGETP_H

#include "Inventor/Fl/SoGuiGLWidgetP.h"
#include "Inventor/Fl/SoFlGLWidget.h"

#include <Inventor/SbVec2s.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

class SoFlGLArea;

class SoFlGLWidgetP :  public SoGuiGLWidgetP
{
public:

    explicit SoFlGLWidgetP(SoFlGLWidget * publ);

    virtual ~SoFlGLWidgetP();

    // Converts Open Inventor GL modes to the FLTK mode.
    void initGLModes(GLModes);
    // Sets or clears an FLTK mode bit, and applies the new mode to the
    // GL window if it is already built.
    void setGLModeBit(int bit, bool enable);
    // Applies gl_attributes to the GL window (FLTK recreates the context
    // if needed). The GL window must be built.
    void applyGLMode();
    // Before the GL area is built: clears the optional mode bits that the
    // driver does not support, and warns.
    void dropUnsupportedModes();

    SoFlGLArea* buildGLWidget();

    Fl_Mode gl_attributes{FL_RGB8};
    // Requested by setSampleBuffers(): FLTK cannot choose it.
    int numsamples{0};
    SbVec2s glSize{0, 0};          // in pixels
    SbVec2s glSizeUnscaled{0, 0};  // in FLTK (logical) units
    SbBool wasresized{};
    // TRUE while SoFlGLArea::draw() runs: Fl_Gl_Window::flush() swaps the
    // buffers itself after draw(), so glSwapBuffers() must not swap again.
    bool indraw{false};

    // Reset by glAreaDeleted(): the application can delete the window
    // that contains the GL area before the component.
    Fl_Widget * currentglwidget{};
    SoFlGLArea * currentglarea{};
    Fl_Widget * glparent{};
    // SoAny::registerGLContext() was called (with the GL area): kept when
    // the application deletes the area, unregistered by ~SoFlGLWidget.
    bool glcontextregistered{false};

    // Called by ~SoFlGLArea: the GL area is gone.
    void glAreaDeleted();

    int borderthickness{0};

    // Callbacks from SoFlGLArea.
    void initGL();
    void reshape();
    void concreteRedraw();
    // Render callback of the scene manager of a render area: asks FLTK to
    // redraw the GL area instead of rendering at once (see concreteRedraw).
    static void sceneManagerRenderCB(void * closure, class SoSceneManager * manager);
    void onMouse(int);
    void onKey(int);

    // Required by the common code
    static void eventHandler(Fl_Widget*, void*, int, bool*);

protected:
    virtual SbBool isDirectRendering(void);
};

#endif //SOFL_SOFLGLWIDGETP_H
