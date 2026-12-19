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

/*!
  \class SoFlDirectionalLightEditor SoFlDirectionalLightEditor.h Inventor/Fl/SoFlDirectionalLightEditor.h
  \brief Component to edit a directional light.

  The window holds a preview (a lit sphere and an arrow showing where the
  light comes from: drag the arrow to change the direction), a slider for
  the intensity, a button that opens a SoFlColorEditor for the color and an
  Edit menu: Copy puts the light on the clipboard (SoFlClipboard, as an
  Inventor file), Paste sets the light from the first directional light
  found in the pasted data.

  Same API and behaviour as SoXtDirectionalLightEditor of SGI Open
  Inventor.
*/

#include "Inventor/Fl/SoFlDirectionalLightEditor.h"

#include "sofldefs.h"
#include "Inventor/Fl/SoFlClipboard.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "Inventor/Fl/SoFlRenderArea.h"
#include "Inventor/Fl/editors/SoFlColorEditor.h"

#include <Inventor/SoFullPath.h>
#include <Inventor/SoPath.h>
#include <Inventor/lists/SoPathList.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/draggers/SoDragger.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/misc/SoCallbackList.h>
#include <Inventor/manips/SoDirectionalLightManip.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoComplexity.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCylinder.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoEnvironment.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/sensors/SoNodeSensor.h>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Window.H>

#include <cmath>
#include <cstdio>

SOFL_OBJECT_SOURCE(SoFlDirectionalLightEditor);

// Kept for compatibility with the SoXt API: the arrow is built in code.
char * SoFlDirectionalLightEditor::geomBuffer = NULL;

namespace {

    const short DEFAULT_WIDTH = 220;
    const short DEFAULT_HEIGHT = 280;

    // intensity slider: [0, 1] in steps of 0.01
    const int INTENSITY_STEPS = 100;

    // layout, in FLTK units
    const int MARGIN = 2;
    const int BUTTON_WIDTH = 80;
    const int LINE_HEIGHT = 24;
    const int LABEL_WIDTH = 40;
    const int VALUE_WIDTH = 40;

    SoSeparator *
    makeArrowPart(SoNode * shape, float sx, float sy, float sz, float z) {
        SoSeparator * sep = new SoSeparator;
        SoTransform * xf = new SoTransform;
        xf->scaleFactor.setValue(sx, sy, sz);
        // cones and cylinders are along +Y: turn them to -Z, the default
        // direction of a directional light
        xf->rotation.setValue(SbVec3f(1, 0, 0), float(-M_PI / 2.0));
        xf->translation.setValue(0, 0, z);
        sep->addChild(xf);
        sep->addChild(shape);
        return sep;
    }

    // Arrow that shows where the light comes from: shaft and tip in front
    // of the sphere (on +Z), pointing to it, and a small tail behind it.
    SoSeparator *
    makeArrow(const SbColor & color) {
        SoSeparator * arrow = new SoSeparator;
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        SoBaseColor * base = new SoBaseColor;
        base->rgb.setValue(color);
        arrow->addChild(model);
        arrow->addChild(base);
        arrow->addChild(makeArrowPart(new SoCone, 0.2f, 0.2f, 0.2f, 1.2f));
        arrow->addChild(makeArrowPart(new SoCylinder, 0.08f, 0.3f, 0.08f, 1.7f));
        arrow->addChild(makeArrowPart(new SoCone, 0.1f, 0.1f, 0.1f, -1.1f));
        return arrow;
    }

} // namespace

// The base widget: it lays out its controls when resized and holds the
// editor they call (reset when the editor is deleted: the form may outlive
// it, e.g. in a window of the application).
class SoFlDirectionalLightEditorForm : public Fl_Window {
public:
    SoFlDirectionalLightEditorForm(int w, int h, SoFlDirectionalLightEditor * owner)
            : Fl_Window(w, h), owner(owner) {}

