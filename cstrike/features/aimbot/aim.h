#pragma once

#include <map>
#include <vector>
#include "../../sdk/const.h"
#include "../../sdk/bypass/CL_Bypass.h"

class CUserCmd;
class CBaseUserCmdPB;
class CCSGOInputHistoryEntryPB;

class CCSPlayerController;
class C_CSPlayerPawn;

struct QAngle_t;

namespace F::LEGITBOT
{
	struct aimbot_settings
	{
		int fov = 0;
		bool silent = false;
		float smooth = 0;
		bool hitboxes[4] = { true, false, false, false };
		bool rcs = false;
		float rcs_p = 100;
		//bool autowall_b = false;
		//int autowall_dmg = 1;
		//bool autowall_lethal = false;
	};

	static constexpr int hitbox_groups[4] = { HITBOX_HEAD, HITBOX_NECK, HITBOX_CHEST, HITBOX_PELVIS };
	static constexpr int weapon_groups[6] = { WEAPONTYPE_PISTOL, WEAPONTYPE_RIFLE, WEAPONTYPE_SNIPER_RIFLE, WEAPONTYPE_SHOTGUN, WEAPONTYPE_MACHINEGUN, WEAPONTYPE_SUBMACHINEGUN };

	void OnMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn);
	bool GetSettings(aimbot_settings& settings, std::vector<int>& hitboxes, int weapon_type);
	void AimBot(CCSGOInput* Input, CBaseUserCmdPB* pUserCmd, C_CSPlayerPawn* pLocalPawn, CCSPlayerController* pLocalController);
}
