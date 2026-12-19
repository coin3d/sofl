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


/*!
  \class SoFlWalkViewer Inventor/Fl/viewers/SoFlWalkViewer.h
  \brief The SoFlWalkViewer class is a viewer that walks through the
  scene, as SoXtWalkViewer of SGI Open Inventor.
  \ingroup components viewers

  The camera moves on the plane perpendicular to the up direction (by
  default +Y, see SoFlConstrainedViewer::setUpDirection()): the eye height
  changes only with the "Height" wheel, the middle mouse button or a seek.

  Mouse and keys, in viewing mode:
  - left button: walk. Keep the button pressed and move the mouse away
    from the point where it was pressed: up and down set the speed forward
    and backward, left and right the speed of the turn. The farther, the
    faster; release the button to stop.
  - middle button, or Ctrl + left button: translate the eye left, right,
    up and down (the scene follows the mouse).
  - Ctrl + middle button: tilt the view up and down, turn left and right.
  - right button: the popup menu.
  - S, then a click: seek to the clicked point (SoFlViewer).
  - U, then a click: the up direction becomes the normal of the clicked
    surface (SoFlConstrainedViewer::findUpDirection()).

  Thumb wheels: "Tilt" (left), "Rotate" (bottom), "Dolly" (right, walks
  forward and backward) and "Height" (above Tilt, moves the eye along the
  up direction). The speeds follow the size of the scene.


  Here is a simple, self-contained example (test-code/docexamples/walkviewer.cpp):

  \code
  // SoFlWalkViewer: walk among the columns of a courtyard. Keep the left
  // button pressed and move the mouse up and down to walk, left and right to
  // turn; the "Height" wheel moves the eye up and down.

  #include <Inventor/Fl/SoFl.h>
  #include <Inventor/Fl/viewers/SoFlWalkViewer.h>
  #include <Inventor/nodes/SoCube.h>
  #include <Inventor/nodes/SoCylinder.h>
  #include <Inventor/nodes/SoMaterial.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <Inventor/nodes/SoTranslation.h>

  int
  main(int, char ** argv)
  {
      Fl_Window * window = SoFl::init(argv[0]);

      SoSeparator * root = new SoSeparator;
      root->ref();
      // the floor, at y = 0
      SoSeparator * floor = new SoSeparator;
      SoTranslation * down = new SoTranslation;
      down->translation.setValue(0.0f, -0.05f, 0.0f);
      SoCube * slab = new SoCube;
      slab->width = 20.0f;
      slab->height = 0.1f;
      slab->depth = 20.0f;
      floor->addChild(down);
      floor->addChild(slab);
      root->addChild(floor);
      // two rows of columns, 3 high
      SoMaterial * stone = new SoMaterial;
      stone->diffuseColor.setValue(0.8f, 0.7f, 0.5f);
      root->addChild(stone);
      for (int i = 0; i < 8; i++) {
          SoSeparator * column = new SoSeparator;
          SoTranslation * place = new SoTranslation;
          place->translation.setValue(i % 2 ? 3.0f : -3.0f, 1.5f, -8.0f + 2.0f * (i / 2) * 2.0f);
          SoCylinder * shaft = new SoCylinder;
          shaft->radius = 0.3f;
          shaft->height = 3.0f;
          column->addChild(place);
          column->addChild(shaft);
          root->addChild(column);
      }

      SoFlWalkViewer * viewer = new SoFlWalkViewer(window);
      viewer->setSceneGraph(root);
      viewer->setTitle("Walk Viewer");
      viewer->show();
      SoFl::show(window);

      SoFl::mainLoop();

      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoFlFlyViewer, SoFlConstrainedViewer
*/

#include "Inventor/Fl/viewers/SoFlWalkViewer.h"
#include "Inventor/Fl/viewers/SoFlWalkViewerP.h"
#include "Inventor/Fl/widgets/SoFlThumbWheel.h"
#include "Inventor/Fl/viewers/WheelFunctions.h"
#include "Inventor/Fl/SoFlCursor.h"
#include "Inventor/Fl/SoFlInternal.h"

#include "sofldefs.h"

#include <Inventor/SbLinear.h>
#include <Inventor/SbTime.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/events/SoLocation2Event.h>
#include <Inventor/events/SoMouseButtonEvent.h>
#include <Inventor/nodes/SoCamera.h>

#include <FL/Fl_Window.H>

#include <cmath>

// *************************************************************************

namespace {

