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
#include "Inventor/Fl/SoFlP.h"

#include <Inventor/SoDB.h>
#include <Inventor/SbTime.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Window.H>
#include <FL/filename.H>

#include "Inventor/Fl/SoGuiComponentP.h"

#include <cassert>

#include "Inventor/Fl/SoFlOffscreen.h"
#include "Inventor/Fl/SoFlIcon.h"

#include "sofldefs.h"

namespace
{
// Give every window without its own icon the SoFl icon. FLTK copies the
// images; applications can still override it with Fl_Window::icon() or
// Fl_Window::default_icons() after SoFl::init().
void
setDefaultWindowIcons()
{
    const Fl_RGB_Image i16(sofl_icon_16, 16, 16, 4);
    const Fl_RGB_Image i32(sofl_icon_32, 32, 32, 4);
    const Fl_RGB_Image i48(sofl_icon_48, 48, 48, 4);
    const Fl_RGB_Image i64(sofl_icon_64, 64, 64, 4);
    const Fl_RGB_Image* icons[] = {&i16, &i32, &i48, &i64};
    Fl_Window::default_icons(icons, 4);
}
} // namespace

// The sensor manager callback is registered from SoFl::init() and
// SoFlP::initCommon(); it is a static member of SoGuiP.
void
SoGuiP::sensorQueueChanged(void*)
{
    SoFlP::sensorQueueChanged();
}

SoFlP*
SoFlP::instance()
{
    static SoFlP singleton;
    return (&singleton);
}

bool
SoFlP::isInitialized() const
{
    return (init);
}

void
SoFlP::setInitialize(bool i)
{
    init = i;
}

void
SoFlP::initCommon(Fl_Widget* mainwindow)
{
    // Initialize Coin, the nodekits, the interaction nodes and the
    // SoFl classes (implemented in the common code).
    SoFlP::commonInit();
    // offscreen GL contexts for Coin made with the GL areas of SoFl
    SoFlOffscreen::install();

    setDefaultWindowIcons();
    if (mainwindow)
        this->setMainWindow(mainwindow);

    SoDB::getSensorManager()->setChangedCallback(SoGuiP::sensorQueueChanged,
                                                 nullptr);
    this->setInitialize(true);
}

Fl_Widget*
SoFlP::buildMainWindow(const char* title, const char* classname)
{
    if (main_window)
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlP::buildMainWindow",
                                  "main window already built");
#endif
        return main_window;
    }

    auto w = new Fl_Window(640, 480);
    // Applications usually pass argv[0]: show only the program name, not
    // its full path.
    const char* name = (title && title[0]) ? fl_filename_name(title) : nullptr;
    w->copy_label((name && name[0]) ? name : "SoFl");
    if (classname)
        w->xclass(classname);
    // Leave the window as current group: applications usually add
    // their widgets (and SoFl components) to it right after SoFl::init().
    main_window_owned = true;
    return w;
}

void
SoFlP::setMainWindow(Fl_Widget* mainWindow)
{
    assert(mainWindow != nullptr && "main Window can not be null");
    main_window = mainWindow;
}

Fl_Widget*
SoFlP::getMainWindow() const
{
    return (main_window);
}

bool
SoFlP::isMainWindowOwned() const
{
    return (main_window_owned);
}

// The timer queue of the sensor manager has ripe sensors.
void
SoFlP::timerQueueCB(void*)
{
    SoDB::getSensorManager()->processTimerQueue();
    // The change callback is _not_ called automatically from
    // SoSensorManager after the process methods, so we need to
    // explicitly trigger it ourselves here.
    SoFlP::sensorQueueChanged();
}

// The delay sensor timeout point has been reached, so process the
// delay queue even though the system is not idle (to avoid
// starvation).
void
SoFlP::delayTimeoutCB(void*)
{
    SoDB::getSensorManager()->processTimerQueue();
    SoDB::getSensorManager()->processDelayQueue(false);
    SoFlP::sensorQueueChanged();
}

// The application is idle: empty the delay queue completely.
void
SoFlP::idleCB(void*)
{
    SoDB::getSensorManager()->processTimerQueue();
    SoDB::getSensorManager()->processDelayQueue(true);
    SoFlP::sensorQueueChanged();
}

void
SoFlP::sensorQueueChanged()
{
    // We need three different mechanisms to interface Coin sensor
    // handling with fltk event handling, which are:
    //
    // 1. Detect when the application is idle and then empty the
    // delay-queue completely for delay-sensors -- handled by idleCB.
    //
    // 2. Detect when one or more timer-sensors are ripe and trigger
    // those -- handled by timerQueueCB.
    //
    // 3. On the "delay-sensor timeout interval", empty all highest
    // priority delay-queue sensors to avoid complete starvation in
    // continually busy applications -- handled by delayTimeoutCB.

    SoSensorManager* sm = SoDB::getSensorManager();

    // FLTK allows several timeouts with the same callback: always
    // remove the pending one before (re)scheduling, otherwise they
    // accumulate.
    Fl::remove_timeout(SoFlP::timerQueueCB, nullptr);

    SbTime t;
    if (sm->isTimerSensorPending(t))
    {
        SbTime interval = t - SbTime::getTimeOfDay();
        // Avoid 0.0 and negative values: clamp to a small positive value.
        if (interval.getValue() <= 0.0) { interval.setValue(1.0 / 5000.0); }
        Fl::add_timeout(interval.getValue(), SoFlP::timerQueueCB, nullptr);
    }

    if (sm->isDelaySensorPending())
    {
        if (!Fl::has_idle(SoFlP::idleCB, nullptr))
            Fl::add_idle(SoFlP::idleCB, nullptr);

        if (!Fl::has_timeout(SoFlP::delayTimeoutCB, nullptr))
        {
            const SbTime& delaySensorTimeout = SoDB::getDelaySensorTimeout();
            if (delaySensorTimeout != SbTime::zero())
            {
                Fl::add_timeout(delaySensorTimeout.getValue(),
                                SoFlP::delayTimeoutCB, nullptr);
            }
        }
    }
    else
    {
        Fl::remove_idle(SoFlP::idleCB, nullptr);
        Fl::remove_timeout(SoFlP::delayTimeoutCB, nullptr);
    }
}

void
SoFlP::stopTimers()
{
    Fl::remove_timeout(SoFlP::timerQueueCB, nullptr);
    Fl::remove_timeout(SoFlP::delayTimeoutCB, nullptr);
    Fl::remove_idle(SoFlP::idleCB, nullptr);
}

void
SoFlP::finish()
{
    stopTimers();
    // To avoid getting any further invocations of
    // SoGuiP::sensorQueueChanged() (which would re-allocate the timers
    // we just removed).
    SoDB::getSensorManager()->setChangedCallback(nullptr, nullptr);
    instance()->init = false;

#if SOFL_DEBUG
    // Components still alive at this point would keep sensors on a
    // sensor manager that SoDB::finish() (the next step of
    // SoFl::done()) tears down: using them afterwards is undefined
    // behavior. The documented order is: delete the components first,
    // then call SoFl::done().
    if (SoGuiComponentP::nrofcomponents > 0) {
        SoDebugError::postWarning("SoFlP::finish",
                                  "%d component(s) still alive at "
                                  "SoFl::done(): delete the components "
                                  "before calling SoFl::done()",
                                  SoGuiComponentP::nrofcomponents);
    }
#endif // SOFL_DEBUG

    // The mutex created by SoGuiP::commonInit() is not needed any more.
    // commonCleanup() also resets state the common code expects to be
    // re-initialized by a later SoFl::init().
    SoGuiP::commonCleanup();
}