    void resize(int x, int y, int w, int h) override {
        Fl_Window::resize(x, y, w, h);
        if (this->owner) this->owner->layout();
    }

    static SoFlDirectionalLightEditor * ownerOf(Fl_Widget * w) {
        SoFlDirectionalLightEditorForm * form =
            static_cast<SoFlDirectionalLightEditorForm *>(w->window());
        return form ? form->owner : NULL;
    }

    static void intensityCB(Fl_Widget * w, void *) {
        SoFlDirectionalLightEditor * editor = ownerOf(w);
        if (editor) editor->onIntensity();
    }

    static void colorCB(Fl_Widget * w, void *) {
        SoFlDirectionalLightEditor * editor = ownerOf(w);
        if (editor) editor->onColorButton();
    }

    static void copyCB(Fl_Widget * w, void *) {
        SoFlDirectionalLightEditor * editor = ownerOf(w);
        if (editor) editor->onCopy();
    }

    static void pasteCB(Fl_Widget * w, void *) {
        SoFlDirectionalLightEditor * editor = ownerOf(w);
        if (editor) editor->onPaste();
    }

    SoFlDirectionalLightEditor * owner;
};

/*!
  Public constructor: builds the component now.
*/
SoFlDirectionalLightEditor::SoFlDirectionalLightEditor(Fl_Window * parent,
                                                       const char * const name,
                                                       SbBool embed)
        : SoFlComponent(parent, name, embed) {
    this->constructor(TRUE);
}

/*!
  Protected constructor: subclasses decide when to build the widget.
*/
SoFlDirectionalLightEditor::SoFlDirectionalLightEditor(Fl_Window * parent,
                                                       const char * const name,
                                                       SbBool embed,
                                                       SbBool build)
        : SoFlComponent(parent, name, embed) {
    this->constructor(build);
}

void
SoFlDirectionalLightEditor::constructor(SbBool build) {
    this->setClassName("SoFlDirectionalLightEditor");
    this->addVisibilityChangeCallback(SoFlDirectionalLightEditor::visibilityChangeCB, this);

    this->dirLight = NULL;
    this->cameraToWatch = NULL;
    this->clipboard = NULL;
    this->colorEditor = NULL;
    this->colorEditorClosed = FALSE;
    this->intensitySlider = NULL;
    this->intensityLabel = NULL;
    this->intensityValue = NULL;
    this->colorButton = NULL;
    this->editMenu = NULL;
    this->renderArea = NULL;
    this->form = NULL;
    this->formTracker = NULL;
    this->ignoreCallback = FALSE;
    this->colorEditorVisible = FALSE;
    this->callbackList = new SoCallbackList;

    // Local light, edited with a manipulator: only the rotator is used, with
    // an arrow as geometry; the translator parts are emptied.
    this->dirLightManip = new SoDirectionalLightManip;
    this->dirLightManip->ref();
    SoDragger * dragger = this->dirLightManip->getDragger();
    dragger->setPart("rotator.rotator", makeArrow(SbColor(0.6f, 0.6f, 0.6f)));
    dragger->setPart("rotator.rotatorActive", makeArrow(SbColor(0.9f, 0.9f, 0.0f)));
    static const char * const emptied[] = {
        "rotator.feedback", "rotator.feedbackActive",
        "translator.xTranslator.translator", "translator.xTranslator.translatorActive",
        "translator.yTranslator.translator", "translator.yTranslator.translatorActive",
        "translator.zTranslator.translator", "translator.zTranslator.translatorActive",
        "translator.xyTranslator.translator", "translator.xyTranslator.translatorActive",
        "translator.xzTranslator.translator", "translator.xzTranslator.translatorActive",
        "translator.yzTranslator.translator", "translator.yzTranslator.translatorActive",
        NULL
    };
    // one empty node per part: Coin refuses the same node twice under one
    // switch
    for (int i = 0; emptied[i]; i++) {
        dragger->setPart(emptied[i], new SoSeparator);
    }
    dragger->addValueChangedCallback(SoFlDirectionalLightEditor::dirLightManipCB, this);

    // the sensors tell when someone else changes the light or the camera
    // of its scene
    this->lightSensor = new SoNodeSensor(SoFlDirectionalLightEditor::lightSensorCB, this);
    this->cameraSensor = new SoNodeSensor(SoFlDirectionalLightEditor::cameraSensorCB, this);

    // Local scene: camera, light (the manip) and a lit sphere
    this->root = new SoSeparator;
    this->root->ref();
    this->myCamera = new SoPerspectiveCamera;
    this->litStuff = new SoSeparator;

    SoEnvironment * environment = new SoEnvironment;
    environment->ambientColor.setValue(1.0f, 1.0f, 1.0f);
    environment->ambientIntensity.setValue(0.5f);
    SoMaterial * material = new SoMaterial;
    material->ambientColor.setValue(0.2f, 0.2f, 0.2f);
    material->diffuseColor.setValue(0.55f, 0.55f, 0.55f);
    material->specularColor.setValue(0.7f, 0.7f, 0.7f);
    material->shininess.setValue(1.0f);
    SoComplexity * complexity = new SoComplexity;
    complexity->value.setValue(0.6f);

    this->litStuff->addChild(environment);
    this->litStuff->addChild(material);
    this->litStuff->addChild(complexity);
    this->litStuff->addChild(new SoSphere);

    this->root->addChild(this->myCamera);
    this->root->addChild(this->dirLightManip);
    this->root->addChild(this->litStuff);

    if (build) {
        Fl_Window * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        this->setSize(SbVec2s(DEFAULT_WIDTH, DEFAULT_HEIGHT));
    }
}

