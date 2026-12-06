#pragma once
#include "../../core/sdk.h"
#include "../datatypes/vector.h"
#include <cstdint>

class CCSPlayerController;

enum EPredictionReason : int
{
	PREDICTION_REASON_CREATEMOVE = 0,
	PREDICTION_REASON_DEMOPREENTITY = 1,
	PREDICTION_REASON_DEMOSIMULATION = 2,
	PREDICTION_REASON_POSTNETUPDATE = 3,
	PREDICTION_REASON_SERVERSTARVEDANDADDEDUSERCMDS = 4,
	PREDICTION_REASON_CLIENTFRAMESIMULATE = 5,
};

//enum signon_state_t
//{
//	SIGNONSTATE_NONE,
//	SIGNONSTATE_CHALLENGE,
//	SIGNONSTATE_CONNECTED,
//	SIGNONSTATE_NEW,
//	SIGNONSTATE_PRESPAWN,
//	SIGNONSTATE_SPAWN,
//	SIGNONSTATE_FULL,
//	SIGNONSTATE_CHANGELEVEL
//};

class C_SubtickMove_
{
public:
	float m_flWhen;
	uint64_t m_uButton;

	union
	{
		bool m_bPressed;

		struct
		{
			float m_flAnalogForwardDelta;
			float m_flAnalogLeftDelta;
			float m_flAnalogPitchDelta;
			float m_flAnalogYawDelta;
		} m_AnalogMove;
	};
};

class IGameNetwork
{
public:
	char pad_0000[48]; //0x0000
	float float_at_30; //0x0030
	float float_at_34; //0x0034
	char pad_0038[12]; //0x0038
	int32_t int_at_44; //0x0044
	char pad_0048[8]; //0x0048
	float float_at_50; //0x0050
	char pad_0054[4]; //0x0054
	int32_t int_at_58; //0x0058
};

struct CMoveData
{
	int32_t N000007F7; //0x0000
	int32_t N00000C53; //0x0004
	Vector_t ViewAngle1; //0x0008
	Vector_t ViewAngle2; //0x0014
	float ForwardMove; //0x0020
	float SideMove; //0x0024
	float UpMove; //0x0028
	float CmdForwardMove; //0x002C
	float CmdSideMove; //0x0030
	float CmdUpMove; //0x0034
	Vector_t VecVelocity; //0x0038
	Vector_t ViewAngle3; //0x0044
	char pad_0050[16]; //0x0050
	int32_t SomeFlags; //0x0060
	char pad_0064[36]; //0x0064
	int32_t N000007FE; //0x0088
	char pad_008C[4]; //0x008C
	float SomeFraction; //0x0090
	char pad_0094[52]; //0x0094
	Vector_t VecOrigin; //0x00C8
	int32_t TickCount1; //0x00D4
	int32_t TickCount2; //0x00D8
	char pad_00DC[12]; //0x00DC
	Vector_t m_outWishVel; //0x00E8
	char pad_00F4[20]; //0x00F4
	Vector_t Velocity_gravity; //0x0108
	Vector_t VelocityHalfGravity; //0x0114
	float flMaxSpeed; //0x0120
	float flMaxSpeed2; //0x0124
	char pad_0128[4]; //0x0128
	float flSavedLastZPos; //0x012C
	float flSavedLastZVel;	//0x0130
	float flNegativeGravity;
	bool bInAir; //0x0138
	bool m_bGameCodeMovedPlayer; //0x0139
	char pad_0139[2]; //0x013A
	int32_t IdkEnd; //0x013C
	//MEM_PAD(0x8);	//0x140
};

class SomeDataPred
{
public:
	char pad_0000[16]; //0x0000
	void* pUnk;
	CCSPlayerController* pPlayerContrl; //0x0018
	char pad_0018[40]; //0x0020
	int32_t m_iEntities; //0x0048
	char pad_0044[52]; //0x004C
	int32_t m_nTickCount; //0x0080
	int32_t m_nServerTickCount; //0x0084
	int32_t m_nCurrentTickcount; //0x0088
	Vector_t Position; //0x008C
	int32_t m_nTickCount4; //0x0098
	char pad_0094[4]; //0x009C
	int32_t m_iSlot; //0x00A0
};

class CPrediction
{
public:
	void Update(int reason)
	{
		return MEM::CallVFunc<void, 11U>(this, reason);
	}
	//#STR: "RestoreEntityToPredictedSlot", "restoretopred:slot %04d"



