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
 * 2. Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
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
// SoFlPrintDialog: print the scene of a viewer.
//
// Mirror of sowx/test-code/components/printdialog.cpp (reduced from
// SoSceneViewer::print(), beforePrintCallback() and afterPrintCallback()
// of SGI Open Inventor): the before-print callback hides the examiner
// feedback and gives the scene to the dialog, the after-print callback
// restores it.
//
// Check: the dialog prints the scene (or writes it to a file: .ps, .eps
// or an image) at the size of the render area. The scene graph of a
// viewer has no camera: the dialog adds one that shows all the scene.
//

#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlPrintDialog.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>

struct PrintData {
    SoFlExaminerViewer *viewer;
    SoFlPrintDialog *printDialog;
    SbBool feedbackShown;
};

static void
beforePrintCallback(void *uData, SoFlPrintDialog *)
{
    PrintData *pd = (PrintData *) uData;

    // turn the feedback axis off while we print
    pd->feedbackShown = pd->viewer->isFeedbackVisible();
    pd->viewer->setFeedbackVisibility(FALSE);

    // set the scene to print
    pd->printDialog->setSceneGraph(pd->viewer->getSceneGraph());
}

static void
afterPrintCallback(void *uData, SoFlPrintDialog *)
{
    PrintData *pd = (PrintData *) uData;

    // restore the examiner feedback
    pd->viewer->setFeedbackVisibility(pd->feedbackShown);
}

int
main(int argc, char ** argv)
{
    Fl_Window *mainWindow = SoFl::init(argc, argv, "printdialog");
    if (mainWindow == NULL) return 1;   // no display: SoFl::init() failed

    SoSeparator *root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);

    SoFlExaminerViewer *viewer = new SoFlExaminerViewer(mainWindow);
    viewer->setSceneGraph(root);
    viewer->setFeedbackVisibility(TRUE);
    viewer->setTitle("Print dialog");
    viewer->show();

    PrintData pd;
    pd.viewer = viewer;
    pd.feedbackShown = TRUE;
    pd.printDialog = new SoFlPrintDialog;
    pd.printDialog->setTitle("SceneViewer Printing");
    pd.printDialog->setBeforePrintCallback(beforePrintCallback, &pd);
    pd.printDialog->setAfterPrintCallback(afterPrintCallback, &pd);

    // Send the render area size to the print dialog
    pd.printDialog->setPrintSize(viewer->getSize());
    pd.printDialog->show();

    SoFl::show(mainWindow);
    SoFl::mainLoop();

    delete pd.printDialog;
    delete viewer;
    root->unref();
    return 0;
}
