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
  \class SoFlPrintDialog Inventor/Fl/SoFlPrintDialog.h
  \brief The SoFlPrintDialog class is a dialog to print a scene, on a
  printer or to a file.
  \ingroup components

  The API of SoXtPrintDialog of SGI Open Inventor. The dialog renders the
  scene off screen (SoOffscreenRenderer) at the print size times the
  resolution, then:
  - to a printer: shows the print dialog of the system (Fl_Printer) and
    prints the image at its size on the page (smaller if it does not fit),
    in the chosen orientation;
  - to a file: .ps and .eps give PostScript (the image at its size in
    inches; .ps half an inch from the corner of the page), any other
    extension an image of that format (.png, .jpg, .bmp, .tif...), as far
    as SoOffscreenRenderer supports it.

  The scene is a node or a path (setSceneGraph()). The scene graph of a
  viewer holds no camera, the viewer adds it: when the scene has none, the
  dialog adds a camera that shows all of it and a directional light.
  The before-print callback is the place to set the scene, as SceneViewer
  of SGI does; the after-print callback is invoked also when printing
  failed. SoOffscreenRenderer renders with the GL of a SoFl window on
  screen: show a viewer or a render area first.

  The controls: printer or file, the file name and Browse, the
  orientation, width and height in inches, the resolution in dots per
  inch, Print and Close. getPrintSize(), setResolution(),
  setPrintToFile(), setFileName(), setLandscape(), print() and their get
  functions are SoFl extensions, to set the dialog and print from the
  program. Its title is "Print Dialog".

  Here is a simple, self-contained example (test-code/components/printdialog.cpp):

  \code
  // SoFlPrintDialog: writes the scene to a file with print(), then shows the
  // dialog to print it again (on a printer, or to another file).

  #include <Inventor/Fl/SoFl.h>
  #include <Inventor/Fl/SoFlPrintDialog.h>
  #include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
  #include <Inventor/nodes/SoCone.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <cstdio>

  int
  main(int argc, char ** argv)
  {
      Fl_Window * window = SoFl::init(argc, argv, "printdialog");
      if (window == NULL) return 1;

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
  \endcode

  \sa SoOffscreenRenderer
*/

/*!
  \typedef void SoFlPrintDialogCB(void * userData, SoFlPrintDialog * dialog)
  The before-print and after-print callbacks.
*/

#include "Inventor/Fl/SoFlPrintDialog.h"

#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/SoPath.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>

#include "Inventor/Fl/SoFlInternal.h"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Printer.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Spinner.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

namespace {
    const float DEFAULT_WIDTH = 6.0f;   // inches
    const float DEFAULT_HEIGHT = 4.5f;
    const int DEFAULT_DPI = 150;

    // Widget geometry, in FLTK units.
    const int DIALOG_WIDTH = 380;
    const int MARGIN = 8;
    const int ROW_H = 25;
    const int PREVIEW_H = 120;
    const int LABEL_W = 110;
    const int BUTTON_W = 80;
    const int FIELD_W = DIALOG_WIDTH - MARGIN - LABEL_W - MARGIN;
    // Seven control rows (the last one shows the size of the image), the
    // preview, the buttons and the status line, each followed by a margin:
    // no empty space under the last row.
    const int DIALOG_HEIGHT = MARGIN + 7 * (ROW_H + MARGIN)
                              + PREVIEW_H + MARGIN
                              + ROW_H + MARGIN
                              + ROW_H + MARGIN;

    // File formats for the Browse chooser.
    const char FILE_PATTERNS[] =
        "PostScript (*.ps)\t*.ps\n"
        "Encapsulated PostScript (*.eps)\t*.eps\n"
        "All Files (*)\t*\n";
}

namespace {
    // The image in PostScript, at its size in inches (and so at the
    // resolution of the dialog: SoOffscreenRenderer::writeToPostScript()
    // places it at the resolution of the screen). EPS: at the origin; PS:
    // half an inch from the corner of the page, and showpage.
    bool
    writePostScript(const char * filename, const unsigned char * data,
                    int w, int h, const SbVec2f & inches, bool eps) {
        FILE * fp = fopen(filename, "w");
        if (fp == NULL) return false;
        const double pw = inches[0] * 72.0, ph = inches[1] * 72.0;
        const int margin = eps ? 0 : 36;
        fprintf(fp, eps ? "%%!PS-Adobe-3.0 EPSF-3.0\n" : "%%!PS-Adobe-3.0\n");
        fprintf(fp, "%%%%BoundingBox: %d %d %d %d\n", margin, margin,
                margin + (int) ceil(pw), margin + (int) ceil(ph));
        fprintf(fp, "%%%%Creator: SoFlPrintDialog\n");
        fprintf(fp, "%%%%Pages: 1\n%%%%EndComments\n");
        fprintf(fp, "save\n/line %d string def\n", w * 3);
        fprintf(fp, "%d %d translate\n%.4f %.4f scale\n", margin, margin, pw, ph);
        fprintf(fp, "%d %d 8 [%d 0 0 %d 0 %d]\n", w, h, w, -h, h);
        fprintf(fp, "{currentfile line readhexstring pop} false 3 colorimage\n");
        static const char HEX[] = "0123456789abcdef";
        const size_t n = size_t(w) * h * 3;
        for (size_t i = 0; i < n; i++) {
            fputc(HEX[data[i] >> 4], fp);
            fputc(HEX[data[i] & 15], fp);
            if (i % 36 == 35) fputc('\n', fp);
        }
        fprintf(fp, "\nrestore\n");
        if (!eps) fprintf(fp, "showpage\n");
        fprintf(fp, "%%%%EOF\n");
        const bool ok = !ferror(fp);
        return fclose(fp) == 0 && ok;
    }

    // The sides of the image are limited so that the sizes of the controls
    // (36000 x 36000 pixels at 30 inches and 1200 dpi) neither overflow the
    // short of SbVec2s nor the allocations of a render:
    // 16384 x 16384 x 3 bytes = 805 MB, still huge but representable.
    const float MAX_SIDE = 16384.0f;

    // Lowercase extension of filename (without the dot), or "".
    SbString
    fileExtension(const char * filename) {
        const char * dot = filename ? strrchr(filename, '.') : NULL;
        if (dot == NULL || dot[1] == '\0') return SbString("");
        std::string ext(dot + 1);
        for (size_t i = 0; i < ext.size(); i++) {
            if (ext[i] >= 'A' && ext[i] <= 'Z') ext[i] = char(ext[i] - 'A' + 'a');
        }
        return SbString(ext.c_str());
    }
}

// The preview canvas: an Fl_Box drawing the last rendered page scaled to
// fit its box (the same image printed or written). FLTK keeps it in sync
// on redraws; no GL context is needed for it.
class SoFlPreviewBox : public Fl_Box {
public:
    SoFlPreviewBox(int x, int y, int w_, int h_)
            : Fl_Box(x, y, w_, h_), image(NULL) {
        this->box(FL_DOWN_BOX);
        this->color(FL_WHITE);
    }

    ~SoFlPreviewBox() override {
        delete this->image;
    }

    void setImage(const unsigned char * data, int w_, int h_) {
        delete this->image;
        this->image = NULL;
        if (data == NULL || w_ <= 0 || h_ <= 0) { this->redraw(); return; }
        unsigned char * copy = new unsigned char[size_t(w_) * h_ * 3];
        memcpy(copy, data, size_t(w_) * h_ * 3);
        // The longer constructor records alloc_array itself: deleting the
        // image frees copy. Set explicitly for older FLTK versions too.
        this->image = new Fl_RGB_Image(copy,
                                       size_t(w_) * h_ * 3,
                                       w_, h_, 3, w_ * 3);
        this->image->alloc_array = 1;
        this->redraw();
    }

protected:
    void draw() override {
        draw_box();
        if (this->image != NULL && this->image->w() > 0 && this->image->h() > 0) {
            const int bw = this->w() - Fl::box_dw(this->box());
            const int bh = this->h() - Fl::box_dh(this->box());
            if (bw > 0 && bh > 0) {
                const double fitw = double(bw) / this->image->w();
                const double fith = double(bh) / this->image->h();
                const double fit = std::min(fitw, fith);
                const int dw = std::max(1, int(this->image->w() * fit));
                const int dh = std::max(1, int(this->image->h() * fit));
                fl_push_clip(this->x() + Fl::box_dx(this->box()),
                             this->y() + Fl::box_dy(this->box()), bw, bh);
                this->image->draw(this->x() + Fl::box_dx(this->box())
                                  + (bw - dw) / 2,
                                  this->y() + Fl::box_dy(this->box())
                                  + (bh - dh) / 2,
                                  dw, dh);
                fl_pop_clip();
            }
        }
    }

private:
    Fl_RGB_Image * image;
};

class SoFlPrintDialogP {
public:
    explicit SoFlPrintDialogP(SoFlPrintDialog *);

    SoFlPrintDialogP(const SoFlPrintDialogP &) = delete;
    SoFlPrintDialogP & operator=(const SoFlPrintDialogP &) = delete;

    SoFlPrintDialog * api;

    SoNode * root;
    SoPath * path;
    SoGLRenderAction * action;
    SbVec2f inches;
    int dpi;
    SbBool toFile;
    SbBool landscape;
    SbString fileName;

    // The last rendered RGB image (dialog-owned copy) shown in the
    // preview canvas and reused for printing/writing.
    std::vector<unsigned char> renderData;
    int renderWidth, renderHeight;
    SoFlPrintDialogCB * beforeCB;
    void * beforeData;
    SoFlPrintDialogCB * afterCB;
    void * afterData;

    Fl_Window * form;
    // the application may delete the window of an embedded dialog
    std::unique_ptr<Fl_Widget_Tracker> formTracker;
    Fl_Choice * destination;
    Fl_Input * fileField;
    Fl_Button * browse;
    Fl_Choice * orientation;
    Fl_Spinner * widthField;
    Fl_Spinner * heightField;
    Fl_Spinner * dpiField;
    Fl_Box * pixels;
    SoFlPreviewBox * previewCanvas;
    Fl_Box * status;

    static void onDestinationCB(Fl_Widget *, void *);
    static void onFileNameCB(Fl_Widget *, void *);
    static void onBrowseCB(Fl_Widget *, void *);
    static void onOrientationCB(Fl_Widget *, void *);
    static void onWidthCB(Fl_Widget *, void *);
    static void onHeightCB(Fl_Widget *, void *);
    static void onDpiCB(Fl_Widget *, void *);
    static void onPrintCB(Fl_Widget *, void *);
    static void onCloseCB(Fl_Widget *, void *);

    bool hasWidgets(void) const {
        return this->form && this->formTracker && !this->formTracker->deleted();
    }
    void build(void);
    void releaseWidgets(void);
    void updateWidgets(void);
    void setStatus(const char * text);
    SbVec2s pixelSize(void) const;
};

SoFlPrintDialogP::SoFlPrintDialogP(SoFlPrintDialog * api_)
        : api(api_), root(NULL), path(NULL), action(NULL),
          inches(DEFAULT_WIDTH, DEFAULT_HEIGHT), dpi(DEFAULT_DPI),
          toFile(TRUE), landscape(FALSE), fileName("scene.ps"),
          renderWidth(0), renderHeight(0),
          beforeCB(NULL), beforeData(NULL), afterCB(NULL), afterData(NULL),
          form(NULL), destination(NULL), fileField(NULL), browse(NULL),
          orientation(NULL), widthField(NULL), heightField(NULL),
          dpiField(NULL), pixels(NULL), previewCanvas(NULL), status(NULL) {
}

// Builds the controls of the dialog. The widgets are created before
// end() of their group so FLTK puts them in it, and get their state from
// updateWidgets().
void
SoFlPrintDialogP::build(void) {
    Fl_Group * current = Fl_Group::current();

    // The dialog window: buildWidget() adds it to the parent shell when
    // embedded, SoFlComponent::setBaseWidget() handles the rest.
    Fl_Window * form = new Fl_Window(0, 0, DIALOG_WIDTH, DIALOG_HEIGHT);
    this->form = form;
    this->formTracker.reset(new Fl_Widget_Tracker(form));

    const int x = MARGIN;
    int y = MARGIN;

    // Destination: printer or file.
    this->destination = new Fl_Choice(x + LABEL_W, y, FIELD_W, ROW_H,
                                      "Print to:");
    this->destination->align(FL_ALIGN_LEFT);
    this->destination->add("Printer", 0, onDestinationCB, this);
    this->destination->add("File", 0, onDestinationCB, this);
    this->destination->tooltip("Print on a printer of the system, or write a file");
    y += ROW_H + MARGIN;

    // File row: field and Browse button.
    this->fileField = new Fl_Input(x + LABEL_W, y,
                                   FIELD_W - 80, ROW_H, "File:");
    this->fileField->align(FL_ALIGN_LEFT);
    this->fileField->callback(onFileNameCB, this);
    this->fileField->when(FL_WHEN_CHANGED);
    this->fileField->tooltip("The file to write: .ps or .eps for PostScript, "
                             "otherwise an image (.png, .jpg, .bmp, .tif...)");
    this->browse = new Fl_Button(x + LABEL_W + FIELD_W - 80 + 4, y,
                                 76, ROW_H, "Browse...");
    this->browse->callback(onBrowseCB, this);
    this->browse->tooltip("Choose the file to write");
    y += ROW_H + MARGIN;

    // Orientation: portrait or landscape.
    this->orientation = new Fl_Choice(x + LABEL_W, y, FIELD_W, ROW_H,
                                      "Orientation:");
    this->orientation->align(FL_ALIGN_LEFT);
    this->orientation->add("Portrait", 0, onOrientationCB, this);
    this->orientation->add("Landscape", 0, onOrientationCB, this);
    this->orientation->tooltip("Orientation of the page on the printer");
    y += ROW_H + MARGIN;

    // Width in inches.
    this->widthField = new Fl_Spinner(x + LABEL_W, y,
                                      FIELD_W, ROW_H, "Width (inches):");
    this->widthField->align(FL_ALIGN_LEFT);
    this->widthField->minimum(0.1);
    this->widthField->maximum(100.0);
    this->widthField->step(0.1);
    this->widthField->format("%.2f");
    this->widthField->type(FL_FLOAT_INPUT);
    this->widthField->callback(onWidthCB, this);
    this->widthField->when(FL_WHEN_CHANGED);
    this->widthField->tooltip("Width of the printed scene, in inches");
    y += ROW_H + MARGIN;

    // Height in inches.
    this->heightField = new Fl_Spinner(x + LABEL_W, y,
                                       FIELD_W, ROW_H, "Height (inches):");
    this->heightField->align(FL_ALIGN_LEFT);
    this->heightField->minimum(0.1);
    this->heightField->maximum(100.0);
    this->heightField->step(0.1);
    this->heightField->format("%.2f");
    this->heightField->type(FL_FLOAT_INPUT);
    this->heightField->callback(onHeightCB, this);
    this->heightField->when(FL_WHEN_CHANGED);
    this->heightField->tooltip("Height of the printed scene, in inches");
    y += ROW_H + MARGIN;

    // Resolution in dots per inch.
    this->dpiField = new Fl_Spinner(x + LABEL_W, y,
                                    FIELD_W, ROW_H, "Resolution (DPI):");
    this->dpiField->align(FL_ALIGN_LEFT);
    this->dpiField->minimum(10.0);
    this->dpiField->maximum(1200.0);
    this->dpiField->step(1.0);
    this->dpiField->format("%d");
    this->dpiField->type(FL_INT_INPUT);
    this->dpiField->callback(onDpiCB, this);
    this->dpiField->when(FL_WHEN_CHANGED);
    this->dpiField->tooltip("Dots per inch of the rendered image");
    y += ROW_H + MARGIN;

    // The size of the image that is rendered.
    this->pixels = new Fl_Box(FL_NO_BOX, x + LABEL_W, y, FIELD_W, ROW_H, "");
    this->pixels->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y += ROW_H + MARGIN;

    // The preview canvas: shows the rendered image scaled to fit.
    this->previewCanvas = new SoFlPreviewBox(x, y,
                                             DIALOG_WIDTH - 2 * MARGIN,
                                             PREVIEW_H);
    this->previewCanvas->tooltip("Preview of the printed page");
    y += PREVIEW_H + MARGIN;

    // Print and Close buttons.
    Fl_Button * printButton = new Fl_Button(
        DIALOG_WIDTH - MARGIN - 2 * BUTTON_W - 8, y,
        BUTTON_W, ROW_H, "Print");
    printButton->callback(onPrintCB, this);
    printButton->tooltip("Render the scene and print it (or write the file)");
    Fl_Button * closeButton = new Fl_Button(
        DIALOG_WIDTH - MARGIN - BUTTON_W, y,
        BUTTON_W, ROW_H, "Close");
    closeButton->callback(onCloseCB, this);
    closeButton->tooltip("Hide the print dialog");
    y += ROW_H + MARGIN;

    // Status line: why printing failed, or that it worked.
    this->status = new Fl_Box(FL_NO_BOX, x, y,
                              DIALOG_WIDTH - 2 * MARGIN, ROW_H, "");
    this->status->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    form->end();
    form->resizable(this->previewCanvas);

    Fl_Group::current(current);

    this->updateWidgets();
}

// Copies the state to the widgets. The set calls of the controls send no
// events while called here.
void
SoFlPrintDialogP::updateWidgets(void) {
    if (!this->hasWidgets()) return;
    this->destination->value(this->toFile ? 1 : 0);
    this->fileField->value(this->fileName.getString());
    const SbBool file = (this->toFile != FALSE);
    if (file) this->fileField->activate();
    else this->fileField->deactivate();
    if (file) this->browse->activate();
    else this->browse->deactivate();
    this->orientation->value(this->landscape ? 1 : 0);
    this->widthField->value(double(this->inches[0]));
    this->heightField->value(double(this->inches[1]));
    this->dpiField->value(double(this->dpi));
    const SbVec2s px = this->pixelSize();
    char text[64];
    snprintf(text, sizeof(text), "Image: %d x %d pixels", px[0], px[1]);
    this->pixels->copy_label(text);
}

// The widgets may outlive the dialog (they belong to the window of the
// application until FLTK deletes them): they must not call it any more.
void
SoFlPrintDialogP::releaseWidgets(void) {
    if (!this->hasWidgets()) return;
    this->destination->clear();     // its items call this object
    this->orientation->clear();
    Fl_Widget * controls[] = {
        this->fileField, this->browse, this->widthField, this->heightField,
        this->dpiField
    };
    for (Fl_Widget * w : controls) w->callback(static_cast<Fl_Callback *>(NULL));
    for (int i = 0; i < this->form->children(); i++) {
        if (Fl_Button * b = dynamic_cast<Fl_Button *>(this->form->child(i)))
            b->callback(static_cast<Fl_Callback *>(NULL));
    }
}

void
SoFlPrintDialogP::setStatus(const char * text) {
    if (this->status && this->hasWidgets()) {
        this->status->label(text);
        this->status->redraw();
    }
}

// The size of the image to render: the print size times the resolution,
// smaller with the same aspect if the GL driver cannot do that big.
SbVec2s
SoFlPrintDialogP::pixelSize(void) const {
    float w = this->inches[0] * this->dpi;
    float h = this->inches[1] * this->dpi;
    const SbVec2s max = SoOffscreenRenderer::getMaximumResolution();
    // too big for the GL driver: smaller, same aspect
    if (max[0] > 0 && max[1] > 0) {
        const float fit = std::min(1.0f, std::min(max[0] / w, max[1] / h));
        w *= fit;
        h *= fit;
    }
    // also too big for the short of SbVec2s and for the allocations
    const float fit = std::min(1.0f, std::min(MAX_SIDE / w, MAX_SIDE / h));
    w *= fit;
    h *= fit;
    return SbVec2s(short(std::max(1.0f, std::floor(w + 0.5f))),
                   short(std::max(1.0f, std::floor(h + 0.5f))));
}

// Renders the scene. A scene without a camera (the scene graph of a
// viewer holds none: the viewer adds it) gets a camera that shows all of
// it and a light. Returns the RGB buffer of the renderer, or NULL.
static const unsigned char *
renderScene(SoFlPrintDialogP * p, SoOffscreenRenderer & renderer,
            const SbViewportRegion & vp, SbVec2s size) {
    SoNode * scene = p->path ? p->path->getHead() : p->root;
    if (scene == NULL) return NULL;
    SoSearchAction search;
    search.setType(SoCamera::getClassTypeId());
    search.setInterest(SoSearchAction::FIRST);
    search.apply(scene);
    if (search.getPath() != NULL) {
        const SbBool rendered =
            p->path ? renderer.render(p->path) : renderer.render(p->root);
        if (!rendered)
            return NULL;
    } else {
        SoSeparator * wrapper = new SoSeparator;
        wrapper->ref();
        SoPerspectiveCamera * camera = new SoPerspectiveCamera;
        wrapper->addChild(camera);
        wrapper->addChild(new SoDirectionalLight);
        wrapper->addChild(scene);
        camera->viewAll(scene, vp);
        const SbBool ok = renderer.render(wrapper);
        wrapper->unref();
        if (!ok) return NULL;
    }
    // GL rows go up from the bottom: flip them for FLTK and files.
    const int w = size[0], h = size[1];
    const unsigned char * src = renderer.getBuffer();
    if (src == NULL) return NULL;
    p->renderData.resize(size_t(w) * h * 3);
    for (int y = 0; y < h; y++)
        memcpy(p->renderData.data() + size_t(y) * w * 3,
               src + size_t(h - 1 - y) * w * 3, size_t(w) * 3);
    p->renderWidth = w;
    p->renderHeight = h;
    return p->renderData.data();
}

// Writes the image to a file. .ps and .eps: PostScript of the flipped
// image at its size in inches; any other extension: an image file that
// SoOffscreenRenderer supports, from its own buffer.
static SbBool
writeFile(SoOffscreenRenderer & renderer, const SbString & fileName,
          const unsigned char * flipped, int w, int h,
          const SbVec2f & inches) {
    if (fileName.getLength() == 0) return FALSE;
    const SbString ext = fileExtension(fileName.getString());
    if (ext == "ps" || ext == "eps") {
        return writePostScript(fileName.getString(), flipped, w, h,
                               inches, ext == "eps") ? TRUE : FALSE;
    }
    return renderer.writeToFile(SbString(fileName.getString()),
                                SbName(ext.getString()));
}

// Prints the image with Fl_Printer: the print dialog of the system
// first, then the image at its size on the page, smaller if it does not
// fit, centered.
static SbBool
printToPrinter(const unsigned char * data, int w, int h,
               const SbVec2f & inches, SbBool landscape) {
    Fl_Printer printer;
    int frompage = 1, topage = 1;
    if (printer.begin_job(1, &frompage, &topage) != 0) return FALSE;
    if (printer.begin_page() != 0) { printer.end_job(); return FALSE; }
    int pw = 0, ph = 0;
    printer.printable_rect(&pw, &ph);
    if (pw <= 0 || ph <= 0 || data == NULL || w <= 0 || h <= 0) {
        printer.end_page();
        printer.end_job();
        return FALSE;
    }
    // The image on the page: its size in points (72 per inch), smaller
    // if it does not fit on the printable area (90 percent of it).
    double iw = inches[0] * 72.0, ih = inches[1] * 72.0;
    const double fit = std::min(1.0,
                                std::min(pw * 0.9 / iw, ph * 0.9 / ih));
    iw *= fit;
    ih *= fit;
    Fl_RGB_Image image(data, w, h);
    const double scale = iw / w;
    printer.scale(float(scale), ih / h);
    printer.origin(int((pw - iw) / 2 + 0.5), int((ph - ih) / 2 + 0.5));
    image.draw(0, 0);
    printer.end_page();
    printer.end_job();
    (void) landscape;   // the orientation is set in the system dialog
    return TRUE;
}

// Widget callbacks: FLTK C callbacks dispatching to the private part.

void
SoFlPrintDialogP::onDestinationCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    p->toFile = p->destination->value() == 1;
    p->updateWidgets();
}

