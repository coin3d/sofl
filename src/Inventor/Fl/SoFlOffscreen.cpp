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


#include "Inventor/Fl/SoFlOffscreen.h"

#include <FL/gl.h>
#include <FL/Fl_Gl_Window.H>

#include "sofldefs.h"

#include <Inventor/C/basic.h>
#include <Inventor/errors/SoDebugError.h>

#include <cstdlib>
#include <cstring>

/* __COIN__ is also defined by thirdparty/Inventor/C/basic.h in OIV builds */
#if defined(__COIN__) && !defined(HAVE_OIV) && !defined(_WIN32)
#define SOFL_HAVE_OFFSCREEN_CALLBACKS 1
#else
#define SOFL_HAVE_OFFSCREEN_CALLBACKS 0
#endif

#if SOFL_HAVE_OFFSCREEN_CALLBACKS

#include <Inventor/system/gl.h>
#include <Inventor/C/glue/gl.h>
#include <Inventor/elements/SoGLCacheContextElement.h>

#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_RENDERBUFFER
#define GL_RENDERBUFFER 0x8D41
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT 0x8D00
#endif
#ifndef GL_STENCIL_ATTACHMENT
#define GL_STENCIL_ATTACHMENT 0x8D20
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_DEPTH24_STENCIL8
#define GL_DEPTH24_STENCIL8 0x88F0
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_MAX_RENDERBUFFER_SIZE
#define GL_MAX_RENDERBUFFER_SIZE 0x84E8
#endif

namespace {

    bool installed = false;
    cc_glglue_offscreen_cb_functions callbacks;

    // Coin (cc_glglue_context_max_dimensions() in glue/gl.cpp) reads the
    // handle returned by create_offscreen as its own window system context
    // data (struct glxglue_contextdata in glxglue_context_pbuffer_max(),
    // struct wglglue_contextdata in wglglue_context_pbuffer_max()), also
    // when the callbacks are set. The handle therefore starts with a block
    // laid out as that struct, all zero: Coin reads "not a pbuffer" and
    // skips the window system query. The trailing padding is a safety margin.
    struct ContextDataLayout {
        void * visinfo;
        void * glxcontext;
        unsigned int width, height;
        unsigned long pixmap;
        unsigned long glxpixmap;
        void * storeddisplay;
        unsigned long storeddrawable;
        void * storedcontext;
        int pbuffer;                 // must stay 0 (FALSE)
        void * display;
        void * fbconfig;
        unsigned char padding[64];
    };

    // An offscreen context: either made with FLTK (a hidden Fl_Gl_Window and
    // a framebuffer object) or, as a fallback, the native one of Coin.
    struct OffscreenContext {
        ContextDataLayout coinview;  // must be the first member
        unsigned int width;
        unsigned int height;
        void * native;             // Coin context, when used as fallback
        Fl_Gl_Window * window;     // the drawable the context is current on
        const cc_glglue * glue;
        GLuint fbo;
        GLuint color;
        GLuint depth;

        OffscreenContext(unsigned int w, unsigned int h)
            : width(w), height(h), native(NULL), window(NULL), glue(NULL),
              fbo(0), color(0), depth(0) {
            std::memset(&coinview, 0, sizeof(coinview));
        }
    };

    // A hidden Fl_Gl_Window providing a shareable GL context for the
    // offscreen rendering: it stands for the on-screen window a native
    // GL context is normally made current on. All the rendering goes to
    // the framebuffer objects of the size Coin asks for.
    class OffscreenWindow : public Fl_Gl_Window {
    public:
        static Fl_Gl_Window *
        instance(void) {
            if (!theInstance) {
                if (!Fl_Gl_Window::can_do(FL_RGB8 | FL_DOUBLE | FL_DEPTH)) {
#if SOFL_DEBUG
                    SoDebugError::postWarning("SoFlOffscreen",
                                              "no display available: no "
                                              "OpenGL visual for the offscreen "
                                              "context");
#endif
                    return NULL;
                }
                // A parentless Fl_Gl_Window: show() realizes it at once with
                // its own hidden native window / X drawable. It is kept for
                // the whole library lifetime: destroying it would destroy a
                // context which may still be current or shared elsewhere.
                static OffscreenWindow window(2, 2);
                window.show();
                window.hide();      // realized, but never exposed on screen:
                                    // FLTK sends no expose event to a hidden
                                    // window, so draw() never runs and the
                                    // buffers of Coin stay untouched.
                theInstance = &window;
            }
            return theInstance;
        }

