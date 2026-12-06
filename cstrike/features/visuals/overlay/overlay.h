#pragma once
#include "../../../common.h"

// used: draw system
#include "../../../utilities/draw.h"

class CCSPlayerController;
class C_BaseEntity;
class C_CSPlayerPawn;

enum ESP_BOX : int {
	DEFAULT = 1,
	CORNER,
	FILLED
};

namespace F::VISUALS::OVERLAY
{
	inline int DetectTick[5] = { 0, 0, 0, 0, 0 };

	void OnFrameStageNotify(CCSPlayerController* pLocal);

	bool GetEntityBoundingBox(C_BaseEntity* pEntity, ImVec4* pVecOut, int type = 1);
	void SpectatorList(CCSPlayerController* pLocal, CCSPlayerController* pPlayer, int& y);
	void Player(CCSPlayerController* pLocal, CCSPlayerController* pPlayer); // esp
	void Weapon(CCSPlayerController* pLocal, C_BaseEntity* pWeapon); // dropped weapon esp
	void Esp(CCSPlayerController* pLocal); // main esp loop
	void Indicators(CCSPlayerController* pLocal); // numeric indicators
	void BindIndicators(CCSPlayerController* pLocal); // bind indicators

}