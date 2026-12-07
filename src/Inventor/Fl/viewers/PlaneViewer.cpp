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

#include "Inventor/Fl/viewers/SoFlPlaneViewer.h"
#include "Inventor/Fl/viewers/SoFlPlaneViewerP.h"
#include "Inventor/Fl/common/pixmaps/ortho.xpm"
#include "Inventor/Fl/common/pixmaps/perspective.xpm"
#include "Inventor/Fl/common/pixmaps/x.xpm"
#include "Inventor/Fl/common/pixmaps/y.xpm"
#include "Inventor/Fl/common/pixmaps/z.xpm"
#include "Inventor/nodes/SoOrthographicCamera.h"
#include "Inventor/nodes/SoPerspectiveCamera.h"

#include "sofldefs.h"
#include "ButtonIndexValues.h"

#include <FL/Fl_Pixmap.H>
#include <cstring>
#include <initializer_list>

#define PUBLIC(o) (o->pub)
#define PRIVATE(o) (o->pimpl)

namespace {
    void onXClicked(Fl_Widget *, void *data) {
        static_cast<SoFlPlaneViewerP *>(data)->xClicked(0);
    }
    void onYClicked(Fl_Widget *, void *data) {
        static_cast<SoFlPlaneViewerP *>(data)->yClicked(0);
    }
    void onZClicked(Fl_Widget *, void *data) {
        static_cast<SoFlPlaneViewerP *>(data)->zClicked(0);
    }
    void onCameraClicked(Fl_Widget *, void *data) {
        static_cast<SoFlPlaneViewerP *>(data)->cameraToggleClicked(0);
    }

    Fl_Button *
    makeButton(Fl_Image * image, Fl_Callback * cb, void * data, const char * tooltip) {
        auto * button = new Fl_Button(0, 0, XPM_BUTTON_SIZE, XPM_BUTTON_SIZE);
        button->image(image);
        button->callback(cb, data);
        button->tooltip(tooltip);
        button->clear_visible_focus();
        return button;
    }
}

Fl_Window*
SoFlPlaneViewer::buildWidget(Fl_Window* parent) {
    return inherited::buildWidget(parent);
}

void
SoFlPlaneViewer::createViewerButtons(Fl_Window* parent,
                                     SbPList * buttons) {
    inherited::createViewerButtons(parent, buttons);

    // add X, Y, Z viewpoint buttons
    PRIVATE(this)->buttons.x = makeButton(PRIVATE(this)->pixmaps.x, onXClicked,
                                          PRIVATE(this), "View along X");
    buttons->append(PRIVATE(this)->buttons.x);
    PRIVATE(this)->buttons.y = makeButton(PRIVATE(this)->pixmaps.y, onYClicked,
                                          PRIVATE(this), "View along Y");
    buttons->append(PRIVATE(this)->buttons.y);
    PRIVATE(this)->buttons.z = makeButton(PRIVATE(this)->pixmaps.z, onZClicked,
                                          PRIVATE(this), "View along Z");
    buttons->append(PRIVATE(this)->buttons.z);

    // add camera toggle button
    Fl_Image * pixmap = PRIVATE(this)->pixmaps.perspective;
    SoType t = this->getCameraType();
    if (t.isDerivedFrom(SoOrthographicCamera::getClassTypeId()))
        pixmap = PRIVATE(this)->pixmaps.orthogonal;
    PRIVATE(this)->buttons.camera = makeButton(pixmap, onCameraClicked,
                                               PRIVATE(this), "Camera type");
    buttons->append(PRIVATE(this)->buttons.camera);
}

void
SoFlPlaneViewer::setCamera( SoCamera* camera) {
    if (camera) {
        SoType type = camera->getTypeId();
        SbBool orthogonal =
                type.isDerivedFrom(SoOrthographicCamera::getClassTypeId());
        const char * oldLabel = this->getRightWheelString();
        if (oldLabel) {
            if (orthogonal) {
                if (strcmp("Dolly",oldLabel) == 0)
                    this->setRightWheelString("Zoom");
            }
            else if (strcmp("Zoom",oldLabel) == 0)
                this->setRightWheelString("Dolly");
        }
        if (PRIVATE(this)->buttons.camera) {
            PRIVATE(this)->buttons.camera->image(orthogonal ?
                                                 PRIVATE(this)->pixmaps.orthogonal :
                                                 PRIVATE(this)->pixmaps.perspective);
            PRIVATE(this)->buttons.camera->redraw();
        }
    }
    inherited::setCamera(camera);
}


SoFlPlaneViewerP::SoFlPlaneViewerP(SoFlPlaneViewer *v)
        : SoGuiPlaneViewerP(v)
{
    this->pixmaps.orthogonal = new Fl_Pixmap(const_cast<char**>(ortho_xpm));
    this->pixmaps.perspective = new Fl_Pixmap(const_cast<char**>(perspective_xpm));
    this->pixmaps.x = new Fl_Pixmap(const_cast<char**>(x_xpm));
    this->pixmaps.y = new Fl_Pixmap(const_cast<char**>(y_xpm));
    this->pixmaps.z = new Fl_Pixmap(const_cast<char**>(z_xpm));
}

SoFlPlaneViewerP::~SoFlPlaneViewerP()
{
    // The buttons belong to the viewer container: just stop using the
    // images before deleting them.
    for (Fl_Button * b : {this->buttons.x, this->buttons.y, this->buttons.z, this->buttons.camera})
        if (b) b->image(nullptr);
    delete this->pixmaps.orthogonal;
    delete this->pixmaps.perspective;
    delete this->pixmaps.x;
    delete this->pixmaps.y;
    delete this->pixmaps.z;
}

void SoFlPlaneViewerP::constructor(SbBool buildnow) {
    this->commonConstructor(); // init generic stuff

    PUBLIC(this)->setClassName("SoFlPlaneViewer");
    PUBLIC(this)->setLeftWheelString("transY");
    PUBLIC(this)->setBottomWheelString("transX");

    if (!buildnow) return;

    Fl_Window * viewer = PUBLIC(this)->buildWidget(PUBLIC(this)->getParentWidget());
    PUBLIC(this)->setBaseWidget(viewer);
    // Default size of a top-level plane viewer (extra buttons -> more
    // height); an embedded viewer fills its parent.
    if (PUBLIC(this)->isTopLevelShell())
        PUBLIC(this)->setSize(SbVec2s(550, 490));
}

void SoFlPlaneViewerP::xClicked(int) {
    this->viewPlaneX();
}

void SoFlPlaneViewerP::yClicked(int) {
    this->viewPlaneY();
}

void SoFlPlaneViewerP::zClicked(int) {
    this->viewPlaneZ();
}

void SoFlPlaneViewerP::cameraToggleClicked(int) {
    PUBLIC(this)->toggleCameraType();
}

#undef PUBLIC
#undef PRIVATE
