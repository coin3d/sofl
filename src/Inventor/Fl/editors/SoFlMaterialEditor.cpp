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
  \class SoFlMaterialEditor Inventor/Fl/editors/SoFlMaterialEditor.h
  \brief Component to edit a material, made of native FLTK widgets.
  \ingroup components editors

  On the left a preview: a sphere with the edited material in front of a
  striped backdrop, which shows the transparency. On the right one row for
  each color (ambient, diffuse, specular, emissive): a swatch, a slider and
  a numeric field with the intensity of the color (the V of its HSV value)
  and a "Color..." button that opens a SoFlColorEditor on that color (a
  click on the swatch does the same). Then the rows of shininess and
  transparency, the Continuous switch and the Accept button. Every control
  has a tooltip.

  The editor of sogui was a render area with the same controls drawn by
  Coin; this one keeps its API and replaces the user interface, as the
  editor of SoWx. Its title is "Material Editor".

  With a parent and embed TRUE the editor is a subwindow of the parent: it
  fills the parent when it is its only child. Without parent, or with
  embed FALSE, it opens in its own window.

  The editor works on a material of its own (getMaterial()). attach()
  connects it to a SoMaterial (the values at \a index) or to a
  SoVRMLMaterial: the editor shows its values, follows its changes and
  writes the changes of the user into it.

  UpdateFrequency: with CONTINUOUS the attached material and the callbacks
  follow every change made in the editor; with AFTER_ACCEPT they are
  updated when the user presses Accept. setMaterial() updates the attached
  material and does not invoke the callbacks, as setColor() of
  SoFlColorEditor.


  Here is a simple, self-contained example (test-code/docexamples/materialeditor.cpp):

  \code
  // SoFlMaterialEditor: edits the material of a sphere, in its own window.
  // The sphere in the viewer changes while the sliders move.

  #include <Inventor/Fl/SoFl.h>
  #include <Inventor/Fl/editors/SoFlMaterialEditor.h>
  #include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
  #include <Inventor/nodes/SoMaterial.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <Inventor/nodes/SoSphere.h>

  int
  main(int, char ** argv)
  {
      Fl_Window * window = SoFl::init(argv[0]);

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoMaterial * material = new SoMaterial;
      material->diffuseColor.setValue(0.2f, 0.4f, 0.8f);
      root->addChild(material);
      root->addChild(new SoSphere);

      SoFlExaminerViewer * viewer = new SoFlExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->show();
      SoFl::show(window);

      SoFlMaterialEditor * editor = new SoFlMaterialEditor;
      editor->attach(material);   // CONTINUOUS: every change goes to the sphere
      editor->show();

      SoFl::mainLoop();

      delete editor;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoFlMaterialSliderSet, SoFlColorEditor, SoFlMaterialList
*/

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "Inventor/Fl/editors/SoFlMaterialEditor.h"
#include "Inventor/Fl/editors/SoFlColorEditor.h"
#include "Inventor/Fl/SoFlRenderArea.h"
#include "Inventor/Fl/SoFlInternal.h"

#include "sofldefs.h"

#include <Inventor/SbColor.h>
#include <Inventor/SoDB.h>
#include <Inventor/lists/SbPList.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoComplexity.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/sensors/SoNodeSensor.h>
#include <Inventor/sensors/SoSensorManager.h>
#ifdef HAVE_SOVRMLMATERIAL
#include <Inventor/VRMLnodes/SoVRMLMaterial.h>
#endif

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Window.H>

#include <cmath>
#include <cstdint>
#include <memory>

// *************************************************************************

namespace {

    // the rows of the editor
    enum Row { AMBIENT, DIFFUSE, SPECULAR, EMISSIVE, SHININESS, TRANSPARENCY, ROWS };
    const int COLORS = SHININESS;

    const char * const rowLabels[ROWS] = {
        "Ambient", "Diffuse", "Specular", "Emissive", "Shininess", "Transparency"
    };
    const char * const rowNames[ROWS] = {
        "ambient", "diffuse", "specular", "emissive", "shininess", "transparency"
    };
    const char * const rowTips[ROWS] = {
        "Intensity of the ambient color: the light reflected from the ambient light",
        "Intensity of the diffuse color: the base color of the surface",
        "Intensity of the specular color: the color of the highlights",
        "Intensity of the emissive color: the light emitted by the surface",
        "Shininess: from wide, dull highlights (0) to small, sharp ones (1)",
        "Transparency: from opaque (0) to fully transparent (1)"
    };

    const int SLIDER_STEPS = 1000;

    // layout, in FLTK units
    const int MARGIN = 4;
    const int PREVIEW_SIZE = 140;
    const int LABEL_WIDTH = 84;
    const int SWATCH_WIDTH = 28;
    const int SWATCH_HEIGHT = 20;
    const int SLIDER_MIN_WIDTH = 140;
    const int SPIN_WIDTH = 80;
    const int BUTTON_WIDTH = 72;
    const int ROW_HEIGHT = 30;
    const int LINE_HEIGHT = 26;
    const int CONTROLS_X = 2 * MARGIN + PREVIEW_SIZE;
    const int MIN_WIDTH = CONTROLS_X + LABEL_WIDTH + MARGIN + SWATCH_WIDTH + MARGIN +
                          SLIDER_MIN_WIDTH + MARGIN + SPIN_WIDTH + MARGIN +
                          BUTTON_WIDTH + MARGIN;

    enum Attachment { DETACHED, MATERIAL, VRMLMATERIAL };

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

    void *
    rowData(int row) {
        return reinterpret_cast<void *>(static_cast<intptr_t>(row));
    }

    int
    rowOf(void * data) {
        return static_cast<int>(reinterpret_cast<intptr_t>(data));
    }

    // value at index of a field, or its last value (Open Inventor rule for
    // fields shorter than the others)
    template <class Field, class Value>
    Value
    valueAt(const Field & field, int index, const Value & fallback) {
        const int num = field.getNum();
        if (num == 0) return fallback;
        return field[index < num ? index : num - 1];
    }

    template <class Field, class Value>
    void
    setIfChanged(Field & field, int index, const Value & value) {
        const int num = field.getNum();
        if (index < num && field[index] == value) return;
        // an index past the end fills [num, index) with the last value:
        // Coin would otherwise expand the array with uninitialized elements
        if (index >= num) {
            const Value last = num > 0 ? field[num - 1] : value;
            for (int i = num; i < index; i++) field.set1Value(i, last);
        }
        field.set1Value(index, value);
    }

    // stripes behind the sphere: they show the transparency
    SoSeparator *
    makeBackdrop() {
        SoSeparator * backdrop = new SoSeparator;
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        backdrop->addChild(model);
        SoTranslation * start = new SoTranslation;
        start->translation.setValue(-1.05f, 0.0f, -2.0f);
        backdrop->addChild(start);
        for (int i = 0; i < 4; i++) {
            SoBaseColor * color = new SoBaseColor;
            const float gray = (i % 2) ? 0.85f : 0.25f;
            color->rgb.setValue(gray, gray, gray);
            SoCube * stripe = new SoCube;
            stripe->width = 0.7f;
            stripe->height = 3.0f;
            stripe->depth = 0.1f;
            backdrop->addChild(color);
            backdrop->addChild(stripe);
            SoTranslation * next = new SoTranslation;
            next->translation.setValue(0.7f, 0.0f, 0.0f);
            backdrop->addChild(next);
        }
        return backdrop;
    }

} // namespace

// *************************************************************************

class SoFlMaterialEditorP;

namespace {

    // The base widget: it lays out its widgets when resized and holds the
    // editor its widgets call (reset when the editor is deleted).
    class MaterialEditorWindow : public Fl_Window {
    public:
        MaterialEditorWindow(int w, int h, SoFlMaterialEditorP * owner)
            : Fl_Window(w, h), owner(owner) {}
        void resize(int x, int y, int w, int h) override;
        SoFlMaterialEditorP * owner;
    };

    SoFlMaterialEditorP *
    ownerOf(Fl_Widget * w) {
        auto * window = static_cast<MaterialEditorWindow *>(w->window());
        return window ? window->owner : nullptr;
    }

    // The swatch of a color: a click opens the color editor on it.
    class Swatch : public Fl_Box {
    public:
        Swatch(int row) : Fl_Box(0, 0, SWATCH_WIDTH, SWATCH_HEIGHT), row(row) {
            this->box(FL_DOWN_BOX);
        }
        int handle(int event) override;
        int row;
    };

} // namespace

class SoFlMaterialEditorP {
public:
    explicit SoFlMaterialEditorP(SoFlMaterialEditor * api);
    ~SoFlMaterialEditorP();

    SoFlMaterialEditor * api;
    // the edited material, also the one of the preview
    SoMaterial * material;
    int update;             // SoGuiMaterialEditor::UpdateFrequency
    bool embedded;
    // AFTER_ACCEPT: the editor holds a change not yet accepted
    bool pending;
    SbPList callbacks;

    Attachment attachment;
    SoNode * attached;      // SoMaterial or SoVRMLMaterial, ref'ed
    int index;
    SoNodeSensor * attachmentSensor;
    // the editor writes the attached material: ignore its sensor
    bool writing;

    // hue and saturation of each color, kept so that a color brought to
    // black by its slider gets them back
    float hue[COLORS];
    float saturation[COLORS];

    // getEditor()
    SoGuiMaterialEditor * node;
    void syncNode();

    // the color editor opened by the "Color..." buttons, in its own window
    SoFlColorEditor * colorEditor;

    // the preview
    SoSeparator * root;
    SoFlRenderArea * renderArea;

    // widgets; the form can be deleted by the application (with its
    // window): the editor stays usable without widgets
    MaterialEditorWindow * form;
    std::unique_ptr<Fl_Widget_Tracker> formTracker;
    Fl_Box * labels[ROWS];
    Swatch * swatches[COLORS];
    Fl_Hor_Slider * sliders[ROWS];
    Fl_Spinner * spins[ROWS];
    Fl_Button * colorButtons[COLORS];
    Fl_Check_Button * continuous;
    Fl_Button * accept;

    bool hasWidgets() const {
        return this->form && this->formTracker && !this->formTracker->deleted();
    }
    Fl_Window * build(Fl_Window * parent);
    void layout();
    int naturalHeight() const;
    void updateWidgets();
    void updateLayout();
    float rowValue(int row) const;

    // the user changed the material
    void userChanged();
    void rowChanged(int row, float value);
    void readAttachment();
    void writeAttachment();
    void invokeCallbacks();
    void openColorEditor(int row);

    static void attachmentCB(void * closure, SoSensor * sensor);
    static void colorEditorCB(void * closure, const SbColor * color);

    static void sliderCB(Fl_Widget * w, void * row);
    static void spinCB(Fl_Widget * w, void * row);
    static void colorButtonCB(Fl_Widget * w, void * row);
    static void continuousCB(Fl_Widget * w, void *);
    static void acceptCB(Fl_Widget * w, void *);
};

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

void
MaterialEditorWindow::resize(int x, int y, int w, int h)
{
    Fl_Window::resize(x, y, w, h);
    if (this->owner) this->owner->layout();
}

int
Swatch::handle(int event)
{
    if (event == FL_PUSH) {
        SoFlMaterialEditorP * me = ownerOf(this);
        if (me) me->openColorEditor(this->row);
        return 1;
    }
    return Fl_Box::handle(event);
}

SoFlMaterialEditorP::SoFlMaterialEditorP(SoFlMaterialEditor * api)
        : api(api), update(SoGuiMaterialEditor::CONTINUOUS), embedded(false),
          pending(false), attachment(DETACHED), attached(nullptr), index(0),
          writing(false), node(nullptr), colorEditor(nullptr), renderArea(nullptr),
          form(nullptr), continuous(nullptr), accept(nullptr) {
    for (int i = 0; i < ROWS; i++) {
        this->labels[i] = nullptr;
        this->sliders[i] = nullptr;
        this->spins[i] = nullptr;
    }
    for (int i = 0; i < COLORS; i++) {
        this->swatches[i] = nullptr;
        this->colorButtons[i] = nullptr;
        this->hue[i] = 0.0f;
        this->saturation[i] = 0.0f;
    }
    this->material = new SoMaterial;
    this->material->ref();

    // priority 0: the editor follows a change of the material at once, not
    // at the next idle time
    this->attachmentSensor = new SoNodeSensor(SoFlMaterialEditorP::attachmentCB, this);
    this->attachmentSensor->setPriority(0);

    // the preview: a lit sphere in front of the backdrop
    this->root = new SoSeparator;
    this->root->ref();
    SoOrthographicCamera * camera = new SoOrthographicCamera;
    camera->position.setValue(0.0f, 0.0f, 5.0f);
    camera->height = 2.6f;
    camera->nearDistance = 1.0f;
    camera->farDistance = 10.0f;
    SoDirectionalLight * light = new SoDirectionalLight;
    light->direction.setValue(-0.4f, -0.4f, -1.0f);
    SoComplexity * complexity = new SoComplexity;
    complexity->value = 0.8f;
    this->root->addChild(camera);
    this->root->addChild(light);
    this->root->addChild(makeBackdrop());
    this->root->addChild(complexity);
    this->root->addChild(this->material);
    this->root->addChild(new SoSphere);
}

SoFlMaterialEditorP::~SoFlMaterialEditorP() {
    delete this->colorEditor;
    delete this->renderArea;
    delete this->attachmentSensor;
    if (this->node) {
        // The node of sogui (common/nodes/MaterialEditor.cpp.in) does not
        // delete its sensors: one still in the delay queue would run on the
        // deleted node. Let them run while it lives.
        SoDB::getSensorManager()->processDelayQueue(FALSE);
        this->node->unref();
    }
    this->root->unref();
    this->material->unref();
}

void
SoFlMaterialEditorP::syncNode() {
    if (!this->node) return;
    // the material is not given to the node: it would copy its first
    // values to the attached material, whatever the index
    if (this->node->update.getValue() != this->update)
        this->node->update.setValue(this->update);
    if (this->node->index.getValue() != this->index)
        this->node->index.setValue(static_cast<short>(this->index));
}

Fl_Window *
SoFlMaterialEditorP::build(Fl_Window * parent) {
    // Built outside of any group, then added to the parent: the group of
    // the application (if any) is left untouched.
    Fl_Group * current = Fl_Group::current();
    Fl_Group::current(nullptr);
    const int w = parent && parent->w() > MIN_WIDTH ? parent->w() : MIN_WIDTH;
    this->form = new MaterialEditorWindow(w, this->naturalHeight(), this);
    this->formTracker.reset(new Fl_Widget_Tracker(this->form));

    for (int i = 0; i < ROWS; i++) {
        this->labels[i] = new Fl_Box(0, 0, LABEL_WIDTH, LINE_HEIGHT, rowLabels[i]);
        this->labels[i]->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        this->labels[i]->tooltip(rowTips[i]);

        if (i < COLORS) {
            this->swatches[i] = new Swatch(i);
            SbString tip("The ");
            tip += rowNames[i];
            tip += " color: click to edit it";
            this->swatches[i]->copy_tooltip(tip.getString());
        }

        this->sliders[i] = new Fl_Hor_Slider(0, 0, SLIDER_MIN_WIDTH, 20);
        this->sliders[i]->bounds(0.0, 1.0);
        this->sliders[i]->step(1.0 / SLIDER_STEPS);
        this->sliders[i]->tooltip(rowTips[i]);
        this->sliders[i]->callback(SoFlMaterialEditorP::sliderCB, rowData(i));

        this->spins[i] = new Fl_Spinner(0, 0, SPIN_WIDTH, 24);
        this->spins[i]->type(FL_FLOAT_INPUT);
        this->spins[i]->range(0.0, 1.0);
        this->spins[i]->step(0.01);
        this->spins[i]->format("%.3f");
        this->spins[i]->tooltip(rowTips[i]);
        this->spins[i]->callback(SoFlMaterialEditorP::spinCB, rowData(i));

        if (i < COLORS) {
            this->colorButtons[i] = new Fl_Button(0, 0, BUTTON_WIDTH, 24, "Color...");
            SbString tip("Open the color editor on the ");
            tip += rowNames[i];
            tip += " color";
            this->colorButtons[i]->copy_tooltip(tip.getString());
            this->colorButtons[i]->callback(SoFlMaterialEditorP::colorButtonCB, rowData(i));
        }
    }

    this->continuous = new Fl_Check_Button(0, 0, 105, LINE_HEIGHT, "Continuous");
    this->continuous->tooltip("On: the material follows every change. "
                              "Off: it changes when you press Accept");
    this->continuous->callback(SoFlMaterialEditorP::continuousCB);
    this->accept = new Fl_Button(0, 0, 80, LINE_HEIGHT, "Accept");
    this->accept->tooltip("Apply the changes to the material");
    this->accept->callback(SoFlMaterialEditorP::acceptCB);
    this->form->end();

    // the preview: a GL subwindow of the form, placed by layout()
    this->renderArea = new SoFlRenderArea(this->form, nullptr, TRUE);
    this->renderArea->setTransparencyType(SoGLRenderAction::SORTED_OBJECT_BLEND);
    this->renderArea->setBackgroundColor(SbColor(0.5f, 0.5f, 0.5f));
    this->renderArea->setSceneGraph(this->root);
    this->renderArea->getBaseWidget()->tooltip("Preview of the material");

    Fl_Group::current(current);
    if (parent) {
        SoFlInternal::addToParent(parent, this->form);
        // created as a hidden top-level window: as a subwindow it must be
        // visible to be shown together with its parent
        this->form->set_visible();
    }

    this->renderArea->show();
    this->updateLayout();
    this->updateWidgets();
    return this->form;
}

int
SoFlMaterialEditorP::naturalHeight() const {
    const int controls = MARGIN + ROWS * ROW_HEIGHT + MARGIN + LINE_HEIGHT + MARGIN;
    const int preview = PREVIEW_SIZE + 2 * MARGIN;
    return controls > preview ? controls : preview;
}

// Places the widgets for the width of the form: the sliders take the
// space left by the other columns.
void
SoFlMaterialEditorP::layout() {
    if (!this->hasWidgets()) return;
    const int width = this->form->w() > MIN_WIDTH ? this->form->w() : MIN_WIDTH;
    if (this->renderArea && this->renderArea->getBaseWidget())
        this->renderArea->getBaseWidget()->resize(MARGIN, MARGIN, PREVIEW_SIZE, PREVIEW_SIZE);

    const int buttonx = width - MARGIN - BUTTON_WIDTH;
    const int spinx = buttonx - MARGIN - SPIN_WIDTH;
    const int swatchx = CONTROLS_X + LABEL_WIDTH + MARGIN;
    const int sliderx = swatchx + SWATCH_WIDTH + MARGIN;
    const int sliderw = spinx - MARGIN - sliderx;
    for (int i = 0; i < ROWS; i++) {
        const int y = MARGIN + i * ROW_HEIGHT;
        this->labels[i]->resize(CONTROLS_X, y, LABEL_WIDTH, 24);
        if (i < COLORS) {
            this->swatches[i]->resize(swatchx, y + 2, SWATCH_WIDTH, SWATCH_HEIGHT);
            this->colorButtons[i]->resize(buttonx, y, BUTTON_WIDTH, 24);
        }
        this->sliders[i]->resize(sliderx, y + 2, sliderw, 20);
        this->spins[i]->resize(spinx, y, SPIN_WIDTH, 24);
    }

    const int y = MARGIN + ROWS * ROW_HEIGHT + MARGIN;
    this->accept->resize(width - MARGIN - 80, y, 80, LINE_HEIGHT);
    this->continuous->resize(width - 2 * MARGIN - 80 - 105, y, 105, LINE_HEIGHT);
    this->form->redraw();
}

// The settings shown by the widgets, and the size of an own window.
void
SoFlMaterialEditorP::updateLayout() {
    if (!this->hasWidgets()) return;
    const bool cont = this->update == SoGuiMaterialEditor::CONTINUOUS;
    this->continuous->value(cont ? 1 : 0);
    if (cont) this->accept->deactivate(); else this->accept->activate();
    this->layout();
    if (!this->embedded && PUBLIC(this)->getBaseWidget() == this->form) {
        const int width = this->form->w() > MIN_WIDTH ? this->form->w() : MIN_WIDTH;
        PUBLIC(this)->setSize(SbVec2s(static_cast<short>(width),
                                      static_cast<short>(this->naturalHeight())));
    }
}

float
SoFlMaterialEditorP::rowValue(int row) const {
    const SoMaterial * m = this->material;
    SbColor color;
    switch (row) {
        case AMBIENT: color = m->ambientColor[0]; break;
        case DIFFUSE: color = m->diffuseColor[0]; break;
        case SPECULAR: color = m->specularColor[0]; break;
        case EMISSIVE: color = m->emissiveColor[0]; break;
        case SHININESS: return m->shininess[0];
        case TRANSPARENCY:
        default: return m->transparency[0];
    }
    float h, s, v;
    color.getHSVValue(h, s, v);
    return v;
}

void
SoFlMaterialEditorP::updateWidgets() {
    const SoMFColor * colors[COLORS] = {
        &this->material->ambientColor, &this->material->diffuseColor,
        &this->material->specularColor, &this->material->emissiveColor
    };
    for (int i = 0; i < COLORS; i++) {
        // remember hue and saturation of the colors that have them
        float h, s, v;
        (*colors[i])[0].getHSVValue(h, s, v);
        if (v > 0.0f && s > 0.0f) this->hue[i] = h;
        if (v > 0.0f) this->saturation[i] = s;
    }
    if (!this->hasWidgets()) return;
    for (int i = 0; i < COLORS; i++) {
        this->swatches[i]->color(toFl((*colors[i])[0]));
        this->swatches[i]->redraw();
    }
    for (int i = 0; i < ROWS; i++) {
        const double value = this->rowValue(i);
        // value() of the slider and of the spinner invokes no callback
        const double position = std::floor(value * SLIDER_STEPS + 0.5) / SLIDER_STEPS;
        if (std::fabs(this->sliders[i]->value() - position) > 0.5 / SLIDER_STEPS)
            this->sliders[i]->value(position);
        if (std::fabs(this->spins[i]->value() - value) > 0.0005)
            this->spins[i]->value(value);
    }
}

void
SoFlMaterialEditorP::userChanged() {
    this->updateWidgets();
    if (this->update == SoGuiMaterialEditor::CONTINUOUS) {
        this->writeAttachment();
        this->invokeCallbacks();
    } else {
        this->pending = true;
    }
}

void
SoFlMaterialEditorP::rowChanged(int row, float value) {
    value = clamp01(value);
    SoMaterial * m = this->material;
    if (row < COLORS) {
        SoMFColor * fields[COLORS] = {
            &m->ambientColor, &m->diffuseColor, &m->specularColor, &m->emissiveColor
        };
        SbColor color;
        color.setHSVValue(this->hue[row], this->saturation[row], value);
        if ((*fields[row])[0] == color) return;
        fields[row]->setValue(color);
    } else {
        SoMFFloat & field = (row == SHININESS) ? m->shininess : m->transparency;
        if (field[0] == value) return;
        field.setValue(value);
    }
    this->userChanged();
}

// The attached material into the one of the editor.
void
SoFlMaterialEditorP::readAttachment() {
    SoMaterial * m = this->material;
    if (this->attachment == MATERIAL) {
        const SoMaterial * a = static_cast<const SoMaterial *>(this->attached);
        const int i = this->index;
        setIfChanged(m->ambientColor, 0, valueAt(a->ambientColor, i, SbColor(0.2f, 0.2f, 0.2f)));
        setIfChanged(m->diffuseColor, 0, valueAt(a->diffuseColor, i, SbColor(0.8f, 0.8f, 0.8f)));
        setIfChanged(m->specularColor, 0, valueAt(a->specularColor, i, SbColor(0, 0, 0)));
        setIfChanged(m->emissiveColor, 0, valueAt(a->emissiveColor, i, SbColor(0, 0, 0)));
        setIfChanged(m->shininess, 0, valueAt(a->shininess, i, 0.2f));
        setIfChanged(m->transparency, 0, valueAt(a->transparency, i, 0.0f));
    }
#ifdef HAVE_SOVRMLMATERIAL
    else if (this->attachment == VRMLMATERIAL) {
        const SoVRMLMaterial * a = static_cast<const SoVRMLMaterial *>(this->attached);
        // VRML has an ambient intensity: a gray ambient color here
        const float ambient = a->ambientIntensity.getValue();
        setIfChanged(m->ambientColor, 0, SbColor(ambient, ambient, ambient));
        setIfChanged(m->diffuseColor, 0, a->diffuseColor.getValue());
        setIfChanged(m->specularColor, 0, a->specularColor.getValue());
        setIfChanged(m->emissiveColor, 0, a->emissiveColor.getValue());
        setIfChanged(m->shininess, 0, a->shininess.getValue());
        setIfChanged(m->transparency, 0, a->transparency.getValue());
    }
#endif
}

// The material of the editor into the attached one.
void
SoFlMaterialEditorP::writeAttachment() {
    const SoMaterial * m = this->material;
    this->writing = true;
    if (this->attachment == MATERIAL) {
        SoMaterial * a = static_cast<SoMaterial *>(this->attached);
        const int i = this->index;
        setIfChanged(a->ambientColor, i, m->ambientColor[0]);
        setIfChanged(a->diffuseColor, i, m->diffuseColor[0]);
        setIfChanged(a->specularColor, i, m->specularColor[0]);
        setIfChanged(a->emissiveColor, i, m->emissiveColor[0]);
        setIfChanged(a->shininess, i, m->shininess[0]);
        setIfChanged(a->transparency, i, m->transparency[0]);
    }
#ifdef HAVE_SOVRMLMATERIAL
    else if (this->attachment == VRMLMATERIAL) {
        SoVRMLMaterial * a = static_cast<SoVRMLMaterial *>(this->attached);
        float h, s, v;
        m->ambientColor[0].getHSVValue(h, s, v);
        if (a->ambientIntensity.getValue() != v) a->ambientIntensity = v;
        if (a->diffuseColor.getValue() != m->diffuseColor[0]) a->diffuseColor = m->diffuseColor[0];
        if (a->specularColor.getValue() != m->specularColor[0]) a->specularColor = m->specularColor[0];
        if (a->emissiveColor.getValue() != m->emissiveColor[0]) a->emissiveColor = m->emissiveColor[0];
        if (a->shininess.getValue() != m->shininess[0]) a->shininess = m->shininess[0];
        if (a->transparency.getValue() != m->transparency[0]) a->transparency = m->transparency[0];
    }
#endif
    this->writing = false;
}

void
SoFlMaterialEditorP::invokeCallbacks() {
    // a copy: a callback may remove itself
    SbPList list(this->callbacks);
    for (int i = 0; i + 1 < list.getLength(); i += 2) {
        auto * cb = reinterpret_cast<SoFlMaterialEditorCB *>(list[i]);
        cb(list[i + 1], this->material);
    }
}

// The attached material changed: show its values.
void
SoFlMaterialEditorP::attachmentCB(void * closure, SoSensor *) {
    auto * me = static_cast<SoFlMaterialEditorP *>(closure);
    if (me->writing) return;
    me->readAttachment();
    me->updateWidgets();
}

// The color editor changed the color of the editor's material.
void
SoFlMaterialEditorP::colorEditorCB(void * closure, const SbColor *) {
    static_cast<SoFlMaterialEditorP *>(closure)->userChanged();
}

// The color editor lives in its own window; closed by the user it is only
// hidden, and shown again by the next request.
void
SoFlMaterialEditorP::openColorEditor(int row) {
    if (this->colorEditor == nullptr) {
        this->colorEditor = new SoFlColorEditor(nullptr, nullptr, FALSE);
        this->colorEditor->addColorChangedCallback(SoFlMaterialEditorP::colorEditorCB, this);
    }
    SoMaterial * m = this->material;
    SoMFColor * fields[COLORS] = {
        &m->ambientColor, &m->diffuseColor, &m->specularColor, &m->emissiveColor
    };
    // the color editor writes the color of the editor's material
    this->colorEditor->attach(fields[row], 0, m);
    SbString title(rowLabels[row]);
    title += " Color";
    this->colorEditor->setTitle(title.getString());
    this->colorEditor->show();
}

void
SoFlMaterialEditorP::sliderCB(Fl_Widget * w, void * row) {
    SoFlMaterialEditorP * me = ownerOf(w);
    if (!me) return;
    me->rowChanged(rowOf(row), static_cast<float>(static_cast<Fl_Valuator *>(w)->value()));
}

void
SoFlMaterialEditorP::spinCB(Fl_Widget * w, void * row) {
    // the spinner is a group: its window is the one of the form
    SoFlMaterialEditorP * me = ownerOf(w);
    if (!me) return;
    me->rowChanged(rowOf(row), static_cast<float>(static_cast<Fl_Spinner *>(w)->value()));
}

void
SoFlMaterialEditorP::colorButtonCB(Fl_Widget * w, void * row) {
    SoFlMaterialEditorP * me = ownerOf(w);
    if (me) me->openColorEditor(rowOf(row));
}

void
SoFlMaterialEditorP::continuousCB(Fl_Widget * w, void *) {
    SoFlMaterialEditorP * me = ownerOf(w);
    if (!me) return;
    PUBLIC(me)->setUpdateFrequency(static_cast<Fl_Check_Button *>(w)->value() ?
                                   SoFlMaterialEditor::CONTINUOUS :
                                   SoFlMaterialEditor::AFTER_ACCEPT);
}

void
SoFlMaterialEditorP::acceptCB(Fl_Widget * w, void *) {
    SoFlMaterialEditorP * me = ownerOf(w);
    if (!me) return;
    me->writeAttachment();
    me->pending = false;
    me->invokeCallbacks();
}

// *************************************************************************

SOFL_OBJECT_SOURCE(SoFlMaterialEditor);

/*!
  Constructor: the editor in \a parent (embedded) or in its own window.
*/
SoFlMaterialEditor::SoFlMaterialEditor(Fl_Window * parent, const char * name, SbBool embed)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlMaterialEditorP(this);
    PRIVATE(this)->embedded = (parent != nullptr && embed);
    this->constructor(TRUE);
}