	//Game save prediction in slots like a stack
	//If slot == -1 - it's mean full repredict
	//if slot == 0 - we move all client data to PLAYER data by server sub-tick
	//if slot == 1 - we move all to PLAYER data to server sub-tick + 1 (or client tick) like it's interpolation
	//etc
	void RestorePredictionEntity(int iSlot)
	{
		static auto RestoreEntityfn = reinterpret_cast<void(__fastcall*)(void*, void*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 44 89 40 18 55 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 48")));
		RestoreEntityfn(this, this->pSplit, iSlot);
	}

	int PredictTick(unsigned int slot, char idk)
	{
		static auto RestoreEntityfn = reinterpret_cast<int(__fastcall*)(void*, void*, unsigned int, char)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 44 88 48 20 44 89 40 18 48 89 48 08 55 48 8D A8")));
		return RestoreEntityfn(this, this->pSplit, slot, idk);
	}

	void StorePredictionResults(SomeDataPred* Spit, int slot, int nCommandsNumber)
	{
		static auto StorePredictionResultsfn = reinterpret_cast<void(__fastcall*)(void*, SomeDataPred*, int, int)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 44 8B 4C 24 ? 8B F7 44 0F 28 BC 24")), 0x1));
		StorePredictionResultsfn(this, Spit, slot, nCommandsNumber);
	}

public:
	char pad_0000[32]; //0x0000
	int32_t state; //0x0020
	char pad_0024[12]; //0x0024
	int32_t reason; //0x0030
	bool InPrediction; //0x0034
	bool EnginePause; //0x0035
	char pad_0036[2]; //0x0036
	CUserCmd* Usercmd; //0x0038
	char pad_0040[4]; //0x0040
	uint32_t incoming_acknowledged; //0x0044
	uint64_t delta_tick; //0x0048
	uint64_t slot; //0x0050
	SomeDataPred* pSplit; //0x0058
	char pad_0060[32]; //0x0060
	int32_t reason_state2; //0x0080
	float interval_per_tick; //0x0084
	char pad_0088[24]; //0x0088
	bool bFirstPrediction_mb; //0x00A0
	char pad_00A1[3]; //0x00A1
	float some_fraction; //0x00A4
	bool bFirstPrediction; //0x00A8
	char pad_00A9[3]; //0x00A9
	int32_t m_nCommands; //0x00AC
	int32_t m_nCommandsPredicted; //0x00B0
	float m_flTime; //0x00B4
	char pad_00B8[64]; //0x00B8
	void* pControlEntity; //0x00F8
};

class CPredictionServer
{
public:
	void Update(int reason)
	{
		return MEM::CallVFunc<void, 11U>(this, reason);
	}
	//#STR: "RestoreEntityToPredictedSlot", "restoretopred:slot %04d"



	//Game save prediction in slots like a stack
	//If slot == -1 - it's mean full repredict
	//if slot == 0 - we move all client data to PLAYER data by server sub-tick
	//if slot == 1 - we move all to PLAYER data to server sub-tick + 1 (or client tick) like it's interpolation
	//etc
	void RestorePredictionEntity(int iSlot)
	{
		static auto RestoreEntityfn = reinterpret_cast<void(__fastcall*)(void*, void*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 44 89 40 18 55 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 48")));
		RestoreEntityfn(this, this->pSplit, iSlot);
	}

	int PredictTick(unsigned int slot, char idk)
	{
		static auto RestoreEntityfn = reinterpret_cast<int(__fastcall*)(void*, void*, unsigned int, char)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 44 88 48 20 44 89 40 18 48 89 48 08 55 48 8D A8")));
		return RestoreEntityfn(this, this->pSplit, slot, idk);
	}

	void StorePredictionResults(SomeDataPred* Spit, int slot, int nCommandsNumber)
	{
		static auto StorePredictionResultsfn = reinterpret_cast<void(__fastcall*)(void*, SomeDataPred*, int, int)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 44 8B 4C 24 ? 8B F7 44 0F 28 BC 24")), 0x1));
		StorePredictionResultsfn(this, Spit, slot, nCommandsNumber);
	}

public:
	char pad_0000[32]; //0x0000
	int32_t state; //0x0020
	char pad_0024[12]; //0x0024
	int32_t reason; //0x0030
	bool InPrediction; //0x0034
	bool EnginePause; //0x0035
	char pad_0036[2]; //0x0036
	CUserCmd* Usercmd; //0x0038
	char pad_0040[4]; //0x0040
	uint32_t incoming_acknowledged; //0x0044
	uint64_t delta_tick; //0x0048
	uint64_t slot; //0x0050
	SomeDataPred* pSplit; //0x0058
	char pad_0060[32]; //0x0060
	int32_t reason_state2; //0x0080
	float interval_per_tick; //0x0084
	char pad_0088[24]; //0x0088
	bool bFirstPrediction_mb; //0x00A0
	char pad_00A1[3]; //0x00A1
	float some_fraction; //0x00A4
	bool bFirstPrediction; //0x00A8
	char pad_00A9[3]; //0x00A9
	int32_t m_nCommands; //0x00AC
	int32_t m_nCommandsPredicted; //0x00B0
	float m_flTime; //0x00B4
	char pad_00B8[64]; //0x00B8
	void* pControlEntity; //0x00F8
};