SoFlDirectionalLightEditor::~SoFlDirectionalLightEditor() {
    this->detach();
    if (this->colorEditor != NULL) {
        // no more calls into this editor while its window goes away
        this->colorEditor->setWindowCloseCallback(NULL, NULL);
        delete this->colorEditor;
    }
    // The widgets go with SoFlComponent (after this destructor): they must
    // no longer call this editor.
    if (this->form != NULL && !this->formTracker->deleted())
        this->form->owner = NULL;
    delete this->formTracker;
    delete this->clipboard;
    delete this->renderArea;
    delete this->lightSensor;
    delete this->cameraSensor;
    delete this->callbackList;
    this->root->unref();
    this->dirLightManip->unref();
}

/*!
  Builds the editor: Color button on top, the preview in the middle and the
  intensity slider at the bottom.
*/
Fl_Window *
SoFlDirectionalLightEditor::buildWidget(Fl_Window * parent) {
    // Built outside of any group, then added to the parent: the group of
    // the application (if any) is left untouched.
    Fl_Group * current = Fl_Group::current();
    Fl_Group::current(NULL);
    this->form = new SoFlDirectionalLightEditorForm(DEFAULT_WIDTH, DEFAULT_HEIGHT, this);
    this->formTracker = new Fl_Widget_Tracker(this->form);
    this->form->label(this->getWidgetName());

    this->colorButton = new Fl_Button(0, 0, BUTTON_WIDTH, LINE_HEIGHT, "Color...");
    this->colorButton->tooltip("Open the color editor on the color of the light");
    this->colorButton->callback(SoFlDirectionalLightEditorForm::colorCB);

    this->editMenu = new Fl_Menu_Button(0, 0, BUTTON_WIDTH, LINE_HEIGHT, "Edit");
    this->editMenu->tooltip("Copy the light to the clipboard or paste one from it");
    this->editMenu->add("Copy", FL_COMMAND + 'c', SoFlDirectionalLightEditorForm::copyCB);
    this->editMenu->add("Paste", FL_COMMAND + 'v', SoFlDirectionalLightEditorForm::pasteCB);

    this->intensityLabel = new Fl_Box(0, 0, LABEL_WIDTH, LINE_HEIGHT, "Inten");
    this->intensityLabel->tooltip("Intensity of the light, from 0 (off) to 1");
    this->intensitySlider = new Fl_Hor_Slider(0, 0, 10, LINE_HEIGHT);
    this->intensitySlider->bounds(0.0, INTENSITY_STEPS);
    this->intensitySlider->step(1.0);
    this->intensitySlider->tooltip("Intensity of the light, from 0 (off) to 1");
    this->intensitySlider->callback(SoFlDirectionalLightEditorForm::intensityCB);
    this->intensityValue = new Fl_Box(0, 0, VALUE_WIDTH, LINE_HEIGHT, "1.00");
    this->intensityValue->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    this->form->end();

    // the preview: a GL subwindow of the form, placed by layout()
    this->renderArea = new SoFlRenderArea(this->form, NULL, TRUE);
    this->renderArea->setSceneGraph(this->root);
    this->renderArea->getBaseWidget()->tooltip("Preview of the light: drag the arrow");
    this->myCamera->viewAll(this->litStuff,
                            SbViewportRegion(DEFAULT_WIDTH, DEFAULT_WIDTH), 2.0f);

    Fl_Group::current(current);
    if (parent) {
        SoFlInternal::addToParent(parent, this->form);
        // created as a hidden top-level window: as a subwindow it must be
        // visible to be shown together with its parent
        this->form->set_visible();
    }

    this->renderArea->show();
    this->layout();
    this->updateLocalComponents();
    return this->form;
}

