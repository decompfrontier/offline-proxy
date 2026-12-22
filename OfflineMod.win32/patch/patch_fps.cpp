/**
* @file fps_cap.cpp
* @brief Throttle the cocos2d render loop to the configured FPS cap ([config] fps, or the server value) without desync.
*
* Two hooks work together. Hooking Render alone causes ghosting (the XAML
* page still calls eglSwapBuffers every vblank, presenting stale back-buffer
* content) and input lag (CCEGLView::ProcessEvents only runs inside Render,
* so pointer events queue up across skipped frames). The combined hook fixes
* both:
*
*   1. ?Render@CCEGLView@cocos2d@@QAEXXZ  (libcocos2d_..._Windows_8.1.dll)
*      Replaced with a mimic that always drains the pointer-event queue but
*      gates the game tick (CCDirector::mainLoop, see EngineWp8/CCDirector.h) by QPC.
*      Sets m_didDraw=1 only when the tick actually ran.
*
*   2. eglSwapBuffers  (libEGL.dll)
*      Returns EGL_TRUE without swapping when m_didDraw is 0 — the back
*      buffer wasn't redrawn this vblank, so swapping it would just present
*      stale or partial content.
*
* Net effect: game logic + draw cadence = FPS cap, display update cadence =
* FPS cap (no ghost), input handling = display refresh (responsive clicks).
*
* The Render mimic mirrors the original prologue checks of
* CCEGLView::m_running and m_initialized (+0x138 / +0x139, see
* EngineWp8/CCEGLView.h). Those offsets are specific to
* libcocos2d_v2.2.5_Windows_8.1.dll and would need re-derivation for any
* other cocos2d build.
*/
#include "pch.h"
#include "patch_fps.h"
#include "network.h"
#include "config.h"
#include "log.h"
#include "EngineWp8/CCDirector.h"
#include "EngineWp8/CCEGLView.h"
#include "patch.h"

#include <stdlib.h>  // atoi
#include <detours/detours.h>

namespace {

// Subtract a small slop so a 60 Hz display reliably hits the 60 FPS cap
// instead of dropping to 30 due to vblank jitter against an exact 16.666 ms
// threshold.
const double kSlopSeconds = 0.0005;


// Endpoint exposed by the offline server (gimuserver's OfflineModController).
// Returns the desired client FPS cap as a bare integer in the response body.
// The request goes through libcurl (network.cpp), which is not covered by the
// WinINet InternetConnect hooks, so host and port are taken directly from the
// proxy configuration (getConfig().ip / port / enable_https / skip_tls_certificate).
const char* const kFpsPath      = "/offline_mod/fps_cap";
const uint32_t    kFpsTimeoutMs = 1000;
const size_t      kFpsMaxBodyBytes = 15; // body is a bare integer

// Synchronous GET against the offline server (see network.h). Returns the
// parsed integer in [0, 1000] on success, -1 on any failure (server down,
// timeout, unparseable body, etc.) so the caller can keep using the
// compile-time default. Bounded by kFpsTimeoutMs (1 sec) so a missing server
// only stalls the very first frame briefly.
int FetchFpsCapFromServer()
{
    NetworkRequest req;
    req.host               = getConfig().ip.c_str();
    req.port               = getConfig().port;
    req.use_https          = getConfig().enable_https;
    req.bypass_certificate = getConfig().skip_tls_certificate;
    req.method             = NetworkMethod::Get;
    req.path               = kFpsPath;
    req.timeout_ms         = kFpsTimeoutMs;
    req.max_response_bytes = kFpsMaxBodyBytes;

    std::string body;
    if (!network_request(req, body))
        return -1;

    int parsed = atoi(body.c_str());
    if (parsed < 0 || parsed > 1000)
        return -1;
    return parsed;
}

} // namespace

static void __fastcall MyRender(
    _In_ cocos2d::CCEGLView* self,
    void* /*unusedEdx: see Render_t*/
)
{
    getAPI().fpscap.MyRender(self);
}

static EGLBoolean EGLAPIENTRY MySwapBuffers(
    _In_ EGLDisplay dpy,
    _In_ EGLSurface surface
)
{
    return getAPI().fpscap.MySwapBuffers(dpy, surface);
}

PatchFPSCAP::PatchFPSCAP()
:
    TrueRender(nullptr),
    TrueEglSwapBuffers(eglSwapBuffers),
    m_qpcFrequency(),
    m_lastDraw(0),
    m_minFrameTicks(0),
    m_didDraw(0),
    m_fpsResolveState(0)
