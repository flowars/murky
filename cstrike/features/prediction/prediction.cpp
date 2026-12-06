#include "prediction.h"

#include "../../sdk/datatypes/usercmd.h"
#include "../../sdk/datatypes/timestamp.h"

// used: game's sdk
#include "../../sdk/interfaces/iswapchaindx11.h"
#include "../../sdk/interfaces/iviewrender.h"
#include "../../sdk/interfaces/cgameentitysystem.h"
#include "../../sdk/interfaces/ccsgoinput.h"
#include "../../sdk/interfaces/iinputsystem.h"
#include "../../sdk/interfaces/iengineclient.h"
#include "../../sdk/interfaces/inetworkclientservice.h"
#include "../../sdk/interfaces/iglobalvars.h"
#include "../../sdk/interfaces/imaterialsystem.h"
#include "../../sdk/interfaces/ipvs.h"
#include "../../sdk/interfaces/ienginecvar.h"

#include "../utilities/ida.h"
#include "../../sdk/bypass/CL_Bypass.h"
#include "../../core/config.h"
#include "../../core/convars.h"

void CEnginePrediction::NetUpdatePreStart(CUserCmd* pCmd, bool should_predict)
{
	if (!I::Engine->IsConnected())
		return;

	if (Check(should_predict))
		return;

	if (m_PredictionData.delta > 0)
	{
		//int slot = m_PredictionData.delta;
		//if (!pCmd->m_iPredictionType)
		//{
		//	if (slot > 0)
		//		slot -= 1;
		//}

		SDK::LocalController->SetInterpolationPhase(NULL, m_PredictionData.interpolation);
		I::Prediction->RestorePredictionEntity(m_PredictionData.delta - 1);
	}
	//else
	//{
	//	SDK::LocalController->SetInterpolationPhase(NULL, m_PredictionData.interpolation);
	//	I::Prediction->RestorePredictionEntity(-1);
	//}
}

