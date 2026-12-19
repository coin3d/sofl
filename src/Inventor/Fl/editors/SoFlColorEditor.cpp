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
  \class SoFlColorEditor Inventor/Fl/editors/SoFlColorEditor.h
  \brief Component to edit a color, made of native FLTK widgets.

  The window holds a swatch with the current color, one row (slider and
  numeric field) for each component of the current slider set (R, G, B,
  H, S, V), a choice of the slider set, the WYSIWYG and Continuous
  switches, the Accept button and a "Pick..." button that opens the color
  chooser of FLTK.

  The editor of sogui drew the same controls with Coin in an OpenGL render
  area; this one keeps its API and replaces the user interface. The
  SoGuiColorEditor node returned by getEditor() (used by the material
  editor of sogui) is created only on request and follows the editor.

  With a parent and embed TRUE the editor is a subwindow of the parent: it
  fills the parent when it is its only child. Without parent, or with
  embed FALSE, it opens in its own window.

  UpdateFrequency: with CONTINUOUS the attached field and the callbacks
  follow every change made in the editor; with AFTER_ACCEPT they are
  updated when the user presses Accept. setColor() updates the attached
  field and does not invoke the callbacks, as in SGI Open Inventor.
*/

#include "Inventor/Fl/editors/SoFlColorEditor.h"
#include "Inventor/Fl/SoFlInternal.h"

#include "sofldefs.h"

#include <Inventor/SbColor.h>
#include <Inventor/lists/SbPList.h>
#include <Inventor/fields/SoMFColor.h>
#include <Inventor/fields/SoMFUInt32.h>
#include <Inventor/fields/SoSFColor.h>
#include <Inventor/sensors/SoFieldSensor.h>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <cmath>
#include <memory>

// *************************************************************************

namespace {

    enum Component { RED, GREEN, BLUE, HUE, SATURATION, VALUE, COMPONENTS };

    const char * const componentLabels[COMPONENTS] = {"R", "G", "B", "H", "S", "V"};
    const char * const sliderSetLabels[] = {
        "None", "Intensity", "RGB", "HSV", "RGB + V", "RGB + HSV"
    };
    const char * const componentTips[COMPONENTS] = {
        "Red component of the color", "Green component of the color",
        "Blue component of the color", "Hue of the color",
        "Saturation of the color: from gray (0) to pure color (1)",
        "Value (brightness) of the color: from black (0) to full (1)"
    };
    const int SLIDER_STEPS = 1000;

    // layout, in FLTK units
    const int MARGIN = 4;
    const int SWATCH_HEIGHT = 48;
    const int LABEL_WIDTH = 18;
    const int SPIN_WIDTH = 80;
    const int ROW_HEIGHT = 32;
    const int LINE_HEIGHT = 26;
    const int MIN_WIDTH = 340;

    enum Attachment { DETACHED, SFCOLOR, MFCOLOR, MFUINT32 };

    // which components are shown by each slider set (SoGuiColorEditor::Sliders)
    bool
    componentShown(int sliders, int component) {
        switch (sliders) {
            case SoGuiColorEditor::INTENSITY: return component == VALUE;
            case SoGuiColorEditor::RGB: return component <= BLUE;
            case SoGuiColorEditor::HSV: return component >= HUE;
            case SoGuiColorEditor::RGB_V: return component <= BLUE || component == VALUE;
            case SoGuiColorEditor::RGB_HSV: return true;
            case SoGuiColorEditor::NONE:
            default: return false;
        }
    }

    unsigned char
    toByte(float v) {
        return static_cast<unsigned char>(v * 255.0f + 0.5f);
    }

    Fl_Color
    toFl(const SbColor & color) {
        return fl_rgb_color(toByte(color[0]), toByte(color[1]), toByte(color[2]));
    }

    float
    clamp01(float v) {
        return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    }

} // namespace

// *************************************************************************

class SoFlColorEditorP;

namespace {

    // The base widget: it lays out its widgets when resized and holds the
    // editor its widgets call (reset when the editor is deleted).
    class ColorEditorWindow : public Fl_Window {
    public:
        ColorEditorWindow(int w, int h, SoFlColorEditorP * owner)
            : Fl_Window(w, h), owner(owner) {}
        void resize(int x, int y, int w, int h) override;
        SoFlColorEditorP * owner;
    };

