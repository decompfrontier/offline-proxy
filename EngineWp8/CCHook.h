/**
* @file EngineWp8/CCHook.h
* @author Arves100
* @date 21/12/2026
* @brief Owns the cocos2d DLL and resolves the engine exports used by the EngineWp8 views
*
* CCHook is proxy code, not part of cocos2d, so it lives outside the cocos2d
* namespace. It is a friend of the EngineWp8 classes and fills their private
* static callbacks (e.g. CCDirector::sharedDirector) from the cocos2d DLL.
* It follows the same Attach/Detach lifecycle as the patches in PatchAPI.
*/
#pragma once

#include <windef.h>

class CCHook
{
public:
	CCHook() : m_hCocos(nullptr) {}

	/**
	* Looks up the cocos2d DLL and resolves the exports needed by the EngineWp8 views.
	* @return true if the DLL is loaded and every export was found, false otherwise
	*         (nothing is set on failure)
	*/
	bool Attach(void);

	/**
	* Clears the resolved exports and releases the reference to the cocos2d DLL.
	*/
	void Detach(void);

	/**
	* Module handle of the cocos2d DLL, valid after a successful Attach.
	* @return The module handle, or nullptr if not attached
	*/
	inline HMODULE getModule(void) const { return m_hCocos; }

	/**
	* Name of the cocos2d DLL shipped with Brave Frontier (Windows 8.1 build).
	*/
	inline const char* getModuleName(void) const { return COCOS2D_DLL_NAME; }

private:
	static constexpr const char* COCOS2D_DLL_NAME = "libcocos2d_v2.2.5_Windows_8.1.dll";

	HMODULE m_hCocos;
};