// Places the controls for the size of the form.
void
SoFlDirectionalLightEditor::layout(void) {
    if (this->form == NULL || this->formTracker->deleted()) return;
    const int width = this->form->w();
    const int height = this->form->h();
    this->colorButton->resize(MARGIN, MARGIN, BUTTON_WIDTH, LINE_HEIGHT);
    this->editMenu->resize(2 * MARGIN + BUTTON_WIDTH, MARGIN, BUTTON_WIDTH, LINE_HEIGHT);

    const int bottom = height - MARGIN - LINE_HEIGHT;
    this->intensityLabel->resize(MARGIN, bottom, LABEL_WIDTH, LINE_HEIGHT);
    const int sliderx = MARGIN + LABEL_WIDTH;
    const int sliderw = width - MARGIN - VALUE_WIDTH - sliderx;
    this->intensitySlider->resize(sliderx, bottom, sliderw > 1 ? sliderw : 1, LINE_HEIGHT);
    this->intensityValue->resize(width - MARGIN - VALUE_WIDTH, bottom, VALUE_WIDTH, LINE_HEIGHT);

    if (this->renderArea != NULL && this->renderArea->getBaseWidget() != NULL) {
        const int top = MARGIN + LINE_HEIGHT + MARGIN;
        const int h = bottom - MARGIN - top;
        this->renderArea->getBaseWidget()->resize(0, top, width, h > 1 ? h : 1);
    }
    this->form->redraw();
}

/*!
  Attaches the editor to the directional light at the tail of \a pathToLight.
  If the path contains a camera, the preview follows its orientation.
*/
void
SoFlDirectionalLightEditor::attach(SoPath * pathToLight) {
    this->detach();
    if (pathToLight == NULL) return;

    pathToLight->ref();
    SoNode * tail = ((SoFullPath *) pathToLight)->getTail();
    if (tail->isOfType(SoDirectionalLight::getClassTypeId())) {
        this->dirLight = (SoDirectionalLight *) tail;
        this->dirLight->ref();

        this->ignoreCallback = TRUE;
        this->copyLight(this->dirLightManip, this->dirLight);
        this->ignoreCallback = FALSE;

        SoSearchAction search;
        search.setType(SoCamera::getClassTypeId());
        search.apply(pathToLight);
        if (search.getPath() != NULL) {
            this->cameraToWatch = (SoCamera *) ((SoFullPath *) search.getPath())->getTail();
            this->cameraToWatch->ref();
            SoFlDirectionalLightEditor::cameraSensorCB(this, NULL);
        }
        else {
            this->myCamera->orientation.setValue(0, 0, 0, 1);
            this->myCamera->position.setValue(0, 0, 0);
            this->myCamera->viewAll(this->litStuff,
                                    SbViewportRegion(DEFAULT_WIDTH, DEFAULT_WIDTH), 2.0f);
        }

        if (this->isVisible()) this->activate();
        else this->updateLocalComponents();
    }
#if SOFL_DEBUG
    else {
        SoDebugError::postWarning("SoFlDirectionalLightEditor::attach",
                                  "the tail of the path is not a directional light");
    }
#endif
    pathToLight->unref();
}

