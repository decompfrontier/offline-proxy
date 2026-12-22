/****************************************************************************
Copyright (c) 2010-2012 cocos2d-x.org
Copyright (c) Microsoft Open Technologies, Inc.

http://www.cocos2d-x.org

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
****************************************************************************/

/**
* @file EngineWp8/CCEGLView.h
* @brief Binary-compatible view of cocos2d::CCEGLView as shipped with
*        Brave Frontier (libcocos2d_v2.2.5_Windows_8.1.dll).
*
* Based on the cocos2d-x v2 Windows Phone 8 port
* (cocos2dx/platform/wp8/CCEGLView.h), which the shipped Windows 8.1 class
* follows (Run/Render/OnRendering), extended with the input-event queue
* (QueueEvent/ProcessEvents) and a XAML panel/dispatcher.
*
* The vftable was mapped against the DLL: the exported vftable
* ??_7CCEGLView@cocos2d@@6B@ was resolved slot by slot to its named exports.
* Slots 0-20 match upstream v2 CCEGLViewProtocol exactly; slot 21 is the
* Brave Frontier Create(float, float), which replaces the wp8
* Create(CoreWindow^) / Create(EGLDisplay, ...) overloads. RTTI confirms the
* single base CCEGLViewProtocol at offset 0.
*
* Render() and ProcessEvents() are not virtual: they are the exported members
* ?Render@CCEGLView@cocos2d@@QAEXXZ and ?ProcessEvents@CCEGLView@cocos2d@@AAEXXZ
* (private in the engine), resolved by CCHook::Attach. In this
* build it is folded with the private OnRendering() (same address) and does:
*
*   if (m_running && m_initialized) {       // bytes at +0x138 / +0x139
*       ProcessEvents();                     // drain the input-event queue
*       CCDirector::sharedDirector()->mainLoop(); // jmp [vftable+0x2c]
*   }
*
* The class is a view over an engine-owned object: it must never be
* constructed, copied or destroyed from the proxy. Obtain the instance through
* CCEGLView::sharedOpenGLView(), which forwards to the DLL export
* ?sharedOpenGLView@CCEGLView@cocos2d@@SAPAV12@XZ once CCHook::Attach has
* resolved it (see EngineWp8/CCHook.h).
*/

#ifndef __CC_EGLVIEW_WINRT_H__
#define __CC_EGLVIEW_WINRT_H__

#include <stddef.h>

// Proxy-side resolver for engine exports; lives outside cocos2d on purpose.
class CCHook;

// Declared in the global namespace by cocos2d (mangled as W4ResolutionPolicy@@).
enum ResolutionPolicy : int;

namespace cocos2d {

class CCEGLView;

// Engine types only ever handled through pointers/references here.
class CCSize;
class CCPoint;
class CCRect;
class EGLTouchDelegate;

/**
@brief Virtual function table of cocos2d::CCEGLView (Windows 8.1 build).

 22 slots, in slot order; on x86 each slot is 4 bytes, so slot N lives at
 byte offset N * 4.

 Functions returning a class by value (getVisibleSize, getVisibleOrigin,
 getScissorRect) use the MSVC member-function convention: the caller passes
 a hidden pointer to the result storage as the first stack argument and the
 callee returns that same pointer. It is spelled out explicitly here because
 these are plain function pointers, not member functions.
*/
struct CCEGLView_vftable
{
    // --- CCEGLViewProtocol (upstream v2 order) -----------------------------