void
SoFlPrintDialogP::onFileNameCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    const char * value = p->fileField->value();
    p->fileName = value ? value : "";
}

void
SoFlPrintDialogP::onBrowseCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    Fl_Native_File_Chooser chooser;
    chooser.type(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
    chooser.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM |
                    Fl_Native_File_Chooser::USE_FILTER_EXT);
    chooser.title("Print to file");
    chooser.filter(FILE_PATTERNS);
    chooser.preset_file(p->fileName.getString());
    if (chooser.show() != 0) return;   // cancelled or failed
    const char * name = chooser.filename();
    if (name == NULL || name[0] == '\0') return;
    p->fileName = name;
    p->updateWidgets();
}

void
SoFlPrintDialogP::onOrientationCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    p->landscape = p->orientation->value() == 1;
}

void
SoFlPrintDialogP::onWidthCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    p->inches[0] = float(p->widthField->value());
    p->updateWidgets();
}

void
SoFlPrintDialogP::onHeightCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    p->inches[1] = float(p->heightField->value());
    p->updateWidgets();
}

void
SoFlPrintDialogP::onDpiCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    p->dpi = int(p->dpiField->value());
    p->updateWidgets();
}

void
SoFlPrintDialogP::onPrintCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    PUBLIC(p)->print();
}