    // The bar under a slider: the colors of the range of the slider.
    class ColorBar : public Fl_Widget {
    public:
        ColorBar(int x, int y, int w, int h, SoFlColorEditorP * owner, int component)
            : Fl_Widget(x, y, w, h), owner(owner), component(component) {}
        void draw() override;
        SoFlColorEditorP * owner;
        int component;
    };

    SoFlColorEditorP *
    ownerOf(Fl_Widget * w) {
        auto * window = static_cast<ColorEditorWindow *>(w->window());
        return window ? window->owner : nullptr;
    }

} // namespace

class SoFlColorEditorP {
public:
    explicit SoFlColorEditorP(SoFlColorEditor * api);
    ~SoFlColorEditorP();

    SoFlColorEditor * api;
    // the state of the editor
    SbColor color;
    int sliderMode;         // SoGuiColorEditor::Sliders
    int update;             // SoGuiColorEditor::UpdateFrequency
    SbBool wysiwygOn;

    // getEditor(): a SoGuiColorEditor node kept in step with the editor,
    // created on request (the node of sogui holds a whole scene and does
    // not free it)
    SoGuiColorEditor * node;
    SoFieldSensor * nodeSensor;
    void syncNode();
    static void nodeCB(void * closure, SoSensor * sensor);
    SbPList callbacks;
    bool embedded;

    Attachment attachment;
    SoSFColor * sfcolor;
    SoMFColor * mfcolor;
    SoMFUInt32 * mfuint32;
    int mfindex;
    SoFieldSensor * attachmentSensor;

    // hue, saturation and value of the color, kept here so that the H and S
    // sliders do not jump when the color is gray or black
    float hsv[3];
    // the change comes from a H, S or V control: keep hsv[]
    bool hsvLocked;
    // AFTER_ACCEPT: the editor holds a change not yet accepted
    bool pending;

    // widgets; the form can be deleted by the application (with its
    // window): the editor stays usable without widgets
    ColorEditorWindow * form;
    std::unique_ptr<Fl_Widget_Tracker> formTracker;
    Fl_Box * swatch;
    Fl_Box * labels[COMPONENTS];
    Fl_Hor_Slider * sliders[COMPONENTS];
    ColorBar * bars[COMPONENTS];
    Fl_Spinner * spins[COMPONENTS];
    Fl_Choice * sliderSet;
    Fl_Check_Button * wysiwyg;
    Fl_Check_Button * continuous;
    Fl_Button * pick;
    Fl_Button * accept;

    bool hasWidgets() const {
        return this->form && this->formTracker && !this->formTracker->deleted();
    }
    Fl_Window * build(Fl_Window * parent);
    void layout();
    // the height that shows every row of the current slider set
    int naturalHeight() const;
    void updateWidgets();
    void updateLayout();
    void updateHSV(const SbColor & color);
    float componentValue(int component) const;
    SbColor barColor(int component, float t) const;

    // a new color: by the user (attached field and callbacks follow) or by
    // the program (setColor(), the attached field)
    void apply(const SbColor & color, bool user);
    void componentChanged(int component, float value);
    void writeAttachment(const SbColor & color);
    SbBool readAttachment(SbColor & color) const;
    void invokeCallbacks();

    static void attachmentCB(void * closure, SoSensor * sensor);

    static void sliderCB(Fl_Widget * w, void * component);
    static void spinCB(Fl_Widget * w, void * component);
    static void sliderSetCB(Fl_Widget * w, void *);
    static void wysiwygCB(Fl_Widget * w, void *);
    static void continuousCB(Fl_Widget * w, void *);
    static void acceptCB(Fl_Widget * w, void *);
    static void pickCB(Fl_Widget * w, void *);
};

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

void
ColorEditorWindow::resize(int x, int y, int w, int h)
{
    Fl_Window::resize(x, y, w, h);
    if (this->owner) this->owner->layout();
}