/*!
  Protected constructor, for the derived classes: with \a build FALSE they
  build the widgets themselves.
*/
SoFlMaterialEditor::SoFlMaterialEditor(Fl_Window * parent, const char * const name,
                                       SbBool embed, SbBool build)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlMaterialEditorP(this);
    PRIVATE(this)->embedded = (parent != nullptr && embed);
    this->constructor(build);
}

void
SoFlMaterialEditor::constructor(SbBool build) {
    this->setClassName("SoFlMaterialEditor");
    if (build) {
        Fl_Window * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        PRIVATE(this)->updateLayout();
    }
}

/*!
  Destructor. Detaches the editor; the color editor and the preview go
  first, the widgets go with SoFlComponent.
*/
SoFlMaterialEditor::~SoFlMaterialEditor(void) {
    this->detach();
    delete PRIVATE(this)->colorEditor;
    PRIVATE(this)->colorEditor = nullptr;
    // The widgets go with SoFlComponent (after this destructor): they must
    // no longer call this editor.
    if (PRIVATE(this)->hasWidgets()) {
        PRIVATE(this)->form->owner = nullptr;
    }
    delete PRIVATE(this)->renderArea;
    PRIVATE(this)->renderArea = nullptr;
    delete PRIVATE(this);
}

/*!
  Builds the widgets of the editor in \a parent.
*/
Fl_Window *
SoFlMaterialEditor::buildWidget(Fl_Window * parent) {
    return PRIVATE(this)->build(parent);
}