void
SoFlPrintDialogP::onCloseCB(Fl_Widget *, void * closure) {
    SoFlPrintDialogP * p = static_cast<SoFlPrintDialogP *>(closure);
    PUBLIC(p)->hide();
}

// *************************************************************************
// SoFlPrintDialog: the public API.
// *************************************************************************

SOFL_OBJECT_SOURCE(SoFlPrintDialog);

/*!
  Constructor: the dialog in \a parent (embedded) or in its own window. It
  prints to the file "scene.ps", 6 x 4.5 inches at 150 dots per inch.
*/
SoFlPrintDialog::SoFlPrintDialog(Fl_Window * parent, const char * name,
                                 SbBool embed)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlPrintDialogP(this);
    this->constructor(TRUE);
}

/*!
  Constructor with the render action to use (see setGLRenderAction()).
*/
SoFlPrintDialog::SoFlPrintDialog(SoGLRenderAction * action, Fl_Window * parent,
                                 const char * name, SbBool embed)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlPrintDialogP(this);
    PRIVATE(this)->action = action;
    this->constructor(TRUE);
}

/*!
  Protected constructor, for the derived classes: with \a build FALSE they
  build the widgets themselves.
*/
SoFlPrintDialog::SoFlPrintDialog(Fl_Window * parent, const char * name,
                                 SbBool embed, SbBool build)
        : SoFlComponent(parent, name, embed) {
    PRIVATE(this) = new SoFlPrintDialogP(this);
    this->constructor(build);
}

