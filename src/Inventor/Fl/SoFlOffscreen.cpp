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


#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "Inventor/Fl/SoFlOffscreen.h"
#include "Inventor/Fl/widgets/SoFlGLArea.h"

#include "sofldefs.h"

#include <Inventor/C/basic.h>
#include <Inventor/errors/SoDebugError.h>

#include <cstdlib>
#include <cstring>

#if defined(__COIN__) && !defined(_WIN32)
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
#ifndef GL_FRAMEBUFFER_BINDING
#define GL_FRAMEBUFFER_BINDING 0x8CA6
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

    // Coin 4.0 (cc_glglue_context_max_dimensions() in glue/gl.cpp) reads
    // the handle returned by create_offscreen as its own GLX context data
    // (struct glxglue_contextdata, in glxglue_context_pbuffer_max()), also
    // when the callbacks are set. The handle therefore starts with a block
    // laid out as that struct, all zero: Coin reads "not a pbuffer" and
    // skips the GLX query. The trailing padding is a safety margin.
    struct GlxContextDataLayout {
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

    // An offscreen context: a framebuffer object in the context of a GL
    // area of SoFl or, as a fallback, the native context of Coin.
    struct OffscreenContext {
        GlxContextDataLayout coinview;  // must be the first member
        unsigned int width;
        unsigned int height;
        void * native{nullptr};          // Coin context, when used as fallback
        SoFlGLArea * area{nullptr};      // the area whose context is used
        SoFlGLArea * previous{nullptr};  // SoFl context current before ours
        bool statesaved{false};
        GLint previousfbo{0};
        const cc_glglue * glue{nullptr};
        GLuint fbo{0};
        GLuint color{0};
        GLuint depth{0};

        OffscreenContext(unsigned int w, unsigned int h) : width(w), height(h) {
            std::memset(&coinview, 0, sizeof(coinview));
        }
    };

    // Calls the native Coin implementation: the callbacks are removed while
    // it runs, so that Coin uses its own code.
    class NativeScope {
    public:
        NativeScope() { cc_glglue_context_set_offscreen_cb_functions(nullptr); }
        ~NativeScope() { cc_glglue_context_set_offscreen_cb_functions(&callbacks); }
    };

    bool
    isAlive(SoFlGLArea * area) {
        for (SoFlGLArea * a : SoFlGLArea::instances())
            if (a == area) return true;
        return false;
    }

    // A GL area shown on screen: its context is made current (the drawing
    // goes to the framebuffer object). The current one is preferred, so
    // that rendering offscreen in the middle of a redraw (a SceneTexture2
    // in a scene) does not switch the context.
    SoFlGLArea *
    findArea(SoFlGLArea * preferred) {
        if (preferred && isAlive(preferred) && preferred->isRealized())
            return preferred;
        SoFlGLArea * current = SoFlGLArea::currentArea();
        if (current && isAlive(current) && current->isRealized())
            return current;
        for (SoFlGLArea * a : SoFlGLArea::instances())
            if (a->isRealized()) return a;
        return nullptr;
    }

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
        if (static_cast<GLint>(ctx->width) > maxsize ||
            static_cast<GLint>(ctx->height) > maxsize) {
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

    // Makes the context of a GL area current and saves its GL state: Coin
    // changes it while it renders, and the area must find it unchanged.
    bool
    makeContextCurrent(OffscreenContext * ctx) {
        SoFlGLArea * area = findArea(ctx->area);
        if (!area) return false;
        if (area != SoFlGLArea::currentArea()) area->makeCurrent();
        ctx->area = area;
        SoFlGLArea::setCurrentArea(area);
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &ctx->previousfbo);
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
        GLenum modes[] = { GL_PROJECTION, GL_TEXTURE, GL_MODELVIEW };
        for (GLenum mode : modes) {
            glMatrixMode(mode);
            glPushMatrix();
        }
        ctx->statesaved = true;
        return true;
    }

    void
    restoreState(OffscreenContext * ctx) {
        if (!ctx->statesaved) return;
        if (ctx->glue)
            cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER,
                                        static_cast<GLuint>(ctx->previousfbo));
        GLenum modes[] = { GL_PROJECTION, GL_TEXTURE, GL_MODELVIEW };
        for (GLenum mode : modes) {
            glMatrixMode(mode);
            glPopMatrix();
        }
        glPopClientAttrib();
        glPopAttrib();
        ctx->statesaved = false;
    }

    // --- callbacks for Coin -----------------------------------------------

    cc_glglue_offscreen_data
    create_offscreen(unsigned int width, unsigned int height) {
        auto * ctx = new OffscreenContext(width, height);
        if (!findArea(nullptr)) {
#if defined(SOFL_COIN_HAS_EGL)
            // No GL area on screen and Coin built with EGL: no context. The
            // EGL offscreen context of Coin 4.0 crashes
            // (eglglue_context_create_offscreen() reads the size from its
            // context data before it allocates it); Coin then reports that
            // it cannot render, as without a GL area on screen.
            delete ctx;
            return nullptr;
#else
            // no GL area on screen yet: the native Coin context
            NativeScope native;
            ctx->native = cc_glglue_context_create_offscreen(width, height);
            if (!ctx->native) {
                delete ctx;
                return nullptr;
            }
#endif
        }
        return ctx;
    }

    SbBool
    make_current(cc_glglue_offscreen_data data) {
        auto * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            return cc_glglue_context_make_current(ctx->native);
        }

        ctx->previous = SoFlGLArea::currentArea();
        if (!makeContextCurrent(ctx)) return FALSE;

        if (!ctx->glue) {
            // The glue holds only the GL entry points: one instance for all
            // the offscreen contexts (Coin 4.0 never frees a glue instance).
            static uint32_t glueid = 0;
            if (glueid == 0) glueid = SoGLCacheContextElement::getUniqueCacheContext();
            ctx->glue = cc_glglue_instance(static_cast<int>(glueid));
            if (!ctx->glue || !cc_glglue_has_framebuffer_objects(ctx->glue)) {
#if SOFL_DEBUG
                SoDebugError::postWarning("SoFlOffscreen::make_current",
                                          "no framebuffer objects in the GL driver");
#endif
                ctx->glue = nullptr;
                restoreState(ctx);
                return FALSE;
            }
        }
        if (ctx->fbo == 0 && !createFramebuffer(ctx)) {
            restoreState(ctx);
            return FALSE;
        }

        cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, ctx->fbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glViewport(0, 0, static_cast<GLsizei>(ctx->width), static_cast<GLsizei>(ctx->height));
        return TRUE;
    }

    void
    reinstate_previous(cc_glglue_offscreen_data data) {
        auto * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            cc_glglue_context_reinstate_previous(ctx->native);
            return;
        }
        restoreState(ctx);
        // make current again the SoFl context that was current before
        if (ctx->previous && ctx->previous != ctx->area && isAlive(ctx->previous))
            ctx->previous->makeCurrent();
        ctx->previous = nullptr;
    }

    void
    destruct(cc_glglue_offscreen_data data) {
        auto * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            cc_glglue_context_destruct(ctx->native);
        }
        else if (ctx->fbo && ctx->area && isAlive(ctx->area) && ctx->area->isRealized()) {
            // The framebuffer belongs to the context of the area: FLTK shares
            // the GL objects of its contexts, but render buffers and
            // framebuffer objects are not shared, so delete them there.
            SoFlGLArea * previous = SoFlGLArea::currentArea();
            if (previous != ctx->area) ctx->area->makeCurrent();
            deleteFramebuffer(ctx);
            if (previous && previous != ctx->area && isAlive(previous))
                previous->makeCurrent();
            SoFlGLArea::setCurrentArea(previous);
        }
        delete ctx;
    }

} // namespace

#endif // SOFL_HAVE_OFFSCREEN_CALLBACKS

void
SoFlOffscreen::install()
{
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
SoFlOffscreen::uninstall()
{
#if SOFL_HAVE_OFFSCREEN_CALLBACKS
    if (!installed) return;
    cc_glglue_context_set_offscreen_cb_functions(nullptr);
    installed = false;
#endif
}

bool
SoFlOffscreen::isInstalled()
{
#if SOFL_HAVE_OFFSCREEN_CALLBACKS
    return installed;
#else
    return false;
#endif
}
