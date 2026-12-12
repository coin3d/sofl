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
  \class SoFlClipboard Inventor/Fl/SoFlClipboard.h
  \brief The SoFlClipboard class copies and pastes 3D data through the
  clipboard of the system.
  \ingroup misc

  The API of SoXtClipboard of SGI Open Inventor, without the X event time.
  copy() puts on the clipboard an Inventor 2.1 ASCII file with the copied
  objects, in two formats: INVENTOR_DATA_TYPE ("INVENTOR_2_1", the target
  of SGI Open Inventor on X11) and text, so that it can be pasted in a text
  editor and a text with an Inventor file can be pasted in the scene.
  paste() reads them back: one path for each object at the top level.

  Other data types: copy(dataType, data, numBytes) puts raw data with a
  format of the application, addPasteInterest() tells paste() how to
  convert such data into paths.

  Here is a simple, self-contained example (test-code/docexamples/clipboard.cpp):

  \code
  // SoFlClipboard: copies a node to the clipboard of the system and pastes
  // it back. Runs without user interaction: the exit status is 0 when the
  // pasted node is a copy of the copied one.

  #include <Inventor/Fl/SoFl.h>
  #include <Inventor/Fl/SoFlClipboard.h>
  #include <Inventor/SoPath.h>
  #include <Inventor/SoLists.h>
  #include <Inventor/nodes/SoCube.h>
  #include <FL/Fl_Window.H>
  #include <cstdio>

  static void
  pasteDone(void * userData, SoPathList * pathList)
  {
      SoNode ** pasted = (SoNode **) userData;
      if (pathList->getLength() > 0) {
          *pasted = (*pathList)[0]->getTail();
          (*pasted)->ref();
      }
      delete pathList;   // the list belongs to the callback
  }

  int
  main(int, char ** argv)
  {
      Fl_Window * window = SoFl::init(argv[0]);

      SoCube * cube = new SoCube;
      cube->ref();
      cube->width = 3.0f;

      SoFlClipboard clipboard(window);
      clipboard.copy(cube);   // also as text: paste it in a text editor

      SoNode * pasted = NULL;
      clipboard.paste(pasteDone, &pasted);   // the callback runs before paste() returns

      int status = 1;
      if (pasted && pasted->isOfType(SoCube::getClassTypeId())) {
          printf("pasted a cube %g wide\n", ((SoCube *) pasted)->width.getValue());
          status = ((SoCube *) pasted)->width.getValue() == 3.0f ? 0 : 1;
      } else {
          printf("nothing pasted (no clipboard?)\n");
      }
      if (pasted) pasted->unref();
      cube->unref();
      SoFl::done();
      return status;
  }
  \endcode
*/

#include "Inventor/Fl/SoFlClipboard.h"

#include <Inventor/SoDB.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/SoInput.h>
#include <Inventor/SoOutput.h>
#include <Inventor/SoPath.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/lists/SoPathList.h>
#include <Inventor/nodes/SoNode.h>

#include <FL/Fl.H>
#include <FL/Fl_Widget.H>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

const char * const SoFlClipboard::INVENTOR_DATA_TYPE = "INVENTOR_2_1";

namespace {

    struct PasteInterest {
        std::string type;
        SoFlClipboardImportCB * func;
        void * userData;
    };

    void *
    growBuffer(void * buffer, size_t size) {
        return std::realloc(buffer, size);
    }

    // The nodes as an Inventor 2.1 ASCII file.
    std::string
    writeNodes(const std::vector<SoNode *> & nodes) {
        for (size_t i = 0; i < nodes.size(); i++) nodes[i]->ref();
        SoOutput out;
        size_t size = 1024;
        void * buffer = std::malloc(size);
        out.setBuffer(buffer, size, growBuffer);
        SoWriteAction write(&out);
        for (size_t i = 0; i < nodes.size(); i++) write.apply(nodes[i]);
        void * written = NULL;
        size_t length = 0;
        out.getBuffer(written, length);
        std::string text(static_cast<const char *>(written), length);
        // setBuffer() may have reallocated it
        out.resetBuffer();
        std::free(written);
        for (size_t i = 0; i < nodes.size(); i++) nodes[i]->unrefNoDelete();
        return text;
    }

} // namespace

// *************************************************************************
// The receiver of Fl::paste(): FLTK delivers clipboard text to an Fl_Widget
// as an FL_PASTE event. Windows and macOS deliver it from within the
// Fl::paste() call; on X11/Wayland FLTK (1.3.8 and later) pumps events
// inside Fl::paste() until the data arrives -- either way handle(FL_PASTE)
// has run before Fl::paste() returns.
// *************************************************************************

class SoFlClipboardP {
public:
    // Receives FL_PASTE without ever being drawn, laid out or displayed.
    class Receiver : public Fl_Widget {
    public:
        Receiver(void)
            : Fl_Widget(0, 0, 1, 1), owner(NULL), arrived(false) {}

