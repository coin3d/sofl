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
#ifdef HAVE_CONFIG_H
#include <config.h>
#endif // HAVE_CONFIG_H

#include <Inventor/Fl/devices/SoFlLinuxJoystick.h>
#include "sofldefs.h"

#include <Inventor/SbTime.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

#include <fcntl.h>
#include <linux/joystick.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#define PRIVATE(p) (p->pimpl)
#define PUBLIC(p) (p->pub)

class SoFlLinuxJoystickP {
public:
    explicit SoFlLinuxJoystickP(SoFlLinuxJoystick * p, int e) : pub(p), events(e) {}

    SoFlLinuxJoystick * pub;
    int events;
    int fd{-1};

    // the state of the joystick: axes shaped by shape(), buttons pressed
    std::vector<int32_t> axes;
    std::vector<bool> buttons;

    // the button of the last button event dispatched
    int lastbutton{-1};
    bool lastbuttondown{false};
    bool focustowindow{false};

    // the defaults of SoXtLinuxJoystick
    float rotationScaleFactor{static_cast<float>(M_PI / (3 * 0x10000))};
    float translationScaleFactor{static_cast<float>(M_PI / 0x10000)};

    SoMotion3Event * motion{nullptr};
    SoSpaceballButtonEvent * button{nullptr};

    struct Registration {
        Fl_Widget * widget;
        SoFlEventHandler * handler;
        void * closure;
    };
    std::vector<Registration> registrations;

    static const char * devicePath();
    static int32_t shape(int16_t v);

    bool open();
    void close();
    void input();
    void dispatch(int event);

    static void inputCB(int fd, void * p);
};

// SOFL_JOYSTICK_DEVICE, else the first joystick of the kernel.
const char *
SoFlLinuxJoystickP::devicePath()
{
    const char * env = std::getenv("SOFL_JOYSTICK_DEVICE");
    return (env && env[0]) ? env : "/dev/input/js0";
}

// The response curve of SoXtLinuxJoystick: the square of the value, with
// its sign, so that small moves around the center give fine control.
int32_t
SoFlLinuxJoystickP::shape(int16_t v)
{
    const int32_t square = static_cast<int32_t>(v) * static_cast<int32_t>(v) / 0x8000;
    return v < 0 ? -square : square;
}

bool
SoFlLinuxJoystickP::open()
{
    const char * path = devicePath();
    this->fd = ::open(path, O_RDONLY | O_NONBLOCK);
    if (this->fd < 0) {
        SoDebugError::postWarning("SoFlLinuxJoystick::enable",
                                  "cannot open the joystick device '%s': %s",
                                  path, std::strerror(errno));
        return false;
    }
    // A FIFO or a driver without these ioctls: the arrays grow with the
    // events (input()).
    unsigned char count = 0;
    if (::ioctl(this->fd, JSIOCGAXES, &count) >= 0)
        this->axes.assign(count, 0);
    if (::ioctl(this->fd, JSIOCGBUTTONS, &count) >= 0)
        this->buttons.assign(count, false);
    Fl::add_fd(this->fd, FL_READ, SoFlLinuxJoystickP::inputCB, this);
    return true;
}

void
SoFlLinuxJoystickP::close()
{
    if (this->fd < 0) return;
    Fl::remove_fd(this->fd);
    ::close(this->fd);
    this->fd = -1;
}

void
SoFlLinuxJoystickP::inputCB(int /*fd*/, void * p)
{
    static_cast<SoFlLinuxJoystickP *>(p)->input();
}