void
SoFlDirectionalLightEditor::detach(void) {
    if (!this->isAttached()) return;
    this->deactivate();
    if (this->cameraToWatch != NULL) {
        this->cameraToWatch->unref();
        this->cameraToWatch = NULL;
    }
    this->dirLight->unref();
    this->dirLight = NULL;
}

SbBool
SoFlDirectionalLightEditor::isAttached(void) {
    return (this->dirLight != NULL);
}

/*!
  Sets the values of the edited light (and of the attached one) and
  invokes the light changed callbacks.
*/
void
SoFlDirectionalLightEditor::setLight(const SoDirectionalLight & newLight) {
    if (this->dirLight != NULL) {
        this->lightSensor->detach();
        this->copyLight(this->dirLight, &newLight);
        if (this->isVisible()) this->lightSensor->attach(this->dirLight);
    }
    this->ignoreCallback = TRUE;
    this->copyLight(this->dirLightManip, &newLight);
    this->ignoreCallback = FALSE;
    this->updateLocalComponents();
    this->invokeCallbacks();
}

/*!
  Returns the light being edited (the local copy).
*/
const SoDirectionalLight &
SoFlDirectionalLightEditor::getLight(void) const {
    return (*this->dirLightManip);
}

void
SoFlDirectionalLightEditor::addLightChangedCallback(SoFlDirectionalLightEditorCB * f,
                                                    void * userData) {
    this->callbackList->addCallback((SoCallbackListCB *) f, userData);
}

void
SoFlDirectionalLightEditor::removeLightChangedCallback(SoFlDirectionalLightEditorCB * f,
                                                       void * userData) {
    this->callbackList->removeCallback((SoCallbackListCB *) f, userData);
}

void
SoFlDirectionalLightEditor::show(void) {
    SoFlComponent::show();
    if (this->colorEditor != NULL && this->colorEditorVisible)
        this->colorEditor->show();
}

void
SoFlDirectionalLightEditor::hide(void) {
    SoFlComponent::hide();
    if (this->colorEditor != NULL)
        this->colorEditor->hide();
}

void
SoFlDirectionalLightEditor::copyLight(SoDirectionalLight * dst,
                                      const SoDirectionalLight * src) {
    dst->color.setValue(src->color.getValue());
    dst->intensity.setValue(src->intensity.getValue());
    dst->direction.setValue(src->direction.getValue());
}

/*!
  Updates the intensity slider and the color editor from the local light.
*/
void
SoFlDirectionalLightEditor::updateLocalComponents(void) {
    this->ignoreCallback = TRUE;
    if (this->form != NULL && !this->formTracker->deleted()) {
        const float intensity = this->dirLightManip->intensity.getValue();
        this->intensitySlider->value(int(intensity * INTENSITY_STEPS + 0.5f));
        this->updateIntensityLabel();
    }
    if (this->colorEditor != NULL && this->colorEditor->getBaseWidget() != NULL) {
        this->colorEditor->setColor(this->dirLightManip->color.getValue());
    }
    this->ignoreCallback = FALSE;
}