    /** Slot 0 (+0x00): MSVC scalar deleting destructor (~CCEGLView).
     Never call it: the engine owns the view. */
    void* (__thiscall* scalarDeletingDestructor)(CCEGLView* self, unsigned int flags);
    /** Slot 1 (+0x04): force destroying EGL view, subclass must implement this method. */
    void (__thiscall* end)(CCEGLView* self);
    /** Slot 2 (+0x08): get whether opengl render system is ready. */
    bool (__thiscall* isOpenGLReady)(CCEGLView* self);
    /** Slot 3 (+0x0c): exchanges the front and back buffers. */
    void (__thiscall* swapBuffers)(CCEGLView* self);
    /** Slot 4 (+0x10): open or close IME keyboard. */
    void (__thiscall* setIMEKeyboardState)(CCEGLView* self, bool bOpen);
    /** Slot 5 (+0x14): get the frame size of EGL view. */
    const CCSize* (__thiscall* getFrameSize)(const CCEGLView* self);
    /** Slot 6 (+0x18): set the frame size of EGL view. */
    void (__thiscall* setFrameSize)(CCEGLView* self, float width, float height);
    /** Slot 7 (+0x1c): get the visible area size of opengl viewport (by value). */
    CCSize* (__thiscall* getVisibleSize)(const CCEGLView* self, CCSize* pRet);
    /** Slot 8 (+0x20): get the visible origin point of opengl viewport (by value). */
    CCPoint* (__thiscall* getVisibleOrigin)(const CCEGLView* self, CCPoint* pRet);
    /** Slot 9 (+0x24): set the design resolution size. */
    void (__thiscall* setDesignResolutionSize)(CCEGLView* self, float width, float height, ResolutionPolicy resolutionPolicy);
    /** Slot 10 (+0x28): get design resolution size. */
    const CCSize* (__thiscall* getDesignResolutionSize)(const CCEGLView* self);
    /** Slot 11 (+0x2c): set touch delegate. */
    void (__thiscall* setTouchDelegate)(CCEGLView* self, EGLTouchDelegate* pDelegate);
    /** Slot 12 (+0x30): set opengl view port rectangle with points (CCEGLView override). */
    void (__thiscall* setViewPortInPoints)(CCEGLView* self, float x, float y, float w, float h);
    /** Slot 13 (+0x34): set Scissor rectangle with points (CCEGLView override). */
    void (__thiscall* setScissorInPoints)(CCEGLView* self, float x, float y, float w, float h);
    /** Slot 14 (+0x38): get whether GL_SCISSOR_TEST is enable. */
    bool (__thiscall* isScissorEnabled)(CCEGLView* self);
    /** Slot 15 (+0x3c): get the current scissor rectangle (by value). */
    CCRect* (__thiscall* getScissorRect)(CCEGLView* self, CCRect* pRet);
    /** Slot 16 (+0x40). */
    void (__thiscall* setViewName)(CCEGLView* self, const char* pszViewName);
    /** Slot 17 (+0x44): touch events are handled by default. */
    void (__thiscall* handleTouchesBegin)(CCEGLView* self, int num, int ids[], float xs[], float ys[]);
    /** Slot 18 (+0x48). */
    void (__thiscall* handleTouchesMove)(CCEGLView* self, int num, int ids[], float xs[], float ys[]);
    /** Slot 19 (+0x4c). */
    void (__thiscall* handleTouchesEnd)(CCEGLView* self, int num, int ids[], float xs[], float ys[]);
    /** Slot 20 (+0x50). */
    void (__thiscall* handleTouchesCancel)(CCEGLView* self, int num, int ids[], float xs[], float ys[]);

    // --- CCEGLView (Brave Frontier) ---------------------------------------