void
ColorBar::draw()
{
    fl_push_clip(x(), y(), w(), h());
    if (this->owner) {
        const int last = w() > 1 ? w() - 1 : 1;
        for (int i = 0; i < w(); i++) {
            const SbColor c = this->owner->barColor(this->component, float(i) / last);
            fl_color(toByte(c[0]), toByte(c[1]), toByte(c[2]));
            fl_yxline(x() + i, y(), y() + h() - 1);
        }
    }
    fl_pop_clip();
}

SoFlColorEditorP::SoFlColorEditorP(SoFlColorEditor * api)
        : api(api), color(0.0f, 0.0f, 0.0f),
          sliderMode(SoGuiColorEditor::RGB_V),
          update(SoGuiColorEditor::CONTINUOUS), wysiwygOn(FALSE), node(nullptr),
          nodeSensor(nullptr), embedded(false), attachment(DETACHED), sfcolor(nullptr),
          mfcolor(nullptr), mfuint32(nullptr), mfindex(0), hsvLocked(false), pending(false),
          form(nullptr), swatch(nullptr), sliderSet(nullptr), wysiwyg(nullptr),
          continuous(nullptr), pick(nullptr), accept(nullptr) {
    for (int i = 0; i < COMPONENTS; i++) {
        this->labels[i] = nullptr;
        this->sliders[i] = nullptr;
        this->bars[i] = nullptr;
        this->spins[i] = nullptr;
    }
    this->hsv[0] = this->hsv[1] = this->hsv[2] = 0.0f;
    this->updateHSV(this->color);
    // priority 0: the editor follows a change of the field at once, not at
    // the next idle time
    this->attachmentSensor = new SoFieldSensor(SoFlColorEditorP::attachmentCB, this);
    this->attachmentSensor->setPriority(0);
}

SoFlColorEditorP::~SoFlColorEditorP() {
    delete this->attachmentSensor;
    delete this->nodeSensor;
    if (this->node) this->node->unref();
}

void
SoFlColorEditorP::syncNode() {
    if (!this->node) return;
    if (this->node->sliders.getValue() != this->sliderMode)
        this->node->sliders.setValue(this->sliderMode);
    if (this->node->update.getValue() != this->update)
        this->node->update.setValue(this->update);
    if (this->node->wysiwyg.getValue() != this->wysiwygOn)
        this->node->wysiwyg.setValue(this->wysiwygOn);
    if (this->node->color.getValue() != this->color)
        this->node->color.setValue(this->color);
}

// The color of the node of getEditor() changed: a change of the user.
void
SoFlColorEditorP::nodeCB(void * closure, SoSensor *) {
    auto * me = static_cast<SoFlColorEditorP *>(closure);
    const SbColor color = me->node->color.getValue();
    if (color != me->color) me->apply(color, true);
}