// Reads every pending event: the buttons are dispatched one by one, in
// order, the motion once for the whole batch.
void
SoFlLinuxJoystickP::input()
{
    bool moved = false;
    for (;;) {
        js_event ev;
        const ssize_t n = ::read(this->fd, &ev, sizeof(ev));
        if (n == static_cast<ssize_t>(sizeof(ev))) {
            const bool init = (ev.type & JS_EVENT_INIT) != 0;
            const int type = ev.type & ~JS_EVENT_INIT;
            if (type == JS_EVENT_AXIS) {
                if (ev.number >= this->axes.size()) this->axes.resize(ev.number + 1, 0);
                this->axes[ev.number] = shape(ev.value);
                if (!init) moved = true;
            }
            else if (type == JS_EVENT_BUTTON) {
                if (ev.number >= this->buttons.size()) this->buttons.resize(ev.number + 1, false);
                this->buttons[ev.number] = ev.value != 0;
                if (!init) {
                    this->lastbutton = ev.number;
                    this->lastbuttondown = ev.value != 0;
                    this->dispatch(this->lastbuttondown ? SOFL_6DOF_BUTTON_PRESS_EVENT
                                                        : SOFL_6DOF_BUTTON_RELEASE_EVENT);
                }
            }
            continue;
        }
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && errno == EAGAIN) break;
        // End of file, the device unplugged (ENODEV), a short read: FLTK
        // would call this again and again for the dead descriptor.
        SoDebugError::postWarning("SoFlLinuxJoystick::input",
                                  "the joystick device '%s' was closed", devicePath());
        this->close();
        return;
    }
    if (moved) this->dispatch(SOFL_6DOF_MOTION_EVENT);
}

void
SoFlLinuxJoystickP::dispatch(int event)
{
    if (this->focustowindow) {
        const Fl_Widget * focus = Fl::focus();
        if (focus == nullptr) return;
        const Fl_Widget * top = focus->top_window();
        const bool focused =
            std::any_of(this->registrations.begin(), this->registrations.end(),
                        [top](const Registration & reg) {
                            return reg.widget->top_window() == top;
                        });
        if (!focused) return;
    }
    PUBLIC(this)->dispatchEvent(event);
}

SOFL_OBJECT_SOURCE(SoFlLinuxJoystick);

SoFlLinuxJoystick::SoFlLinuxJoystick(int events)
{
    PRIVATE(this) = new SoFlLinuxJoystickP(this, events);
}

SoFlLinuxJoystick::~SoFlLinuxJoystick()
{
    PRIVATE(this)->close();
    delete PRIVATE(this)->motion;
    delete PRIVATE(this)->button;
    delete PRIVATE(this);
}

void
SoFlLinuxJoystick::enable(Fl_Widget * widget, SoFlEventHandler * handler, void * closure)
{
    if (PRIVATE(this)->fd < 0 && !PRIVATE(this)->open()) return;
    PRIVATE(this)->registrations.push_back({widget, handler, closure});
    this->addEventHandler(widget, handler, closure);
}

// handler NULL: every registration of widget (SoFlRenderArea::unregisterDevice()).
void
SoFlLinuxJoystick::disable(Fl_Widget * widget, SoFlEventHandler * handler, void * closure)
{
    auto & regs = PRIVATE(this)->registrations;
    for (auto it = regs.begin(); it != regs.end();) {
        if (it->widget == widget &&
            (handler == nullptr || (it->handler == handler && it->closure == closure))) {
            this->removeEventHandler(it->widget, it->handler, it->closure);
            it = regs.erase(it);
        }
        else {
            ++it;
        }
    }
    if (regs.empty()) PRIVATE(this)->close();
}

