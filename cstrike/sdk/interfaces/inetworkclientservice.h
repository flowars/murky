#pragma once
#include "../../utilities/memory.h"
#include "inetworkstring.h"

class CNetworkGameClient
{
public:
	bool IsConnected()
	{
		return MEM::CallVFunc<bool, 12U>(this);
	}

	// force game to clear cache and reset delta tick
	void FullUpdate()
	{
		// @ida: #STR: "Requesting full game update (%s)...\n"
		MEM::CallVFunc<void, 28U>(this, CS_XOR("unk"));
	}

	int GetDeltaTick()
	{
		// @ida: offset in FullUpdate();
		// (nDeltaTick = -1) == FullUpdate() called
		return *reinterpret_cast<int*>(reinterpret_cast<std::uintptr_t>(this) + 0x24C);
	}

	bool InPrediction()
	{
		return *(bool*)(std::uintptr_t(this) + 0xE0);
	}

	void SetPrediction(bool value)
	{
		*(bool*)(std::uintptr_t(this) + 0xE0) = value;
	}

	unsigned int GetTickBase()
	{
		return *(unsigned int*)(std::uintptr_t(this) + 0x2C3554);
	}

	int GetClientTick()
	{
		return MEM::CallVFunc<int, 5U>(this);
	}

	int GetTickIdk()
	{
		return MEM::CallVFunc<int, 9U>(this);
	}

	CNetworkStringTableContainer* GetStringTable()
	{
		return *reinterpret_cast<CNetworkStringTableContainer**>(uintptr_t(this) + 0x1C8);
	}

	char pad_0000[144]; //0x0000
	float m_realtime; //0x0090
	int32_t m_frame_count; //0x0094
	float m_frame_time; //0x0098
	float m_frame_time2; //0x009C
	int32_t m_max_clients; //0x00A0
	char pad_00A4[8]; //0x00A4
	float m_player_interp; //0x00AC
	double m_some_timer_db; //0x00B0
	char pad_00B8[8]; //0x00B8
	float N00000210; //0x00C0
	char pad_00C4[8]; //0x00C4
	float N000002F9; //0x00CC
	char pad_00D0[4]; //0x00D0
	int32_t N00000287; //0x00D4
	int32_t N00000213; //0x00D8
	float m_some_timer; //0x00DC
	char pad_00E0[8]; //0x00E0
	int32_t N0000029A; //0x00E8
	int32_t N0000029E; //0x00EC
	void* m_net_channel_info; //0x00F0
	char pad_00F8[8]; //0x00F8
	bool m_should_predict; //0x0100
	char pad_0101[319]; //0x0101
	int32_t m_maxclients; //0x0240
	char pad_0244[8]; //0x0244
	int32_t m_delta_tick; //0x024C
	char pad_0250[296]; //0x0250
	int32_t m_server_tick; //0x0378
	int32_t m_server_tick2; //0x037C
};

class INetworkClientService
{
public:


	[[nodiscard]] CNetworkGameClient* GetNetworkGameClient()
	{
		return MEM::CallVFunc<CNetworkGameClient*, 23U>(this);
	}
};
