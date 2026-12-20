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

#include "Inventor/Fl/SoFl.h"

#include "Inventor/Fl/SoFlOffscreen.h"

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/fl_ask.H>

#include <Inventor/SoDB.h>
#include <Inventor/errors/SoDebugError.h>

#include "Inventor/Fl/SoFlP.h"
#include "Inventor/Fl/SoFlInternal.h"
#include "Inventor/Fl/SoFlOffscreen.h"
#include "sofldefs.h"

/*!
  \mainpage

  %SoFl is a library which provides the glue between the \COIN
  high-level 3D visualization library and the
  <a href="https://www.fltk.org"><b>FLTK</b></a> (Fast Light Toolkit)
  2D user interface library.

  FLTK is a small and fast cross-platform C++ toolkit for 2D user
  interfaces, with built-in OpenGL support. FLTK is currently
  available on Microsoft Windows, Linux and other UNIX-like systems
  (with the X11 and Wayland backends) and macOS.

  For more information on the FLTK toolkit, see its web site:
  <https://www.fltk.org>.

  By using the combination of \COIN, FLTK and %SoFl for your 3D
  applications, you have a framework for writing portable software
  across Microsoft Windows, Linux and other UNIX-like operating
  systems. \COIN, FLTK and %SoFl make this possible from a 100%
  common code base, which means there is a minimum of hassle for
  developers when working on multi platform software.

  %SoFl, like \COIN and FLTK, provides the programmer with a
  high-level Application Programming Interface (API) in C++. The
  library primarily includes a class hierarchy of viewer components of
  varying functionality and complexity, with various modes for the
  end-user to control the 3D-scene camera interaction.

  For a small, completely stand-alone usage example on how to
  initialize the library and set up a viewer instance window, see the
  following code:

  \code
  #include <Inventor/Fl/SoFl.h>
  #include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
  #include <Inventor/nodes/SoBaseColor.h>
  #include <Inventor/nodes/SoCone.h>
  #include <Inventor/nodes/SoSeparator.h>

  int
  main(int argc, char ** argv)
  {
    // Initializes SoFl library (and implicitly also the Coin and
    // FLTK libraries). Returns a top-level FLTK window to use.
    Fl_Widget * mainwin = SoFl::init(argc, argv, argv[0]);

    // Make a dead simple scene graph by using the Coin library, only
    // containing a single yellow cone under the scene graph root.
    SoSeparator * root = new SoSeparator;
    root->ref();

    SoBaseColor * col = new SoBaseColor;
    col->rgb = SbColor(1, 1, 0);
    root->addChild(col);

    root->addChild(new SoCone);

    // Use one of the convenient SoFl viewer classes.
    SoFlExaminerViewer * eviewer = new SoFlExaminerViewer(mainwin);
    eviewer->setSceneGraph(root);
    eviewer->show();

    // Pop up the main window.
    SoFl::show(mainwin);
    // Loop until exit.
    SoFl::mainLoop();

    // Clean up resources.
    delete eviewer;
    root->unref();
    SoFl::done();

    return 0;
  }
  \endcode

  As compiled and run, this example provides the end-user with a full
  fledged 3D viewer. The viewer automatically contains mouse
  interaction handling logic to let the end-user "examine" the
  3D-model / scene (since this is the SoFlExaminerViewer class), plus
  toolbar controls on the right-side decorations border for often used
  controls:

  \image html sogui-class-example.png

  The %SoFl library contains several such high-level classes as the
  SoFlExaminerViewer used in the above example. These are primarily
  used for doing Rapid Application Development (RAD) of new concepts
  and ideas for your 3D system. The "real" application will typically
  use one of the lower-complexity classes higher up in the inheritance
  hierarchy, such as the SoFlRenderArea, which provides the
  application programmer with full control over the user interface
  components and general layout to present for the end-user, as
  suitable for the specific application needs.

  This is how the %SoFl library fits in with the other system
  components:

  \htmlonly
  <table style="margin: 1em auto; border-collapse: separate; border-spacing: 4px; text-align: center; min-width: 26em;">
    <tr><td colspan="2" style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px; background: var(--side-nav-background, #f5f5f5);">Application</td></tr>
    <tr><td colspan="2" style="padding: 0.6em; border: 1px solid var(--primary-color, #1779c4); border-radius: 6px; font-weight: bold;">SoFl</td></tr>
    <tr>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">Coin<br/><small>3D scene graph</small></td>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">FLTK<br/><small>2D user interface</small></td>
    </tr>
    <tr>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">OpenGL</td>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">Native windowing system<br/><small>Win32, X11, Wayland, Cocoa</small></td>
    </tr>
  </table>
  \endhtmlonly

  As can be seen from the above figure, %SoFl builds on the \COIN
  library for the 3D graphics, and the FLTK library for the 2D
  user interface components and the OpenGL window binding.

  The additional functionality provided by %SoFl over \COIN and
  FLTK is:

  <ul>

  <li>The most convenient management of OpenGL context types, such as
  single buffered versus double buffered rendering, the use of overlay
  planes, stereo rendering, etc. This is handled through the
  SoFlGLWidget class, which builds on the Fl_Gl_Window class of
  FLTK, and through the SoFlRenderArea class (which contains the
  main binding into the \COIN library's main data structures).</li>

  <li>The translation of native FLTK interaction device events
  (from e.g. the mouse or the keyboard) into the \COIN library's event
  types. The translation is done by the SoFlDevice classes, controlled
  by the SoFlRenderArea.

  These "generic" \COIN events are then passed into the 3D scene graph
  for further processing, for instance by \COIN's 3D user interaction
  components -- like this "trackball manipulator" attached to a simple
  cone:

  \image html trackball-cone.png
  </li>

  <li>Some abstract viewer classes, like the SoFlViewer and
  SoFlFullViewer, which provides additional services on top of the
  SoFlRenderArea for assisting the application programmer in
  convenient handling of cameras and light sources in the 3D scene (by
  the SoFlViewer), plus adding the basic, common user interface
  components (by the SoFlFullViewer).</li>

  <li>A set of high-level viewer classes, as has been presented by the
  SoFlExaminerViewer in the above source code example. There are
  currently three different non-abstract viewer classes to choose
  from: the SoFlExaminerViewer (a plain model viewer), the
  SoFlFlyViewer (for fly-throughs in larger 3D scenes) and the
  SoFlPlaneViewer (for CAD-style viewing and interaction along the 3
  principal axes).</li>

  </ul>

  %SoFl is released publicly under the 3-clause BSD license.

  The %SoFl API is based on and closely matches the InventorXt library
  API, originally developed by SGI, and the API of its sibling
  libraries SoQt, SoWin, SoXt and SoWx. This should make it
  straightforward to port existing code over to %SoFl.

  \sa The documentation for the \COIN library: <https://coin3d.github.io/coin/>.
  \sa The source code and issue tracker: <https://github.com/coin3d/sofl>.
*/