const SoEvent *
SoFlLinuxJoystick::translateEvent(int event)
{
    SoFlLinuxJoystickP * p = PRIVATE(this);
    switch (event) {
    case SOFL_6DOF_MOTION_EVENT: {
        if (!p->motion) p->motion = new SoMotion3Event;
        auto axis = [p](size_t i) {
            return i < p->axes.size() ? static_cast<float>(p->axes[i]) : 0.0f;
        };
        const float t = p->translationScaleFactor;
        const float r = p->rotationScaleFactor;
        p->motion->setTranslation(SbVec3f(t * axis(0), t * axis(1), -t * axis(2)));
        p->motion->setRotation(SbRotation(SbVec3f(1.0f, 0.0f, 0.0f), r * axis(3)) *
                               SbRotation(SbVec3f(0.0f, 1.0f, 0.0f), r * axis(4)) *
                               SbRotation(SbVec3f(0.0f, 0.0f, 1.0f), -r * axis(5)));
        p->motion->setTime(SbTime::getTimeOfDay());
        return p->motion;
    }
    case SOFL_6DOF_BUTTON_PRESS_EVENT:
    case SOFL_6DOF_BUTTON_RELEASE_EVENT: {
        if (p->lastbutton < 0) return nullptr;
        if (!p->button) p->button = new SoSpaceballButtonEvent;
        // buttons 0..7: BUTTON1..BUTTON8, 8: PICK (they follow ANY in the
        // enum of Coin), any other: ANY
        p->button->setButton(p->lastbutton <= 8
                             ? static_cast<SoSpaceballButtonEvent::Button>(
                                   SoSpaceballButtonEvent::BUTTON1 + p->lastbutton)
                             : SoSpaceballButtonEvent::ANY);
        p->button->setState(event == SOFL_6DOF_BUTTON_PRESS_EVENT ? SoButtonEvent::DOWN
                                                                  : SoButtonEvent::UP);
        p->button->setTime(SbTime::getTimeOfDay());
        return p->button;
    }
    default:
        return nullptr;
    }
}

void
SoFlLinuxJoystick::setRotationScaleFactor(const float factor)
{
    PRIVATE(this)->rotationScaleFactor = factor;
}

float
SoFlLinuxJoystick::getRotationScaleFactor(void) const
{
    return PRIVATE(this)->rotationScaleFactor;
}

void
SoFlLinuxJoystick::setTranslationScaleFactor(const float factor)
{
    PRIVATE(this)->translationScaleFactor = factor;
}

float
SoFlLinuxJoystick::getTranslationScaleFactor(void) const
{
    return PRIVATE(this)->translationScaleFactor;
}

SbBool
SoFlLinuxJoystick::exists(void)
{
    const int f = ::open(SoFlLinuxJoystickP::devicePath(), O_RDONLY | O_NONBLOCK);
    if (f < 0) return FALSE;
    ::close(f);
    return TRUE;
}

void
SoFlLinuxJoystick::setFocusToWindow(SbBool enable)
{
    PRIVATE(this)->focustowindow = enable ? true : false;
}

SbBool
SoFlLinuxJoystick::isFocusToWindow(void) const
{
    return PRIVATE(this)->focustowindow ? TRUE : FALSE;
}

int
SoFlLinuxJoystick::getNumButtons(void) const
{
    return static_cast<int>(PRIVATE(this)->buttons.size());
}

SbBool
SoFlLinuxJoystick::getButtonValue(const int button) const
{
    if (button < 0 || button >= this->getNumButtons()) {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlLinuxJoystick::getButtonValue",
                                  "button %d out of range [0, %d)",
                                  button, this->getNumButtons());
#endif // SOFL_DEBUG
        return FALSE;
    }
    return PRIVATE(this)->buttons[button] ? TRUE : FALSE;
}

int
SoFlLinuxJoystick::getNumAxes(void) const
{
    return static_cast<int>(PRIVATE(this)->axes.size());
}

// As SoXtLinuxJoystick: the shaped value scaled by the translation factor.
float
SoFlLinuxJoystick::getAxisValue(const int axis) const
{
    if (axis < 0 || axis >= this->getNumAxes()) {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlLinuxJoystick::getAxisValue",
                                  "axis %d out of range [0, %d)",
                                  axis, this->getNumAxes());
#endif // SOFL_DEBUG
        return 0.0f;
    }
    return static_cast<float>(PRIVATE(this)->axes[axis]) * PRIVATE(this)->translationScaleFactor;
}

#undef PRIVATE
#undef PUBLIC