    /** Slot 21 (+0x54): not in upstream v2 wp8, which has
     Create(CoreWindow^) / Create(EGLDisplay, EGLContext, EGLSurface, float, float). */
    bool (__thiscall* Create)(CCEGLView* self, float width, float height);
};

static_assert(offsetof(CCEGLView_vftable, setIMEKeyboardState) == 4 * sizeof(void*),
    "CCEGLView::setIMEKeyboardState must be at vftable slot 4");
static_assert(offsetof(CCEGLView_vftable, setTouchDelegate) == 11 * sizeof(void*),
    "CCEGLView::setTouchDelegate must be at vftable slot 11");
static_assert(offsetof(CCEGLView_vftable, handleTouchesCancel) == 20 * sizeof(void*),
    "CCEGLView::handleTouchesCancel must be at vftable slot 20");
static_assert(offsetof(CCEGLView_vftable, Create) == 21 * sizeof(void*),
    "CCEGLView::Create must be at vftable slot 21");
static_assert(sizeof(CCEGLView_vftable) == 22 * sizeof(void*),
    "CCEGLView vftable has 22 slots");

/**
@brief WinRT EGL view (main GL window) of the engine.

 Binary-compatible view: only the vftable pointer (offset 0) and the
 m_running / m_initialized flags (+0x138 / +0x139) are described; the bytes
 in between are opaque padding and the rest of the real object is not
 declared, so never use sizeof(CCEGLView) or access fields beyond
 m_initialized.
*/
class CCEGLView
{
public:
    /** Signature of the engine's static CCEGLView::sharedOpenGLView export. */
    typedef CCEGLView* (__cdecl* sharedOpenGLView_cb)(void);
    /** Signature of the engine's CCEGLView::Render export (non-virtual member). */
    typedef void (__thiscall* Render_cb)(CCEGLView* self);
    /** Signature of the engine's CCEGLView::ProcessEvents export (non-virtual,
     private in the engine). */
    typedef void (__thiscall* ProcessEvents_cb)(CCEGLView* self);

    /**
    @brief    get the shared main open gl window
     Returns nullptr until CCHook::Attach has resolved the engine export, or
     while the engine has not created the view yet.
    */
    static inline CCEGLView* sharedOpenGLView(void)
    {
        return s_pSharedOpenGLView ? s_pSharedOpenGLView() : nullptr;
    }

    /** Renders one frame: processes queued input events, then runs
     CCDirector::mainLoop. Does nothing until the view is running and
     initialized. Calls the exported ?Render@CCEGLView@cocos2d@@QAEXXZ. */
    inline void Render(void) { if (s_pRender) s_pRender(this); }

    /** Address of the engine's Render export as resolved by CCHook::Attach
     (nullptr until then), e.g. as a Detours hook target. */
    static inline Render_cb getRenderCallback(void) { return s_pRender; }

    /** Drains the queued input events (touch, key, back button) and runs
     them on the calling thread. Private in the engine; exposed here so a
     hook that replaces Render can still process input before mainLoop.
     Calls the exported ?ProcessEvents@CCEGLView@cocos2d@@AAEXXZ. */
    inline void ProcessEvents(void) { if (s_pProcessEvents) s_pProcessEvents(this); }

    // CCEGLViewProtocol
    inline void end(void) { m_pVftable->end(this); }
    inline bool isOpenGLReady(void) { return m_pVftable->isOpenGLReady(this); }
    inline void swapBuffers(void) { m_pVftable->swapBuffers(this); }
    inline void setIMEKeyboardState(bool bOpen) { m_pVftable->setIMEKeyboardState(this, bOpen); }
    inline const CCSize& getFrameSize(void) const { return *m_pVftable->getFrameSize(this); }
    inline void setFrameSize(float width, float height) { m_pVftable->setFrameSize(this, width, height); }
    /** By-value getter: writes the result into *pOut and returns pOut. */
    inline CCSize* getVisibleSize(CCSize* pOut) const { return m_pVftable->getVisibleSize(this, pOut); }
    /** By-value getter: writes the result into *pOut and returns pOut. */
    inline CCPoint* getVisibleOrigin(CCPoint* pOut) const { return m_pVftable->getVisibleOrigin(this, pOut); }
    inline void setDesignResolutionSize(float width, float height, ResolutionPolicy resolutionPolicy) { m_pVftable->setDesignResolutionSize(this, width, height, resolutionPolicy); }
    inline const CCSize& getDesignResolutionSize(void) const { return *m_pVftable->getDesignResolutionSize(this); }
    inline void setTouchDelegate(EGLTouchDelegate* pDelegate) { m_pVftable->setTouchDelegate(this, pDelegate); }
    inline void setViewPortInPoints(float x, float y, float w, float h) { m_pVftable->setViewPortInPoints(this, x, y, w, h); }
    inline void setScissorInPoints(float x, float y, float w, float h) { m_pVftable->setScissorInPoints(this, x, y, w, h); }
    inline bool isScissorEnabled(void) { return m_pVftable->isScissorEnabled(this); }
    /** By-value getter: writes the result into *pOut and returns pOut. */
    inline CCRect* getScissorRect(CCRect* pOut) { return m_pVftable->getScissorRect(this, pOut); }
    inline void setViewName(const char* pszViewName) { m_pVftable->setViewName(this, pszViewName); }
    inline void handleTouchesBegin(int num, int ids[], float xs[], float ys[]) { m_pVftable->handleTouchesBegin(this, num, ids, xs, ys); }
    inline void handleTouchesMove(int num, int ids[], float xs[], float ys[]) { m_pVftable->handleTouchesMove(this, num, ids, xs, ys); }
    inline void handleTouchesEnd(int num, int ids[], float xs[], float ys[]) { m_pVftable->handleTouchesEnd(this, num, ids, xs, ys); }
    inline void handleTouchesCancel(int num, int ids[], float xs[], float ys[]) { m_pVftable->handleTouchesCancel(this, num, ids, xs, ys); }