Fl_Widget*
SoFl::init(int& argc,
           char** argv,
           const char* appname,
           const char* classname)
{
    SoFlP* p = SoFlP::instance();
    if (p->isInitialized())
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFl::init",
                                  "This method should be called only once.");
#endif
        return (p->getMainWindow());
    }

    Fl_Widget* mainwindow = nullptr;
    if (Fl::first_window() == nullptr)
    {
        mainwindow = p->buildMainWindow(appname, classname);
        // Let FLTK parse its standard options (-geometry, -scheme, ...)
        // and apply them to the window when it is shown.
        if (argc > 0 && argv)
            Fl::args(argc, argv);
    }
    else
    {
        mainwindow = Fl::first_window();
    }

    p->initCommon(mainwindow);
    // offscreen GL contexts for Coin made with FLTK
    SoFlOffscreen::install();

#if SOFL_DEBUG
    SoDebugError::postInfo("SoFl::init",
                           "%s",
                           dumpWindowData(p->getMainWindow()).c_str());
#endif
    return (p->getMainWindow());
}

void
SoFl::init(Fl_Widget* toplevelwidget)
{
    SoFlP* p = SoFlP::instance();
    if (p->isInitialized())
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFl::init",
                                  "This method should be called only once.");
#endif
        return;
    }

    if (!toplevelwidget)
        toplevelwidget = Fl::first_window();

    p->initCommon(toplevelwidget);
    // offscreen GL contexts for Coin made with FLTK
    SoFlOffscreen::install();

#if SOFL_DEBUG
    SoDebugError::postInfo("SoFl::init",
                           "%s",
                           dumpWindowData(p->getMainWindow()).c_str());
#endif
}

/**
 * mainLoop is required only if an external app is not available
 * (embedded in already existing window).
 */
void
SoFl::mainLoop()
{
    Fl_Widget* mainwindow = SoFlP::instance()->getMainWindow();
    // The window built by SoFl::init() is left as current group so the
    // application can populate it: close it before running.
    Fl_Group* current = Fl_Group::current();
    if (mainwindow && current == mainwindow)
        current->end();
    Fl::run();
}

void
SoFl::exitMainLoop()
{
    // Fl::run() returns when no window is shown anymore.
    while (Fl_Widget* w = Fl::first_window())
        w->hide();
}

void
SoFl::done()
{
    SoFlOffscreen::uninstall();
    SoFlP::finish();
    SoFlOffscreen::uninstall();
    SoDB::finish();
}

void
SoFl::show(Fl_Widget* const widget)
{
    if (widget)
        widget->show();
}

void
SoFl::hide(Fl_Widget* const widget)
{
    if (widget)
        widget->hide();
}

void
SoFl::createSimpleErrorDialog(Fl_Widget* /*widget*/,
                              const char* title,
                              const char* string1,
                              const char* string2)
{
    fl_message_title(title ? title : "Error");
    if (string2)
        fl_alert("%s\n%s", string1 ? string1 : "", string2);
    else
        fl_alert("%s", string1 ? string1 : "");
}

Fl_Widget*
SoFl::getTopLevelWidget()
{
    Fl_Widget* w = SoFlP::instance()->getMainWindow();
    return (w ? w : Fl::first_window());
}

Fl_Widget*
SoFl::getShellWidget(const Fl_Widget* widget)
{
    if (widget)
    {
        Fl_Widget* top = const_cast<Fl_Widget*>(widget)->top_window();
        return (top ? top : const_cast<Fl_Widget*>(widget));
    }
    return (SoFl::getTopLevelWidget());
}

void
SoFl::setWidgetSize(Fl_Widget* const widget, const SbVec2s size)
{
    if (!widget)
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFl::setWidgetSize",
                                  "null widget on setting: <%d, %d>.",
                                  size[0], size[1]);
#endif
        return;
    }
    if (size[0] <= 0 || size[1] <= 0)
    {
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFl::setWidgetSize",
                                  "invalid size: <%d, %d>.",
                                  size[0], size[1]);
#endif
        return;
    }
    widget->size(size[0], size[1]);
}

SbVec2s
SoFl::getWidgetSize(const Fl_Widget* widget)
{
    SbVec2s size(-1, -1);
    if (widget)
    {
        size[0] = static_cast<short>(widget->w());
        size[1] = static_cast<short>(widget->h());
    }
#if SOFL_DEBUG
    else
    {
        SoDebugError::postWarning("SoFl::getWidgetSize",
                                  "null widget");
    }
#endif // SOFL_DEBUG
    return size;
}