Fl_Window *
SoFlColorEditorP::build(Fl_Window * parent) {
    // Built outside of any group, then added to the parent: the group of
    // the application (if any) is left untouched.
    Fl_Group * current = Fl_Group::current();
    Fl_Group::current(nullptr);
    const int w = parent && parent->w() > MIN_WIDTH ? parent->w() : MIN_WIDTH;
    this->form = new ColorEditorWindow(w, 300, this);
    this->formTracker.reset(new Fl_Widget_Tracker(this->form));

    this->swatch = new Fl_Box(0, 0, 10, SWATCH_HEIGHT);
    this->swatch->box(FL_DOWN_BOX);
    this->swatch->tooltip("The current color");

    for (int i = 0; i < COMPONENTS; i++) {
        this->labels[i] = new Fl_Box(0, 0, LABEL_WIDTH, LINE_HEIGHT, componentLabels[i]);
        this->labels[i]->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        this->labels[i]->tooltip(componentTips[i]);

        // the slider and, under it, a bar with the colors of its range
        this->sliders[i] = new Fl_Hor_Slider(0, 0, 10, 20);
        this->sliders[i]->bounds(0.0, 1.0);
        this->sliders[i]->step(1.0 / SLIDER_STEPS);
        this->sliders[i]->tooltip(componentTips[i]);
        this->sliders[i]->callback(SoFlColorEditorP::sliderCB,
                                   reinterpret_cast<void *>(static_cast<intptr_t>(i)));
        this->bars[i] = new ColorBar(0, 0, 10, 6, this, i);

        this->spins[i] = new Fl_Spinner(0, 0, SPIN_WIDTH, 24);
        this->spins[i]->type(FL_FLOAT_INPUT);
        this->spins[i]->range(0.0, 1.0);
        this->spins[i]->step(0.01);
        this->spins[i]->format("%.3f");
        this->spins[i]->tooltip(componentTips[i]);
        this->spins[i]->callback(SoFlColorEditorP::spinCB,
                                 reinterpret_cast<void *>(static_cast<intptr_t>(i)));
    }

    this->sliderSet = new Fl_Choice(0, 0, 110, 24);
    for (const char * label : sliderSetLabels)
        this->sliderSet->add(label);
    this->sliderSet->tooltip("The sliders shown: RGB, HSV or both");
    this->sliderSet->callback(SoFlColorEditorP::sliderSetCB);
    this->wysiwyg = new Fl_Check_Button(0, 0, 90, 24, "WYSIWYG");
    this->wysiwyg->tooltip("On: the bar under each slider shows the colors it gives. "
                           "Off: the component alone");
    this->wysiwyg->callback(SoFlColorEditorP::wysiwygCB);
    this->continuous = new Fl_Check_Button(0, 0, 100, 24, "Continuous");
    this->continuous->tooltip("On: the color follows every change. "
                              "Off: it changes when you press Accept");
    this->continuous->callback(SoFlColorEditorP::continuousCB);

    this->pick = new Fl_Button(0, 0, 80, LINE_HEIGHT, "Pick...");
    this->pick->tooltip("Choose the color with the color chooser");
    this->pick->callback(SoFlColorEditorP::pickCB);
    this->accept = new Fl_Button(0, 0, 80, LINE_HEIGHT, "Accept");
    this->accept->tooltip("Apply the changes to the color");
    this->accept->callback(SoFlColorEditorP::acceptCB);

    this->form->end();
    Fl_Group::current(current);
    if (parent) {
        SoFlInternal::addToParent(parent, this->form);
        // created as a hidden top-level window: as a subwindow it must be
        // visible to be shown together with its parent
        this->form->set_visible();
    }

    this->updateLayout();
    this->updateWidgets();
    return this->form;
}

int
SoFlColorEditorP::naturalHeight() const {
    int rows = 0;
    for (int i = 0; i < COMPONENTS; i++)
        if (componentShown(this->sliderMode, i)) ++rows;
    return MARGIN + SWATCH_HEIGHT + MARGIN + rows * ROW_HEIGHT +
           2 * (LINE_HEIGHT + MARGIN) + MARGIN;
}

// Places the widgets for the width of the form; the rows of the components
// that the slider set does not show are hidden.
void
SoFlColorEditorP::layout() {
    if (!this->hasWidgets()) return;
    const int width = this->form->w();
    int y = MARGIN;
    this->swatch->resize(MARGIN, y, width - 2 * MARGIN, SWATCH_HEIGHT);
    y += SWATCH_HEIGHT + MARGIN;

    const int sliderx = MARGIN + LABEL_WIDTH + MARGIN;
    const int sliderw = width - sliderx - SPIN_WIDTH - 2 * MARGIN;
    for (int i = 0; i < COMPONENTS; i++) {
        const bool shown = componentShown(this->sliderMode, i);
        Fl_Widget * row[] = { this->labels[i], this->sliders[i], this->bars[i], this->spins[i] };
        for (Fl_Widget * w : row) {
            if (shown) w->show(); else w->hide();
        }
        if (!shown) continue;
        this->labels[i]->resize(MARGIN, y, LABEL_WIDTH, LINE_HEIGHT - 2);
        this->sliders[i]->resize(sliderx, y, sliderw, 20);
        this->bars[i]->resize(sliderx + 6, y + 21, sliderw - 12, 6);
        this->spins[i]->resize(width - MARGIN - SPIN_WIDTH, y, SPIN_WIDTH, 24);
        y += ROW_HEIGHT;
    }

    this->sliderSet->resize(MARGIN, y, 110, 24);
    this->wysiwyg->resize(MARGIN + 116, y, 95, 24);
    this->continuous->resize(MARGIN + 216, y, 105, 24);
    y += LINE_HEIGHT + MARGIN;
    this->accept->resize(width - MARGIN - 80, y, 80, LINE_HEIGHT);
    this->pick->resize(width - 2 * MARGIN - 160, y, 80, LINE_HEIGHT);
    this->form->redraw();
}

