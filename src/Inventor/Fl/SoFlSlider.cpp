/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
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

/*!
  \class SoFlSlider Inventor/Fl/SoFlSlider.h
  \brief The SoFlSlider class is a slider with a title and a numeric field.
  \ingroup misc

  SoFlSlider is the row of the slider sets (SoFlSliderSet), as SoXtSlider
  of SGI Open Inventor: a label with the title, an Fl_Slider over the range
  of the slider and an Fl_Value_Input with the value. The numeric field also
  takes values out of the range: the range then widens to include them.

  The value is kept by the object, also before buildWidget() and after the
  widgets are destroyed. The callbacks are invoked only for the changes
  made by the user, not for setValue().


  Here is a simple, self-contained example (test-code/docexamples/slider.cpp):

  \code
  // SoFlSlider: a slider with a title and a numeric field. Here it sets the
  // scale of a cube.

  #include <Inventor/Fl/SoFl.h>
  #include <Inventor/Fl/SoFlSlider.h>
  #include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
  #include <Inventor/nodes/SoCube.h>
  #include <Inventor/nodes/SoScale.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <FL/Fl_Window.H>

  static void
  sizeChanged(void * closure, const char *, float value)
  {
      SoScale * scale = (SoScale *) closure;
      scale->scaleFactor.setValue(value, value, value);
  }

  int
  main(int, char ** argv)
  {
      Fl_Window * window = SoFl::init(argv[0]);

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoScale * scale = new SoScale;
      root->addChild(scale);
      root->addChild(new SoCube);

      // the slider: a range, a value and a callback for the changes of the user
      SoFlSlider * slider = new SoFlSlider("Size");
      slider->setRange(0.1f, 2.0f);
      slider->setValue(1.0f);
      slider->addCallback(sizeChanged, scale);

      Fl_Window * frame = new Fl_Window(300, 28, "SoFlSlider");
      frame->end();
      slider->buildWidget(frame);

      SoFlExaminerViewer * viewer = new SoFlExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->viewAll();
      viewer->show();
      SoFl::show(window);
      frame->show();

      SoFl::mainLoop();

      delete slider;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoFlSliderSet
*/

#include "Inventor/Fl/SoFlSlider.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Value_Input.H>
#include <FL/fl_draw.H>
#include <Inventor/SbString.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

// *************************************************************************


namespace {
    const int STEPS = 1000;
    const int LABEL_WIDTH = 90;
    const int FIELD_WIDTH = 70;
    const int ROW_HEIGHT = 24;
    const int MARGIN = 4;
    // The numeric field takes any value: the range of the slider follows.
    const float FIELD_LIMIT = 1e6f;
    // How the user input is reported: at once while dragging, when the
    // enter key ends a typed value (FL_WHEN_NOT_CHANGED: report also a
    // typed value equal to the current one).
    const int SLIDER_WHEN = FL_WHEN_CHANGED;
    const int FIELD_WHEN = FL_WHEN_ENTER_KEY | FL_WHEN_NOT_CHANGED;
} // namespace

    // driven by SoFlSliderP.
class SliderRow;

class SoFlSliderP {
public:
    SoFlSliderP(void)
        : api(NULL), title(""), value(0.0f), minimum(0.0f), maximum(1.0f),
          panel(NULL), label(NULL), slider(NULL), field(NULL) {}

    // the application may delete the window of the row: the widgets are
    // then gone and the slider keeps only its value
    bool hasWidgets(void) const {
        return this->panel && this->tracker && !this->tracker->deleted();
    }

    SoFlSlider * api;
    SbString title;
    float value;
    float minimum;
    float maximum;
    std::vector<std::pair<SoFlSliderCB *, void *> > callbacks;

    SliderRow * panel;
    Fl_Box * label;
    Fl_Slider * slider;
    Fl_Value_Input * field;
    std::unique_ptr<Fl_Widget_Tracker> tracker;

    int position(float v) const;
    void updateWidgets(void);
    void userChanged(float v);
    void relayout(void);

    static void sliderCB(Fl_Widget * widget, void * closure);
    static void fieldCB(Fl_Widget * widget, void * closure);
};

    class SliderRow : public Fl_Group {
    public:
        SliderRow(int x, int y, int w, int h)
            : Fl_Group(x, y, w, h), pimpl(NULL)
        {
            // Fl_Group's constructor makes the new group current: nothing
            // else must end up inside it.
            this->end();
        }

        void setPimpl(SoFlSliderP * p) { this->pimpl = p; }
        void relayout(void) {
            if (this->pimpl) this->pimpl->relayout();
            this->redraw();
        }

        // The children are placed by relayout(), never stretched by FLTK.
        void resize(int x, int y, int w, int h) override {
            Fl_Group::resize(x, y, w, h);
            if (this->pimpl) this->pimpl->relayout();
        }

    private:
        SoFlSliderP * pimpl;
};



