/**
* @file patch_fps.h
* @author Arves100
* @date 29/09/2026
* @brief FPS CAP patching API
*/
#pragma once

#include <EGL/egl.h>

// FPS_CAP_DIAG enables per-frame render/swap counters and a heartbeat debug
// log line (LOG_DBUG) every 600 Render calls. Default OFF for production builds.
// All other fps-cap messages are always emitted as debug logs.
#ifndef FPS_CAP_DIAG
#define FPS_CAP_DIAG 0
#endif

namespace cocos2d { class CCEGLView; }

// ?Render@CCEGLView@cocos2d@@QAEXXZ (resolved by CCHook, EngineWp8/CCEGLView.h).
// __thiscall on MSVC x86: this in ECX, no other args. __fastcall on MSVC x86
// also puts arg0 in ECX (and arg1 in EDX). Declaring a hook __fastcall with
// a dummy EDX is the idiomatic way to intercept __thiscall under Detours.
// Render is a CCEGLView member, so ECX (self) is the CCEGLView instance.
// EDX carries nothing: Render takes no arguments, so it only holds whatever
// the caller left in that scratch register. The parameter exists purely so
// that __fastcall reads `self` from ECX; it must never be used.
typedef void(__fastcall* Render_t)(
    _In_ cocos2d::CCEGLView* self,
    void* /*unusedEdx*/
    );

// eglSwapBuffers from libEGL.dll (ANGLE), linked through the import library
// generated from libEGL.def. EGLAPIENTRY = KHRONOS_APIENTRY, which is
// __stdcall on Windows.
typedef EGLBoolean(EGLAPIENTRY* eglSwapBuffers_t)(
    _In_ EGLDisplay dpy,
    _In_ EGLSurface surface
    );

struct PatchFPSCAP
{
    PatchFPSCAP();

    void MyRender(
        _In_ cocos2d::CCEGLView* self
    );

    EGLBoolean MySwapBuffers(
        _In_ EGLDisplay dpy,
        _In_ EGLSurface surface
    );

    bool Attach(void);
    void Detach(void);

private:
    // Recomputes m_minFrameTicks for the new cap. cap==0 disables gating.
    void ApplyFpsCap(int cap);

    Render_t TrueRender;
    eglSwapBuffers_t TrueEglSwapBuffers;

    LARGE_INTEGER m_qpcFrequency;
    // QPC timestamp of the last Render that ran the game tick.
    LONGLONG m_lastDraw;
    // Minimum QPC ticks between two game ticks (0 = no gating).
    LONGLONG m_minFrameTicks;

    // Set to 1 each time we actually let the tick + draw run. eglSwapBuffers
    // reads-and-clears this to decide whether to swap or short-circuit. Volatile
    // because both writers and readers run on the UI thread but the compiler
    // shouldn't elide the load/store across our function-call boundaries.
    volatile LONG m_didDraw;

    // One-shot resolver state. 0 = not yet attempted, 1 = in flight, 2 = done.
    // Probed exactly once on the first valid Render call (rather than at attach
    // time) because the offline server may still be starting up when DllMain runs.
    volatile LONG m_fpsResolveState;

#if FPS_CAP_DIAG
    LONGLONG m_renderCalls;
    LONGLONG m_renderSkips;
    LONGLONG m_swapCalls;
    LONGLONG m_swapSkips;
    LONGLONG m_diagLastQpc;
#endif
};

