#include "../SkinChanger/SkinChanger.h"

#ifndef _WIN64
SIGNATURE(CL_CallPostDataUpdates, "engine.dll", "55 8B EC 8B 45 ? 53 33 DB");

HOOK(CL_CallPostDataUpdates, Sigs::CL_CallPostDataUpdates.Get(), void, __cdecl, void* u)
{
	g_SkinChanger.ApplySkins();

	CALL_ORIGINAL(u);
}
#else
static std::uintptr_t GetFrameStageNotifyAddress()
{
	return (*reinterpret_cast<std::uintptr_t**>(I::BaseClientDLL))[35];
}

HOOK(CHLClient_FrameStageNotify, GetFrameStageNotifyAddress(), void, __fastcall, void* pThis, ClientFrameStage_t stage)
{
	if (stage == FRAME_NET_UPDATE_POSTDATAUPDATE_START)
		g_SkinChanger.ApplySkins();

	CALL_ORIGINAL(pThis, stage);
}
#endif