        void reset(SoFlClipboardP * clipboard) {
            this->owner = clipboard;
            this->arrived = false;
            this->data.clear();
        }

        const std::string & text(void) const { return this->data; }

        virtual void draw(void);
        virtual int handle(int event);

    private:
        SoFlClipboardP * owner;
        bool arrived;
        std::string data;
    };

    std::vector<PasteInterest> interests;
    Receiver receiver;

    // The converters registered with addPasteInterest(), in registration
    // order, against raw data of the type; NULL when none of them accepts it.
    SoPathList * tryInterests(const char * type, void * data,
                              size_t numBytes);

    void copyNodes(const std::vector<SoNode *> & nodes);
    SoPathList * read(void);
};

void
SoFlClipboardP::Receiver::draw(void) {
    // never drawn: only an Fl::paste() target
}

int
SoFlClipboardP::Receiver::handle(int event) {
    if (event != FL_PASTE || this->owner == NULL) return 0;
    const int length = Fl::event_length();
    const char * text = Fl::event_text();
    if (text != NULL && length > 0)
        this->data.assign(text, static_cast<size_t>(length));
    this->arrived = true;
    return true;
}

SoPathList *
SoFlClipboardP::tryInterests(const char * type, void * data,
                             size_t numBytes) {
    for (size_t i = 0; i < this->interests.size(); i++) {
        const PasteInterest & interest = this->interests[i];
        if (interest.type != type) continue;
        SoPathList * paths =
            interest.func(interest.userData, interest.type.c_str(),
                          data, numBytes);
        if (paths) return paths;
    }
    return NULL;
}

// The clipboard of this program, when the one of the system cannot be used:
// the last data copied and its format. A static in an anonymous namespace
// would not be visible to the class members below, so it lives file-global.
namespace {

    struct LocalClipboard {
        bool valid;
        std::string type;
        std::string data;
    };
    LocalClipboard localClipboard = { false, std::string(), std::string() };

    void
    copyLocal(const char * type, const void * data, size_t size) {
        localClipboard.valid = true;
        localClipboard.type = type;
        localClipboard.data.assign(static_cast<const char *>(data), size);
    }

    // The window system cannot be reached without a window: copy and paste
    // then go through the clipboard of the program. (The wxGTK port had a
    // similar guard: a Wayland compositor without seat crashes in GDK.)
    bool
    systemClipboardUsable(void) {
        const bool usable = (Fl::first_window() != NULL);
        static bool warned = false;
        if (!usable && !warned) {
            warned = true;
            SoDebugError::postWarning("SoFlClipboard",
                                      "no window on the display: the clipboard "
                                      "of the system cannot be used, copy and "
                                      "paste work inside this program only");
        }
        return usable;
    }

    bool
    isSceneText(const std::string & text) {
        size_t start = text.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return false;
        return text.compare(start, 9, "#Inventor") == 0 ||
               text.compare(start, 5, "#VRML") == 0;
    }

} // namespace

void
SoFlClipboardP::copyNodes(const std::vector<SoNode *> & nodes) {
    const std::string text = writeNodes(nodes);
    copyLocal(SoFlClipboard::INVENTOR_DATA_TYPE,
              text.data(), text.size());
    if (!systemClipboardUsable()) return;
    // FLTK has one plain text channel: put the Inventor file there. Other
    // programs see it as text as well (an editor shows an Inventor file).
    Fl::copy(text.data(), static_cast<int>(text.size()), 1);
}

// The best data available as paths; NULL if there is none. Raw data of a
// type registered with addPasteInterest() comes first (it lives in the
// clipboard of the program), then the text of the clipboard as an Inventor
// or VRML file.
SoPathList *
SoFlClipboardP::read(void) {
    if (!systemClipboardUsable()) {
        if (!localClipboard.valid) return NULL;
        const LocalClipboard & local = localClipboard;
        SoPathList * paths =
            this->tryInterests(local.type.c_str(),
                               const_cast<char *>(local.data.data()),
                               local.data.size());
        if (paths == NULL &&
            local.type == SoFlClipboard::INVENTOR_DATA_TYPE)
            paths = SoFlClipboard::convertData(local.data.data(),
                                               local.data.size());
        return paths;
    }

    // FLTK has one plain text channel: whatever the clipboard holds comes
    // back as text, scene data as an Inventor file with its "#Inventor"
    // header. handle(FL_PASTE) has run when Fl::paste() returns.
    this->receiver.reset(this);
    Fl::paste(this->receiver, 1);

    const std::string & text = this->receiver.text();

    // The converters of addPasteInterest() come first, in registration
    // order: FLTK carries plain text only, so raw data of a format of the
    // application lives in the clipboard of the program.
    if (localClipboard.valid) {
        const LocalClipboard & local = localClipboard;
        SoPathList * paths =
            this->tryInterests(local.type.c_str(),
                               const_cast<char *>(local.data.data()),
                               local.data.size());
        if (paths) return paths;
    }

    // Then the text of the clipboard as an Inventor or VRML file.
    if (isSceneText(text))
        return SoFlClipboard::convertData(text.data(), text.size());
    return NULL;
}