void
SoFlPrintDialog::constructor(SbBool build) {
    this->setClassName("SoFlPrintDialog");
    if (build) {
        Fl_Window * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        if (this->isTopLevelShell()) {
            this->setSize(SbVec2s(short(DIALOG_WIDTH),
                                  short(DIALOG_HEIGHT)));
        }
    }
}

/*!
  Destructor. Unref's the scene; the render action is not deleted.
*/
SoFlPrintDialog::~SoFlPrintDialog() {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->releaseWidgets();
    if (p->root) p->root->unref();
    if (p->path) p->path->unref();
    delete p;
    this->pimpl = NULL;
}

/*!
  Builds the controls of the dialog in \a parent.
*/
Fl_Window *
SoFlPrintDialog::buildWidget(Fl_Window * parent) {
    SoFlPrintDialogP * p = PRIVATE(this);
    Fl_Group * current = Fl_Group::current();
    p->build();
    Fl_Window * form = p->form;
    form->copy_label(this->getDefaultTitle());
    if (parent != NULL && parent != form) {
        SoFlInternal::addToParent(parent, form);
        form->set_visible();
        form->resize(0, 0, parent->w(), parent->h());
    }
    Fl_Group::current(current);
    return form;
}

/*!
  Sets the scene to print: \a path (ref'ed). Replaces a node set before.
*/
void
SoFlPrintDialog::setSceneGraph(SoPath * path) {
    SoFlPrintDialogP * p = PRIVATE(this);
    if (path) path->ref();
    if (p->path) p->path->unref();
    if (p->root) p->root->unref();
    p->root = NULL;
    p->path = path;
}

