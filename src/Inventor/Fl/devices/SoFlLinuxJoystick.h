/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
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

#ifndef SOFL_SOFLLINUXJOYSTICK_H
#define SOFL_SOFLLINUXJOYSTICK_H

#include <Inventor/Fl/devices/SoFlDevice.h>
#include <Inventor/Fl/devices/6DOFEvents.h>

/*!
  \class SoFlLinuxJoystick SoFlLinuxJoystick.h Inventor/Fl/devices/SoFlLinuxJoystick.h
  \brief The SoFlLinuxJoystick class translates the events of a Linux
  joystick into SoMotion3Event and SoSpaceballButtonEvent.

  \ingroup devices

  The joystick is read through the joydev API of the Linux kernel
  (linux/joystick.h) from the device given by the environment variable
  SOFL_JOYSTICK_DEVICE, or /dev/input/js0 when it is not set. The events
  are read in the FLTK event loop (Fl::add_fd()).

  The handlers registered with enable() receive the event numbers of
  6DOFEvents.h: SOFL_6DOF_MOTION_EVENT once for every batch of axis
  events, SOFL_6DOF_BUTTON_PRESS_EVENT and SOFL_6DOF_BUTTON_RELEASE_EVENT
  for each button event. translateEvent() turns them into Coin events.

  Axes 0, 1 and 2 are the translation along x, y and -z; axes 3, 4 and 5
  are the rotation around x, y and -z. Buttons 0 to 7 are BUTTON1 to
  BUTTON8 of SoSpaceballButtonEvent, button 8 is PICK, any other button is
  ANY.

  SoFlRenderArea registers a SoFlLinuxJoystick by itself when the joystick
  device exists (see exists()).
*/
class SOFL_DLL_API SoFlLinuxJoystick : public SoFlDevice {
  SOFL_OBJECT_HEADER(SoFlLinuxJoystick, SoFlDevice);

public:
  enum LinuxJoystickEvents {
    ALL_EVENTS = 0
  };

  SoFlLinuxJoystick(int events = SoFlLinuxJoystick::ALL_EVENTS);
  virtual ~SoFlLinuxJoystick();

  virtual void enable(Fl_Widget * widget, SoFlEventHandler * handler, void * closure);
  virtual void disable(Fl_Widget * widget, SoFlEventHandler * handler, void * closure);

  virtual const SoEvent * translateEvent(int event);

  void setRotationScaleFactor(const float factor);
  float getRotationScaleFactor(void) const;
  void setTranslationScaleFactor(const float factor);
  float getTranslationScaleFactor(void) const;

  static SbBool exists(void);

  void setFocusToWindow(SbBool enable);
  SbBool isFocusToWindow(void) const;

  int getNumButtons(void) const;
  SbBool getButtonValue(const int button) const;

  int getNumAxes(void) const;
  float getAxisValue(const int axis) const;

private:
  void dispatchEvent(int event) { this->invokeHandlers(event); }

  class SoFlLinuxJoystickP * pimpl;
  friend class SoFlLinuxJoystickP;
};

#define SO_FL_ALL_LINUX_JOYSTICK_EVENTS SoFlLinuxJoystick::ALL_EVENTS

#endif // !SOFL_SOFLLINUXJOYSTICK_H
