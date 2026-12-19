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

// Graph editor next to an examiner viewer of the same scene, in one
// window: the fields edited in the graph editor (select a field, type the
// value, press Enter) change the scene at once.
// Usage: grapheditor_viewer [file.iv]
//   without a file: a material ("color": try diffuseColor 1 0 0) and the
//   spinning cubes of the other examples.

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlGraphEditor.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>

#include <Inventor/nodes/SoMaterial.h>

#include <FL/Fl_Tile.H>
#include <FL/Fl_Window.H>

#include "common/get_scene_graph.h"

int
main(int argc, char ** argv)
{
  Fl_Window * window = SoFl::init(argv[0])->as_window();

  SoSeparator * root;
  if (argc > 1) {
    root = get_scene_graph(argc, argv);
    if (!root) return 1;
  } else {
    root = new SoSeparator;
    SoMaterial * material = new SoMaterial;
    material->setName("color");
    root->addChild(material);
    root->addChild(get_scene_graph());
  }
  root->ref();

  // the viewer and the graph editor each in a window of a tile: the
  // border between them can be moved
  const int width = 800, height = 500;
  window->size(width, height);
  window->begin();
  Fl_Tile * tile = new Fl_Tile(0, 0, width, height);
  Fl_Window * viewerpanel = new Fl_Window(0, 0, 450, height);
  viewerpanel->end();
  Fl_Window * editorpanel = new Fl_Window(450, 0, width - 450, height);
  editorpanel->end();
  tile->end();
  window->resizable(tile);
  window->end();

  SoFlExaminerViewer * viewer = new SoFlExaminerViewer(viewerpanel);
  viewer->setSceneGraph(root);

  SoFlGraphEditor * grapheditor = new SoFlGraphEditor(editorpanel);
  grapheditor->setSceneGraph(root);

  viewer->show();
  grapheditor->show();
  SoFl::show(window);

  SoFl::mainLoop();

  delete grapheditor;
  delete viewer;
  root->unref();
  return 0;
}