// The settings shown by the widgets, and the size of an own window.
void
SoFlColorEditorP::updateLayout() {
    if (!this->hasWidgets()) return;
    this->sliderSet->value(this->sliderMode);
    this->wysiwyg->value(this->wysiwygOn ? 1 : 0);
    const bool cont = this->update == SoGuiColorEditor::CONTINUOUS;
    this->continuous->value(cont ? 1 : 0);
    if (cont) this->accept->deactivate(); else this->accept->activate();
    this->layout();
    if (!this->embedded && PUBLIC(this)->getBaseWidget() == this->form) {
        // the own window follows the rows shown
        const int width = this->form->w() > MIN_WIDTH ? this->form->w() : MIN_WIDTH;
        PUBLIC(this)->setSize(SbVec2s(static_cast<short>(width),
                                      static_cast<short>(this->naturalHeight())));
    }
}

void
SoFlColorEditorP::updateHSV(const SbColor & color) {
    float h, s, v;
    color.getHSVValue(h, s, v);
    // gray: no hue; black: no hue and no saturation. Keep the old ones.
    if (v > 0.0f && s > 0.0f) this->hsv[0] = h;
    if (v > 0.0f) this->hsv[1] = s;
    this->hsv[2] = v;
}

float
SoFlColorEditorP::componentValue(int component) const {
    const SbColor & color = this->color;
    return component <= BLUE ? color[component] : this->hsv[component - HUE];
}

// Color at position t (0..1) of the bar of a component. WYSIWYG: the
// current color with that component changed; otherwise the component alone.
SbColor
SoFlColorEditorP::barColor(int component, float t) const {
    SbColor color;
    if (this->wysiwygOn) {
        if (component <= BLUE) {
            color = this->color;
            color[component] = t;
        } else {
            float values[3] = {this->hsv[0], this->hsv[1], this->hsv[2]};
            values[component - HUE] = t;
            color.setHSVValue(values);
        }
        return color;
    }
    switch (component) {
        case RED: return SbColor(t, 0, 0);
        case GREEN: return SbColor(0, t, 0);
        case BLUE: return SbColor(0, 0, t);
        case HUE: color.setHSVValue(t, 1.0f, 1.0f); return color;
        case SATURATION: color.setHSVValue(this->hsv[0], t, 1.0f); return color;
        default: return SbColor(t, t, t);
    }
}

void
SoFlColorEditorP::updateWidgets() {
    if (!this->hasWidgets()) return;
    this->swatch->color(toFl(this->color));
    this->swatch->redraw();
    for (int i = 0; i < COMPONENTS; i++) {
        const double value = this->componentValue(i);
        // value() of the slider and of the spinner invokes no callback
        const double position = std::floor(value * SLIDER_STEPS + 0.5) / SLIDER_STEPS;
        if (std::fabs(this->sliders[i]->value() - position) > 0.5 / SLIDER_STEPS)
            this->sliders[i]->value(position);
        if (std::fabs(this->spins[i]->value() - value) > 0.0005)
            this->spins[i]->value(value);
        this->bars[i]->redraw();
    }
}

void
SoFlColorEditorP::apply(const SbColor & color, bool user) {
    this->color = color;
    if (!this->hsvLocked) this->updateHSV(color);
    this->updateWidgets();
    this->syncNode();
    if (!user) return;
    if (this->update == SoGuiColorEditor::CONTINUOUS) {
        this->writeAttachment(color);
        this->invokeCallbacks();
    } else {
        this->pending = true;
    }
}

void
SoFlColorEditorP::componentChanged(int component, float value) {
    value = clamp01(value);
    if (component <= BLUE) {
        SbColor c = this->color;
        c[component] = value;
        this->apply(c, true);
    } else {
        this->hsv[component - HUE] = value;
        SbColor c;
        c.setHSVValue(this->hsv);
        this->hsvLocked = true;
        this->apply(c, true);
        this->hsvLocked = false;
    }
}

