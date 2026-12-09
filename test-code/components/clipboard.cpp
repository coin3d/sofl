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

//
// SoFlClipboard: copy and paste of 3D data.
//
// Reduced from the Edit menu of SoSceneViewer (SV_EDIT_COPY,
// SV_EDIT_CUT, SV_EDIT_PASTE and pasteDoneCB in
// apps/demos/SceneViewer/SoSceneViewer.c++ of SGI Open Inventor).
// Click an object to select it, then:
//   c  copy the selection to the clipboard
//   x  cut the selection
//   v  paste: the pasted objects are added to the scene, moved by 3 on x
//
// The SGI API takes the X event time (copy(..., Time), paste(Time, ...));
// with FLTK it is not needed either: SoFlClipboard has copy(SoPathList *)
// and paste(callback, userData).
//
// Check: copy and paste in the same program, and paste in a second
// instance of the program (or in a text editor: the text is Inventor).
//

#include <cstdio>
#include <Inventor/SoPath.h>
#include <Inventor/lists/SoPathList.h>
#include <Inventor/actions/SoBoxHighlightRenderAction.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoEventCallback.h>
#include <Inventor/nodes/SoSelection.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/Fl/SoFl.h>
#include <FL/Fl_Window.H>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/Fl/SoFlClipboard.h>

struct AppData {
    SoSelection *selection;
    SoFlClipboard *clipboard;
};

// Called when the paste has completed: add the pasted data to the scene
static void
pasteDoneCB(void *userData, SoPathList *pathList)
{
    AppData *app = (AppData *) userData;
    for (int i = 0; i < pathList->getLength(); i++) {
        SoSeparator *sep = new SoSeparator;
        SoTranslation *t = new SoTranslation;
        t->translation.setValue(3, 0, 0);
        sep->addChild(t);
        sep->addChild((*pathList)[i]->getTail());
        app->selection->addChild(sep);
    }
    delete pathList;
}

static void
destroySelectedObjects(SoSelection *selection)
{
    // copy the list: removing children changes the selection
    SoPathList paths(*selection->getList());
    selection->deselectAll();
    for (int i = 0; i < paths.getLength(); i++) {
        SoPath *p = paths[i];
        if (p->getLength() < 2) continue;
        SoGroup *parent = (SoGroup *) p->getNodeFromTail(1);
        parent->removeChild(p->getTail());
    }
}

static void
keyCB(void *userData, SoEventCallback *cb)
{
    AppData *app = (AppData *) userData;
    const SoEvent *event = cb->getEvent();

    if (SO_KEY_PRESS_EVENT(event, C)) {
        app->clipboard->copy((SoPathList *) app->selection->getList());
        cb->setHandled();
    }
    else if (SO_KEY_PRESS_EVENT(event, X)) {
        app->clipboard->copy((SoPathList *) app->selection->getList());
        destroySelectedObjects(app->selection);
        cb->setHandled();
    }
    else if (SO_KEY_PRESS_EVENT(event, V)) {
        app->clipboard->paste(pasteDoneCB, app);
        cb->setHandled();
    }
}

int
main(int argc, char *argv[])
{
    Fl_Window *mainWindow = SoFl::init(argc, argv, "SoFlClipboard");
    if (mainWindow == NULL) return 1;   // no display: SoFl::init() failed

    SoSeparator *root = new SoSeparator;
    root->ref();
    SoEventCallback *keys = new SoEventCallback;
    root->addChild(keys);

    SoSelection *selection = new SoSelection;
    root->addChild(selection);
    SoSeparator *left = new SoSeparator;
    SoTranslation *t = new SoTranslation;
    t->translation.setValue(-2, 0, 0);
    left->addChild(t);
    left->addChild(new SoCube);
    selection->addChild(left);
    selection->addChild(new SoCone);

    SoFlExaminerViewer *viewer = new SoFlExaminerViewer(mainWindow);
    SoBoxHighlightRenderAction *highlight = new SoBoxHighlightRenderAction;
    viewer->setGLRenderAction(highlight);
    viewer->redrawOnSelectionChange(selection);
    viewer->setSceneGraph(root);
    viewer->setViewing(FALSE); // pick mode: clicks select objects
    viewer->setTitle("Clipboard: c copy, x cut, v paste");
    viewer->show();

    // clipboard is for copy/paste of 3d data.
    AppData app;
    app.selection = selection;
    app.clipboard = new SoFlClipboard(viewer->getWidget());
    keys->addEventCallback(SoKeyboardEvent::getClassTypeId(), keyCB, &app);

    printf("Click an object, then c (copy), x (cut), v (paste).\n");

    SoFl::show(mainWindow);
    SoFl::mainLoop();

    delete app.clipboard;
    delete viewer;
    delete highlight;
    root->unref();
    return 0;
}
