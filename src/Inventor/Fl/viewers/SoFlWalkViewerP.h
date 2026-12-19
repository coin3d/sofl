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
#ifndef SOFL_SOFLWALKVIEWERP_H
#define SOFL_SOFLWALKVIEWERP_H

#ifndef SOFL_INTERNAL
#error this is a private header file
#endif

#include <Inventor/SbBasic.h>
#include <Inventor/SbLinear.h>
#include <Inventor/SbTime.h>
#include "Inventor/Fl/viewers/WheelFunctions.h"

class SoFlWalkViewer;
class SoCamera;

// The FLTK private implementation of SoFlWalkViewer: the walk state
// machine and the extra "Height" thumb wheel of the left trim.
class SoFlWalkViewerP {
public:
    explicit SoFlWalkViewerP(SoFlWalkViewer * api);
    ~SoFlWalkViewerP();
    // Callbacks of the "Height" wheel, in the SoFlFullViewerP idiom
    // (stored as the thumbwheel user data, see WheelFunctions.h).
    WheelFunctions heightWheelFunctions;

    enum Mode { IDLE, WALKING, PANNING, TILTING, WAITING_FOR_SEEK, WAITING_FOR_UP_PICK };

    SoFlWalkViewer * api;
    Mode mode;
    // positions in normalized window coordinates (0..1, y up)
    SbVec2f anchor;
    SbVec2f mouse;
    SbVec2f last;
    SbTime lastStep;
    float sceneSize;

    // The extra "Height" thumb wheel above the "Tilt" wheel of the left
    // trim (an SoFlThumbWheel); null until buildLeftTrim() runs.
    Fl_Window * heightWheel;
    float heightWheelVal;

    void setMode(Mode mode);
    void updateCursor(void);
    void updateSceneSize(void);
    SbVec2f normalized(const SbVec2s & position) const;
    SbVec3f walkDirection(const SoCamera * camera) const;

    void startWalking(void);
    void walk(double dt);
    void pan(const SbVec2f & delta);
    void tilt(const SbVec2f & delta);
    void moveUp(float delta);
    void dolly(float delta);
    void stop(void);
};

#endif // SOFL_SOFLWALKVIEWERP_H