/*!
  Sets the scene to print: \a root (ref'ed). Replaces a path set before.
*/
void
SoFlPrintDialog::setSceneGraph(SoNode * root) {
    SoFlPrintDialogP * p = PRIVATE(this);
    if (root) root->ref();
    if (p->root) p->root->unref();
    if (p->path) p->path->unref();
    p->path = NULL;
    p->root = root;
}

/*!
  Returns the node set with setSceneGraph(), or NULL.
*/
SoNode *
SoFlPrintDialog::getSceneGraph(void) {
    return PRIVATE(this)->root;
}

/*!
  Returns the path set with setSceneGraph(), or NULL.
*/
SoPath *
SoFlPrintDialog::getSceneGraphPath(void) {
    return PRIVATE(this)->path;
}

/*!
  Sets the render action of the off screen rendering (for example the one
  of a viewer, with its transparency type); NULL: one of its own. Its
  viewport is changed while printing and then given back. The dialog does
  not delete it.
*/
void
SoFlPrintDialog::setGLRenderAction(const SoGLRenderAction * action) {
    PRIVATE(this)->action = const_cast<SoGLRenderAction *>(action);
}

/*!
  Returns the render action set, or NULL.
*/
SoGLRenderAction *
SoFlPrintDialog::getGLRenderAction(void) {
    return PRIVATE(this)->action;
}