    // CCEGLView
    inline bool Create(float width, float height) { return m_pVftable->Create(this, width, height); }

    /** Raw access to the vftable, e.g. for hooking a slot. */
    inline CCEGLView_vftable* getVftable(void) { return m_pVftable; }

    /** true once Run() was called (m_running, +0x138). */
    inline bool isRunning(void) const { return m_running; }
    inline void setRunning(bool bRunning) { m_running = bRunning; }

    /** true once the view got its first window size (m_initialized, +0x139). */
    inline bool isInitialized(void) const { return m_initialized; }
    inline void setInitialized(bool bInitialized) { m_initialized = bInitialized; }

private:
    // Engine-owned object: never construct, copy or destroy it from here.
    CCEGLView(void) = delete;
    CCEGLView(const CCEGLView&) = delete;
    CCEGLView& operator=(const CCEGLView&) = delete;
    ~CCEGLView(void) = delete;

    // CCHook resolves the engine exports and fills the static callbacks.
    friend class ::CCHook;

    /** Engine export behind sharedOpenGLView(); set by CCHook::Attach.
     Defined in EngineWp8/CCHook.cpp. */
    static sharedOpenGLView_cb s_pSharedOpenGLView;
    /** Engine export behind Render(); set by CCHook::Attach.
     Defined in EngineWp8/CCHook.cpp. */
    static Render_cb s_pRender;
    /** Engine export behind ProcessEvents(); set by CCHook::Attach.
     Defined in EngineWp8/CCHook.cpp. */
    static ProcessEvents_cb s_pProcessEvents;

    /** Compile-time check of the data member offsets. offsetof needs access to
     the protected members and a complete class, which a member function body
     provides; it is never called. */
    static inline void verifyLayout(void)
    {
        static_assert(offsetof(CCEGLView, m_pVftable) == 0x000, "CCEGLView vftable must be at +0x000");
        static_assert(offsetof(CCEGLView, m_running) == 0x138, "CCEGLView::m_running must be at +0x138");
        static_assert(offsetof(CCEGLView, m_initialized) == 0x139, "CCEGLView::m_initialized must be at +0x139");
    }

protected:
    /** Pointer to the engine's vftable (offset 0 of the real object).
     No virtuals and all data members share one access level, so the class is
     standard layout and the declared offsets are the real ones. */
    CCEGLView_vftable* m_pVftable;

    /** Members between the vftable and m_running (CCEGLViewProtocol data,
     window bounds, orientation matrices, ...); not described. */
    unsigned char m_pad004[0x138 - sizeof(CCEGLView_vftable*)];

    /** +0x138: set to true by Run(), cleared by the constructor.
     Render does nothing while it is false. */
    bool m_running;

    /** +0x139: set to true by UpdateWindowSize() the first time the view gets
     its window size (then setFrameSize), cleared by the constructor.
     Render does nothing while it is false. */
    bool m_initialized;
};

} // namespace cocos2d

#endif // __CC_EGLVIEW_WINRT_H__
