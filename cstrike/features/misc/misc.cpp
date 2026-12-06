#include "misc.h"

// used: config system
#include "../core/config.h"

// used: sdk entity
#include "../sdk/entity.h"
// used: cusercmd
#include "../sdk/datatypes/usercmd.h"
// used: activation button
#include "../utilities/inputsystem.h"
// used: get convar
#include "../sdk/interfaces/ienginecvar.h"
#include "../sdk/interfaces/iengineclient.h"
#include "../sdk/interfaces/igameevent.h"

// used: sdk variables
#include "../core/sdk.h"

//void F::MISC::OnMove(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn)
//{
//}

void F::MISC::HitSound(void* Event, const uint32_t& EventHash) {
	if (!I::Engine->IsConnected() || !I::Engine->IsInGame() || !Config::Misc::bHitMarkerSound)
		return;

	if (!SDK::LocalController || !SDK::LocalController->IsPawnAlive())
		return;

	if (!EventHash || EventHash != IGameEvent::PlayerHurt)
		return;

	IGameEvent::CUtlStringToken AttackerToken(CS_XOR("attacker"));
	AttackerToken.pad = 0xFFFFFFFF;

	CCSPlayerController* AttackerController = reinterpret_cast<CCSPlayerController*>(IGameEvent::GetPlayerController(Event, &AttackerToken));
	if (!AttackerController || AttackerController != SDK::LocalController)
		return;

	static auto PlayVSoundFn = reinterpret_cast<void(__fastcall*)(const char*)>(MEM::FindPattern(SOUNDSYSTEM_DLL, CS_XOR("48 89 5C 24 08 48 89 74 24 18 48 89 7C 24 20 55 48 8D 6C 24")));
	if (!PlayVSoundFn)
		return;

	switch (Config::Misc::iHitmarkerSoundType) {
	case 0: PlayVSoundFn(CS_XOR("sounds/ui/beep07.vsnd_c")); break;
	case 1: PlayVSoundFn(CS_XOR("sounds/buttons/bell1.vsnd_c")); break;
	case 2: PlayVSoundFn(CS_XOR("sounds/buttons/blip1.vsnd_c")); break;
	case 3: PlayVSoundFn(CS_XOR("sounds/buttons/light_power_on_switch_01.vsnd_c")); break;
	}
}