void
SoFlDirectionalLightEditor::updateIntensityLabel(void) {
    char text[16];
    snprintf(text, sizeof(text), "%.2f", this->dirLightManip->intensity.getValue());
    this->intensityValue->copy_label(text);
}

void
SoFlDirectionalLightEditor::invokeCallbacks(void) {
    this->callbackList->invokeCallbacks(this->dirLightManip);
}

// The sensors are attached only while the editor is visible.
void
SoFlDirectionalLightEditor::activate(void) {
    this->updateLocalComponents();
    if (this->dirLight == NULL) return;
    if (this->lightSensor->getAttachedNode() == NULL)
        this->lightSensor->attach(this->dirLight);
    if (this->cameraToWatch != NULL) {
        SoFlDirectionalLightEditor::cameraSensorCB(this, NULL);
        if (this->cameraSensor->getAttachedNode() == NULL)
            this->cameraSensor->attach(this->cameraToWatch);
    }
}

void
SoFlDirectionalLightEditor::deactivate(void) {
    this->lightSensor->detach();
    this->cameraSensor->detach();
}

void
SoFlDirectionalLightEditor::onIntensity(void) {
    if (this->ignoreCallback) return;
    const float intensity = float(this->intensitySlider->value()) / INTENSITY_STEPS;
    if (this->dirLight != NULL) {
        this->lightSensor->detach();
        this->dirLight->intensity.setValue(intensity);
        this->lightSensor->attach(this->dirLight);
    }
    this->ignoreCallback = TRUE;
    this->dirLightManip->intensity.setValue(intensity);
    this->ignoreCallback = FALSE;
    this->updateIntensityLabel();
    this->invokeCallbacks();
}

void
SoFlDirectionalLightEditor::onColorButton(void) {
    // the color editor lives in its own window: once that window was
    // destroyed, the component is stale and is rebuilt
    if (this->colorEditor != NULL && this->colorEditorClosed) {
        delete this->colorEditor;
        this->colorEditor = NULL;
    }
    if (this->colorEditor == NULL) {
        this->colorEditor = new SoFlColorEditor(NULL, NULL, FALSE);
        this->colorEditor->setTitle("Directional Light Color");
        this->colorEditor->setCurrentSliders(SoFlColorEditor::RGB_V);
        this->colorEditor->setWindowCloseCallback(
                SoFlDirectionalLightEditor::colorEditorClosedCB, this);
        this->ignoreCallback = TRUE;
        this->colorEditor->setColor(this->dirLightManip->color.getValue());
        this->ignoreCallback = FALSE;
        this->colorEditor->addColorChangedCallback(
                SoFlDirectionalLightEditor::colorEditorCB, this);
        this->colorEditorClosed = FALSE;
    }
    this->colorEditorVisible = TRUE;
    this->colorEditor->show();
}

SoFlClipboard *
SoFlDirectionalLightEditor::getClipboard(void) {
    if (this->clipboard == NULL)
        this->clipboard = new SoFlClipboard(this->form);
    return this->clipboard;
}

// Edit > Copy: a plain directional light with the values of the local one
// (not the manip, whose dragger would go along).
void
SoFlDirectionalLightEditor::onCopy(void) {
    SoDirectionalLight * light = new SoDirectionalLight;
    light->ref();
    this->copyLight(light, this->dirLightManip);
    this->getClipboard()->copy(light);
    light->unref();
}

// Edit > Paste: done in pasteDoneCB, before paste() returns.
void
SoFlDirectionalLightEditor::onPaste(void) {
    this->getClipboard()->paste(SoFlDirectionalLightEditor::pasteDoneCB, this);
}