    // walking: fractions of the size of the scene per second, for the
    // mouse at half a window from the anchor
    const float WALK_SPEED = 0.2f;
    // turning: radians per second, same distance
    const float TURN_SPEED = float(M_PI) / 2.0f;
    // the thumb wheels: fraction of the size of the scene per unit
    const float WHEEL_SPEED = 0.25f;

} // namespace

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

// *************************************************************************

SoFlWalkViewerP::SoFlWalkViewerP(SoFlWalkViewer * api)
        : api(api), mode(IDLE), anchor(0.5f, 0.5f), mouse(0.5f, 0.5f),
          last(0.5f, 0.5f), sceneSize(1.0f), heightWheel(NULL),
          heightWheelVal(0.0f) {
}

SoFlWalkViewerP::~SoFlWalkViewerP(void) {
}

void
SoFlWalkViewerP::setMode(Mode newmode) {
    const Mode old = this->mode;
    if (old == newmode) return;
    const bool wasMoving = (old == WALKING || old == PANNING || old == TILTING);
    const bool moving = (newmode == WALKING || newmode == PANNING || newmode == TILTING);
    this->mode = newmode;
    if (moving && !wasMoving) PUBLIC(this)->interactiveCountInc();
    if (!moving && wasMoving) PUBLIC(this)->interactiveCountDec();
    this->updateCursor();
}

// Cursor feedback of the mode: FLTK cursors mapped through SoFlCursor,
// as done by the other sofl viewers.
void
SoFlWalkViewerP::updateCursor(void) {
    if (!PUBLIC(this)->getGLWidget()) return;
    if (!PUBLIC(this)->isCursorEnabled()) {
        PUBLIC(this)->setComponentCursor(SoFlCursor::getBlankCursor());
        return;
    }
    switch (this->mode) {
        case WALKING:
        case WAITING_FOR_SEEK:
            PUBLIC(this)->setComponentCursor(SoFlCursor(SoFlCursor::CROSSHAIR));
            break;
        case PANNING:
            PUBLIC(this)->setComponentCursor(SoFlCursor::getPanCursor());
            break;
        case TILTING:
            PUBLIC(this)->setComponentCursor(SoFlCursor::getRotateCursor());
            break;
        case WAITING_FOR_UP_PICK:
            PUBLIC(this)->setComponentCursor(SoFlCursor(SoFlCursor::UPARROW));
            break;
        case IDLE:
        default:
            PUBLIC(this)->setComponentCursor(SoFlCursor(SoFlCursor::DEFAULT));
            break;
    }
}

// The speeds follow the size of the scene: the diagonal of its bounding box.
void
SoFlWalkViewerP::updateSceneSize(void) {
    this->sceneSize = 1.0f;
    SoNode * root = PUBLIC(this)->getSceneGraph();
    if (root == NULL) return;
    SoGetBoundingBoxAction action(PUBLIC(this)->getViewportRegion());
    action.apply(root);
    const SbBox3f box = action.getBoundingBox();
    if (box.isEmpty()) return;
    const float size = (box.getMax() - box.getMin()).length();
    if (size > 0.0f) this->sceneSize = size;
}

SbVec2f
SoFlWalkViewerP::normalized(const SbVec2s & position) const {
    const SbVec2s size = PUBLIC(this)->getGLSize();
    return SbVec2f(size[0] > 0 ? float(position[0]) / size[0] : 0.5f,
                   size[1] > 0 ? float(position[1]) / size[1] : 0.5f);
}

// The direction of the camera on the walk plane (perpendicular to the up
// direction). Looking straight up or down: the "up" of the camera.
SbVec3f
SoFlWalkViewerP::walkDirection(const SoCamera * camera) const {
    const SbVec3f up = PUBLIC(this)->getUpDirection();
    SbVec3f dir;
    camera->orientation.getValue().multVec(SbVec3f(0, 0, -1), dir);
    SbVec3f flat = dir - up * dir.dot(up);
    if (flat.length() < 1e-4f) {
        camera->orientation.getValue().multVec(SbVec3f(0, dir.dot(up) > 0 ? -1.0f : 1.0f, 0), dir);
        flat = dir - up * dir.dot(up);
    }
    if (flat.length() > 0.0f) flat.normalize();
    return flat;
}

void
SoFlWalkViewerP::startWalking(void) {
    this->updateSceneSize();
    this->lastStep = SbTime::getTimeOfDay();
    this->setMode(WALKING);
    PUBLIC(this)->scheduleRedraw();
}

