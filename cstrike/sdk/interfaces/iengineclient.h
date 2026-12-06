#pragma once

// used: callvfunc
#include "../../utilities/memory.h"
#include "../datatypes/vector.h"
#include "../datatypes/qangle.h"

enum EClientFrameStage : int
{
	FRAME_NET_UPDATE_POSTDATAUPDATE_START = 2,
	FRAME_NET_UPDATE_POSTDATAUPDATE_END,
	FRAME_NET_FULL_FRAME_UPDATE_ON_REMOVE,
	FRAME_RENDER_START,
	FRAME_RENDER_END,
	FRAME_NET_UPDATE_END,
	FRAME_NET_CREATION,
	FRAME_RESTORE_SERVER_STATE,
	FRAME_SIMULATE_END = 11
};

class CNetworkGameClientInfo
{
	public:
	struct CLocalData
	{
		QAngle_t m_angViewAngles; //0x0000 
		Vector_t m_vecShootPostion; //0x000C 
		__int32 m_nTargetEntityIndex; //0x0018 
		char pad_0x001C[0x20C]; //0x001C
	};

	char pad_new0[0x4];                     // 0x0000
	std::int32_t m_nRenderTickCount;        // 0x0004
	std::float_t m_flRenderTickFraction;    // 0x0008
	std::int32_t m_nPlayerTickCount;        // 0x000C
	std::float_t m_flPlayerTickFraction;    // 0x0010
	char pad_new1[0x4];                     // 0x0014
	CLocalData* m_pLocalData;               // 0x0018
	char pad_0000[160];
	float m_flTime; //0x00C0
	float N0000027B; //0x00C4
	char pad_00C8[12]; //0x00C8
	int32_t m_iTickCount; //0x00D4
	char pad_00D8[24]; //0x00D8
	void* iNetChannel; //0x00F0
};

class IEngineClient
{
public:
	int GetMaxClients()
	{
		return MEM::CallVFunc<int, 38U>(this);
	}

	bool IsInGame()
	{
		return MEM::CallVFunc<bool, 40U>(this);
	}

	bool IsConnected()
	{
		return MEM::CallVFunc<bool, 39U>(this);
	}

	// return CBaseHandle index
	int GetLocalPlayer()
	{
		int nIndex = -1;

		MEM::CallVFunc<void, 57U>(this, std::ref(nIndex), 0);

		return nIndex + 1;
	}

	[[nodiscard]] const char* GetLevelName()
	{
		return MEM::CallVFunc<const char*, 62U>(this);
	}

	[[nodiscard]] const char* GetLevelNameShort()
	{
		return MEM::CallVFunc<const char*, 63U>(this);
	}

	[[nodiscard]] const char* GetProductVersionString()
	{
		return MEM::CallVFunc<const char*, 93U>(this);
	}

	//8B 0D ?? ?? ?? ?? 4C 8B C2 B8
	CNetworkGameClientInfo* get_networked_client_info()
	{
		CNetworkGameClientInfo client_info;
		MEM::CallVFunc<CNetworkGameClientInfo*, 173U>(this, &client_info);
		return &client_info;
	}
};