void CEnginePrediction::SetupData(CUserCmd* pCmd, bool should_predict)
{
	if (!I::Engine->IsInGame())
		return;

	if (Check(should_predict))
		return;

	auto pNetworkGameClient = I::NetworkClientService->GetNetworkGameClient();
	if (!pNetworkGameClient)
		return;

	auto pMovementServices = SDK::LocalPawn->GetMovementServices();
	if (!pMovementServices)
		return;

	m_PredictionData.nCommandNumber = pCmd->m_nCommandNumber;
	m_PredictionData.m_iCommands = pCmd->m_iCommandType;

	m_PredictionData.m_bInPrediction = I::Prediction->InPrediction;
	m_PredictionData.m_bFirstPrediction = I::Prediction->bFirstPrediction;
	if(I::Prediction->slot >= 0)
		m_PredictionData.m_slot = I::Prediction->slot;
	m_PredictionData.m_bHasBeenPredicted = pCmd->m_bHasBeenPredicted;
	m_PredictionData.m_bShouldPredict = pNetworkGameClient->m_should_predict;

	m_PredictionData.m_nTickCount = I::GlobalVars->m_nTickCount;
	m_PredictionData.shitpred = I::GlobalVars->shitforPred;
	m_PredictionData.m_flIntervalPerTick = I::GlobalVars->m_flIntervalPerTick;
	m_PredictionData.m_flCurrentTime = I::GlobalVars->m_flCurrentTime;
	m_PredictionData.ThreadId = I::GlobalVars->ThreadId;

	m_PredictionData.m_flRealTime = I::GlobalVars->m_flRealTime;
	m_PredictionData.m_nFrameCount = I::GlobalVars->m_nFrameCount;
	m_PredictionData.m_flFrameTime = I::GlobalVars->m_flFrameTime;
	m_PredictionData.m_flFrameTime2 = I::GlobalVars->m_flFrameTime2;
	m_PredictionData.m_nTickBase_globals = I::GlobalVars->m_nTickBase;
	m_PredictionData.m_flIntervalPerSubTick = I::GlobalVars->m_flIntervalPerSubTick;
	m_PredictionData.m_dSomeTime = I::GlobalVars->m_dSomeTime;
	m_PredictionData.m_flSomeTickFrac = I::GlobalVars->m_flSomeTickFrac;
	m_PredictionData.m_flSomeTickFrac2 = I::GlobalVars->m_flSomeTickFrac2;
	m_PredictionData.m_nTickCount2 = I::GlobalVars->m_nTickCount2;
	m_PredictionData.m_flTickFraction = I::GlobalVars->m_flTickFraction;

	m_PredictionData.m_flAccumulatedJumpError = pMovementServices->m_flAccumulatedJumpError();
	m_PredictionData.m_flSurfaceFriction = pMovementServices->m_flSurfaceFriction();
	m_PredictionData.m_bJumpApexPending = pMovementServices->m_bJumpApexPending();
	m_PredictionData.m_flDuckAmount = pMovementServices->m_flDuckAmount();

	m_PredictionData.m_flMaxVelocity = 0.f;
	auto weapon = SDK::LocalPawn->GetActiveWeapon();
	if (weapon)
	{
		m_PredictionData.m_flMaxVelocity = weapon->GetWeaponSpeed();
		float duckSpeedModifier = (0.34f * m_PredictionData.m_flDuckAmount + 1.0f) - m_PredictionData.m_flDuckAmount;
		m_PredictionData.m_flMaxVelocity *= duckSpeedModifier;
	}

	m_PredictionData.m_vAbsVelocityBackup = SDK::LocalPawn->GetAbsVelocity();
	m_PredictionData.m_vVelocityBackup = SDK::LocalPawn->GetVecVelocity();
	m_PredictionData.m_vPreAbsOrigin = SDK::LocalPawn->GetGameSceneNode()->GetAbsOrigin();
	m_PredictionData.m_vPreVecOrigin = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();

	m_PredictionData.m_nPreMoveType = SDK::LocalPawn->GetMoveType();
	m_PredictionData.m_nPrePredictionFlags = SDK::LocalPawn->GetFlags();

	m_PredictionData.m_nTickBase = SDK::LocalController->GetTickBase();

	//m_PredictionData.m_pMovementServicesBackup = I::MemAlloc->Alloc(0x240);
// 
	//memcpy(m_PredictionData.m_pMovementServicesBackup, pMovementServices, 0x240);
		//if (!should_predict)
	//{
	//	memset(&this->moveData, 0, sizeof(CMoveData));
	//	pMovementServices->SetMoveData(pCmd, &this->moveData);
	//}

}

