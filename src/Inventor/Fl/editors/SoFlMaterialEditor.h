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

#ifndef SOFL_MATERIALEDITOR_H
#define SOFL_MATERIALEDITOR_H

// Native FLTK material editor. It replaces the editor generated from sogui
// (common/editors/SoGuiMaterialEditor.h.in), a render area that drew its
// sliders with Coin: src/CMakeLists.txt removes the generated files and
// builds and installs these.

#include <Inventor/Fl/SoFlComponent.h>
#include <Inventor/Fl/nodes/SoGuiMaterialEditor.h>

class SoMaterial;
class SoVRMLMaterial;

typedef void SoFlMaterialEditorCB(void * userdata, const SoMaterial * material);

/*!
  Component to edit a material, with the API of SoXtMaterialEditor. It can
  live in its own window (no parent, or embed FALSE) or be embedded in a
  window of the application (parent given and embed TRUE).
*/
class SOFL_DLL_API SoFlMaterialEditor : public SoFlComponent {
  SOFL_OBJECT_HEADER(SoFlMaterialEditor, SoFlComponent);

public:
  SoFlMaterialEditor(Fl_Window * parent = NULL, const char * name = NULL,
                     SbBool embed = TRUE);
  ~SoFlMaterialEditor(void);

  enum UpdateFrequency {
    CONTINUOUS = SoGuiMaterialEditor::CONTINUOUS,
    AFTER_ACCEPT = SoGuiMaterialEditor::AFTER_ACCEPT
  };

  void attach(SoMaterial * material, int index = 0);
  void attach(SoVRMLMaterial * material);
  void detach(void);
  SbBool isAttached(void);

  void addMaterialChangedCallback(SoFlMaterialEditorCB * callback,
                                  void * closure = NULL);
  void removeMaterialChangedCallback(SoFlMaterialEditorCB * callback,
                                     void * closure = NULL);

  void setUpdateFrequency(SoFlMaterialEditor::UpdateFrequency frequency);
  SoFlMaterialEditor::UpdateFrequency getUpdateFrequency(void) const;

  void setMaterial(const SoMaterial & material);
  void setMaterial(const SoVRMLMaterial & material);
  const SoMaterial & getMaterial(void) const;
  SbBool isAttachedVRML(void);

  // A node that follows the editor (update frequency and index), created
  // at the first call.
  SoGuiMaterialEditor * getEditor(void) const;

protected:
  SoFlMaterialEditor(Fl_Window * parent, const char * const name,
                     SbBool embed, SbBool build);

  Fl_Window * buildWidget(Fl_Window * parent);

  virtual const char * getDefaultWidgetName(void) const;
  virtual const char * getDefaultTitle(void) const;
  virtual const char * getDefaultIconTitle(void) const;

private:
  void constructor(SbBool build);
  class SoFlMaterialEditorP * pimpl;
  friend class SoFlMaterialEditorP;
};

#endif // !SOFL_MATERIALEDITOR_H
