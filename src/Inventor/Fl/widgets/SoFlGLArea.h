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
#ifndef SOFL_SOFLGLAREA_H
#define SOFL_SOFLGLAREA_H

#include <FL/Fl_Gl_Window.H>
#include <FL/Enumerations.H>

#include <vector>

class SoFlGLWidgetP;

// The FLTK OpenGL window used by SoFlGLWidget.
class SoFlGLArea : public Fl_Gl_Window {
public:

    SoFlGLArea(Fl_Window *parent,
               SoFlGLWidgetP *parentWidget,
               Fl_Mode );

    ~SoFlGLArea() override;

    void makeCurrent();

    // The GL areas alive, in order of creation (SoFlOffscreen renders with
    // the context of one of them).
    static const std::vector<SoFlGLArea *> & instances();
    // The area whose context was made current last by SoFl (draw() or
    // makeCurrent()), or nullptr; reset by SoFlOffscreen when it makes
    // another context current.
    static SoFlGLArea * currentArea();
    static void setCurrentArea(SoFlGLArea * area);
    // Shown on screen: its context can be made current.
    bool isRealized() const;
    // The GL widget is being deleted: the area no longer calls it (it is
    // deleted by the component later, see ~SoFlComponent).
    void detach() { widget_p = nullptr; }

    static bool isGLFeatureAvailable(const Fl_Mode & format,
                                     Fl_Mode feature);

    static bool areEqual(const Fl_Mode & format1,
                         const Fl_Mode & format2);

    void resize(int x, int y, int w, int h) override;
    // Detaches the GL area from its SoFlGLWidgetP before the private
    // object goes away: a draw or event dispatched later by FLTK finds
    // no widget_p and returns without touching the dead viewer.
    void detachWidget();
    static void deferredRedrawCB(void * closure);

protected:
    int handle(int event) override;

    void draw() override;

private:
    void initGL();

    SoFlGLWidgetP* widget_p; // nulled by detachWidget()
    bool is_gl_initialized;
};


#endif //SOFL_SOFLGLAREA_H