void CEnginePrediction::Run(CUserCmd* pCmd, bool should_predict)
{
	if (!I::Engine->IsConnected())
		return;

	if (Check(should_predict))
		return;

	//CNetworkGameClientInfo* client_info = I::Engine->get_networked_client_info();
	//if (!client_info)
	//	return;

	auto pNetworkGameClient = I::NetworkClientService->GetNetworkGameClient();
	if (!pNetworkGameClient)
		return;

	auto pMovementServices = SDK::LocalPawn->GetMovementServices();
	if (!pMovementServices)
		return;

	this->bInPrediction = true;

	SDK::LocalController->GetCurrentCommand() = pCmd;

	pMovementServices->SetCurrentCommand(pCmd);

	pMovementServices->UpdateButtonState(pCmd);

	const uint64_t backupButtonsValue = pMovementServices->m_ButtonState().nValue;
	const uint64_t backupButtonsValueChanged = pMovementServices->m_ButtonState().nValueChanged;
	const uint64_t backupValueScroll = pMovementServices->m_ButtonState().nValueScroll;
	const uint64_t backupButtonDownMask = pMovementServices->m_nQueuedButtonDownMask();
	const uint64_t backupButtonChangeMask = pMovementServices->m_nQueuedButtonChangeMask();
	const uint64_t backupButtonDoublePressed = pMovementServices->m_nButtonDoublePressed();
	const uint64_t backupToggleButtonDownMask = pMovementServices->m_nToggleButtonDownMask();

	//CheckTickBase func:
	int TickBase = SDK::LocalController->GetTickBase() + 1;
	SDK::LocalController->SetPlayerTickBase(TickBase);

	//I::GlobalVars->m_nTickCount = TickBase;
	//I::GlobalVars->shitforPred = 0.0;
	//I::GlobalVars->m_flIntervalPerTick = TICK_INTERVAL;
	//I::GlobalVars->m_flCurrentTime = (float)(TickBase * TICK_INTERVAL);
	I::GlobalVars->m_nTickCount = TickBase;
	I::GlobalVars->shitforPred = 0.f;
	I::GlobalVars->m_flIntervalPerTick = TICK_INTERVAL;
	I::GlobalVars->m_flCurrentTime = (float)(TickBase * TICK_INTERVAL);
	I::GlobalVars->ThreadId = GetCurrentThreadId();

	pCmd->m_bHasBeenPredicted = false;
	pNetworkGameClient->m_should_predict = true;
	I::Prediction->bFirstPrediction = false;
	I::Prediction->InPrediction = true;
	auto saved_command = pCmd->m_iCommandType;
	auto saved_prediction = pCmd->m_iPredictionType;
	auto saved_flags = pCmd->m_iFlags;

	//pCmd->m_iCommandType = 1;

	//if(pCmd->m_iCommandType != 3)
	//	SDK::LocalController->PhysicsRunThink();

	pMovementServices->ProcessMovementRecoded(pCmd, this->moveData);
	//pMovementServices->ProcessMovement(pCmd);

	if (!should_predict)
	{
		m_PredictionData.m_nPostPredictionFlags = SDK::LocalPawn->GetFlags();
		m_PredictionData.m_nPostMoveType = SDK::LocalPawn->GetMoveType();
		m_PredictionData.m_vPostVecOrigin = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();
		m_PredictionData.modern_jump = pMovementServices->GetModernJump().m_flLastLandedFrac;
	}

	//pCmd->m_iCommandType = saved_command;
	//pCmd->m_iPredictionType = saved_prediction;
	//pCmd->m_iFlags = saved_flags;

	pMovementServices->m_ButtonState().nValue = backupButtonsValue;
	pMovementServices->m_ButtonState().nValueChanged = backupButtonsValueChanged;
	pMovementServices->m_ButtonState().nValueScroll = backupValueScroll;
	pMovementServices->m_nQueuedButtonDownMask() = backupButtonDownMask;
	pMovementServices->m_nQueuedButtonChangeMask() = backupButtonChangeMask;
	pMovementServices->m_nButtonDoublePressed() = backupButtonDoublePressed;
	pMovementServices->m_nToggleButtonDownMask() = backupToggleButtonDownMask;

	pMovementServices->ResetCurrentCommand();

	SDK::LocalController->GetCurrentCommand() = nullptr;
}