#if FPS_CAP_DIAG
    ,
    m_renderCalls(0),
    m_renderSkips(0),
    m_swapCalls(0),
    m_swapSkips(0),
    m_diagLastQpc(0)
#endif
{}

// Recomputes m_minFrameTicks for the new cap. cap==0 disables gating by
// setting the threshold to 0 (every Render passes; the swap hook also
// becomes a passthrough because m_didDraw is always set).
void PatchFPSCAP::ApplyFpsCap(int cap)
{
    if (cap <= 0) {
        m_minFrameTicks = 0;
        LOG_DBUG("[fps-cap] server returned cap=0; disabling gate (every frame passes).");
        return;
    }
    const double frameSeconds = (1.0 / (double)cap) - kSlopSeconds;
    LONGLONG ticks = (LONGLONG)((double)m_qpcFrequency.QuadPart * frameSeconds);
    if (ticks < 1) ticks = 1;
    m_minFrameTicks = ticks;
    LOG_DBUG("[fps-cap] server cap applied: cap=%dfps min_ticks=%lld", cap, ticks);
}

void PatchFPSCAP::MyRender(cocos2d::CCEGLView* self)
{
    // Mirror the original Render's checks (m_running && m_initialized). If the
    // view isn't ready, the original would bail without touching the director —
    // do the same so we don't drive cocos2d before EGL initialization completes.
    if (!self->isRunning() || !self->isInitialized()) return;

    // Always drain queued pointer / window events. This keeps clicks
    // responsive even on vblanks where we skip the game tick.
    // self is the CCEGLView Render was called on (ECX), see EngineWp8/CCEGLView.h.
    self->ProcessEvents();

    // One-shot: probe the offline server for the configured FPS cap. We
    // do this on the first valid Render (rather than at attach time) so
    // the offline server has had time to come up. CompareExchange ensures
    // exactly one thread does the fetch even if Render fires reentrantly.
    if (m_fpsResolveState == 0
        && InterlockedCompareExchange(&m_fpsResolveState, 1, 0) == 0)
    {
        int fetched = FetchFpsCapFromServer();
        if (fetched >= 0)
            ApplyFpsCap(fetched);
        InterlockedExchange(&m_fpsResolveState, 2);
    }

    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);

#if FPS_CAP_DIAG
    m_renderCalls++;
    if ((m_renderCalls % 600) == 0) {
        const double sec = m_qpcFrequency.QuadPart
            ? (double)(now.QuadPart - m_diagLastQpc) / (double)m_qpcFrequency.QuadPart
            : 0.0;
        LOG_DBUG("[fps-cap] heartbeat render_calls=%lld render_skips=%lld swap_calls=%lld swap_skips=%lld interval=%.3fs call_hz=%.1f",
                m_renderCalls, m_renderSkips, m_swapCalls, m_swapSkips,
                sec, sec > 0 ? 600.0 / sec : 0.0);
        m_diagLastQpc = now.QuadPart;
    }
#endif

    if ((now.QuadPart - m_lastDraw) < m_minFrameTicks) {
#if FPS_CAP_DIAG
        m_renderSkips++;
#endif
        return; // gated: events drained, but no tick / draw / swap this vblank
    }

    m_lastDraw = now.QuadPart;

    // Tail-call CCDirector::mainLoop (vftable slot 11, see EngineWp8/CCDirector.h).
    // We re-resolve the director each call rather than caching at attach time
    // because the director instance may not yet exist when our DllMain runs.
    cocos2d::CCDirector* director = cocos2d::CCDirector::sharedDirector();
    if (!director) return;
    director->mainLoop();

    // Mark that the back buffer was redrawn this vblank, so the upcoming
    // eglSwapBuffers is allowed through.
    InterlockedExchange(&m_didDraw, 1);
}

EGLBoolean PatchFPSCAP::MySwapBuffers(
    _In_ EGLDisplay dpy,
    _In_ EGLSurface surface
)
{
#if FPS_CAP_DIAG
    m_swapCalls++;
#endif
    LONG didDraw = InterlockedExchange(&m_didDraw, 0);
    if (!didDraw) {
#if FPS_CAP_DIAG
        m_swapSkips++;
#endif
        return EGL_TRUE; // pretend we swapped so the caller continues normally
    }
    return TrueEglSwapBuffers(dpy, surface);
}