// *************************************************************************

/*!
  Constructor. \a w, the widget of SoXtClipboard, is not needed with FLTK
  (one application-wide text channel) and is ignored.
*/
SoFlClipboard::SoFlClipboard(Fl_Widget * /* w */) {
    this->pimpl = new SoFlClipboardP;
}

/*!
  Destructor. The data copied stays on the clipboard.
*/
SoFlClipboard::~SoFlClipboard() {
    // detach the FL_PASTE receiver from the event flow before the FLTK
    // display goes away (destruction order at exit)
    this->pimpl->receiver.reset(NULL);
    delete this->pimpl;
}

/*!
  Copies \a node (and its children) to the clipboard as an Inventor 2.1
  ASCII file, in the formats INVENTOR_DATA_TYPE and text.
*/
void
SoFlClipboard::copy(SoNode * node) {
    if (node == NULL) return;
    std::vector<SoNode *> nodes(1, node);
    this->pimpl->copyNodes(nodes);
}

/*!
  Copies the tail of \a path: the object that the path selects.
*/
void
SoFlClipboard::copy(SoPath * path) {
    if (path == NULL || path->getLength() == 0) return;
    path->ref();
    this->copy(path->getTail());
    path->unrefNoDelete();
}

/*!
  Copies the tails of the paths of \a pathList, in order.
*/
void
SoFlClipboard::copy(SoPathList * pathList) {
    if (pathList == NULL) return;
    std::vector<SoNode *> nodes;
    for (int i = 0; i < pathList->getLength(); i++) {
        SoPath * path = (*pathList)[i];
        if (path && path->getLength() > 0) nodes.push_back(path->getTail());
    }
    if (nodes.empty()) return;
    this->pimpl->copyNodes(nodes);
}

/*!
  Copies \a numBytes bytes of \a data under the format name \a dataType of
  the application. Read it back with addPasteInterest().
*/
void
SoFlClipboard::copy(const char * dataType, void * data, size_t numBytes) {
    if (dataType == NULL || data == NULL) return;
    copyLocal(dataType, data, numBytes);
}

/*!
  Reads what copy() put away and invokes \a pasteDoneFunc with \a userData
  and a new SoPathList, which the callback deletes: one path for each object
  at the top level of the pasted data; empty when there is nothing that can
  be read. The converters of addPasteInterest() come first -- for raw data
  copied with copy(dataType, ...) -- then INVENTOR_DATA_TYPE or text that is
  an Inventor or VRML file. The callback is invoked before paste() returns.
*/
void
SoFlClipboard::paste(SoFlClipboardPasteCB * pasteDoneFunc,
                     void * userData) {
    SoPathList * paths = this->pimpl->read();
    if (paths == NULL) paths = new SoPathList;
    if (pasteDoneFunc) pasteDoneFunc(userData, paths);
    else delete paths;
}

/*!
  Tells paste() to read the data of format \a dataType too: \a f converts
  the data into paths (it returns a new SoPathList, or NULL).
*/
void
SoFlClipboard::addPasteInterest(const char * dataType,
                                SoFlClipboardImportCB * pasteImportFunc,
                                void * userData) {
    if (dataType == NULL || pasteImportFunc == NULL) return;
    PasteInterest interest = {dataType, pasteImportFunc, userData};
    this->pimpl->interests.push_back(interest);
}

/*!
  Returns FALSE when the clipboard of the system cannot be used: no window
  on the display (as with a Wayland compositor without seat). Copy and paste
  then go through a clipboard of the program: they work inside the program
  only. SoFl extension.
*/
SbBool
SoFlClipboard::hasSystemClipboard(void) {
    return systemClipboardUsable() ? TRUE : FALSE;
}

/*!
  Reads an Inventor or VRML file from memory: one path for each object at
  the top level. Returns a new SoPathList (deleted by the caller), or NULL
  if the data cannot be read.
*/
SoPathList *
SoFlClipboard::convertData(const void * data, size_t numBytes) {
    if (data == NULL || numBytes == 0) return NULL;
    SoInput in;
    in.setBuffer(const_cast<void *>(data), numBytes);
    if (!in.isValidBuffer()) return NULL;
    SoPathList * paths = new SoPathList;
    for (;;) {
        SoNode * node = NULL;
        if (!SoDB::read(&in, node)) {
            delete paths;
            return NULL;
        }
        if (node == NULL) break;   // end of the data
        paths->append(new SoPath(node));
    }
    return paths;
}