/*!
  Attaches the editor to the values at \a index of \a material: the editor
  shows them, follows their changes and writes the changes of the user.
*/
void
SoFlMaterialEditor::attach(SoMaterial * material, int index) {
    this->detach();
    if (material == nullptr) return;
    material->ref();
    PRIVATE(this)->attachment = MATERIAL;
    PRIVATE(this)->attached = material;
    PRIVATE(this)->index = index < 0 ? 0 : index;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->attachmentSensor->attach(material);
    SoFlMaterialEditorP::attachmentCB(PRIVATE(this), nullptr);
}

/*!
  Attaches the editor to a VRML material. Its ambient intensity is shown
  as a gray ambient color.
*/
void
SoFlMaterialEditor::attach(SoVRMLMaterial * material) {
    this->detach();
#ifdef HAVE_SOVRMLMATERIAL
    if (material == nullptr) return;
    material->ref();
    PRIVATE(this)->attachment = VRMLMATERIAL;
    PRIVATE(this)->attached = material;
    PRIVATE(this)->index = 0;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->attachmentSensor->attach(material);
    SoFlMaterialEditorP::attachmentCB(PRIVATE(this), nullptr);
#else
    (void) material;
#endif
}

/*!
  Detaches the editor from the attached material, if any.
*/
void
SoFlMaterialEditor::detach(void) {
    if (PRIVATE(this)->attachment == DETACHED) return;
    PRIVATE(this)->attachmentSensor->detach();
    SoNode * node = PRIVATE(this)->attached;
    PRIVATE(this)->attachment = DETACHED;
    PRIVATE(this)->attached = nullptr;
    PRIVATE(this)->index = 0;
    PRIVATE(this)->pending = false;
    PRIVATE(this)->syncNode();
    node->unref();
}

