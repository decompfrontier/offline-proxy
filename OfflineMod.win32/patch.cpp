/**
* @file patch.cpp
* @author Arves100
* @date 29/09/2026
* @brief Patch entrypoint
*/
#include "pch.h"
#include "patch.h"
#include "log.h"
#include <detours/detours.h>

static PatchAPI g_theAPI;

bool PatchAPI::Attach(void)
{
	// Resolve the cocos2d exports once, before any patch that relies on the
	// EngineWp8 views (e.g. CCDirector::sharedDirector) is attached.
	if (!cocos.Attach())
	{
		LOG_ERRO("Unable to attach to cocos2d (%s, err=%lu)",
			cocos.getModuleName(), GetLastError());
		return false;
	}

	DetourTransactionBegin();
	DetourUpdateThread(GetCurrentThread());
	http.Attach();
	
	if (!fpscap.Attach())
	{
		DetourTransactionAbort();
		cocos.Detach();
		return false;
	}

	DetourTransactionCommit();
	return true;
}

void PatchAPI::Detach(void)
{
	DetourTransactionBegin();
	DetourUpdateThread(GetCurrentThread());
	http.Detach();
	fpscap.Detach();
	DetourTransactionCommit();

	// Only after the hooks are gone: nothing can reach the EngineWp8 views anymore.
	cocos.Detach();
}

PatchAPI& getAPI(void)
{
	return g_theAPI;
}
