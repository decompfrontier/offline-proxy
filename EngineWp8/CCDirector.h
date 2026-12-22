/****************************************************************************
Copyright (c) 2010-2012 cocos2d-x.org
Copyright (c) 2008-2010 Ricardo Quesada
Copyright (c) 2011      Zynga Inc.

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
* @file EngineWp8/CCDirector.h
* @brief Binary-compatible view of cocos2d::CCDirector as shipped with
*        Brave Frontier (libcocos2d_v2.2.5_Windows_8.1.dll).
*
* This is NOT the upstream cocos2d-x declaration. The shipped DLL adds
* virtuals that upstream v2 does not have (getSpeedFactor/setSpeedFactor
* before init, getConnectErrorFlg/setConnectErrorFlg at the end), which moves
* mainLoop from upstream slot 9 to slot 11. Declaring the class with real C++
* virtuals from the upstream header would therefore call the wrong function,
* so the vftable is described explicitly instead.
*
* Every slot was mapped against the DLL: the exported vftable
* ??_7CCDirector@cocos2d@@6BCCObject@1@@ was resolved slot by slot to its
* named exports, and the pure slots 8-11 were matched against the concrete
* CCDisplayLinkDirector vftable (found through its RTTI) and its disassembly.
*
* The class is a view over an engine-owned object: it must never be
* constructed, copied or destroyed from the proxy. Obtain the instance through
* CCDirector::sharedDirector(), which forwards to the DLL export
* ?sharedDirector@CCDirector@cocos2d@@SAPAV12@XZ once CCHook::Attach has
* resolved it (see EngineWp8/CCHook.h).
*/

#ifndef __CCDIRECTOR_H__
#define __CCDIRECTOR_H__

#include <stddef.h>

// Proxy-side resolver for engine exports; lives outside cocos2d on purpose.
class CCHook;

namespace cocos2d {

/**
 * @addtogroup base_nodes
 * @{
 */

class CCDirector;

// Engine types only ever handled through pointers/references here.
class CCObject;
class CCZone;
class CCDataVisitor;
class CCScheduler;
class CCActionManager;
class CCTouchDispatcher;
class CCKeypadDispatcher;
class CCAccelerometer;

/**
@brief Virtual function table of cocos2d::CCDirector (Windows 8.1 build).

 Primary (CCObject) vftable, 25 slots, in slot order; on x86 each slot is
 4 bytes, so slot N lives at byte offset N * 4. The secondary TypeInfo
 vftable (getClassTypeInfo) is a separate table and is not described here.

 Slots 8-11 are pure in CCDirector; the live object is a
 CCDisplayLinkDirector, which provides them.
*/
struct CCDirector_vftable
{
    // --- CCCopying / CCObject ---------------------------------------------

    /** Slot 0 (+0x00): CCCopying::copyWithZone. */
    CCObject* (__thiscall* copyWithZone)(CCDirector* self, CCZone* pZone);
    /** Slot 1 (+0x04): MSVC scalar deleting destructor (~CCDirector).
     Never call it: the engine owns the director. */
    void* (__thiscall* scalarDeletingDestructor)(CCDirector* self, unsigned int flags);
    /** Slot 2 (+0x08): CCObject::isEqual. */
    bool (__thiscall* isEqual)(CCDirector* self, const CCObject* pObject);
    /** Slot 3 (+0x0c): CCObject::acceptVisitor. */
    void (__thiscall* acceptVisitor)(CCDirector* self, CCDataVisitor& visitor);
    /** Slot 4 (+0x10): CCObject::update. */
    void (__thiscall* update)(CCDirector* self, float dt);

    // --- CCDirector (Brave Frontier additions) ----------------------------

    /** Slot 5 (+0x14): not in upstream v2. */
    float (__thiscall* getSpeedFactor)(CCDirector* self);
    /** Slot 6 (+0x18): not in upstream v2. */
    void (__thiscall* setSpeedFactor)(CCDirector* self, float fSpeedFactor);

    // --- CCDirector ---------------------------------------------------------

