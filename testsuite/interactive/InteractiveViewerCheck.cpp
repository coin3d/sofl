// Interactive checklist of the examiner and plane viewers, driven by
// synthetic FLTK events: each check prints OK or FAIL, the exit code is the
// number of failures. Needs a display (Xvfb in the CI on Linux).
//
// Usage: test_sofl_interactive examiner|plane
#include <Inventor/Fl/SoFl.h>
#include <Inventor/SbTime.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/Fl/viewers/SoFlPlaneViewer.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Gl_Window.H>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>

static int failures = 0;
static void check(bool ok, const char* what, const std::string& info = "") {
    printf("%s  %s %s\n", ok ? "OK  " : "FAIL", what, info.c_str());
    if (!ok) failures++;
}

// Exposes the protected wheels.
template <class V> struct Open : V {
    using V::V;
    Fl_Window* left() { return this->leftWheel; }
    Fl_Window* bottom() { return this->bottomWheel; }
    Fl_Window* right() { return this->rightWheel; }
    SbBool seekMode() const { return this->isSeekMode(); }
};

static void pump(double t = 0.05) {
    double end = SbTime::getTimeOfDay().getValue() + t;
    while (SbTime::getTimeOfDay().getValue() < end) Fl::wait(0.01);
}

static void mouse(Fl_Window* w, int ev, int x, int y, int button = 1) {
    Fl::e_x = x; Fl::e_y = y;
    Fl::e_x_root = w->x_root() + x; Fl::e_y_root = w->y_root() + y;
    Fl::e_keysym = FL_Button + button;
    Fl::e_state = (ev == FL_RELEASE || ev == FL_MOVE) ? 0 : (FL_BUTTON1 << (button - 1));
    Fl::e_clicks = 0; Fl::e_is_click = 0;
    w->handle(ev);
    pump(0.02);
}

static void drag(Fl_Window* w, int x0, int y0, int x1, int y1, int button = 1) {
    mouse(w, FL_PUSH, x0, y0, button);
    for (int i = 1; i <= 10; ++i)
        mouse(w, FL_DRAG, x0 + (x1 - x0) * i / 10, y0 + (y1 - y0) * i / 10, button);
    mouse(w, FL_RELEASE, x1, y1, button);
}

static void key(Fl_Window* w, int keysym) {
    static char empty[1] = {0};
    Fl::e_keysym = keysym; Fl::e_state = 0; Fl::e_text = empty; Fl::e_length = 0;
    w->handle(FL_KEYDOWN); pump(0.02);
    w->handle(FL_KEYUP); pump(0.02);
}

static void wheel(Fl_Window* w, int x, int y, int dy) {
    Fl::e_x = x; Fl::e_y = y; Fl::e_dy = dy; Fl::e_dx = 0; Fl::e_state = 0;
    w->handle(FL_MOUSEWHEEL);
    pump(0.05);
}

static void collect(Fl_Widget* w, std::vector<Fl_Button*>& out) {
    if (auto* b = dynamic_cast<Fl_Button*>(w)) out.push_back(b);
    if (auto* g = w->as_group())
        for (int i = 0; i < g->children(); ++i) collect(g->child(i), out);
}

static Fl_Button* button(Fl_Window* top, const char* tip) {
    std::vector<Fl_Button*> all; collect(top, all);
    for (auto* b : all) if (b->tooltip() && !strcmp(b->tooltip(), tip)) return b;
    return nullptr;
}

static std::string rot(SoCamera* c) {
    float x, y, z, a; SbVec3f ax; c->orientation.getValue().getValue(ax, a);
    ax.getValue(x, y, z);
    char buf[128]; snprintf(buf, sizeof buf, "(%.2f %.2f %.2f / %.2f)", x, y, z, a); return buf;
}
static bool sameRot(const SbRotation& a, const SbRotation& b) { return a.equals(b, 1e-4f); }
static bool samePos(const SbVec3f& a, const SbVec3f& b) { return (a - b).length() < 1e-4f; }