/*!
  Sets the size of the printed scene, in inches (at least 0.1).
*/
void
SoFlPrintDialog::setPrintSize(const SbVec2f & inches) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->inches = SbVec2f(std::max(0.1f, inches[0]), std::max(0.1f, inches[1]));
    p->updateWidgets();
}

/*!
  Sets the size of the printed scene from a size in pixels, as the size of
  a render area: the size it has on the screen
  (SoOffscreenRenderer::getScreenPixelsPerInch()). A size not set
  (<= 0) keeps the current print size.
*/
void
SoFlPrintDialog::setPrintSize(const SbVec2s & pixels) {
    if (pixels[0] <= 0 || pixels[1] <= 0) return;
    const float ppi = SoOffscreenRenderer::getScreenPixelsPerInch();
    this->setPrintSize(SbVec2f(pixels[0] / ppi, pixels[1] / ppi));
}

/*!
  Sets the callback invoked when printing starts, before the scene is
  read: it can set the scene and hide what must not be printed.
*/
void
SoFlPrintDialog::setBeforePrintCallback(SoFlPrintDialogCB * callback,
                                        void * userData) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->beforeCB = callback;
    p->beforeData = userData;
}

/*!
  Sets the callback invoked when printing ends, also when it failed.
*/
void
SoFlPrintDialog::setAfterPrintCallback(SoFlPrintDialogCB * callback,
                                       void * userData) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->afterCB = callback;
    p->afterData = userData;
}