/*!
  Returns TRUE if the editor is attached to a material.
*/
SbBool
SoFlMaterialEditor::isAttached(void) {
    return PRIVATE(this)->attachment != DETACHED;
}

/*!
  Returns TRUE if the editor is attached to a SoVRMLMaterial.
*/
SbBool
SoFlMaterialEditor::isAttachedVRML(void) {
    return PRIVATE(this)->attachment == VRMLMATERIAL;
}

/*!
  Adds a callback invoked with \a closure and the material of the editor
  when the user changes it (see setUpdateFrequency()).
*/
void
SoFlMaterialEditor::addMaterialChangedCallback(SoFlMaterialEditorCB * callback,
                                               void * closure) {
    PRIVATE(this)->callbacks.append(reinterpret_cast<void *>(callback));
    PRIVATE(this)->callbacks.append(closure);
}

/*!
  Removes a callback added with addMaterialChangedCallback().
*/
void
SoFlMaterialEditor::removeMaterialChangedCallback(SoFlMaterialEditorCB * callback,
                                                  void * closure) {
    SbPList & list = PRIVATE(this)->callbacks;
    for (int i = list.getLength() - 2; i >= 0; i -= 2) {
        if (list[i] == reinterpret_cast<void *>(callback) && list[i + 1] == closure) {
            list.remove(i + 1);
            list.remove(i);
        }
    }
}