SbBool
SoFlColorEditorP::readAttachment(SbColor & c) const {
    float transparency = 0.0f;
    switch (this->attachment) {
        case SFCOLOR: c = this->sfcolor->getValue(); return TRUE;
        case MFCOLOR:
            if (this->mfindex >= this->mfcolor->getNum()) return FALSE;
            c = (*this->mfcolor)[this->mfindex];
            return TRUE;
        case MFUINT32:
            if (this->mfindex >= this->mfuint32->getNum()) return FALSE;
            c.setPackedValue((*this->mfuint32)[this->mfindex], transparency);
            return TRUE;
        case DETACHED:
        default:
            return FALSE;
    }
}

void
SoFlColorEditorP::writeAttachment(const SbColor & c) {
    SbColor current;
    if (this->readAttachment(current) && current == c) return;
    switch (this->attachment) {
        case SFCOLOR: this->sfcolor->setValue(c); break;
        case MFCOLOR: this->mfcolor->set1Value(this->mfindex, c); break;
        case MFUINT32: {
            // keep the alpha of the packed color
            uint32_t alpha = 0xff;
            if (this->mfindex < this->mfuint32->getNum())
                alpha = (*this->mfuint32)[this->mfindex] & 0xff;
            this->mfuint32->set1Value(this->mfindex,
                                      (c.getPackedValue() & 0xffffff00) | alpha);
            break;
        }
        case DETACHED:
        default:
            break;
    }
}

void
SoFlColorEditorP::invokeCallbacks() {
    const SbColor c = this->color;
    // a copy: a callback may remove itself
    SbPList list(this->callbacks);
    for (int i = 0; i + 1 < list.getLength(); i += 2) {
        auto * cb = reinterpret_cast<SoFlColorEditorCB *>(list[i]);
        cb(list[i + 1], &c);
    }
}

// The attached field changed: show its value.
void
SoFlColorEditorP::attachmentCB(void * closure, SoSensor *) {
    auto * me = static_cast<SoFlColorEditorP *>(closure);
    SbColor c;
    if (!me->readAttachment(c) || c == me->color) return;
    me->apply(c, false);
}

void
SoFlColorEditorP::sliderCB(Fl_Widget * w, void * component) {
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    me->componentChanged(static_cast<int>(reinterpret_cast<intptr_t>(component)),
                         static_cast<float>(static_cast<Fl_Valuator *>(w)->value()));
}

void
SoFlColorEditorP::spinCB(Fl_Widget * w, void * component) {
    // the spinner is a group: its window is the one of the form
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    me->componentChanged(static_cast<int>(reinterpret_cast<intptr_t>(component)),
                         static_cast<float>(static_cast<Fl_Spinner *>(w)->value()));
}

void
SoFlColorEditorP::sliderSetCB(Fl_Widget * w, void *) {
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    PUBLIC(me)->setCurrentSliders(
        static_cast<SoFlColorEditor::Sliders>(static_cast<Fl_Choice *>(w)->value()));
}

void
SoFlColorEditorP::wysiwygCB(Fl_Widget * w, void *) {
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    PUBLIC(me)->setWYSIWYG(static_cast<Fl_Check_Button *>(w)->value() ? TRUE : FALSE);
}

void
SoFlColorEditorP::continuousCB(Fl_Widget * w, void *) {
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    PUBLIC(me)->setUpdateFrequency(static_cast<Fl_Check_Button *>(w)->value() ?
                                   SoFlColorEditor::CONTINUOUS :
                                   SoFlColorEditor::AFTER_ACCEPT);
}

void
SoFlColorEditorP::acceptCB(Fl_Widget * w, void *) {
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    me->writeAttachment(me->color);
    me->pending = false;
    me->invokeCallbacks();
}

// The color chooser of FLTK.
void
SoFlColorEditorP::pickCB(Fl_Widget * w, void *) {
    SoFlColorEditorP * me = ownerOf(w);
    if (!me) return;
    double r = me->color[0], g = me->color[1], b = me->color[2];
    if (fl_color_chooser("Pick a color", r, g, b, 1)) {
        // the editor may have been deleted while the chooser was open
        me = ownerOf(w);
        if (me) me->apply(SbColor(float(r), float(g), float(b)), true);
    }
}