/*!
  Returns the size of the printed scene, in inches. SoFl extension.
*/
SbVec2f
SoFlPrintDialog::getPrintSize(void) const {
    return PRIVATE(this)->inches;
}

/*!
  Sets the resolution of the rendered image, in dots per inch (10 to
  1200). SoFl extension.
*/
void
SoFlPrintDialog::setResolution(int dpi) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->dpi = std::max(10, std::min(1200, dpi));
    p->updateWidgets();
}

/*!
  Returns the resolution, in dots per inch. SoFl extension.
*/
int
SoFlPrintDialog::getResolution(void) const {
    return PRIVATE(this)->dpi;
}

/*!
  TRUE: print() writes the file of setFileName(); FALSE: it prints on a
  printer. SoFl extension.
*/
void
SoFlPrintDialog::setPrintToFile(SbBool toFile) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->toFile = toFile;
    p->updateWidgets();
}

/*!
  Returns TRUE when printing to a file. SoFl extension.
*/
SbBool
SoFlPrintDialog::isPrintToFile(void) const {
    return PRIVATE(this)->toFile;
}

/*!
  Sets the file to write; its extension gives the format. SoFl extension.
*/
void
SoFlPrintDialog::setFileName(const char * filename) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->fileName = filename ? filename : "";
    p->updateWidgets();
}

