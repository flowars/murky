#pragma once

#include "../common.h"

class CUserCmd;
class CBaseUserCmdPB;
class CCSPlayerController;
class C_CSPlayerPawn;
class CMeshData;
class CCSGOInput;
class CSceneSkyBoxObject;

namespace F
{
	bool Setup();
	void Destroy();

	void OnPresent();
	void OnClientOutput();
	void OnPreMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn);
	void OnMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn);
	bool OnDrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk);
	void OnFrameStage(int nFrameStage);
	void OnGameFireEvent(void* Event, const uint32_t& EventHash);
	void OnLevelInit();
	void OnLevelShutDown();
}