    /** Slot 7 (+0x1c). */
    bool (__thiscall* init)(CCDirector* self);
    /** Slot 8 (+0x20): pure; CCDisplayLinkDirector stores the interval and
     restarts the animation (stopAnimation + startAnimation) if valid. */
    void (__thiscall* setAnimationInterval)(CCDirector* self, double dValue);
    /** Slot 9 (+0x24): pure. */
    void (__thiscall* stopAnimation)(CCDirector* self);
    /** Slot 10 (+0x28): pure. */
    void (__thiscall* startAnimation)(CCDirector* self);
    /** Slot 11 (+0x2c): pure; runs one director tick (purge, or drawScene +
     autorelease pool pop). Also reached from CCEGLView::Render
     (`jmp [edx+0x2c]`). */
    void (__thiscall* mainLoop)(CCDirector* self);

    // --- CC_PROPERTY accessors ---------------------------------------------

    /** Slot 12 (+0x30). */
    CCScheduler* (__thiscall* getScheduler)(CCDirector* self);
    /** Slot 13 (+0x34). */
    void (__thiscall* setScheduler)(CCDirector* self, CCScheduler* pScheduler);
    /** Slot 14 (+0x38). */
    CCActionManager* (__thiscall* getActionManager)(CCDirector* self);
    /** Slot 15 (+0x3c). */
    void (__thiscall* setActionManager)(CCDirector* self, CCActionManager* pActionManager);
    /** Slot 16 (+0x40). */
    CCTouchDispatcher* (__thiscall* getTouchDispatcher)(CCDirector* self);
    /** Slot 17 (+0x44). */
    void (__thiscall* setTouchDispatcher)(CCDirector* self, CCTouchDispatcher* pTouchDispatcher);
    /** Slot 18 (+0x48). */
    CCKeypadDispatcher* (__thiscall* getKeypadDispatcher)(CCDirector* self);
    /** Slot 19 (+0x4c). */
    void (__thiscall* setKeypadDispatcher)(CCDirector* self, CCKeypadDispatcher* pKeypadDispatcher);
    /** Slot 20 (+0x50). */
    CCAccelerometer* (__thiscall* getAccelerometer)(CCDirector* self);
    /** Slot 21 (+0x54). */
    void (__thiscall* setAccelerometer)(CCDirector* self, CCAccelerometer* pAccelerometer);
    /** Slot 22 (+0x58): CC_PROPERTY_READONLY(float, m_fDeltaTime, DeltaTime). */
    float (__thiscall* getDeltaTime)(CCDirector* self);

    // --- CCDirector (Brave Frontier additions) ----------------------------

    /** Slot 23 (+0x5c): not in upstream v2 (const in the binary). */
    bool (__thiscall* getConnectErrorFlg)(const CCDirector* self);
    /** Slot 24 (+0x60): not in upstream v2. */
    void (__thiscall* setConnectErrorFlg)(CCDirector* self, bool bFlag);
};

static_assert(offsetof(CCDirector_vftable, getSpeedFactor) == 5 * sizeof(void*),
    "CCDirector::getSpeedFactor must be at vftable slot 5");
static_assert(offsetof(CCDirector_vftable, init) == 7 * sizeof(void*),
    "CCDirector::init must be at vftable slot 7");
static_assert(offsetof(CCDirector_vftable, mainLoop) == 11 * sizeof(void*),
    "CCDirector::mainLoop must be at vftable slot 11");
static_assert(offsetof(CCDirector_vftable, getScheduler) == 12 * sizeof(void*),
    "CCDirector::getScheduler must be at vftable slot 12");
static_assert(offsetof(CCDirector_vftable, getDeltaTime) == 22 * sizeof(void*),
    "CCDirector::getDeltaTime must be at vftable slot 22");
static_assert(sizeof(CCDirector_vftable) == 25 * sizeof(void*),
    "CCDirector primary vftable has 25 slots");

/**
@brief Class that creates and handle the main Window and manages how
and when to execute the Scenes.

 Binary-compatible view: the only member described is the vftable pointer
 at offset 0. Data members of the real object follow it but are not
 declared here, so never use sizeof(CCDirector) or access fields beyond
 the vftable.

 Since the CCDirector is a singleton, the standard way to use it is by calling:
  _ CCDirector::sharedDirector()->methodName();
*/
class CCDirector
{
public:
    /** Signature of the engine's static CCDirector::sharedDirector export. */
    typedef CCDirector* (__cdecl* sharedDirector_cb)(void);