int
SoFlSliderP::position(float v) const {
    if (this->maximum <= this->minimum) return 0;
    float t = (v - this->minimum) / (this->maximum - this->minimum);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (int) std::floor(t * STEPS + 0.5f);
}

void
SoFlSliderP::updateWidgets(void) {
    if (!this->hasWidgets()) return;
    // Fl_Valuator::value(double) invokes no callback. The slider is
    // normalized to [0, 1] (see sliderCB()), in steps of 1/STEPS.
    const double pos = double(this->position(this->value)) / STEPS;
    if (std::fabs(this->slider->value() - pos) > 0.5 / STEPS) this->slider->value(pos);
    if (std::fabs(this->field->value() - this->value) > 1e-4)
        this->field->value(this->value);
}

void
SoFlSliderP::userChanged(float v) {
    if (v == this->value) return;
    this->api->setValue(v);
    // a copy: a callback may remove itself
    const std::vector<std::pair<SoFlSliderCB *, void *> > list(this->callbacks);
    for (size_t i = 0; i < list.size(); i++)
        list[i].first(list[i].second, this->title.getString(), this->value);
}

void
SoFlSliderP::sliderCB(Fl_Widget *, void * closure) {
    SoFlSliderP * p = (SoFlSliderP *) closure;
    // the inner Fl_Slider reports 0..1 (bounds(0,1)): map it on the range
    const float t = float(p->slider->value());
    p->userChanged(p->minimum + t * (p->maximum - p->minimum));
}

void
SoFlSliderP::fieldCB(Fl_Widget *, void * closure) {
    SoFlSliderP * p = (SoFlSliderP *) closure;
    p->userChanged((float) p->field->value());
}

// The row: the label on the left as wide as its text (never narrower than
// LABEL_WIDTH), then the slider wide as possible and the numeric field.
void
SoFlSliderP::relayout(void) {
    if (!this->hasWidgets()) return;
    const int W = this->panel->w();
    const int H = this->panel->h();
    // fl_width() needs a font set; without a display (tests) FLTK may have
    // none: fall back to the fixed label width.
    int labelwidth = LABEL_WIDTH;
    if (Fl::first_window() != NULL) {
        fl_font(FL_HELVETICA, FL_NORMAL_SIZE);
        labelwidth = std::max(LABEL_WIDTH,
                              (int) fl_width(this->title.getString()) + MARGIN);
    }
    this->label->resize(0, 0, labelwidth, H);
    const int fieldwidth =
        std::min(FIELD_WIDTH + MARGIN, std::max(0, W - labelwidth));
    const int sliderwidth = std::max(1, W - labelwidth - fieldwidth - MARGIN);
    const int sliderheight = std::min(ROW_HEIGHT - MARGIN / 2, H);
    this->slider->resize(labelwidth + MARGIN / 2, (H - sliderheight) / 2,
                         sliderwidth, std::max(1, sliderheight));
    this->field->resize(W - fieldwidth, MARGIN / 2,
                        std::max(1, fieldwidth - MARGIN / 2),
                        std::max(1, H - MARGIN));
}

// *************************************************************************

/*!
  Constructor. \a title is shown on the left of the slider and names its
  widgets; it is passed to the callbacks. The range is [0, 1] and the value
  0. The widgets are made by buildWidget().
*/
SoFlSlider::SoFlSlider(const char * const title) {
    this->pimpl = new SoFlSliderP;
    this->pimpl->api = this;
    this->pimpl->title = title ? title : "";
}

/*!
  Destructor. The widgets stay with their parent window, which destroys
  them; they do not call back any more.
*/
SoFlSlider::~SoFlSlider() {
    SoFlSliderP * p = this->pimpl;
    // the widgets must not call this object any more
    if (p->hasWidgets()) {
        p->panel->setPimpl(NULL);
        p->slider->callback(static_cast<Fl_Callback *>(NULL));
        p->field->callback(static_cast<Fl_Callback *>(NULL));
    }
    delete this->pimpl;
}

/*!
  Sets the value. A value out of the range widens the range. The callbacks
  are not invoked.
*/
void
SoFlSlider::setValue(float value) {
    this->pimpl->value = value;
    if (value < this->pimpl->minimum) this->pimpl->minimum = value;
    if (value > this->pimpl->maximum) this->pimpl->maximum = value;
    this->pimpl->updateWidgets();
}

/*!
  Returns the value.
*/
float
SoFlSlider::getValue(void) const {
    return this->pimpl->value;
}