// One step of the walk, dt seconds after the previous one.
void
SoFlWalkViewerP::walk(double dt) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL || dt <= 0.0) return;
    if (dt > 0.25) dt = 0.25;   // after a pause: no jump
    // half a window from the anchor: full speed
    const float forward = (this->mouse[1] - this->anchor[1]) * 2.0f;
    const float turn = (this->mouse[0] - this->anchor[0]) * 2.0f;
    if (turn != 0.0f) {
        camera->orientation = camera->orientation.getValue() *
            SbRotation(PUBLIC(this)->getUpDirection(), -turn * TURN_SPEED * float(dt));
    }
    if (forward != 0.0f) {
        camera->position = camera->position.getValue() +
            this->walkDirection(camera) * (forward * WALK_SPEED * this->sceneSize * float(dt));
    }
}

// Middle button: the scene follows the mouse, on the plane of the screen
// made of the up direction and of the side direction.
void
SoFlWalkViewerP::pan(const SbVec2f & delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    const float aspect = PUBLIC(this)->getGLAspectRatio();
    const SbViewVolume volume = camera->getViewVolume(aspect);
    SbVec3f dir;
    camera->orientation.getValue().multVec(SbVec3f(0, 0, -1), dir);
    const SbVec3f focal = camera->position.getValue() + dir * camera->focalDistance.getValue();
    // world size of the height of the window at the focal point
    const float height = volume.getWorldToScreenScale(focal, 1.0f);
    const SbVec3f up = PUBLIC(this)->getUpDirection();
    SbVec3f side = this->walkDirection(camera).cross(up);
    if (side.length() > 0.0f) side.normalize();
    camera->position = camera->position.getValue() -
        side * (delta[0] * height * aspect) - up * (delta[1] * height);
}

// Ctrl + middle button: look up and down, turn left and right.
void
SoFlWalkViewerP::tilt(const SbVec2f & delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    PUBLIC(this)->tiltCamera(-delta[1] * float(M_PI));
    camera->orientation = camera->orientation.getValue() *
        SbRotation(PUBLIC(this)->getUpDirection(), -delta[0] * float(M_PI));
}

void
SoFlWalkViewerP::moveUp(float delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    camera->position = camera->position.getValue() +
        PUBLIC(this)->getUpDirection() * (delta * WHEEL_SPEED * this->sceneSize);
}

void
SoFlWalkViewerP::dolly(float delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    camera->position = camera->position.getValue() +
        this->walkDirection(camera) * (delta * WHEEL_SPEED * this->sceneSize);
}

void
SoFlWalkViewerP::stop(void) {
    if (this->mode == WALKING || this->mode == PANNING || this->mode == TILTING)
        this->setMode(IDLE);
}

// *************************************************************************

SOFL_OBJECT_SOURCE(SoFlWalkViewer);

// *************************************************************************

/*!
  Public constructor.
*/
SoFlWalkViewer::SoFlWalkViewer(Fl_Window* parent, const char * name, SbBool embed,
                               SoFlFullViewer::BuildFlag flag, SoFlViewer::Type type)
        : inherited(parent, name, embed, flag, type, FALSE) {
    this->constructor(TRUE);
}

/*!
  Protected constructor, for the viewers derived from SoFlWalkViewer.
*/
SoFlWalkViewer::SoFlWalkViewer(Fl_Window* parent, const char * const name, SbBool embed,
                               SoFlFullViewer::BuildFlag flag, SoFlViewer::Type type,
                               SbBool build)
        : inherited(parent, name, embed, flag, type, FALSE) {
    this->constructor(build);
}

/*!
  Common code of the constructors.
*/
void
SoFlWalkViewer::constructor(SbBool build) {
    PRIVATE(this) = new SoFlWalkViewerP(this);
    this->setClassName("SoFlWalkViewer");
    this->setPopupMenuString("Walk Viewer");
    if (build) {
        Fl_Window* viewer = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(viewer);
        // Default size of a top-level walk viewer; an embedded viewer fills
        // its parent.
        if (this->isTopLevelShell())
            this->setSize(SbVec2s(600, 480));
    }
}

/*!
  Destructor.
*/
SoFlWalkViewer::~SoFlWalkViewer() {
    // The wheel belongs to the container of the viewer, which may outlive
    // it; without base widget the application deleted it with its window.
    if (this->getBaseWidget() != nullptr)
        PRIVATE(this)->heightWheelFunctions.disconnect(PRIVATE(this)->heightWheel);
    delete PRIVATE(this);
}