// *************************************************************************

SOFL_OBJECT_SOURCE(SoFlColorEditor);

SoFlColorEditor::SoFlColorEditor(Fl_Window * parent, const char * name, SbBool embed)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlColorEditorP(this);
    PRIVATE(this)->embedded = (parent != nullptr && embed);
    this->constructor(TRUE);
}

SoFlColorEditor::SoFlColorEditor(Fl_Window * parent, const char * name,
                                 SbBool embed, SbBool build)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlColorEditorP(this);
    PRIVATE(this)->embedded = (parent != nullptr && embed);
    this->constructor(build);
}

void
SoFlColorEditor::constructor(SbBool build) {
    this->setClassName("SoFlColorEditor");
    if (build) {
        Fl_Window * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        PRIVATE(this)->updateLayout();
    }
}

SoFlColorEditor::~SoFlColorEditor(void) {
    this->detach();
    // The widgets go with SoFlComponent (after this destructor): they must
    // no longer call this editor.
    if (PRIVATE(this)->hasWidgets()) {
        PRIVATE(this)->form->owner = nullptr;
        for (ColorBar * bar : PRIVATE(this)->bars) bar->owner = nullptr;
    }
    delete PRIVATE(this);
}

Fl_Window *
SoFlColorEditor::buildWidget(Fl_Window * parent) {
    return PRIVATE(this)->build(parent);
}

/*!
  Attaches the editor to a color field: the editor shows its value and
  changes it. The node argument is ignored (SGI compatibility).
*/
void
SoFlColorEditor::attach(SoSFColor * color, SoBase * /* node */) {
    this->detach();
    if (color == nullptr) return;
    SoFieldContainer * container = color->getContainer();
    if (container) container->ref();
    PRIVATE(this)->attachment = SFCOLOR;
    PRIVATE(this)->sfcolor = color;
    PRIVATE(this)->attachmentSensor->attach(color);
    SoFlColorEditorP::attachmentCB(PRIVATE(this), nullptr);
}

/*!
  Attaches the editor to the element \a idx of a color field.
*/
void
SoFlColorEditor::attach(SoMFColor * color, int idx, SoBase * /* node */) {
    this->detach();
    if (color == nullptr) return;
    SoFieldContainer * container = color->getContainer();
    if (container) container->ref();
    PRIVATE(this)->attachment = MFCOLOR;
    PRIVATE(this)->mfcolor = color;
    PRIVATE(this)->mfindex = idx;
    PRIVATE(this)->attachmentSensor->attach(color);
    SoFlColorEditorP::attachmentCB(PRIVATE(this), nullptr);
}

/*!
  Attaches the editor to the element \a idx of a field of packed RGBA
  colors. The alpha of the element is kept.
*/
void
SoFlColorEditor::attach(SoMFUInt32 * color, int idx, SoBase * /* node */) {
    this->detach();
    if (color == nullptr) return;
    SoFieldContainer * container = color->getContainer();
    if (container) container->ref();
    PRIVATE(this)->attachment = MFUINT32;
    PRIVATE(this)->mfuint32 = color;
    PRIVATE(this)->mfindex = idx;
    PRIVATE(this)->attachmentSensor->attach(color);
    SoFlColorEditorP::attachmentCB(PRIVATE(this), nullptr);
}

void
SoFlColorEditor::detach(void) {
    SoField * field = nullptr;
    switch (PRIVATE(this)->attachment) {
        case SFCOLOR: field = PRIVATE(this)->sfcolor; break;
        case MFCOLOR: field = PRIVATE(this)->mfcolor; break;
        case MFUINT32: field = PRIVATE(this)->mfuint32; break;
        case DETACHED:
        default: return;
    }
    PRIVATE(this)->attachmentSensor->detach();
    PRIVATE(this)->attachment = DETACHED;
    PRIVATE(this)->sfcolor = nullptr;
    PRIVATE(this)->mfcolor = nullptr;
    PRIVATE(this)->mfuint32 = nullptr;
    PRIVATE(this)->mfindex = 0;
    PRIVATE(this)->pending = false;
    SoFieldContainer * container = field->getContainer();
    if (container) container->unref();
}