/*!
  Sets the range of the slider (the numeric field takes any value). The
  limits are swapped if \a maximum is less than \a minimum.
*/
void
SoFlSlider::setRange(float minimum, float maximum) {
    if (maximum < minimum) { float t = minimum; minimum = maximum; maximum = t; }
    this->pimpl->minimum = minimum;
    this->pimpl->maximum = maximum;
    if (this->pimpl->hasWidgets()) {
        this->pimpl->slider->bounds(0.0f, 1.0f); // normalized: mapped in sliderCB
        this->pimpl->updateWidgets();
    }
}

/*!
  Returns the range of the slider.
*/
void
SoFlSlider::getRange(float & minimum, float & maximum) const {
    minimum = this->pimpl->minimum;
    maximum = this->pimpl->maximum;
}

/*!
  Returns the title given to the constructor.
*/
const char *
SoFlSlider::getTitle(void) const {
    return this->pimpl->title.getString();
}

/*!
  Makes the widgets in \a parent and returns their group; add it to \a
  parent as any other widget (see SoFlInternal::addToParent() and how the
  other components do it). The group lays out its children when it is
  resized. A second call on a built slider rebuilds nothing: it returns the
  group made by the first call.

  The group is named after \a title + " panel", so is every widget of the
  row named after \a title: "title" for the Fl_Slider itself, title +
  " label" for the label and title + " value" for the numeric field.

  The field takes values between -FIELD_LIMIT and +FIELD_LIMIT: a typed
  value out of that is refused; everything within widens also the range of
  the slider (see setValue()).
*/
Fl_Window *
SoFlSlider::buildWidget(Fl_Window * parentArg) {
    SoFlSliderP * p = this->pimpl;
    // the parent is a group in practice (a group box of the slider set, or
    // the window shell): only its w()/h() and add() are used here.
    Fl_Group * parent = dynamic_cast<Fl_Group *>(parentArg);
    // Fl_Group's constructor makes the new group current, so the children
    // made right after it land inside it (and nothing else must).
    Fl_Group * current = Fl_Group::current();
    SliderRow * row = new SliderRow(0, 0, std::max(1, parent ? parent->w() : 300),
                                    ROW_HEIGHT);
    p->panel = row;
    p->tracker.reset(new Fl_Widget_Tracker(row));
    p->panel->setPimpl(p);
    // the children of the row are created now: the row must be the current
    // group while they are made (it was ended in its constructor)
    Fl_Group::current(row);

    const char * const title = p->title.getString();
    p->label = new Fl_Box(0, 0, LABEL_WIDTH, ROW_HEIGHT, title);
    p->label->box(FL_FLAT_BOX);
    p->label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    p->label->copy_tooltip(title);

    p->slider = new Fl_Slider(0, 0, 150, ROW_HEIGHT - MARGIN, title);
    p->slider->type(FL_HOR_NICE_SLIDER);
    p->slider->bounds(0.0, 1.0);
    p->slider->when(SLIDER_WHEN);
    p->slider->callback(SoFlSliderP::sliderCB, p);
    p->slider->copy_tooltip(title);

    p->field = new Fl_Value_Input(0, 0, FIELD_WIDTH, ROW_HEIGHT - MARGIN);
    p->field->bounds(-FIELD_LIMIT, FIELD_LIMIT);
    p->field->step(0.01);
    p->field->when(FIELD_WHEN);
    p->field->callback(SoFlSliderP::fieldCB, p);
    SbString tooltip(title);
    tooltip += ": type a value (also out of the range of the slider)";
    p->field->copy_tooltip(tooltip.getString());

    // the children are all there: lay them out and be done
    row->end();
    Fl_Group::current(current);   // restore the caller's group
    if (parent) parent->add(row);
    else if (parentArg) { /* a plain window: the row is positioned manually */ row->position(0,0); }
    row->relayout();
    p->updateWidgets();
    return (Fl_Window *) p->panel;
}

/*!
  Returns the group made by buildWidget(), or NULL (not built yet, or
  destroyed with its parent).
*/
Fl_Window *
SoFlSlider::getWidget(void) const {
    return this->pimpl->hasWidgets() ? (Fl_Window *) this->pimpl->panel : NULL;
}

/*!
  Adds a callback, invoked with \a closure, the title and the new value
  when the user moves the slider or types a value.
*/
void
SoFlSlider::addCallback(SoFlSliderCB * callback, void * closure) {
    this->pimpl->callbacks.push_back(std::make_pair(callback, closure));
}

/*!
  Removes a callback added with addCallback() with the same \a closure.
*/
void
SoFlSlider::removeCallback(SoFlSliderCB * callback, void * closure) {
    std::vector<std::pair<SoFlSliderCB *, void *> > & list = this->pimpl->callbacks;
    for (size_t i = list.size(); i > 0; i--) {
        if (list[i - 1].first == callback && list[i - 1].second == closure)
            list.erase(list.begin() + (i - 1));
    }
}
