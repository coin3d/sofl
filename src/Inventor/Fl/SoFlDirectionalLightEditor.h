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

#ifndef SOFL_SOFLDIRECTIONALLIGHTEDITOR_H
#define SOFL_SOFLDIRECTIONALLIGHTEDITOR_H

#include <Inventor/SoPath.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/Fl/SoFlComponent.h>

class SoPath;
class SoSeparator;
class SoCamera;
class SoPerspectiveCamera;
class SoNodeSensor;
class SoSensor;
class SoDragger;
class SoDirectionalLightManip;
class SoCallbackList;
class SoFlClipboard;
class SoFlRenderArea;
class SoFlColorEditor;
class SbColor;
class Fl_Box;
class Fl_Button;
class Fl_Menu_Button;
class SoPathList;
class Fl_Slider;
class Fl_Widget;
class Fl_Widget_Tracker;

// *************************************************************************

typedef void SoFlDirectionalLightEditorCB(
        void * user, const SoDirectionalLight * light);

/*!
  Component to edit a directional light: its direction (dragging the arrow
  in the preview), its intensity (slider) and its color (color editor,
  opened with the "Color..." button).

  The editor works on a local copy of the light: attach() it to a path to
  the light to edit, or use setLight()/getLight() and the light changed
  callbacks. The Edit menu copies the light to the clipboard and pastes
  one from it (SoFlClipboard).
*/
class SOFL_DLL_API SoFlDirectionalLightEditor : public SoFlComponent {

SOFL_OBJECT_HEADER(SoFlDirectionalLightEditor, SoFlComponent);

public:
    SoFlDirectionalLightEditor(
            Fl_Window* parent = NULL,
            const char * const name = NULL,
            SbBool embed = TRUE);
    ~SoFlDirectionalLightEditor();

    void attach(SoPath * pathToLight);
    void detach(void);
    SbBool isAttached(void);

    void setLight(const SoDirectionalLight & light);
    const SoDirectionalLight & getLight(void) const;

    void addLightChangedCallback(
            SoFlDirectionalLightEditorCB * callback, void * user = NULL);
    void removeLightChangedCallback(
            SoFlDirectionalLightEditorCB * callback, void * user = NULL);

    virtual void show(void);
    virtual void hide(void);

protected:
    SoFlDirectionalLightEditor(
            Fl_Window* parent,
            const char * const name,
            SbBool embed,
            SbBool build);

    virtual const char * getDefaultWidgetName(void) const;
    virtual const char * getDefaultTitle(void) const;
    virtual const char * getDefaultIconTitle(void) const;

    SoDirectionalLight * dirLight;
    SoSeparator * root;
    SoSeparator * litStuff;

    SoPerspectiveCamera * myCamera;
    SoCamera * cameraToWatch;

    SoFlColorEditor * colorEditor;
    Fl_Slider * intensitySlider;
    SoFlRenderArea * renderArea;
    SoNodeSensor * lightSensor;
    SoNodeSensor * cameraSensor;
    SoDirectionalLightManip * dirLightManip;
    static char * geomBuffer;
    SbBool ignoreCallback;
    SoCallbackList * callbackList;

    SoFlClipboard * clipboard;

    void copyLight(SoDirectionalLight * dst, const SoDirectionalLight * src);
    void updateLocalComponents(void);

    Fl_Window* buildWidget(Fl_Window* parent);

private:
    friend class SoFlDirectionalLightEditorForm;

    void constructor(SbBool build);
    void activate(void);
    void deactivate(void);
    void invokeCallbacks(void);
    void layout(void);
    void updateIntensityLabel(void);
    void onIntensity(void);
    void onColorButton(void);
    void onCopy(void);
    void onPaste(void);
    SoFlClipboard * getClipboard(void);

    static void visibilityChangeCB(void * user, SbBool visible);
    static void lightSensorCB(void * user, SoSensor * sensor);
    static void cameraSensorCB(void * user, SoSensor * sensor);
    static void dirLightManipCB(void * user, SoDragger * dragger);
    static void colorEditorCB(void * user, const SbColor * color);
    static void colorEditorClosedCB(void * user, SoFlComponent * component);
    static void pasteDoneCB(void * user, SoPathList * pathList);

    class SoFlDirectionalLightEditorForm * form; // the built form (base widget)
    Fl_Widget_Tracker * formTracker; // tells when the application deleted the form
    Fl_Button * colorButton;
    Fl_Menu_Button * editMenu;
    Fl_Box * intensityLabel;
    Fl_Box * intensityValue;
    SbBool colorEditorVisible;
    SbBool colorEditorClosed;
}; // class SoFlDirectionalLightEditor

#endif //SOFL_SOFLDIRECTIONALLIGHTEDITOR_H
