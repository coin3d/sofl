/*
 *
 *  Copyright (C) 2000 Silicon Graphics, Inc.  All Rights Reserved. 
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  Further, this software is distributed without any warranty that it is
 *  free of the rightful claim of any third person regarding infringement
 *  or the like.  Any license provided herein, whether implied or
 *  otherwise, applies only to this software file.  Patent licenses, if
 *  any, provided herein do not apply to combinations of this program with
 *  other software, or any other product whatsoever.
 * 
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact information: Silicon Graphics, Inc., 1600 Amphitheatre Pkwy,
 *  Mountain View, CA  94043, or:
 * 
 *  http://www.sgi.com 
 * 
 *  For further information regarding this notice, see: 
 * 
 *  http://oss.sgi.com/projects/GenInfo/NoticeExplan/
 *
 */

/*-------------------------------------------------------------
 *  This is an example from the Inventor Mentor,
 *  chapter 16, example 4.
 *
 *  This example builds a render area and Material Editor within
 *  a window supplied by the application. It uses a Motif form
 *  widget to lay both components inside the same window.
 *  It attaches the editor to the material of an object.
 *
 *  SoFl port: the Motif form becomes an Fl_Grid with one row and two
 *  columns (render area 40%, editor 60%). Each component gets its own
 *  cell, a window that the component fills.
 *  dogDish.iv is searched in the current directory (run the example
 *  from test-code/data); without it a sphere is used instead.
 *-----------------------------------------------------------*/

#include <cmath>
#include <cstdio>
#include <FL/Fl_Grid.H>
#include <FL/Fl_Window.H>
#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/editors/SoFlMaterialEditor.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>

// A cell of the form: a window that the component built in it fills
static Fl_Widget *
addCell(Fl_Grid *form, int column)
{
   form->begin();
   Fl_Window *cell = new Fl_Window(0, 0, 100, 100);
   cell->end();
   form->end();
   form->widget(cell, 0, column, 1, 1, FL_GRID_FILL);
   return cell;
}

int
main(int , char **argv)
{
   // Initialize Inventor and FLTK
   Fl_Window * myWindow = SoFl::init(argv[0])->as_window();

   // Build the form to hold both components, laid out in two columns
   // (render area 40%, editor 60%)
   myWindow->size(700, 300);
   myWindow->begin();
   Fl_Grid *myForm = new Fl_Grid(0, 0, 700, 300);
   myForm->layout(1, 2, 0, 0);
   myForm->col_weight(0, 40);
   myForm->col_weight(1, 60);
   myForm->end();
   myWindow->resizable(myForm);
   myWindow->end();

   // Each component gets its own window in the form
   Fl_Widget *renderPanel = addCell(myForm, 0);
   Fl_Widget *editorPanel = addCell(myForm, 1);

   // Build the render area and Material Editor
   SoFlRenderArea *myRenderArea = new SoFlRenderArea(renderPanel);
   SoFlMaterialEditor *myEditor =
            new SoFlMaterialEditor(editorPanel);

   // Create a scene graph
   SoSeparator *root = new SoSeparator;
   SoPerspectiveCamera *myCamera = new SoPerspectiveCamera;
   SoMaterial *myMaterial = new SoMaterial;

   root->ref();
   myCamera->position.setValue(0.212482, -0.881014, 2.5);
   myCamera->heightAngle = M_PI/4;
   root->addChild(myCamera);
   root->addChild(new SoDirectionalLight);
   root->addChild(myMaterial);

   // Read the geometry from a file and add to the scene
   SoInput myInput;
   SoSeparator *geomObject = NULL;
   if (myInput.openFile("dogDish.iv", TRUE))
      geomObject = SoDB::readAll(&myInput);
   if (geomObject == NULL) {
      fprintf(stderr, "dogDish.iv not found: using a sphere.\n");
      geomObject = new SoSeparator;
      geomObject->addChild(new SoSphere);
   }
   root->addChild(geomObject);

   // Make the scene graph visible
   myRenderArea->setSceneGraph(root);

   // Attach the material editor to the material in the scene
   myEditor->attach(myMaterial);

   // Show the main window
   myRenderArea->show();
   myEditor->show();
   SoFl::show(myWindow);

   // Loop forever
   SoFl::mainLoop();

   delete myEditor;
   delete myRenderArea;
   root->unref();
   return 0;
}