// The first directional light of the pasted data becomes the light; data
// without one is ignored.
void
SoFlDirectionalLightEditor::pasteDoneCB(void * user, SoPathList * pathList) {
    SoFlDirectionalLightEditor * editor = (SoFlDirectionalLightEditor *) user;
    SoSearchAction search;
    search.setType(SoDirectionalLight::getClassTypeId());
    search.setInterest(SoSearchAction::FIRST);
    for (int i = 0; i < pathList->getLength(); i++) {
        search.apply((*pathList)[i]);
        SoPath * found = search.getPath();
        if (found != NULL) {
            found->ref();
            editor->setLight(*(SoDirectionalLight *) ((SoFullPath *) found)->getTail());
            found->unref();
            break;
        }
        search.reset();
    }
    delete pathList;
}

// The window of the color editor was closed: the user closed it (hide it,
// "Color..." shows it again), or it was destroyed and the component is
// stale (rebuilt at the next "Color...").
void
SoFlDirectionalLightEditor::colorEditorClosedCB(void * user, SoFlComponent * component) {
    SoFlDirectionalLightEditor * editor = static_cast<SoFlDirectionalLightEditor *>(user);
    editor->colorEditorVisible = FALSE;
    if (component->getBaseWidget() == NULL) editor->colorEditorClosed = TRUE;
    else component->hide();
}

void
SoFlDirectionalLightEditor::colorEditorCB(void * user, const SbColor * color) {
    SoFlDirectionalLightEditor * editor = (SoFlDirectionalLightEditor *) user;
    if (editor->ignoreCallback) return;
    if (editor->dirLight != NULL) {
        editor->lightSensor->detach();
        editor->dirLight->color.setValue(*color);
        editor->lightSensor->attach(editor->dirLight);
    }
    editor->ignoreCallback = TRUE;
    editor->dirLightManip->color.setValue(*color);
    editor->ignoreCallback = FALSE;
    editor->invokeCallbacks();
}

// The light was changed by someone else: update the local copy.
void
SoFlDirectionalLightEditor::lightSensorCB(void * user, SoSensor *) {
    SoFlDirectionalLightEditor * editor = (SoFlDirectionalLightEditor *) user;
    if (editor->dirLight == NULL || !editor->isVisible()) return;
    editor->ignoreCallback = TRUE;
    editor->copyLight(editor->dirLightManip, editor->dirLight);
    editor->ignoreCallback = FALSE;
    editor->updateLocalComponents();
    editor->invokeCallbacks();
}

// Keep the preview oriented as the camera of the light's scene.
void
SoFlDirectionalLightEditor::cameraSensorCB(void * user, SoSensor *) {
    SoFlDirectionalLightEditor * editor = (SoFlDirectionalLightEditor *) user;
    if (editor->cameraToWatch == NULL) return;
    editor->myCamera->orientation.setValue(editor->cameraToWatch->orientation.getValue());
    editor->myCamera->viewAll(editor->litStuff,
                              SbViewportRegion(DEFAULT_WIDTH, DEFAULT_WIDTH), 2.0f);
}

// The arrow was dragged: update the attached light.
void
SoFlDirectionalLightEditor::dirLightManipCB(void * user, SoDragger *) {
    SoFlDirectionalLightEditor * editor = (SoFlDirectionalLightEditor *) user;
    if (editor->ignoreCallback) return;
    if (editor->dirLight != NULL) {
        editor->lightSensor->detach();
        editor->dirLight->direction.setValue(editor->dirLightManip->direction.getValue());
        editor->lightSensor->attach(editor->dirLight);
    }
    editor->invokeCallbacks();
}

void
SoFlDirectionalLightEditor::visibilityChangeCB(void * user, SbBool visible) {
    SoFlDirectionalLightEditor * editor = (SoFlDirectionalLightEditor *) user;
    if (visible) editor->activate();
    else editor->deactivate();
}

const char *
SoFlDirectionalLightEditor::getDefaultWidgetName(void) const {
    return "SoFlDirectionalLightEditor";
}

const char *
SoFlDirectionalLightEditor::getDefaultTitle(void) const {
    return "Dir Light Editor";
}

const char *
SoFlDirectionalLightEditor::getDefaultIconTitle(void) const {
    return "Dir Light Ed";
}
