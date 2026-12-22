/**
* @file EngineWp8/CCHook.cpp
* @author Arves100
* @date 21/12/2026
* @brief Owns the cocos2d DLL and resolves the engine exports used by the EngineWp8 views
*/
#include <windows.h>
#include "EngineWp8/CCHook.h"
#include "EngineWp8/CCDirector.h"
#include "EngineWp8/CCEGLView.h"

// Storage for CCDirector's private static callback (declared in CCDirector.h).
cocos2d::CCDirector::sharedDirector_cb cocos2d::CCDirector::s_pSharedDirector = nullptr;

// Storage for CCEGLView's private static callbacks (declared in CCEGLView.h).
cocos2d::CCEGLView::sharedOpenGLView_cb cocos2d::CCEGLView::s_pSharedOpenGLView = nullptr;
cocos2d::CCEGLView::Render_cb cocos2d::CCEGLView::s_pRender = nullptr;
cocos2d::CCEGLView::ProcessEvents_cb cocos2d::CCEGLView::s_pProcessEvents = nullptr;

static constexpr const char* kSharedDirectorExport = "?sharedDirector@CCDirector@cocos2d@@SAPAV12@XZ";
static constexpr const char* kSharedOpenGLViewExport = "?sharedOpenGLView@CCEGLView@cocos2d@@SAPAV12@XZ";
static constexpr const char* kRenderExport = "?Render@CCEGLView@cocos2d@@QAEXXZ";
static constexpr const char* kProcessEventsExport = "?ProcessEvents@CCEGLView@cocos2d@@AAEXXZ";

bool CCHook::Attach(void)
{
	if (m_hCocos)
		return true; // already attached

	// Take our own reference to the already-loaded DLL (flags = 0 increments
	// the module reference count), so the handle stays valid while we use it
	// and Detach can release it with FreeLibrary.
	HMODULE hCocos = nullptr;
	if (!GetModuleHandleExA(0, COCOS2D_DLL_NAME, &hCocos) || !hCocos)
		return false;

	cocos2d::CCDirector::sharedDirector_cb sharedDirector =
		(cocos2d::CCDirector::sharedDirector_cb)GetProcAddress(hCocos, kSharedDirectorExport);
	cocos2d::CCEGLView::sharedOpenGLView_cb sharedOpenGLView =
		(cocos2d::CCEGLView::sharedOpenGLView_cb)GetProcAddress(hCocos, kSharedOpenGLViewExport);
	cocos2d::CCEGLView::Render_cb render =
		(cocos2d::CCEGLView::Render_cb)GetProcAddress(hCocos, kRenderExport);
	cocos2d::CCEGLView::ProcessEvents_cb processEvents =
		(cocos2d::CCEGLView::ProcessEvents_cb)GetProcAddress(hCocos, kProcessEventsExport);
	if (!sharedDirector || !sharedOpenGLView || !render || !processEvents)
	{
		FreeLibrary(hCocos);
		return false;
	}

	m_hCocos = hCocos;
	cocos2d::CCDirector::s_pSharedDirector = sharedDirector;
	cocos2d::CCEGLView::s_pSharedOpenGLView = sharedOpenGLView;
	cocos2d::CCEGLView::s_pRender = render;
	cocos2d::CCEGLView::s_pProcessEvents = processEvents;
	return true;
}

void CCHook::Detach(void)
{
	cocos2d::CCDirector::s_pSharedDirector = nullptr;
	cocos2d::CCEGLView::s_pSharedOpenGLView = nullptr;
	cocos2d::CCEGLView::s_pRender = nullptr;
	cocos2d::CCEGLView::s_pProcessEvents = nullptr;

	if (m_hCocos)
	{
		FreeLibrary(m_hCocos); // releases the reference taken in Attach
		m_hCocos = nullptr;
	}
}
