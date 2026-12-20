/**************************************************************************\
 * Copyright (c) Kongsberg Oil & Gas Technologies AS
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 * 
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * 
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 * 
 * Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/

/*
  This is just a simple test application to check that we can have
  SoFlComponent derived objects within other widgets.

  It also demonstrates having multiple views on a scene from multiple
  SoFlRenderArea instances.

  Note that this example doesn't work correctly with SoFl + TGS'
  Inventor for some reason. Looks like a TGS' Inventor bug to me. See
  also Bugzilla #20.

  mortene@sim.no
*/

/***********************************************************************/

// Three render areas showing the same animated scene from different
// directions, laid out with an Fl_Grid: one tall view on the left and
// two stacked views on the right.
// Usage: tripleview [file.iv]

#include <cmath>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoGroup.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoRotation.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/sensors/SoTimerSensor.h>

#include <FL/Fl.H>
#include <FL/Fl_Grid.H>
#include <FL/Fl_Window.H>

#include "common/get_scene_graph.h"

// Rotates the scene according to the current time.
static void
timer_callback(void * data, SoSensor *)
{
    static const SbTime start = SbTime::getTimeOfDay();
    const double t = (SbTime::getTimeOfDay() - start).getValue();

    SbRotation rotx(SbVec3f(1, 0, 0), float(0.5 * t));
    SbRotation roty(SbVec3f(0, 1, 0), float(t));
    SbRotation rotz(SbVec3f(0, 0, 1), float(1.5 * t));
    static_cast<SoRotation *>(data)->rotation.setValue(rotx * roty * rotz);
}

// Creates a render area in a new cell of the grid, showing the common
// scene through a camera with the given orientation.
static SoFlRenderArea *
add_view(Fl_Grid * grid, int row, int col, int rowspan,
         SoGroup * common, SbRotation cameraorientation)
{
    // Each render area gets its own container window, so that it fills
    // its grid cell.
    grid->begin();
    Fl_Window * cell = new Fl_Window(0, 0, 100, 100);
    cell->end();
    grid->end();
    grid->widget(cell, row, col, rowspan, 1, FL_GRID_FILL);

    SoSeparator * root = new SoSeparator;
    SoPerspectiveCamera * camera = new SoPerspectiveCamera;
    camera->orientation = cameraorientation;
    root->addChild(camera);
    root->addChild(common);

    SoFlRenderArea * area = new SoFlRenderArea(cell);
    area->setSceneGraph(root);
    camera->viewAll(root, area->getViewportRegion());
    area->show();
    return area;
}

static SoGroup *
build_default_scene()
{
    SoGroup * group = new SoGroup;

    SoMaterial * mat = new SoMaterial;
    mat->diffuseColor.setValue(1, 1, 0);
    group->addChild(mat);
    group->addChild(new SoCube);

    mat = new SoMaterial;
    mat->diffuseColor.setValue(0, 0, 1);
    group->addChild(mat);

    SoTranslation * trans = new SoTranslation;
    trans->translation.setValue(0, 0, 1);
    group->addChild(trans);

    SoSphere * sphere = new SoSphere;
    sphere->radius = 0.5;
    group->addChild(sphere);
    return group;
}

int
main(int argc, char ** argv)
{
    Fl_Window * window = SoFl::init(argv[0])->as_window();
    window->size(600, 400);
    window->begin();
    Fl_Grid * grid = new Fl_Grid(0, 0, 600, 400);
    grid->layout(2, 2, 5, 5);
    grid->end();
    window->resizable(grid);
    window->end();

    // The part of the scene graph shared by the three views.
    SoGroup * commonroot = new SoGroup;
    commonroot->ref();
    SoDirectionalLight * light = new SoDirectionalLight;
    light->direction.setValue(-0.5f, -0.5f, -0.8f);
    commonroot->addChild(light);
    SoRotation * scenerotate = new SoRotation;
    commonroot->addChild(scenerotate);

    if (argc > 1) {
        SoSeparator * fileroot = get_scene_graph(argc, argv);
        if (!fileroot) return 1;
        commonroot->addChild(fileroot);
    }
    else {
        commonroot->addChild(build_default_scene());
    }

    SoFlRenderArea * views[3];
    views[0] = add_view(grid, 0, 0, 2, commonroot,
                        SbRotation(SbVec3f(0, 0, 1), 0));
    views[1] = add_view(grid, 0, 1, 1, commonroot,
                        SbRotation(SbVec3f(0, 1, 0), float(M_PI / 2.0)));
    views[2] = add_view(grid, 1, 1, 1, commonroot,
                        SbRotation(SbVec3f(1, 0, 0), float(-M_PI / 2.0)));

    // A simple animation.
    SoTimerSensor ts(timer_callback, scenerotate);
    ts.setInterval(0.02f); // at most 50 fps
    ts.schedule();

    SoFl::show(window);
    SoFl::mainLoop();

    ts.unschedule();
    for (SoFlRenderArea * v : views) delete v;
    commonroot->unref();
    return 0;
}