static const char* mode;
static Fl_Window* top;
static SoFlFullViewer* viewer;
static Open<SoFlExaminerViewer>* ex;
static Open<SoFlPlaneViewer>* pl;

static bool isSeek() { return ex ? ex->seekMode() : pl->seekMode(); }

static bool menuSeen = false;
static void closeMenu(void*) {
    Fl_Window* g = Fl::grab();
    menuSeen = (g != nullptr && g != top);
    static char empty[1] = {0};
    Fl::e_keysym = FL_Escape; Fl::e_text = empty; Fl::e_length = 0; Fl::e_state = 0;
    Fl::handle(FL_KEYBOARD, g ? g : Fl::first_window());
}

static void run(void*) {
    Fl_Window* gl = viewer->getGLWidget();
    const int cx = gl->w() / 2, cy = gl->h() / 2;
    printf("--- %s viewer, GL %dx%d (pixels %dx%d), scale %.2f\n", mode, gl->w(), gl->h(),
           viewer->getViewportRegion().getWindowSize()[0],
           viewer->getViewportRegion().getWindowSize()[1],
           Fl::screen_scale(top->screen_num()));
    if (ex) ex->setAnimationEnabled(FALSE);

    // Viewport in pixels = GL size * scale (HiDPI).
    {
        SbVec2s vp = viewer->getViewportRegion().getWindowSize();
        float s = Fl::screen_scale(top->screen_num());
        check(std::abs(vp[0] - std::lround(gl->w() * s)) <= 1 &&
              std::abs(vp[1] - std::lround(gl->h() * s)) <= 1,
              "viewport in pixel = area GL x scala");
    }

    // ESC toggles viewing/interact; the radio buttons follow.
    {
        SbBool v0 = viewer->isViewing();
        key(gl, FL_Escape);
        SbBool v1 = viewer->isViewing();
        Fl_Button* bi = button(top, "Interact");
        Fl_Button* bv = button(top, "View");
        check(v1 != v0, "ESC alterna viewing/interact");
        check(bi && bv && bv->value() == (v1 ? 1 : 0) && bi->value() == (v1 ? 0 : 1),
              "pulsanti Interact/View seguono ESC");
        key(gl, FL_Escape);
        check(viewer->isViewing() == v0, "secondo ESC ripristina la modalità");
        if (bi && bv) {
            bi->do_callback(); pump();
            check(!viewer->isViewing(), "pulsante Interact -> interact");
            bv->do_callback(); pump();
            check(viewer->isViewing(), "pulsante View -> viewing");
        }
    }

    SoCamera* cam = viewer->getCamera();
    if (ex) {
        // Rotation with the left button.
        SbRotation r0 = cam->orientation.getValue();
        drag(gl, cx - 60, cy, cx + 60, cy + 20);
        check(!sameRot(r0, cam->orientation.getValue()), "drag tasto sinistro ruota",
              rot(cam));
        // Pan with the middle button.
        SbVec3f p0 = cam->position.getValue();
        drag(gl, cx, cy, cx + 50, cy + 30, 2);
        check(!samePos(p0, cam->position.getValue()), "drag tasto centrale fa pan");
    }
    else {
        // Plane viewer: left button = translate.
        SbVec3f p0 = cam->position.getValue();
        drag(gl, cx - 50, cy, cx + 50, cy + 20);
        check(!samePos(p0, cam->position.getValue()), "drag tasto sinistro trasla");
    }

    // Mouse wheel = dolly/zoom.
    {
        SbVec3f p0 = cam->position.getValue();
        float h0 = cam->isOfType(SoOrthographicCamera::getClassTypeId())
                   ? static_cast<SoOrthographicCamera*>(cam)->height.getValue() : 0;
        wheel(gl, cx, cy, -3);
        float h1 = cam->isOfType(SoOrthographicCamera::getClassTypeId())
                   ? static_cast<SoOrthographicCamera*>(cam)->height.getValue() : 0;
        check(!samePos(p0, cam->position.getValue()) || h0 != h1, "rotella fa zoom/dolly");
    }

    // Thumbwheels.
    Fl_Window* wheels[3] = { ex ? ex->left() : pl->left(), ex ? ex->bottom() : pl->bottom(),
                             ex ? ex->right() : pl->right() };
    const char* wname[3] = { "ruota sinistra", "ruota in basso", "ruota destra" };
    for (int i = 0; i < 3; ++i) {
        Fl_Window* w = wheels[i];
        if (!w) { check(false, wname[i], "assente"); continue; }
        SbRotation r0 = cam->orientation.getValue();
        SbVec3f p0 = cam->position.getValue();
        float h0 = cam->isOfType(SoOrthographicCamera::getClassTypeId())
                   ? static_cast<SoOrthographicCamera*>(cam)->height.getValue() : 0;
        const bool vert = w->h() > w->w();
        const int mx = w->w() / 2, my = w->h() / 2;
        if (vert) drag(w, mx, my, mx, my - w->h() / 3);
        else drag(w, mx, my, mx + w->w() / 3, my);
        float h1 = cam->isOfType(SoOrthographicCamera::getClassTypeId())
                   ? static_cast<SoOrthographicCamera*>(cam)->height.getValue() : 0;
        check(!sameRot(r0, cam->orientation.getValue()) ||
              !samePos(p0, cam->position.getValue()) || h0 != h1,
              wname[i], "muove la camera");
    }

    // Home / set home / view all.
    {
        Fl_Button* home = button(top, "Home");
        Fl_Button* sethome = button(top, "Set home");
        Fl_Button* all = button(top, "View all");
        check(home && sethome && all, "pulsanti Home/Set home/View all presenti");
        if (home && sethome && all) {
            sethome->do_callback(); pump();
            SbVec3f ph = cam->position.getValue();
            SbRotation rh = cam->orientation.getValue();
            if (ex) drag(gl, cx - 40, cy, cx + 40, cy);
            else drag(gl, cx - 40, cy, cx + 40, cy);
            home->do_callback(); pump();
            check(samePos(ph, cam->position.getValue()) &&
                  sameRot(rh, cam->orientation.getValue()), "Home torna alla posizione salvata");
            wheel(gl, cx, cy, 20);
            SbVec3f pz = cam->position.getValue();
            all->do_callback(); pump();
            check(!samePos(pz, cam->position.getValue()) ||
                  cam->isOfType(SoOrthographicCamera::getClassTypeId()),
                  "View all sposta la camera");
        }
    }

    // Seek.
    {
        Fl_Button* seek = button(top, "Seek");
        check(seek != nullptr, "pulsante Seek presente");
        if (seek) {
            viewer->setDetailSeek(FALSE);
            viewer->setSeekTime(0.2f);
            seek->do_callback(); pump();
            check(isSeek(), "Seek attiva la modalità seek");
            SbVec3f p0 = cam->position.getValue();
            mouse(gl, FL_PUSH, cx, cy); mouse(gl, FL_RELEASE, cx, cy);
            for (int i = 0; i < 100 && isSeek(); ++i) pump(0.05);
            check(!isSeek(), "click in seek: modalità terminata");
            check(!samePos(p0, viewer->getCamera()->position.getValue()), "seek sposta la camera");
        }
    }

    // Camera type toggle.
    {
        Fl_Button* ct = button(top, "Camera type");
        check(ct != nullptr, "pulsante Camera type presente");
        if (ct) {
            SoType t0 = viewer->getCamera()->getTypeId();
            ct->do_callback(); pump();
            SoType t1 = viewer->getCamera()->getTypeId();
            check(t0 != t1, "Camera type cambia tipo di camera",
                  std::string(t0.getName().getString()) + " -> " + t1.getName().getString());
            ct->do_callback(); pump();
            check(viewer->getCamera()->getTypeId() == t0, "secondo click ripristina");
        }
    }

    // Plane viewer X/Y/Z.
    if (pl) {
        struct { const char* tip; SbVec3f dir; } axes[3] = {
            { "View along X", SbVec3f(-1, 0, 0) }, { "View along Y", SbVec3f(0, -1, 0) },
            { "View along Z", SbVec3f(0, 0, -1) } };
        for (auto& a : axes) {
            Fl_Button* b = button(top, a.tip);
            if (!b) { check(false, a.tip, "assente"); continue; }
            b->do_callback(); pump();
            SbVec3f d; viewer->getCamera()->orientation.getValue().multVec(SbVec3f(0, 0, -1), d);
            check(std::fabs(std::fabs(d.dot(a.dir)) - 1) < 1e-3, a.tip);
        }
    }

    // Decorations off/on.
    {
        viewer->setDecoration(FALSE); pump();
        int full = (gl->w() == top->w() && gl->h() == top->h());
        check(full, "senza decorazioni la GL area riempie la finestra");
        viewer->setDecoration(TRUE); pump();
        check(gl->w() < top->w(), "con decorazioni la GL area si restringe");
    }

    // Resize.
    {
        const int gw = gl->w(), gh = gl->h();
        top->size(top->w() + 120, top->h() + 80); pump(0.3);
        check(gl->w() == gw + 120 && gl->h() == gh + 80,
              "la GL area segue il resize della finestra",
              std::to_string(gw) + "x" + std::to_string(gh) + " -> " +
              std::to_string(gl->w()) + "x" + std::to_string(gl->h()));
        SbVec2s vp = viewer->getViewportRegion().getWindowSize();
        float s = Fl::screen_scale(top->screen_num());
        check(std::abs(vp[0] - std::lround(gl->w() * s)) <= 1 &&
              std::abs(vp[1] - std::lround(gl->h() * s)) <= 1,
              "dopo resize il viewport segue la GL area",
              std::to_string(vp[0]) + "x" + std::to_string(vp[1]));
    }

    // Popup menu: right click opens it (modal), ESC closes it.
    {
        menuSeen = false;
        Fl::add_timeout(0.3, closeMenu);
        mouse(gl, FL_PUSH, cx, cy, 3);
        mouse(gl, FL_RELEASE, cx, cy, 3);
        pump(0.5);
        check(menuSeen, "tasto destro apre il menu popup (chiuso con ESC)");
        viewer->setPopupMenuEnabled(FALSE);
        menuSeen = false;
        Fl::add_timeout(0.3, closeMenu);
        mouse(gl, FL_PUSH, cx, cy, 3);
        mouse(gl, FL_RELEASE, cx, cy, 3);
        pump(0.5);
        check(!menuSeen, "menu disabilitato: il tasto destro non lo apre");
        viewer->setPopupMenuEnabled(TRUE);
    }

    SoFl::exitMainLoop();
}

int main(int argc, char** argv) {
    mode = argc > 1 ? argv[1] : "examiner";
    top = SoFl::init(argv[0]);
    SoSeparator* root = new SoSeparator; root->ref();
    root->addChild(new SoCone);
    if (!strcmp(mode, "plane")) viewer = pl = new Open<SoFlPlaneViewer>(top);
    else viewer = ex = new Open<SoFlExaminerViewer>(top);
    viewer->setSceneGraph(root);
    viewer->show();
    SoFl::show(top);
    Fl::add_timeout(1.0, run);
    // Watchdog: a check waiting forever must fail, not hang the CI.
    Fl::add_timeout(90.0, [](void*) {
        printf("FAIL  watchdog: checks not completed in 90 s\n");
        fflush(stdout);
        std::exit(2);
    });
    SoFl::mainLoop();
    // Close: mainLoop returned, now destroy everything.
    if (ex) delete ex; else delete pl;
    root->unref();
    printf("%s  chiusura e distruzione senza crash\n", "OK  ");
    printf("RISULTATO %s: %d errori\n", mode, failures);
    return failures ? 1 : 0;
}
