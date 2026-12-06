#include "entity.h"

// used: convars
#include "../core/convars.h"
#include "interfaces/cgameentitysystem.h"
#include "interfaces/ienginecvar.h"
#include "interfaces/iengineclient.h"
#include "interfaces/cprediction.h"
#include "interfaces/cgametracemanager.h"
#include "interfaces/inetworkclientservice.h"

// used: game's definitions, enums
#include "const.h"

// global empty vector for when we can't get the origin
static Vector_t vecEmpty = Vector_t(0, 0, 0);

CCSPlayerController* CCSPlayerController::GetLocalPlayerController()
{
	//const int nIndex = I::Engine->GetLocalPlayer();
	//return I::GameResourceService->pGameEntitySystem->Get<CCSPlayerController>(nIndex);

	static auto GetPlayerByIndex = reinterpret_cast<CCSPlayerController * (__fastcall*)(int)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B E8 48 85 C0 74 ? 33 DB 39 1D")), 0x1));
	return GetPlayerByIndex(-1);
}

const Vector_t& CCSPlayerController::GetPawnOrigin()
{
	CBaseHandle hPawnHandle = this->GetPawnHandle();
	if (!hPawnHandle.IsValid())
		return vecEmpty;

	C_CSPlayerPawn* pPlayerPawn = I::GameResourceService->pGameEntitySystem->Get<C_CSPlayerPawn>(hPawnHandle);
	if (pPlayerPawn == nullptr)
		return vecEmpty;

	return pPlayerPawn->GetSceneOrigin();
}

void CCSPlayerController::SetPlayerTickBase(int nTickBase)
{
	//@ida str: ":    client advancing tick base to %u for command %d\n"
	//And second sub is above
	static auto m_set_player_tickbase = reinterpret_cast<void(__fastcall*)(CCSPlayerController*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("39 91 B8 06 00 00")));

	if (!this)
		return;


	m_set_player_tickbase(this, nTickBase);
}

