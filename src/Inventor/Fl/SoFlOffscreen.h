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


#ifndef SOFL_SOFLOFFSCREEN_H
#define SOFL_SOFLOFFSCREEN_H

// Offscreen GL contexts for Coin (SoOffscreenRenderer, and through it the
// SceneTexture2 previews of the common editors and the print dialog),
// made with the GL of SoFl instead of the native GLX/EGL code of Coin.
//
// Coin creates its offscreen contexts with an X pixmap / pbuffer
// ("software" GLX context). That fails on many current systems (Mesa
// without GLX pixmap support, XWayland, Wayland): Coin then warns
// "Couldn't create GLX context" and "render buffer is null". With
// install(), Coin asks SoFl for the offscreen contexts
// (cc_glglue_context_set_offscreen_cb_functions): SoFl makes current the
// context of a SoFlGLArea shown on screen, saves its GL state and renders
// into a framebuffer object of the requested size. FLTK makes no GL
// context of its own for this, but it shares the display lists of all its
// GL windows, so the context of any area will do.
//
// When no SoFlGLArea is shown yet, or the GL driver has no framebuffer
// objects, the native Coin code is used, as before (not with a Coin built
// with EGL: its native offscreen context crashes, see SoFlOffscreen.cpp).
// Not installed on Windows: there Coin creates its offscreen contexts with
// WGL directly, without the callbacks.
// Set SOFL_OFFSCREEN=native in the environment to always use the Coin code.

class SoFlOffscreen {
public:
    static void install();
    static void uninstall();
    static bool isInstalled();
};

#endif // SOFL_SOFLOFFSCREEN_H