SbBool
SoFlColorEditor::isAttached(void) const {
    return PRIVATE(this)->attachment != DETACHED;
}

void
SoFlColorEditor::addColorChangedCallback(SoFlColorEditorCB * cb, void * closure) {
    PRIVATE(this)->callbacks.append(reinterpret_cast<void *>(cb));
    PRIVATE(this)->callbacks.append(closure);
}

void
SoFlColorEditor::removeColorChangedCallback(SoFlColorEditorCB * cb, void * closure) {
    SbPList & list = PRIVATE(this)->callbacks;
    for (int i = list.getLength() - 2; i >= 0; i -= 2) {
        if (list[i] == reinterpret_cast<void *>(cb) && list[i + 1] == closure) {
            list.remove(i + 1);
            list.remove(i);
        }
    }
}

/*!
  Sets the color shown by the editor and of the attached field. The
  color changed callbacks are not invoked.
*/
void
SoFlColorEditor::setColor(const SbColor & color) {
    PRIVATE(this)->writeAttachment(color);
    PRIVATE(this)->apply(color, false);
    PRIVATE(this)->pending = false;
}

const SbColor &
SoFlColorEditor::getColor(void) const {
    return PRIVATE(this)->color;
}

/*!
  With WYSIWYG on, the bar under each slider shows the colors that the
  slider gives with the other components unchanged; off, the component
  alone.
*/
void
SoFlColorEditor::setWYSIWYG(SbBool enable) {
    PRIVATE(this)->wysiwygOn = enable ? TRUE : FALSE;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
    PRIVATE(this)->updateWidgets();
}

SbBool
SoFlColorEditor::isWYSIWYG(void) const {
    return PRIVATE(this)->wysiwygOn;
}

void
SoFlColorEditor::setCurrentSliders(Sliders which) {
    PRIVATE(this)->sliderMode = static_cast<int>(which);
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
}

SoFlColorEditor::Sliders
SoFlColorEditor::getCurrentSliders(void) const {
    return static_cast<Sliders>(PRIVATE(this)->sliderMode);
}

/*!
  CONTINUOUS: the attached field and the callbacks follow every change.
  AFTER_ACCEPT: they are updated by the Accept button. Going back to
  CONTINUOUS applies a change not yet accepted.
*/
void
SoFlColorEditor::setUpdateFrequency(UpdateFrequency freq) {
    PRIVATE(this)->update = static_cast<int>(freq);
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
    if (freq == CONTINUOUS && PRIVATE(this)->pending) {
        PRIVATE(this)->pending = false;
        PRIVATE(this)->writeAttachment(PRIVATE(this)->color);
        PRIVATE(this)->invokeCallbacks();
    }
}

SoFlColorEditor::UpdateFrequency
SoFlColorEditor::getUpdateFrequency(void) const {
    return static_cast<UpdateFrequency>(PRIVATE(this)->update);
}

/*!
  Returns a SoGuiColorEditor node that follows the editor: its color and
  settings are the ones of the editor, and a change of its color field is
  a change of the user. Created at the first call.
*/
SoGuiColorEditor *
SoFlColorEditor::getEditor(void) const {
    SoFlColorEditorP * p = PRIVATE(this);
    if (p->node == nullptr) {
        p->node = new SoGuiColorEditor;
        p->node->ref();
        p->syncNode();
        p->nodeSensor = new SoFieldSensor(SoFlColorEditorP::nodeCB, p);
        p->nodeSensor->setPriority(0);
        p->nodeSensor->attach(&p->node->color);
    }
    return p->node;
}

const char *
SoFlColorEditor::getDefaultWidgetName(void) const {
    return "SoFlColorEditor";
}

const char *
SoFlColorEditor::getDefaultTitle(void) const {
    return "Color Editor";
}

const char *
SoFlColorEditor::getDefaultIconTitle(void) const {
    return "Color Editor";
}

#undef PRIVATE
#undef PUBLIC