void CCSPlayerController::PhysicsRunThink()
{
	static auto PhysicsRunThinkfn = reinterpret_cast<void* (__fastcall*)(CCSPlayerController*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B D5 48 8B CE E8 ? ? ? ? 48 8B 06")), 0x1));
	if (!this)
		return;

	PhysicsRunThinkfn(this);
}

C_BaseEntity* C_BaseEntity::GetLocalPlayer()
{
	const int nIndex = I::Engine->GetLocalPlayer();
	return I::GameResourceService->pGameEntitySystem->Get(nIndex);
}

const Vector_t& C_BaseEntity::GetSceneOrigin()
{
	if (this->GetGameSceneNode())
		return GetGameSceneNode()->GetAbsOrigin();

	return vecEmpty;
}

int C_BaseEntity::GetBoneIdByName(const char* szName)
{
	static auto GetBoneIdByName = reinterpret_cast<int(__fastcall*)(C_BaseEntity*, const char*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B CF 85 C0 78 ? 44 8B C0")), 0x1));

	if (!this)
		return -1;

	return GetBoneIdByName(this, szName);
}

void CCSPlayerController::CustomPredictionRecoded(CUserCmd* pCmd, CMoveData& move_data)
{
	if(!this)
		return;

	//if(this->m_nSimulationTick() != I::GlobalVars->m_nTickCount)
	{
		//this->m_nSimulationTick() = I::GlobalVars->m_nTickCount;

		if (this->bShouldPrediction())
		{
			this->PrePredictionSetup();

			SDK::LocalPawn->GetMovementServices()->SetCurrentCommand(pCmd);

			SDK::LocalPawn->GetMovementServices()->UpdateButtonState(pCmd);

			//SDK::LocalPawn->GetMovementServices()->RunCommand(pCmd);
			SDK::LocalPawn->RunCommandMovement(pCmd, move_data);

			SDK::LocalPawn->GetMovementServices()->ResetCurrentCommand();

			this->PostPrediction();
		}
	}

	this->bShouldPrediction() = false;
}

C_CSWeaponBase* C_CSPlayerPawn::GetActiveWeapon()
{

	CCSPlayer_WeaponServices* weapon_services = this->GetWeaponServices();
	// sanity
	if (weapon_services == nullptr)
		return nullptr;

	C_CSWeaponBase* active_weapon = I::GameResourceService->pGameEntitySystem->Get<C_CSWeaponBase>(weapon_services->GetActiveWeapon());
	if (!active_weapon)
		return nullptr;

	return active_weapon;
}

bool C_CSPlayerPawn::IsOtherEnemy(C_CSPlayerPawn* pOther)
{
	// check are other player is invalid or we're comparing against ourselves
	if (pOther == nullptr || this == pOther)
		return false;

	// check is not teammate
	if (CONVAR::game_type->value.i32 == GAMETYPE_FREEFORALL && CONVAR::game_mode->value.i32 == GAMEMODE_FREEFORALL_SURVIVAL)
		return (this->GetSurvivalTeam() != pOther->GetSurvivalTeam());

	// @todo: check is deathmatch
	if (CONVAR::mp_teammates_are_enemies->value.i1)
		return true;

	return this->GetAssociatedTeam() != pOther->GetAssociatedTeam();
}

bool C_CSPlayerPawn::CanSeePlayer(C_CSPlayerPawn* Player, const Vector_t& Pos)
{
	GameTrace_t tr{};
	I::GameTraceManager->SetupGameTrace(&tr);

	TraceFilter_t ft{};
	ft.InitFilter(this, 0x2014003, 4, 7);

	Ray_t ray;
	I::GameTraceManager->TraceShape(&ray, this->GetEyePosition(), Pos, &ft, &tr);

	return tr.pHitEntity == Player || tr.flFraction > 0.97f;
}

int C_CSPlayerPawn::GetAssociatedTeam()
{
	const int nTeam = this->GetTeam();

	// @todo: check is coaching, currently cs2 doesnt have sv_coaching_enabled, so just let it be for now...
	//if (CONVAR::sv_coaching_enabled->GetBool() && nTeam == TEAM_SPECTATOR)
	//	return this->GetCoachingTeam();

	return nTeam;
}

bool C_CSPlayerPawn::CanAttack(const float flServerTime)
{
	// check is player ready to attack
	//if (CCSPlayer_WeaponServices* pWeaponServices = this->GetWeaponServices(); pWeaponServices != nullptr)
	//	if (this->IsWaitForNoAttack() || pWeaponServices->GetNextAttack() > flServerTime)
	return false;

	return true;
}


std::uint32_t C_CSPlayerPawn::GetOwnerHandleIndex()
{
	std::uint32_t Result = -1;
	if (this && GetCollision() && !(GetCollision()->GetSolidFlags() & 4))
		Result = this->GetOwnerHandle().GetEntryIndex();

	return Result;
}

std::uint16_t C_CSPlayerPawn::GetCollisionMask()
{
	if (this && GetCollision())
		return GetCollision()->CollisionMask(); // Collision + 0x38

	return 0;
}

std::uint32_t C_CSPlayerPawn::GetEntityHandle()
{
	static auto fnGetEntityHandle = reinterpret_cast<std::uint32_t(__fastcall*)(C_CSPlayerPawn*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 85 C9 74 32 48 8B 49 10 48 85 C9 74 29 44 8B 41 10 BA")));

	if (!this)
		return 0;

	return fnGetEntityHandle(this);
}

Vector_t C_CSPlayerPawn::GetEyePosition(bool bLocal)
{
	Vector_t vecEyePosition = Vector_t(0.0f, 0.0f, 0.0f);
	if (bLocal)
	{
		if (!I::Engine->get_networked_client_info()->m_pLocalData)
			return vecEyePosition;

		vecEyePosition = I::Engine->get_networked_client_info()->m_pLocalData->m_vecShootPostion;
	}
	else
	{
		// Credit: https://www.unknowncheats.me/forum/4258133-post6228.html
		MEM::CallVFunc<void, 173U>(this, &vecEyePosition);
	}
	return vecEyePosition;
}

bool C_CSWeaponBaseGun::CanPrimaryAttack(const int nWeaponType, const float flServerTime)
{
	// check are weapon support burst mode and it's ready to attack
	if (this->IsBurstMode())
	{
		// check is it ready to attack
		if (this->GetBurstShotsRemaining() > 0 /*&& this->GetNextBurstShotTime() <= flServerTime*/)
			return true;
	}

	// check is weapon ready to attack
	if (this->GetNextPrimaryAttackTick() > TIME_TO_TICKS(flServerTime))
		return false;

	// we doesn't need additional checks for knives
	if (nWeaponType == WEAPONTYPE_KNIFE)
		return true;

	// check do weapon have ammo
	if (this->GetClip1() <= 0)
		return false;

	const ItemDefinitionIndex_t nDefinitionIndex = this->GetAttributeManager()->GetItem()->GetItemDefinitionIndex();

	// check for revolver cocking ready
	if (nDefinitionIndex == WEAPON_REVOLVER && this->GetPostponeFireReadyFrac() > flServerTime)
		return false;

	return true;
}

bool C_CSWeaponBaseGun::CanSecondaryAttack(const int nWeaponType, const float flServerTime)
{
	// check is weapon ready to attack
	if (this->GetNextSecondaryAttackTick() > TIME_TO_TICKS(flServerTime))
		return false;

	// we doesn't need additional checks for knives
	if (nWeaponType == WEAPONTYPE_KNIFE)
		return true;

	// check do weapon have ammo
	if (this->GetClip1() <= 0)
		return false;

	// only revolver is allowed weapon for secondary attack
	if (this->GetAttributeManager()->GetItem()->GetItemDefinitionIndex() != WEAPON_REVOLVER)
		return false;

	return true;
}
//
//void CPlayer_MovementServices::SetCurrentCommand(CUserCmd* cmd)
//{
//	static auto m_SetCurrentCommand = reinterpret_cast<void(__fastcall*)(CPlayer_MovementServices*, CUserCmd*)>(MEM::FindPattern(CLIENT_DLL, "48 89 5C 24 ? 57 48 83 EC 20 48 8B DA E8 ? ? ? ? 48 8B F8 48"));
//
//	if (!this || !m_SetCurrentCommand)
//		return;
//
//	m_SetCurrentCommand(this, cmd);
//}

//void CPlayer_MovementServices::ResetCurrentCommand()
//{
//	static auto m_ResetCurrentCommand = reinterpret_cast<void(__fastcall*)(CPlayer_MovementServices*)>(MEM::FindPattern(CLIENT_DLL, "48 83 EC ? B9 ? ? ? ? E8 ? ? ? ? 48 C7 05"));
//
//	if (!this || !m_ResetCurrentCommand)
//		return;
//
//	m_ResetCurrentCommand(this);
//}

void CPlayer_MovementServices::process_input_buttons(CUserCmd* cmd, CMoveData* move_data)
{
	//auto a1 = reinterpret_cast<uintptr_t*>(this);

	//int event_count = move_data->event_count;
	//if (event_count < 1)
	//	return;

	//uint64_t pressed_mask = 0;

	////using fn_resolve_handle = void*(__fastcall*)(void*);
	////auto resolve_handle = patterns.resolve_handle.as<fn_resolve_handle>();
	//static auto resolve_handle = reinterpret_cast<void*(__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, "48 8B 41 ? 45 33 D2"));
	//static auto handle_button_release = reinterpret_cast<uint64_t(__fastcall*)(void*, uint64_t, bool)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, "48 8B 41 ? 45 33 D2"), 0x1, 0x5));

	//for (int i = 0; i < event_count; i++)
	//{
	//	int64_t ev = move_data->events + i * 0x20;

	//	uint64_t button = *reinterpret_cast<uint64_t*>(ev + 0x8);
	//	if (!button)
	//		continue;

	//	uint8_t is_repeat = *reinterpret_cast<uint8_t*>(ev + 0x10);

	//	if (pressed_mask & button)
	//	{
	//		//using fn_handle_button_release = uint64_t(__fastcall*)(void*, uint64_t, bool);
	//		//patterns.handle_button_release.as<fn_handle_button_release>()(&this->GetButtons(), button, is_repeat);
	//		handle_button_release(&this->GetButtons(), button, is_repeat);

	//		int64_t state_ptr = 0;
	//		int64_t tmp = reinterpret_cast<int64_t>(resolve_handle(a1));
	//		if (tmp)
	//			state_ptr = *reinterpret_cast<int64_t*>(tmp + 0x6A8);

	//		uint64_t filtered = state_ptr & a1[0xA];
	//		if (a1[0x31] != filtered)
	//			a1[0x31] = filtered;

	//		a1[0x32] &= ~button;
	//	}
	//	else
	//	{
	//		pressed_mask |= button;

	//		int64_t state = 0;
	//		int64_t tmp = reinterpret_cast<int64_t>(resolve_handle(a1));
	//		if (tmp)
	//		{
	//			if (!a1[6])
	//				continue;

	//			if ((*reinterpret_cast<uint32_t*>(a1[6] + 0x3F8) & 0x10) == 0)
	//				state = *reinterpret_cast<int64_t*>(tmp + 0x6A8);
	//		}

	//		if (state & button)
	//		{
	//			bool allow = ((button & a1[0xA]) != 0) && !is_repeat;
	//			/*using fn_handle_button_press = uint64_t(__fastcall*)(void*, uint64_t, bool);
	//			patterns.handle_button_press.as<fn_handle_button_press>()(&this->GetButtons(), button, allow);*/
	//			handle_button_release(&this->GetButtons(), button, is_repeat);
	//			a1[0x32] &= ~button;
	//		}
	//		else
	//		{
	//			/*using fn_process_special_button = void(__fastcall*)(void*, uint64_t, bool);
	//			patterns.process_special_button.as<fn_process_special_button>()(this, button, is_repeat);*/
	//			handle_button_release(&this->GetButtons(), button, is_repeat);
	//		}
	//	}
	//}
}

void C_CSPlayerPawnBase::RunCommandMovement(CUserCmd* pCmd, CMoveData& move_data)
{
	auto pMovementServices = this->GetMovementServices();
	auto pNetworkGameClient = I::NetworkClientService->GetNetworkGameClient();

	const uint64_t backupButtonsValue = pMovementServices->m_ButtonState().nValue;
	const uint64_t backupButtonsValueChanged = pMovementServices->m_ButtonState().nValueChanged;
	const uint64_t backupValueScroll = pMovementServices->m_ButtonState().nValueScroll;
	const uint64_t backupButtonDownMask = pMovementServices->m_nQueuedButtonDownMask();
	const uint64_t backupButtonChangeMask = pMovementServices->m_nQueuedButtonChangeMask();
	const uint64_t backupButtonDoublePressed = pMovementServices->m_nButtonDoublePressed();
	const uint64_t backupToggleButtonDownMask = pMovementServices->m_nToggleButtonDownMask();

	int m_iCommandType = pCmd->m_iCommandType;

	//CheckTickBase func:
	int TickBase = SDK::LocalController->GetTickBase() + 1;
	SDK::LocalController->SetPlayerTickBase(TickBase);

	I::GlobalVars->m_nTickCount = TickBase;
	I::GlobalVars->shitforPred = 0.f;
	I::GlobalVars->m_flIntervalPerTick = TICK_INTERVAL;
	I::GlobalVars->m_flCurrentTime = (float)(TickBase * TICK_INTERVAL);
	I::GlobalVars->ThreadId = GetCurrentThreadId();

	pCmd->m_bHasBeenPredicted = false;
	pNetworkGameClient->m_should_predict = true;
	I::Prediction->bFirstPrediction = false;
	I::Prediction->InPrediction = true;

	//SDK::LocalController->PhysicsRunThink();

	pMovementServices->ProcessMovementRecoded(pCmd, move_data);
	//pMovementServices->ProcessMovement(pCmd);


	pMovementServices->m_ButtonState().nValue = backupButtonsValue;
	pMovementServices->m_ButtonState().nValueChanged = backupButtonsValueChanged;
	pMovementServices->m_ButtonState().nValueScroll = backupValueScroll;
	pMovementServices->m_nQueuedButtonDownMask() = backupButtonDownMask;
	pMovementServices->m_nQueuedButtonChangeMask() = backupButtonChangeMask;
	pMovementServices->m_nButtonDoublePressed() = backupButtonDoublePressed;
	pMovementServices->m_nToggleButtonDownMask() = backupToggleButtonDownMask;
}

void CPlayer_MovementServices::ProcessMovementRecoded(CUserCmd* cmd, CMoveData& move_data)
{
	uint64_t saved_threadid = I::GlobalVars->ThreadId;
	float m_flCurrentTime = I::GlobalVars->m_flCurrentTime;
	int m_nTickCount = I::GlobalVars->m_nTickCount;
	int shitforPred = I::GlobalVars->shitforPred;
	float m_flIntervalPerTick = I::GlobalVars->m_flIntervalPerTick;

	I::GlobalVars->m_flIntervalPerTick = TICK_INTERVAL;
	I::GlobalVars->shitforPred = 0.f;
	I::GlobalVars->m_nTickCount = (int)((m_flCurrentTime * 64.0) + 0.5);
	I::GlobalVars->ThreadId = GetCurrentThreadId();

	uint32_t r14, r15, r16 = 0;

	//if (cmd->m_iCommandType != 3)
	//{
	//	*reinterpret_cast<uint64_t*>(this + 0x1E0) = *reinterpret_cast<uint64_t*>(this + 0x58);
	//	*reinterpret_cast<uint64_t*>(this + 0x1E8) = *reinterpret_cast<uint64_t*>(this + 0x60);
	//	*reinterpret_cast<uint64_t*>(this + 0x1F0) = *reinterpret_cast<uint64_t*>(this + 0x68);
	//	*reinterpret_cast<uint64_t*>(this + 0x1F8) = *reinterpret_cast<uint64_t*>(this + 0x70);
	//	*reinterpret_cast<uint64_t*>(this + 0x200) = *reinterpret_cast<uint64_t*>(this + 0x78);
	//	*reinterpret_cast<uint64_t*>(this + 0x208) = *reinterpret_cast<uint64_t*>(this + 0x80);
	//	*reinterpret_cast<uint64_t*>(this + 0x210) = *reinterpret_cast<uint64_t*>(this + 0x190);

	//	r14 = *reinterpret_cast<uint32_t*>(this + 0x1A0);
	//	r15 = *reinterpret_cast<uint32_t*>(this + 0x1A4);
	//	r16 = *reinterpret_cast<uint32_t*>(this + 0x1A8);
	//}

	//static auto Check = reinterpret_cast<bool(__fastcall*)(std::uint64_t)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 44 0F B6 E0 84 C0 74 15 48 8B 17 48 8B CF FF 92")), 0x1));
	//static auto GetSomePtr = reinterpret_cast<std::uint64_t(__fastcall*)(void*, void*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 8B 08 E8 ? ? ? ? 44 0F B6 E0 84 C0 74 15 48 8B 17")), 0x1));
	
	//std::uint64_t some_ptr = GetSomePtr(SDK::LocalPawn->GetMovementServices(), &SDK::LocalController);
	bool v6 = false;

	static auto EntitySystem = *reinterpret_cast<void**>(MEM::ResolveRelativeAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B 0D ? ? ? ? B2 01 E8 ? ? ? ? 48 83 7F ? ? 75 08 48 8B CF E8")), 0x3, 0x7));
	static auto SetHostMaybe = reinterpret_cast<void(__fastcall*)(void*, int)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 83 7F ? ? 75 08 48 8B CF E8 ? ? ? ? 48 8B 47 38 48 8D 0D ? ? ? ? 48 89 05")), 0x1));
	SetHostMaybe(EntitySystem, 1);

	static auto pPlayerPawn = *reinterpret_cast<void**>(MEM::ResolveRelativeAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 05 ? ? ? ? 48 8D 15 ? ? ? ? 83 FD 03 0F 84")), 0x3, 0x7));
	pPlayerPawn = SDK::LocalPawn;

	SDK::LocalPawn->GetMovementServices()->playerpawn = SDK::LocalPawn;

	SDK::LocalPawn->GetMovementServices()->CheckGround(TICK_INTERVAL);

	SDK::LocalPawn->EntityThinks();

	static auto sub_180BAC6C0 = reinterpret_cast<bool(__fastcall*)(void*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B 07 48 8B CF FF 90 ? ? ? ? 4C 8B F0 45 84 E4 74")), 0x1));
	sub_180BAC6C0(SDK::LocalPawn);

	bool should_correct = false;

	if (v6 && SDK::LocalPawn->GetMovementServices()->ShouldCorrectTickCount())
		should_correct = 1;

	static auto CorrectTickCount = reinterpret_cast<void(__fastcall*)(CMoveData*, CUserCmd*, int, bool)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B 07 4D 8B C6 49 8B D5 48 8B CF FF 90 ? ? ? ? 33 C0 48 C7 44 24")), 0x1));
	CorrectTickCount(&move_data, cmd, I::GlobalVars->m_nTickCount, should_correct);

	SDK::LocalPawn->GetMovementServices()->SetupMove(cmd, &move_data);

	SDK::LocalPawn->GetMovementServices()->ProcessMovementMain(cmd, &move_data);

	SDK::LocalPawn->GetMovementServices()->FinishMove(cmd, &move_data);

	static auto sub_180A64CD0 = reinterpret_cast<void(__fastcall*)(void*, CUserCmd*, CMoveData*, bool)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B 87 ? ? ? ? 48 8D 9F ? ? ? ? 48 89 87 ? ? ? ?")), 0x1));
	sub_180A64CD0(SDK::LocalPawn->GetMovementServices(), cmd, &move_data, false);

	pPlayerPawn = NULL;

	SetHostMaybe(EntitySystem, 0);

	/*if (cmd->m_iCommandType != 3)
	{
		*reinterpret_cast<uint64_t*>(this + 0x58) = *reinterpret_cast<uint64_t*>(this + 0x1E0);
		*reinterpret_cast<uint64_t*>(this + 0x60) = *reinterpret_cast<uint64_t*>(this + 0x1E8);
		*reinterpret_cast<uint64_t*>(this + 0x68) = *reinterpret_cast<uint64_t*>(this + 0x1F0);
		*reinterpret_cast<uint64_t*>(this + 0x70) = *reinterpret_cast<uint64_t*>(this + 0x1F8);
		*reinterpret_cast<uint64_t*>(this + 0x78) = *reinterpret_cast<uint64_t*>(this + 0x200);
		*reinterpret_cast<uint64_t*>(this + 0x80) = *reinterpret_cast<uint64_t*>(this + 0x208);

		uint64_t v21 = *reinterpret_cast<uint64_t*>(this + 0x210);
		if (*reinterpret_cast<uint64_t*>(this + 0x190) != v21)
		{
			*reinterpret_cast<uint64_t*>(this + 0x190) = v21;
		}

		*reinterpret_cast<uint32_t*>(this + 0x1A0) = r14;
		*reinterpret_cast<uint32_t*>(this + 0x1A4) = r15;
		*reinterpret_cast<uint32_t*>(this + 0x1A8) = r16;
	}*/

	I::GlobalVars->m_flCurrentTime = m_flCurrentTime;
	I::GlobalVars->m_nTickCount = m_nTickCount;
	I::GlobalVars->shitforPred = shitforPred;
	I::GlobalVars->m_flIntervalPerTick = m_flIntervalPerTick;
	I::GlobalVars->ThreadId = saved_threadid;
}

CHitBox* CModel::GetHitBox(const std::int32_t nIndex)
{
	if (nIndex < 0 || nIndex >= 32)
		return nullptr;

	if (m_nRendermeshCount <= 0 || !m_pRenderMeshes)
		return nullptr;

	__try
	{
		CRenderMesh* pMeshes = m_pRenderMeshes->m_pMeshes;
		if (!pMeshes)
			return nullptr;

		CRenderMesh mesh = pMeshes[0];
		CHitBoxSets* pHitBoxSets = mesh.m_pHitboxSets;
		if (!pHitBoxSets)
			return nullptr;

		if (pHitBoxSets[0].m_nHitboxCount <= 0 || nIndex >= pHitBoxSets[0].m_nHitboxCount)
			return nullptr;

		CHitBox* pHitBox = pHitBoxSets[0].m_pHitBox;
		if (!pHitBox)
			return nullptr;

		return &pHitBox[nIndex];
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return nullptr;
	}
}

enum EBoneFlags : uint32_t
{
	FLAG_NO_BONE_FLAGS = 0x0,
	FLAG_BONEFLEXDRIVER = 0x4,
	FLAG_CLOTH = 0x8,
	FLAG_PHYSICS = 0x10,
	FLAG_ATTACHMENT = 0x20,
	FLAG_ANIMATION = 0x40,
	FLAG_MESH = 0x80,
	FLAG_HITBOX = 0x100,
	FLAG_BONE_USED_BY_VERTEX_LOD0 = 0x400,
	FLAG_BONE_USED_BY_VERTEX_LOD1 = 0x800,
	FLAG_BONE_USED_BY_VERTEX_LOD2 = 0x1000,
	FLAG_BONE_USED_BY_VERTEX_LOD3 = 0x2000,
	FLAG_BONE_USED_BY_VERTEX_LOD4 = 0x4000,
	FLAG_BONE_USED_BY_VERTEX_LOD5 = 0x8000,
	FLAG_BONE_USED_BY_VERTEX_LOD6 = 0x10000,
	FLAG_BONE_USED_BY_VERTEX_LOD7 = 0x20000,
	FLAG_BONE_MERGE_READ = 0x40000,
	FLAG_BONE_MERGE_WRITE = 0x80000,
	FLAG_ALL_BONE_FLAGS = 0xfffff,
	BLEND_PREALIGNED = 0x100000,
	FLAG_RIGIDLENGTH = 0x200000,
	FLAG_PROCEDURAL = 0x400000,
};


bool CGameSceneNode::GetBonePositionAndRotation(const std::int32_t eBoneIndex, Vector_t& vecBonePositionOut, Vector4D_t& vecBoneRotationOut)
{

	if (static_cast<int>(eBoneIndex) < 0 || static_cast<int>(eBoneIndex) >= 128)
		return false;

	CSkeletonInstance* pSkeleton = GetSkeletonInstance();
	if (pSkeleton == nullptr)
		return false;

	pSkeleton->CalcWorldSpaceBones(FLAG_ALL_BONE_FLAGS);

	Matrix2x4_t* pBoneArray = pSkeleton->m_bone_cache;
	if (pBoneArray == nullptr)
		return false;

	__try
	{
		vecBonePositionOut = pBoneArray->GetOrigin(eBoneIndex);
		vecBoneRotationOut = pBoneArray->GetRotation(eBoneIndex);

		if (!vecBonePositionOut.IsValid())
			return false;

		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		vecBonePositionOut = Vector_t(0, 0, 0);
		vecBoneRotationOut = Vector4D_t(0, 0, 0, 0);
		return false;
	}
}

Vector_t CGameSceneNode::GetBonePosition(const std::int32_t eBoneIndex)
{

	if (eBoneIndex < 0 || eBoneIndex >= 128)
		return Vector_t(0, 0, 0);

	CSkeletonInstance* pSkeleton = GetSkeletonInstance();
	if (pSkeleton == nullptr)
		return Vector_t(0, 0, 0);

	pSkeleton->CalcWorldSpaceBones(FLAG_ALL_BONE_FLAGS);

	Matrix2x4_t* pBoneArray = pSkeleton->m_bone_cache;
	if (pBoneArray == nullptr)
		return Vector_t(0, 0, 0);

	__try
	{
		Vector_t result = pBoneArray->GetOrigin(eBoneIndex);

		if (!result.IsValid() || (result.x == 0.0f && result.y == 0.0f && result.z == 0.0f))
			return Vector_t(0, 0, 0);
		return result;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return Vector_t(0, 0, 0);
	}
}