/*!
  Returns the file to write. SoFl extension.
*/
const char *
SoFlPrintDialog::getFileName(void) const {
    return PRIVATE(this)->fileName.getString();
}

/*!
  Sets the orientation of the page on the printer. SoFl extension.
*/
void
SoFlPrintDialog::setLandscape(SbBool landscape) {
    SoFlPrintDialogP * p = PRIVATE(this);
    p->landscape = landscape;
    p->updateWidgets();
}

/*!
  Returns TRUE for a landscape page. SoFl extension.
*/
SbBool
SoFlPrintDialog::isLandscape(void) const {
    return PRIVATE(this)->landscape;
}

/*!
  Prints, as the Print button: invokes the before-print callback, renders
  the scene and prints it or writes the file, invokes the after-print
  callback. Returns TRUE if it worked; otherwise the dialog shows why.
  On a printer, the print dialog of the system is shown first. SoFl
  extension.
*/
SbBool
SoFlPrintDialog::print(void) {
    SoFlPrintDialogP * p = PRIVATE(this);
    // the before callback usually sets the scene
    if (p->beforeCB) p->beforeCB(p->beforeData, this);
    SbBool ok = FALSE;
    if (p->root == NULL && p->path == NULL) {
        p->setStatus("No scene to print");
    } else {
        const SbVec2s size = p->pixelSize();
        SbViewportRegion vp(size);
        vp.setPixelsPerInch((float) p->dpi);
        SoOffscreenRenderer renderer(vp);
        SbViewportRegion savedRegion;
        if (p->action) {
            savedRegion = p->action->getViewportRegion();
            p->action->setViewportRegion(vp);
            renderer.setGLRenderAction(p->action);
        }
        renderer.setComponents(SoOffscreenRenderer::RGB);
        const unsigned char * data =
            renderScene(p, renderer, vp, size);
        // The preview shows the same image that is printed or written.
        if (data != NULL && p->previewCanvas)
            p->previewCanvas->setImage(data, p->renderWidth,
                                       p->renderHeight);
        if (data == NULL) {
            p->setStatus("Cannot render the scene off screen");
        } else if (p->toFile) {
            ok = writeFile(renderer, p->fileName, data,
                           p->renderWidth, p->renderHeight,
                           p->inches);
            if (!ok)
                p->setStatus(p->fileName.getLength() == 0
                             ? "No file name" : "Cannot write the file");
            else
                p->setStatus("File written");
        } else {
            ok = printToPrinter(data,
                                p->renderWidth, p->renderHeight,
                                p->inches, p->landscape);
            if (!ok)
                p->setStatus("Printing cancelled or failed");
            else
                p->setStatus("Printed");
        }
        if (p->action) p->action->setViewportRegion(savedRegion);
    }
    if (p->afterCB) p->afterCB(p->afterData, this);
    return ok;
}

const char *
SoFlPrintDialog::getDefaultWidgetName(void) const {
    return "SoFlPrintDialog";
}

const char *
SoFlPrintDialog::getDefaultTitle(void) const {
    return "Print Dialog";
}

const char *
SoFlPrintDialog::getDefaultIconTitle(void) const {
    return "Print";
}