// Documented in superclass.
void
SoFlWalkViewer::setViewing(SbBool enable) {
    if (!enable) PRIVATE(this)->stop();
    inherited::setViewing(enable);
}

// Documented in superclass.
void
SoFlWalkViewer::setCamera(SoCamera * camera) {
    PRIVATE(this)->stop();
    inherited::setCamera(camera);
}

// Documented in superclass.
void
SoFlWalkViewer::setCursorEnabled(SbBool enable) {
    inherited::setCursorEnabled(enable);
    PRIVATE(this)->updateCursor();
}

// Documented in superclass.
void
SoFlWalkViewer::setCameraType(SoType type) {
    PRIVATE(this)->stop();
    inherited::setCameraType(type);
}

// Documented in superclass.
void
SoFlWalkViewer::viewAll(void) {
    PRIVATE(this)->stop();
    inherited::viewAll();
}

// Documented in superclass.
void
SoFlWalkViewer::resetToHomePosition(void) {
    PRIVATE(this)->stop();
    inherited::resetToHomePosition();
}

// Documented in superclass.
const char *
SoFlWalkViewer::getDefaultWidgetName(void) const {
    return "SoFlWalkViewer";
}

// Documented in superclass.
const char *
SoFlWalkViewer::getDefaultTitle(void) const {
    return "Walk Viewer";
}

// Documented in superclass.
const char *
SoFlWalkViewer::getDefaultIconTitle(void) const {
    return "Walk Viewer";
}

/*!
  Walks, pans and tilts with the mouse (see the class description); a bare
  middle-button press is passed on to SoFlFullViewer for its popup menu,
  all other events go to SoFlConstrainedViewer.
*/
SbBool
SoFlWalkViewer::processSoEvent(const SoEvent * const event) {
    // interact mode: the events go to the scene graph; seek mode: handled
    // by SoFlViewer
    if (!this->isViewing() || this->isSeekMode()) return inherited::processSoEvent(event);

    SoFlWalkViewerP * p = PRIVATE(this);

    if (event->isOfType(SoKeyboardEvent::getClassTypeId())) {
        const SoKeyboardEvent * ke = static_cast<const SoKeyboardEvent *>(event);
        if (ke->getKey() == SoKeyboardEvent::U && ke->getState() == SoButtonEvent::DOWN) {
            // to the up direction pick, or back (cancel)
            p->setMode(p->mode == SoFlWalkViewerP::WAITING_FOR_UP_PICK ?
                       SoFlWalkViewerP::IDLE : SoFlWalkViewerP::WAITING_FOR_UP_PICK);
            return TRUE;
        }
    }
    else if (event->isOfType(SoMouseButtonEvent::getClassTypeId())) {
        const SoMouseButtonEvent * me = static_cast<const SoMouseButtonEvent *>(event);
        const int button = me->getButton();
        const SbBool down = me->getState() == SoButtonEvent::DOWN;
        const SbVec2f pos = p->normalized(me->getPosition());

        if (p->mode == SoFlWalkViewerP::WAITING_FOR_UP_PICK) {
            if (button == SoMouseButtonEvent::BUTTON1 && down) {
                this->findUpDirection(me->getPosition());
                p->setMode(SoFlWalkViewerP::IDLE);
                return TRUE;
            }
        }
        else if (button == SoMouseButtonEvent::BUTTON1 || button == SoMouseButtonEvent::BUTTON2) {
            // BUTTON1: walk, or pan with Ctrl. BUTTON2: pan, or tilt with
            // Ctrl. The plain BUTTON2 of the popup menu is not handled
            // here (BUTTON3 on wx has two buttons on FLTK mice).
            if (down) {
                p->anchor = p->mouse = p->last = pos;
                if ((button == SoMouseButtonEvent::BUTTON1 && me->wasCtrlDown()) ||
                    (button == SoMouseButtonEvent::BUTTON2 && !me->wasCtrlDown())) {
                    p->updateSceneSize();
                    p->setMode(SoFlWalkViewerP::PANNING);
                }
                else if (button == SoMouseButtonEvent::BUTTON2 && me->wasCtrlDown()) {
                    p->setMode(SoFlWalkViewerP::TILTING);
                }
                else {
                    p->startWalking();
                }
            } else {
                p->stop();
            }
            return TRUE;
        }
    }
    else if (event->isOfType(SoLocation2Event::getClassTypeId())) {
        const SoLocation2Event * le = static_cast<const SoLocation2Event *>(event);
        p->mouse = p->normalized(le->getPosition());
        const SbVec2f delta = p->mouse - p->last;
        switch (p->mode) {
            case SoFlWalkViewerP::WALKING:
                p->last = p->mouse;
                return TRUE;
            case SoFlWalkViewerP::PANNING:
                p->pan(delta);
                p->last = p->mouse;
                return TRUE;
            case SoFlWalkViewerP::TILTING:
                p->tilt(delta);
                p->last = p->mouse;
                return TRUE;
            default:
                break;
        }
    }
    return inherited::processSoEvent(event);
}