    /** returns a shared instance of the director.
     Returns nullptr until CCHook::Attach has resolved the engine export, or
     while the engine has not created the director yet.
     */
    static inline CCDirector* sharedDirector(void)
    {
        return s_pSharedDirector ? s_pSharedDirector() : nullptr;
    }

    // CCObject
    inline CCObject* copyWithZone(CCZone* pZone) { return m_pVftable->copyWithZone(this, pZone); }
    inline bool isEqual(const CCObject* pObject) { return m_pVftable->isEqual(this, pObject); }
    inline void acceptVisitor(CCDataVisitor& visitor) { m_pVftable->acceptVisitor(this, visitor); }
    inline void update(float dt) { m_pVftable->update(this, dt); }

    // CCDirector
    inline float getSpeedFactor(void) { return m_pVftable->getSpeedFactor(this); }
    inline void setSpeedFactor(float fSpeedFactor) { m_pVftable->setSpeedFactor(this, fSpeedFactor); }
    inline bool init(void) { return m_pVftable->init(this); }
    /** Set the FPS value. */
    inline void setAnimationInterval(double dValue) { m_pVftable->setAnimationInterval(this, dValue); }
    /** Stops the animation. Nothing will be drawn. */
    inline void stopAnimation(void) { m_pVftable->stopAnimation(this); }
    /** The main loop is triggered again. */
    inline void startAnimation(void) { m_pVftable->startAnimation(this); }
    /** Runs one director tick through vftable slot 11. */
    inline void mainLoop(void) { m_pVftable->mainLoop(this); }

    inline CCScheduler* getScheduler(void) { return m_pVftable->getScheduler(this); }
    inline void setScheduler(CCScheduler* pScheduler) { m_pVftable->setScheduler(this, pScheduler); }
    inline CCActionManager* getActionManager(void) { return m_pVftable->getActionManager(this); }
    inline void setActionManager(CCActionManager* pActionManager) { m_pVftable->setActionManager(this, pActionManager); }
    inline CCTouchDispatcher* getTouchDispatcher(void) { return m_pVftable->getTouchDispatcher(this); }
    inline void setTouchDispatcher(CCTouchDispatcher* pTouchDispatcher) { m_pVftable->setTouchDispatcher(this, pTouchDispatcher); }
    inline CCKeypadDispatcher* getKeypadDispatcher(void) { return m_pVftable->getKeypadDispatcher(this); }
    inline void setKeypadDispatcher(CCKeypadDispatcher* pKeypadDispatcher) { m_pVftable->setKeypadDispatcher(this, pKeypadDispatcher); }
    inline CCAccelerometer* getAccelerometer(void) { return m_pVftable->getAccelerometer(this); }
    inline void setAccelerometer(CCAccelerometer* pAccelerometer) { m_pVftable->setAccelerometer(this, pAccelerometer); }
    inline float getDeltaTime(void) { return m_pVftable->getDeltaTime(this); }

    inline bool getConnectErrorFlg(void) const { return m_pVftable->getConnectErrorFlg(this); }
    inline void setConnectErrorFlg(bool bFlag) { m_pVftable->setConnectErrorFlg(this, bFlag); }

    /** Raw access to the vftable, e.g. for hooking a slot. */
    inline CCDirector_vftable* getVftable(void) { return m_pVftable; }

private:
    // Engine-owned object: never construct, copy or destroy it from here.
    CCDirector(void) = delete;
    CCDirector(const CCDirector&) = delete;
    CCDirector& operator=(const CCDirector&) = delete;
    ~CCDirector(void) = delete;

    // CCHook resolves the engine exports and fills s_pSharedDirector.
    friend class ::CCHook;

    /** Engine export behind sharedDirector(); set by CCHook::Attach.
     Defined in EngineWp8/CCHook.cpp. */
    static sharedDirector_cb s_pSharedDirector;

protected:
    /** Pointer to the engine's vftable (offset 0 of the real object).
     Single data member, no virtuals: standard layout guarantees offset 0. */
    CCDirector_vftable* m_pVftable;
};

// end of base_node group
/// @}

} // namespace cocos2d

#endif // __CCDIRECTOR_H__