/*!
  CONTINUOUS: the attached material and the callbacks follow every change.
  AFTER_ACCEPT: they are updated by the Accept button. Going back to
  CONTINUOUS applies a change not yet accepted.
*/
void
SoFlMaterialEditor::setUpdateFrequency(SoFlMaterialEditor::UpdateFrequency frequency) {
    PRIVATE(this)->update = static_cast<int>(frequency);
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
    if (frequency == CONTINUOUS && PRIVATE(this)->pending) {
        PRIVATE(this)->pending = false;
        PRIVATE(this)->writeAttachment();
        PRIVATE(this)->invokeCallbacks();
    }
}

SoFlMaterialEditor::UpdateFrequency
SoFlMaterialEditor::getUpdateFrequency(void) const {
    return static_cast<UpdateFrequency>(PRIVATE(this)->update);
}

/*!
  Sets the material shown by the editor (the first values of \a material)
  and of the attached material. The callbacks are not invoked.
*/
void
SoFlMaterialEditor::setMaterial(const SoMaterial & material) {
    SoMaterial * m = PRIVATE(this)->material;
    setIfChanged(m->ambientColor, 0, valueAt(material.ambientColor, 0, SbColor(0.2f, 0.2f, 0.2f)));
    setIfChanged(m->diffuseColor, 0, valueAt(material.diffuseColor, 0, SbColor(0.8f, 0.8f, 0.8f)));
    setIfChanged(m->specularColor, 0, valueAt(material.specularColor, 0, SbColor(0, 0, 0)));
    setIfChanged(m->emissiveColor, 0, valueAt(material.emissiveColor, 0, SbColor(0, 0, 0)));
    setIfChanged(m->shininess, 0, valueAt(material.shininess, 0, 0.2f));
    setIfChanged(m->transparency, 0, valueAt(material.transparency, 0, 0.0f));
    PRIVATE(this)->pending = false;
    PRIVATE(this)->writeAttachment();
    PRIVATE(this)->updateWidgets();
}