void CEnginePrediction::StartPrediction(CUserCmd* pCmd, bool should_predict)
{
	if (!I::Engine->IsConnected())
		return;

	if (Check(should_predict))
		return;

	auto pMovementServices = SDK::LocalPawn->GetMovementServices();
	if (!pMovementServices)
		return;

	this->bInPrediction = true;

	auto saved_1 = pCmd->m_iPredictionType;
	auto saved_2 = pCmd->m_iFlags;
	auto iCommandType = pCmd->m_iCommandType;

	pCmd->m_iPredictionType = 0;
	pCmd->m_iCommandType = 1;

	pCmd->m_bHasBeenPredicted = false;
	//pNetworkGameClient->m_should_predict = true;
	I::Prediction->bFirstPrediction = false;

	I::Prediction->Usercmd = pCmd;
	I::Prediction->InPrediction = true;

	RunSimulation(pCmd);

	I::Prediction->InPrediction = false;
	I::Prediction->Usercmd = nullptr;

	if (!should_predict)
	{
		Vector_t vNonInterpolatedShootPos = SDK::InterpolatedEyePos;
		using fnCalculateShootPosition = void(__fastcall*)(Vector_t*, C_CSPlayerPawn*, TimeStamp_t*, void*, void*);
		static fnCalculateShootPosition CalculateShootPosition = (fnCalculateShootPosition)(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 56 57 41 56 48 83 EC 60 44 8B 92 ? ? ? ?")));
		TimeStamp_t objTimeStamp = { (int)SDK::LocalController->GetTickBase(), 0.f };
		CalculateShootPosition(&vNonInterpolatedShootPos, SDK::LocalPawn, &objTimeStamp, nullptr, nullptr);
		SDK::RealEyePos = vNonInterpolatedShootPos;

		m_PredictionData.m_nPostPredictionFlags = SDK::LocalPawn->GetFlags();
		m_PredictionData.m_nPostMoveType = SDK::LocalPawn->GetMoveType();
		m_PredictionData.m_vPostVecOrigin = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();
		m_PredictionData.modern_jump = pMovementServices->GetModernJump().m_flLastLandedFrac;
	}

	pCmd->m_iCommandType = iCommandType;
	pCmd->m_iPredictionType = saved_1;
	pCmd->m_iFlags = saved_2;
}

void CEnginePrediction::FinishPrediction(CUserCmd* pCmd, bool should_predict)
{
	if (!I::Engine->IsConnected())
		return;

	if (Check(should_predict))
		return;

	CPlayer_MovementServices* pMovementServices = SDK::LocalPawn->GetMovementServices();
	if (!pMovementServices)
		return;

	auto pNetworkGameClient = I::NetworkClientService->GetNetworkGameClient();
	if (!pNetworkGameClient)
		return;

	I::GlobalVars->m_nTickCount = m_PredictionData.m_nTickCount;
	I::GlobalVars->shitforPred = m_PredictionData.shitpred;
	I::GlobalVars->m_flIntervalPerTick = m_PredictionData.m_flIntervalPerTick;
	I::GlobalVars->m_flCurrentTime = m_PredictionData.m_flCurrentTime;
	I::GlobalVars->ThreadId = m_PredictionData.ThreadId;

	I::Prediction->bFirstPrediction = m_PredictionData.m_bFirstPrediction;
	I::Prediction->InPrediction = m_PredictionData.m_bInPrediction;
	if (m_PredictionData.m_slot >= 0)
		I::Prediction->slot = m_PredictionData.m_slot;
	pCmd->m_bHasBeenPredicted = m_PredictionData.m_bHasBeenPredicted;
	pNetworkGameClient->m_should_predict = m_PredictionData.m_bShouldPredict;
	pCmd->m_nCommandNumber = m_PredictionData.nCommandNumber;
	pCmd->m_iCommandType = m_PredictionData.m_iCommands;

	I::GlobalVars->m_flRealTime = m_PredictionData.m_flRealTime;
	I::GlobalVars->m_nFrameCount = m_PredictionData.m_nFrameCount;
	I::GlobalVars->m_flFrameTime = m_PredictionData.m_flFrameTime;
	I::GlobalVars->m_flFrameTime2 = m_PredictionData.m_flFrameTime2;
	I::GlobalVars->m_nTickBase = m_PredictionData.m_nTickBase_globals;
	I::GlobalVars->m_flIntervalPerSubTick = m_PredictionData.m_flIntervalPerSubTick;
	I::GlobalVars->m_dSomeTime = m_PredictionData.m_dSomeTime;
	I::GlobalVars->m_flSomeTickFrac = m_PredictionData.m_flSomeTickFrac;
	I::GlobalVars->m_flSomeTickFrac2 = m_PredictionData.m_flSomeTickFrac2;
	I::GlobalVars->m_nTickCount2 = m_PredictionData.m_nTickCount2;
	I::GlobalVars->m_flTickFraction = m_PredictionData.m_flTickFraction;

	//SDK::LocalController->SetPlayerTickBase(m_PredictionData.m_nTickBase);

	//SDK::LocalPawn->GetVecVelocity() = m_PredictionData.m_vVelocityBackup;
	//SDK::LocalPawn->GetAbsVelocity() = m_PredictionData.m_vAbsVelocityBackup;

	//SDK::LocalPawn->GetGameSceneNode()->GetAbsOrigin() = m_PredictionData.m_vPreAbsOrigin;
	//SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin() = m_PredictionData.m_vPreVecOrigin;

	//SDK::LocalPawn->GetMoveType() = m_PredictionData.m_nPreMoveType;
	//SDK::LocalPawn->GetFlags() = m_PredictionData.m_nPrePredictionFlags;

	//memcpy(pMovementServices, m_PredictionData.m_pMovementServicesBackup, 0x240);
	//I::MemAlloc->Free(m_PredictionData.m_pMovementServicesBackup);

	this->bInPrediction = false;
}

void CEnginePrediction::OnPostCreateMove()
{
	if (!I::Engine->IsConnected())
		return;

	if (Check())
		return;

	//Vector_t origin = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();

	this->RestoreEntity();
	//SDK::LocalController->SetInterpolationPhase(NULL, m_PredictionData.interpolation);
	//I::Prediction->RestorePredictionEntity(-1);
	//Vector_t origin2 = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();

	//if (origin != origin2)
	//{
	//	L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << " Idk";
	//}

	this->m_nLastSequenceProcessed = SDK::Cmd->m_nCommandNumber;
	this->bInPrediction = false;
}

void CEnginePrediction::RestoreEntity(bool should_fullrepredict)
{
	if (m_PredictionData.delta > 0 && !should_fullrepredict)
	{
		SDK::LocalController->SetInterpolationPhase(NULL, m_PredictionData.interpolation);
		I::Prediction->RestorePredictionEntity(m_PredictionData.delta - 1);
	}
	else
	{
		SDK::LocalController->SetInterpolationPhase(NULL, m_PredictionData.interpolation);
		I::Prediction->RestorePredictionEntity(-1);
	}

	/*int slot = m_PredictionData.delta;
	if (!SDK::Cmd->m_iPredictionType)
	{
		if (slot > 0)
			slot -= 1;
		else
			slot = -1;
	}

	SDK::LocalController->SetInterpolationPhase(NULL, m_PredictionData.interpolation);
	I::Prediction->RestorePredictionEntity(slot);*/
}

bool CEnginePrediction::Check(bool should_predict)
{
	if(this->m_nLastSequenceProcessed == SDK::Cmd->m_nCommandNumber && m_PredictionData.delta > 0 && !should_predict)
		return true;

	return false;
}

void CEnginePrediction::RunSimulation(CUserCmd* pCmd)
{
	uint64_t m_nCommandNumber = pCmd->m_nCommandNumber;
	I::Prediction->pSplit->pPlayerContrl = SDK::LocalController;
	CCSPlayerController* player = I::Prediction->pSplit->pPlayerContrl;

	m_PredictionData.v25 = I::pGameNetWork->int_at_44;
	m_PredictionData.v26 = I::pGameNetWork->int_at_58;
	m_PredictionData.v27 = I::pGameNetWork->float_at_30;
	m_PredictionData.v28 = I::pGameNetWork->float_at_50;
	m_PredictionData.v29 = I::pGameNetWork->float_at_34;

	float m_flTime = (float)(SDK::LocalController->GetTickBase() * TICK_INTERVAL);

	I::pGameNetWork->int_at_58 = GetCurrentThreadId();
	I::pGameNetWork->float_at_30 = m_flTime;
	I::pGameNetWork->float_at_34 = TICK_INTERVAL;
	I::pGameNetWork->int_at_44 = (int)((m_flTime * 64.0f) + 0.5f);
	I::pGameNetWork->float_at_50 = 0.0f;

	static auto SetUserCmdToSplit = reinterpret_cast<void(__fastcall*)(void*, CUserCmd*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 83 BE ? ? ? ? ? 74 24 83 BE")), 0x1));
	SetUserCmdToSplit(player, pCmd);

	player->bShouldPrediction() = true;

	player->CustomPredictionRecoded(pCmd, this->moveData);

	SetUserCmdToSplit(player, NULL);

	I::pGameNetWork->int_at_44 = m_PredictionData.v25;
	I::pGameNetWork->int_at_58 = m_PredictionData.v26;
	I::pGameNetWork->float_at_30 = m_PredictionData.v27;
	I::pGameNetWork->float_at_50 = m_PredictionData.v28;
	I::pGameNetWork->float_at_34 = m_PredictionData.v29;

	pCmd->m_nCommandNumber = m_nCommandNumber;
}