// Documented in superclass.
void
SoFlWalkViewer::setSeekMode(SbBool enable) {
    if (enable == this->isSeekMode()) return;
    PRIVATE(this)->stop();
    inherited::setSeekMode(enable);
    PRIVATE(this)->setMode(enable ? SoFlWalkViewerP::WAITING_FOR_SEEK : SoFlWalkViewerP::IDLE);
}

/*!
  Moves the camera while walking (the speed depends on the time since the
  last frame), then renders.
*/
void
SoFlWalkViewer::actualRedraw(void) {
    SoFlWalkViewerP * p = PRIVATE(this);
    if (this->isViewing() && p->mode == SoFlWalkViewerP::WALKING) {
        const SbTime now = SbTime::getTimeOfDay();
        p->walk((now - p->lastStep).getValue());
        p->lastStep = now;
        inherited::actualRedraw();
        this->scheduleRedraw();
        return;
    }
    inherited::actualRedraw();
}

/*!
  The "Dolly" wheel walks forward and backward on the walking plane.
*/
void
SoFlWalkViewer::rightWheelMotion(float value) {
    PRIVATE(this)->updateSceneSize();
    PRIVATE(this)->dolly(value - this->getRightWheelValue());
    inherited::rightWheelMotion(value);
}

/*!
  The left trim of SoFlFullViewer ("Tilt" wheel), with the "Height" wheel
  above it, as in SoXtWalkViewer. The wheel is connected through the same
  WheelFunctions used by SoFlFullViewerP for the other wheels.
*/
Fl_Window*
SoFlWalkViewer::buildLeftTrim(Fl_Window* parent) {
    // Let the superclass create the "Tilt" wheel and its label, then add
    // the "Height" wheel above them, inside the same decoration column.
    Fl_Window* trim = inherited::buildLeftTrim(parent);

    auto * wheel = new SoFlThumbWheel(SoFlThumbWheel::Vertical, SbVec2s(0, 0),
                                      "height thumb wheel");
    wheel->setRangeBoundaryHandling(SoFlThumbWheel::ACCUMULATE);
    wheel->tooltip("Height: move the eye up and down");
    SoFlInternal::addToParent(parent, wheel);
    PRIVATE(this)->heightWheel = wheel;
    PRIVATE(this)->heightWheelVal = wheel->value();
    // The callbacks of the wheel, as the wheels of SoFlFullViewerP (see
    // WheelFunctions.h). The member-function pointers are upcast to the
    // SoFlFullViewer signatures.
    PRIVATE(this)->heightWheelFunctions = WheelFunctions(
        this,
        static_cast<VoidFuncNoPar>(&SoFlWalkViewer::heightWheelStart),
        static_cast<VoidFuncNoPar>(&SoFlWalkViewer::heightWheelFinish),
        static_cast<VoidFuncOnePar>(&SoFlWalkViewer::heightWheelMotion));
    PRIVATE(this)->heightWheelFunctions.connect(wheel);

    return trim;
}

/*!
  The "Height" wheel is pressed.
*/
void
SoFlWalkViewer::heightWheelStart(void) {
    PRIVATE(this)->updateSceneSize();
    this->interactiveCountInc();
}

/*!
  The "Height" wheel moved to \a value: the eye moves along the up
  direction.
*/
void
SoFlWalkViewer::heightWheelMotion(float value) {
    PRIVATE(this)->moveUp(value - PRIVATE(this)->heightWheelVal);
    PRIVATE(this)->heightWheelVal = value;
}

/*!
  The "Height" wheel is released.
*/
void
SoFlWalkViewer::heightWheelFinish(void) {
    this->interactiveCountDec();
}

/*!
  Returns the value of the "Height" wheel.
*/
float
SoFlWalkViewer::getHeightWheelValue(void) const {
    return PRIVATE(this)->heightWheelVal;
}

// Documented in superclass.
void
SoFlWalkViewer::afterRealizeHook(void) {
    PRIVATE(this)->updateCursor();
    inherited::afterRealizeHook();
}

#undef PRIVATE
#undef PUBLIC
