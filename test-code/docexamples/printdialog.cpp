/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2025-2026, Fabrizio Morciano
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

// SoFlPrintDialog: writes the scene to a file with print(), then shows the
// dialog to print it again (on a printer, or to another file).

#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlPrintDialog.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>
#include <cstdio>

int
main(int, char ** argv)
{
    Fl_Window * window = SoFl::init(argv[0]);

    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);

    // SoOffscreenRenderer renders with the GL of a window on screen
    SoFlExaminerViewer * viewer = new SoFlExaminerViewer(window);
    viewer->setSceneGraph(root);
    viewer->show();
    SoFl::show(window);

    SoFlPrintDialog * dialog = new SoFlPrintDialog;
    dialog->setSceneGraph(root);           // no camera: the dialog adds one
    dialog->setPrintSize(SbVec2f(4.0f, 3.0f));   // inches
    dialog->setResolution(100);            // dots per inch: 400 x 300 pixels
    dialog->setPrintToFile(TRUE);
    dialog->setFileName("cone.png");       // .ps and .eps: PostScript
    if (dialog->print()) printf("cone.png written\n");
    else printf("cone.png not written\n");
    dialog->show();

    SoFl::mainLoop();

    delete dialog;
    delete viewer;
    root->unref();
    return 0;
}