bool PatchFPSCAP::Attach(void)
{
    // Render (like ProcessEvents) is resolved by CCHook, attached in
    // PatchAPI::Attach before any patch (EngineWp8/CCEGLView.h).
    PVOID renderAddr = (PVOID)cocos2d::CCEGLView::getRenderCallback();
    if (!renderAddr) {
        LOG_DBUG("[fps-cap] FAIL: CCEGLView::Render not resolved (%s not attached).",
                getAPI().cocos.getModuleName());
        return false;
    }

    if (!QueryPerformanceFrequency(&m_qpcFrequency) || m_qpcFrequency.QuadPart == 0) {
        LOG_DBUG("[fps-cap] FAIL: QueryPerformanceFrequency failed (err=%lu).", GetLastError());
        return false;
    }

    // Seed m_minFrameTicks with the configured default ([config] fps in the
    // ini, getConfig().fps_cap) so we have a sane cap from the very first
    // frame. The first MyRender call probes the offline server
    // (GET /offline_mod/fps_cap) and ApplyFpsCap overrides this with the
    // server-configured value. If the probe fails (server down, unreachable)
    // the configured default remains in effect. 0 disables the gate.
    const int configCap = (int)getConfig().fps_cap;
    if (configCap > 0) {
        const double frameSeconds = (1.0 / (double)configCap) - kSlopSeconds;
        m_minFrameTicks = (LONGLONG)((double)m_qpcFrequency.QuadPart * frameSeconds);
        if (m_minFrameTicks < 1) m_minFrameTicks = 1;
    } else {
        m_minFrameTicks = 0;
    }

    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    // Bias the last-draw timestamp into the past so the first Render call
    // is not gated and the game gets to render at least one frame promptly.
    m_lastDraw = now.QuadPart - m_minFrameTicks;
#if FPS_CAP_DIAG
    m_diagLastQpc = now.QuadPart;
#endif

    TrueRender         = (Render_t)renderAddr;
    // TrueEglSwapBuffers is bound to eglSwapBuffers (libEGL.dll import) in the
    // constructor, like the WinINet functions in PatchHTTPAPI.
    PVOID swapAddr     = (PVOID)TrueEglSwapBuffers;

    LONG err1 = DetourAttach(&(PVOID&)TrueRender,         (PVOID)::MyRender);
    LONG err2 = DetourAttach(&(PVOID&)TrueEglSwapBuffers, (PVOID)::MySwapBuffers);
    if (err1 != NO_ERROR || err2 != NO_ERROR) {
        LOG_DBUG("[fps-cap] FAIL: DetourAttach render=%ld swap=%ld.", err1, err2);
        // Best-effort detach of any partial attachment.
        if (err1 == NO_ERROR) DetourDetach(&(PVOID&)TrueRender,         (PVOID)::MyRender);
        if (err2 == NO_ERROR) DetourDetach(&(PVOID&)TrueEglSwapBuffers, (PVOID)::MySwapBuffers);
        // TrueEglSwapBuffers stays bound to eglSwapBuffers: Detours restores it
        // when the attach is undone (or the transaction aborted).
        TrueRender = nullptr;
        return false;
    }
    LOG_DBUG("[fps-cap] OK: render hook at %p, swap hook at %p, config_cap=%dfps slop=%.4fs min_ticks=%lld qpc_hz=%lld (server probe deferred to first Render)",
            renderAddr, swapAddr, configCap,
            kSlopSeconds, m_minFrameTicks, m_qpcFrequency.QuadPart);
    return true;
}

void PatchFPSCAP::Detach(void)
{
    // Attach installs both hooks or neither, and TrueRender is only set
    // while they are attached. TrueEglSwapBuffers is always bound (to the
    // libEGL.dll import, or to the trampoline while hooked), so it cannot tell
    // whether the hook is attached; Detours points it back at eglSwapBuffers
    // once the detach commits, as for the WinINet functions in PatchHTTPAPI.
    if (TrueRender) {
        DetourDetach(&(PVOID&)TrueRender, (PVOID)::MyRender);
        DetourDetach(&(PVOID&)TrueEglSwapBuffers, (PVOID)::MySwapBuffers);
        TrueRender = nullptr;
    }
#if FPS_CAP_DIAG
    LOG_DBUG("[fps-cap] detached. render_calls=%lld render_skips=%lld swap_calls=%lld swap_skips=%lld",
            m_renderCalls, m_renderSkips, m_swapCalls, m_swapSkips);
#endif
}
