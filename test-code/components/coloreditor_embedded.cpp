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

// One window with a viewer and, on its right, a SoFlColorEditor embedded
// in a window of the application: the editor changes the color of the cube.

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/editors/SoFlColorEditor.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>

#include <FL/Fl_Flex.H>
#include <FL/Fl_Window.H>

int
main(int argc, char ** argv)
{
  Fl_Window * window = SoFl::init(argc, argv, "Embedded SoFlColorEditor")->as_window();

  SoSeparator * root = new SoSeparator;
  root->ref();
  SoMaterial * material = new SoMaterial;
  material->diffuseColor.setValue(0.8f, 0.3f, 0.1f);
  root->addChild(material);
  root->addChild(new SoCube);

  // the viewer and the editor each in a window of the same window, in a
  // row: the editor has the width it needs, the viewer takes the rest
  const int width = 900, height = 450;
  window->size(width, height);
  window->begin();
  Fl_Flex * row = new Fl_Flex(0, 0, width, height, Fl_Flex::ROW);
  row->gap(4);
  Fl_Window * viewerPanel = new Fl_Window(0, 0, 100, 100);
  viewerPanel->end();
  Fl_Window * editorPanel = new Fl_Window(0, 0, 350, 100);
  editorPanel->end();
  row->fixed(editorPanel, 350);
  row->end();
  window->resizable(row);
  window->end();

  SoFlExaminerViewer * viewer = new SoFlExaminerViewer(viewerPanel);
  viewer->setSceneGraph(root);
  viewer->show();

  SoFlColorEditor * editor = new SoFlColorEditor(editorPanel);
  editor->setCurrentSliders(SoFlColorEditor::RGB_HSV);
  editor->setWYSIWYG(TRUE);
  editor->attach(&material->diffuseColor);
  editor->show();

  SoFl::show(window);
  SoFl::mainLoop();

  delete editor;
  delete viewer;
  root->unref();
  return 0;
}