/*!
  Sets the material shown by the editor from a VRML material, whose
  ambient intensity becomes a gray ambient color.
*/
void
SoFlMaterialEditor::setMaterial(const SoVRMLMaterial & material) {
#ifdef HAVE_SOVRMLMATERIAL
    SoMaterial * copy = new SoMaterial;
    copy->ref();
    const float ambient = material.ambientIntensity.getValue();
    copy->ambientColor.setValue(ambient, ambient, ambient);
    copy->diffuseColor.setValue(material.diffuseColor.getValue());
    copy->specularColor.setValue(material.specularColor.getValue());
    copy->emissiveColor.setValue(material.emissiveColor.getValue());
    copy->shininess.setValue(material.shininess.getValue());
    copy->transparency.setValue(material.transparency.getValue());
    this->setMaterial(*copy);
    copy->unref();
#else
    (void) material;
#endif
}

/*!
  Returns the material shown by the editor.
*/
const SoMaterial &
SoFlMaterialEditor::getMaterial(void) const {
    return *PRIVATE(this)->material;
}

/*!
  Returns a SoGuiMaterialEditor node that follows the update frequency and
  the index of the editor. Created at the first call. The attached
  material is not given to the node: its own logic would write the first
  values of the material at the index of the editor.
*/
SoGuiMaterialEditor *
SoFlMaterialEditor::getEditor(void) const {
    SoFlMaterialEditorP * p = PRIVATE(this);
    if (p->node == nullptr) {
        p->node = new SoGuiMaterialEditor;
        p->node->ref();
        p->syncNode();
    }
    return p->node;
}

const char *
SoFlMaterialEditor::getDefaultWidgetName(void) const {
    return "SoFlMaterialEditor";
}

const char *
SoFlMaterialEditor::getDefaultTitle(void) const {
    return "Material Editor";
}

const char *
SoFlMaterialEditor::getDefaultIconTitle(void) const {
    return "MatEd";
}

#undef PRIVATE
#undef PUBLIC
