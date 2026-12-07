/**************************************************************************\
 * Copyright (c) Kongsberg Oil & Gas Technologies AS
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 * 
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * 
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 * 
 * Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/

/*
  Demonstrates embedding of an SoFlRenderArea in an Fl_Scroll: the render
  area is larger than the window and can be scrolled.
*/

// A drawing larger than the window, scrolled with two scrollbars.
//
// The render area itself does not move: it always fills the visible part
// of the window, and the scrollbars move the Coin viewport over a larger
// virtual canvas. Moving the GL window instead (e.g. inside an Fl_Scroll)
// does not work: a GL area is a native subwindow, and native subwindows
// are not clipped to their parent on Wayland, nor to the scroll area by
// FLTK on X11.

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/SbViewportRegion.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>

#include <FL/Fl.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Window.H>
#include <FL/filename.H>

namespace {

const int CANVAS_W = 700;   // size of the virtual canvas, in FLTK units
const int CANVAS_H = 600;

class ScrollRenderArea;

struct ScrollView {
  Fl_Window * viewport = nullptr;   // visible part, filled by the render area
  Fl_Scrollbar * hbar = nullptr;
  Fl_Scrollbar * vbar = nullptr;
  ScrollRenderArea * area = nullptr;

  void update();   // scrollbar ranges for the current viewport size
  void apply();    // Coin viewport for the current scroll position
};

// A render area that keeps the scroll position when it is resized.
class ScrollRenderArea : public SoFlRenderArea {
public:
  ScrollRenderArea(Fl_Window * parent, ScrollView * view)
    : SoFlRenderArea(parent), view(view) {}

protected:
  void sizeChanged(const SbVec2s & size) override {
    SoFlRenderArea::sizeChanged(size);  // resets the viewport to the window
    if (view->area == this) view->update();
  }

private:
  ScrollView * view;
};

int clampValue(int v, int maxv) {
  if (maxv < 0) maxv = 0;
  return v < 0 ? 0 : (v > maxv ? maxv : v);
}

void ScrollView::update() {
  const int vw = viewport->w(), vh = viewport->h();
  hbar->value(clampValue(hbar->value(), CANVAS_W - vw), vw, 0, CANVAS_W);
  vbar->value(clampValue(vbar->value(), CANVAS_H - vh), vh, 0, CANVAS_H);
  apply();
}

void ScrollView::apply() {
  if (!area) return;
  // The viewport region is in pixels: with HiDPI one FLTK unit is more
  // than one pixel.
  const SbVec2s win = area->getViewportRegion().getWindowSize();
  const float scale = viewport->w() > 0 ? float(win[0]) / viewport->w() : 1.0f;
  // OpenGL counts y from the bottom of the window.
  const int x = -hbar->value();
  const int y = -(CANVAS_H - vbar->value() - viewport->h());
  SbViewportRegion region(win);
  region.setViewportPixels(short(x * scale), short(y * scale),
                           short(CANVAS_W * scale), short(CANVAS_H * scale));
  area->setViewportRegion(region);
  area->scheduleRedraw();
}

// The top window lays out the viewport and the scrollbars on resize.
class ScrollWindow : public Fl_Window {
public:
  ScrollWindow(int w, int h) : Fl_Window(w, h) {}
  ScrollView * view = nullptr;

  void resize(int x, int y, int w, int h) override {
    Fl_Window::resize(x, y, w, h);
    if (!view) return;
    const int sb = Fl::scrollbar_size();
    view->viewport->resize(0, 0, w - sb, h - sb);
    view->hbar->resize(0, h - sb, w - sb, sb);
    view->vbar->resize(w - sb, 0, sb, h - sb);
    view->update();
  }
};

void scrolled(Fl_Widget *, void * data) {
  static_cast<ScrollView *>(data)->apply();
}

} // namespace

int
main(int, char ** argv)
{
  const int sb = Fl::scrollbar_size();
  ScrollView view;

  // SoFl::init() would create a plain window: this program needs its own
  // window class, so it builds the window and gives it to SoFl::init().
  ScrollWindow * window = new ScrollWindow(500, 400);
  view.viewport = new Fl_Window(0, 0, 500 - sb, 400 - sb);
  view.viewport->end();
  view.hbar = new Fl_Scrollbar(0, 400 - sb, 500 - sb, sb);
  view.hbar->type(FL_HORIZONTAL);
  view.hbar->callback(scrolled, &view);
  view.vbar = new Fl_Scrollbar(500 - sb, 0, sb, 400 - sb);
  view.vbar->callback(scrolled, &view);
  window->end();
  window->resizable(view.viewport);
  window->copy_label(fl_filename_name(argv[0]));

  SoFl::init(window);

  // Construct a simple scene graph.
  SoSeparator * root = new SoSeparator;
  root->ref();
  SoDirectionalLight * light = new SoDirectionalLight;
  light->direction.setValue(-0.5f, -0.5f, -0.8f);
  root->addChild(light);
  SoPerspectiveCamera * camera = new SoPerspectiveCamera;
  root->addChild(camera);
  root->addChild(new SoCone);

  // The render area fills the viewport window; the camera frames the
  // scene for the whole canvas.
  view.area = new ScrollRenderArea(view.viewport, &view);
  view.area->setSceneGraph(root);
  view.area->setBackgroundColor(SbColor(0.16f, 0.31f, 0.0f));
  camera->viewAll(root, SbViewportRegion(CANVAS_W, CANVAS_H));
  view.area->show();

  window->view = &view;
  view.update();
  SoFl::show(window);
  SoFl::mainLoop();

  delete view.area;
  root->unref();
  return 0;
}