    protected:
        ~OffscreenWindow() { theInstance = NULL; }

    private:
        OffscreenWindow(int w, int h)
            : Fl_Gl_Window(w, h) {
            this->end();                    // nothing goes into this group
            this->mode(FL_RGB8 | FL_DOUBLE | FL_DEPTH);
            this->border(0);
        }

        static Fl_Gl_Window * theInstance;
    };

    Fl_Gl_Window * OffscreenWindow::theInstance = NULL;

    // Calls the native Coin implementation: the callbacks are removed while
    // it runs, so that Coin uses its own code.
    class NativeScope {
    public:
        NativeScope() { cc_glglue_context_set_offscreen_cb_functions(NULL); }
        ~NativeScope() { cc_glglue_context_set_offscreen_cb_functions(&callbacks); }
    };

    void
    deleteFramebuffer(OffscreenContext * ctx) {
        if (!ctx->glue) return;
        if (ctx->fbo) cc_glglue_glDeleteFramebuffers(ctx->glue, 1, &ctx->fbo);
        if (ctx->color) cc_glglue_glDeleteRenderbuffers(ctx->glue, 1, &ctx->color);
        if (ctx->depth) cc_glglue_glDeleteRenderbuffers(ctx->glue, 1, &ctx->depth);
        ctx->fbo = ctx->color = ctx->depth = 0;
    }

    bool
    createFramebuffer(OffscreenContext * ctx) {
        const cc_glglue * glue = ctx->glue;
        GLint maxsize = 0;
        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxsize);
        if ((GLint) ctx->width > maxsize || (GLint) ctx->height > maxsize) {
            // Coin retries with smaller tiles
            return false;
        }

        cc_glglue_glGenFramebuffers(glue, 1, &ctx->fbo);
        cc_glglue_glBindFramebuffer(glue, GL_FRAMEBUFFER, ctx->fbo);

