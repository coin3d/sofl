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

#ifndef SOFL_SOFLPRINTDIALOG_H
#define SOFL_SOFLPRINTDIALOG_H

// Print dialog for a scene, as SoXtPrintDialog: prints to a printer of the
// system or writes a file (PostScript or an image).

#include <Inventor/Fl/SoFlComponent.h>
#include <Inventor/SbLinear.h>

class SoGLRenderAction;
class SoNode;
class SoPath;
class SoFlPrintDialog;

typedef void SoFlPrintDialogCB(void * userData, SoFlPrintDialog * dialog);

class SOFL_DLL_API SoFlPrintDialog : public SoFlComponent {
  SOFL_OBJECT_HEADER(SoFlPrintDialog, SoFlComponent);

public:
  SoFlPrintDialog(Fl_Window * parent = NULL, const char * name = NULL,
                  SbBool embed = TRUE);
  SoFlPrintDialog(SoGLRenderAction * action, Fl_Window * parent = NULL,
                  const char * name = NULL, SbBool embed = TRUE);
  ~SoFlPrintDialog();

  void setSceneGraph(SoPath * path);
  void setSceneGraph(SoNode * root);
  SoNode * getSceneGraph(void);
  SoPath * getSceneGraphPath(void);

  void setGLRenderAction(const SoGLRenderAction * action);
  SoGLRenderAction * getGLRenderAction(void);

  void setPrintSize(const SbVec2f & inches);
  void setPrintSize(const SbVec2s & pixels);

  void setBeforePrintCallback(SoFlPrintDialogCB * callback, void * userData = NULL);
  void setAfterPrintCallback(SoFlPrintDialogCB * callback, void * userData = NULL);

  // SoFl extensions: what the controls of the dialog set, and print().
  SbVec2f getPrintSize(void) const;
  void setResolution(int dpi);
  int getResolution(void) const;
  void setPrintToFile(SbBool toFile);
  SbBool isPrintToFile(void) const;
  void setFileName(const char * filename);
  const char * getFileName(void) const;
  void setLandscape(SbBool landscape);
  SbBool isLandscape(void) const;
  SbBool print(void);

protected:
  SoFlPrintDialog(Fl_Window * parent, const char * name, SbBool embed,
                  SbBool build);

  Fl_Window * buildWidget(Fl_Window * parent);

  virtual const char * getDefaultWidgetName(void) const;
  virtual const char * getDefaultTitle(void) const;
  virtual const char * getDefaultIconTitle(void) const;

private:
  void constructor(SbBool build);
  class SoFlPrintDialogP * pimpl;
  friend class SoFlPrintDialogP;
};

#endif // !SOFL_SOFLPRINTDIALOG_H
