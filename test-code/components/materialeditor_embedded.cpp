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

// One window with a viewer and, on its right, a SoFlMaterialEditor embedded
// in a window of the application: every change of the editor shows at once
// on the cube. Uncheck "Continuous" to apply the changes with Accept.
// The cube is turned and its specular color is low: a face in front of the
// headlight with a strong specular color looks white, whatever its diffuse
// color.

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoRotation.h>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/editors/SoFlMaterialEditor.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>

#include <FL/Fl_Flex.H>
#include <FL/Fl_Window.H>

int
main(int argc, char ** argv)
{
  Fl_Window * window = SoFl::init(argc, argv, "Embedded SoFlMaterialEditor")->as_window();

  SoSeparator * root = new SoSeparator;
  root->ref();
  SoMaterial * material = new SoMaterial;
  material->diffuseColor.setValue(0.2f, 0.4f, 0.8f);
  material->specularColor.setValue(0.3f, 0.3f, 0.3f);
  material->shininess = 0.3f;
  SoRotation * turn = new SoRotation;
  turn->rotation.setValue(SbRotation(SbVec3f(1, 1, 0), 0.6f));
  root->addChild(turn);
  root->addChild(material);
  root->addChild(new SoCube);

  // the viewer and the editor each in a window of the same window, in a
  // row: the editor has the width it needs, the viewer takes the rest
  const int width = 1100, height = 450;
  window->size(width, height);
  window->begin();
  Fl_Flex * row = new Fl_Flex(0, 0, width, height, Fl_Flex::ROW);
  row->gap(4);
  Fl_Window * viewerPanel = new Fl_Window(0, 0, 100, 100);
  viewerPanel->end();
  Fl_Window * editorPanel = new Fl_Window(0, 0, 400, 100);
  editorPanel->end();
  row->fixed(editorPanel, 400);
  row->end();
  window->resizable(row);
  window->end();

  SoFlExaminerViewer * viewer = new SoFlExaminerViewer(viewerPanel);
  viewer->setSceneGraph(root);
  viewer->show();

  // parent given, embed TRUE (default): a window inside editorPanel
  SoFlMaterialEditor * editor = new SoFlMaterialEditor(editorPanel);
  editor->attach(material);
  editor->show();

  SoFl::show(window);
  SoFl::mainLoop();

  delete editor;
  delete viewer;
  root->unref();
  return 0;
}