        cc_glglue_glGenRenderbuffers(glue, 1, &ctx->color);
        cc_glglue_glBindRenderbuffer(glue, GL_RENDERBUFFER, ctx->color);
        cc_glglue_glRenderbufferStorage(glue, GL_RENDERBUFFER, GL_RGBA8,
                                        ctx->width, ctx->height);
        cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                            GL_RENDERBUFFER, ctx->color);

        // depth and stencil; depth only if the driver refuses the pair
        cc_glglue_glGenRenderbuffers(glue, 1, &ctx->depth);
        cc_glglue_glBindRenderbuffer(glue, GL_RENDERBUFFER, ctx->depth);
        cc_glglue_glRenderbufferStorage(glue, GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
                                        ctx->width, ctx->height);
        cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                            GL_RENDERBUFFER, ctx->depth);
        cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
                                            GL_RENDERBUFFER, ctx->depth);
        if (cc_glglue_glCheckFramebufferStatus(glue, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
                                                GL_RENDERBUFFER, 0);
            cc_glglue_glRenderbufferStorage(glue, GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                                            ctx->width, ctx->height);
            cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                                GL_RENDERBUFFER, ctx->depth);
        }
        cc_glglue_glBindRenderbuffer(glue, GL_RENDERBUFFER, 0);

        if (cc_glglue_glCheckFramebufferStatus(glue, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            cc_glglue_glBindFramebuffer(glue, GL_FRAMEBUFFER, 0);
            deleteFramebuffer(ctx);
            return false;
        }
        return true;
    }

    // Makes the hidden shared window current (realizing it if needed).
    bool
    makeWindowCurrent(OffscreenContext * ctx) {
#if defined(SOFL_COIN_HAS_EGL)
        // No shown area and Coin built with EGL: no context. The EGL
        // offscreen context of Coin crashes when created without a display
        // to clone (eglglue_context_create_offscreen() reads the size from
        // its context data before it allocates it); report no context at
        // once: Coin then reports that it cannot render.
#if SOFL_DEBUG
        SoDebugError::postWarning("SoFlOffscreen::makeWindowCurrent",
                                  "Coin built with EGL: offscreen rendering "
                                  "needs a shown SoFl viewer");
#endif
        return false;
#else /* !SOFL_COIN_HAS_EGL */
        Fl_Gl_Window * window = OffscreenWindow::instance();
        if (!window) return false;
        window->make_current();
        ctx->window = window;
        return true;
#endif /* !SOFL_COIN_HAS_EGL */
    }

    // --- callbacks for Coin -----------------------------------------------

    cc_glglue_offscreen_data
    create_offscreen(unsigned int width, unsigned int height) {
#if defined(SOFL_COIN_HAS_EGL)
        (void) width; (void) height;
        return NULL;   // see makeWindowCurrent()
#else /* !SOFL_COIN_HAS_EGL */
#if SOFL_DEBUG && 0   // enable to trace the offscreen creation requests
        SoDebugError::postInfo("SoFlOffscreen::create_offscreen",
                               "%ux%u", width, height);
#endif

        OffscreenContext * ctx = new OffscreenContext(width, height);
        // no realized on-screen window yet: use the native Coin context.
        // (Coin's own software path works everywhere but it is slow.)
        if (!OffscreenWindow::instance()) {
            NativeScope native;
            ctx->native = cc_glglue_context_create_offscreen(width, height);
            if (!ctx->native) {
                delete ctx;
                return NULL;
            }
        }
        return ctx;

#endif /* !SOFL_COIN_HAS_EGL */
    }

    SbBool
    make_current(cc_glglue_offscreen_data data) {
        OffscreenContext * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            return cc_glglue_context_make_current(ctx->native);
        }

        if (!makeWindowCurrent(ctx)) return FALSE;

        if (!ctx->glue) {
            // The glue holds only the GL entry points: one instance for all
            // the offscreen contexts (Coin never frees a glue instance).
            static uint32_t glueid = 0;
            if (glueid == 0) glueid = SoGLCacheContextElement::getUniqueCacheContext();
            ctx->glue = cc_glglue_instance(glueid);
            if (!ctx->glue || !cc_glglue_has_framebuffer_objects(ctx->glue)) {
#if SOFL_DEBUG
                SoDebugError::postWarning("SoFlOffscreen::make_current",
                                          "no framebuffer objects in the GL driver");
#endif
                ctx->glue = NULL;
                return FALSE;
            }
        }
        if (ctx->fbo == 0 && !createFramebuffer(ctx)) return FALSE;

        cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, ctx->fbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glViewport(0, 0, ctx->width, ctx->height);
        return TRUE;
    }

    void
    reinstate_previous(cc_glglue_offscreen_data data) {
        OffscreenContext * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            cc_glglue_context_reinstate_previous(ctx->native);
            return;
        }
        if (ctx->glue && ctx->window && ctx->window->shown()) {
            // only unbind when the drawable still exists: the window can be
            // destroyed between make_current() and here.
            cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, 0);
        }
        ctx->window = NULL;
    }

    void
    destruct(cc_glglue_offscreen_data data) {
        OffscreenContext * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            cc_glglue_context_destruct(ctx->native);
        }
        else if (ctx->window && ctx->window->shown()) {
            if (ctx->fbo && makeWindowCurrent(ctx)) {
                if (ctx->glue) cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, 0);
                deleteFramebuffer(ctx);
            }
        }
        delete ctx;
    }

} // namespace

#endif // SOFL_HAVE_OFFSCREEN_CALLBACKS

void
SoFlOffscreen::install(void) {
#if SOFL_HAVE_OFFSCREEN_CALLBACKS
    if (installed) return;
    const char * env = std::getenv("SOFL_OFFSCREEN");
    if (env && std::strcmp(env, "native") == 0) return;

    callbacks.create_offscreen = create_offscreen;
    callbacks.make_current = make_current;
    callbacks.reinstate_previous = reinstate_previous;
    callbacks.destruct = destruct;
    cc_glglue_context_set_offscreen_cb_functions(&callbacks);
    installed = true;
#endif
}

void
SoFlOffscreen::uninstall(void) {
#if SOFL_HAVE_OFFSCREEN_CALLBACKS
    if (!installed) return;
    cc_glglue_context_set_offscreen_cb_functions(NULL);
    installed = false;
#endif
}

bool
SoFlOffscreen::isInstalled(void) {
#if SOFL_HAVE_OFFSCREEN_CALLBACKS
    return installed;
#else
    return false;
#endif
}
