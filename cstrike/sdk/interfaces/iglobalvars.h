#pragma once

// used: mem_pad
#include "../../utilities/memory.h"

class IGlobalVars
{
public:
	float m_flRealTime; //0x0000
	int32_t m_nFrameCount; //0x0004
	float m_flFrameTime; //0x0008
	float m_flFrameTime2; //0x000C
	int32_t m_nMaxClients; //0x0010
	int32_t m_nTickBase; //0x0014
	char pad_0018[4]; //0x0018
	float m_flIntervalPerSubTick; //0x001C
	double m_dSomeTime; //0x0020
	char pad_0028[8]; //0x0028
	float m_flCurrentTime; //0x0030
	float m_flIntervalPerTick; //0x0034
	float m_flSomeTickFrac; //0x0038
	float m_flSomeTickFrac2; //0x003C
	char pad_0040[4]; //0x0040
	int32_t m_nTickCount; //0x0044
	int32_t m_nTickCount2; //0x0048
	float m_flTickFraction; //0x004C
	uint32_t shitforPred; //0x0050
	int32_t SomeTick; //0x0054
	uint64_t ThreadId; //0x0058
	void* NetChannel; //0x0060
	char pad_0068[280]; //0x0068
	char* m_szCurrentMap; //0x0180
	char* m_szCurrentMapName; //0x0188
};
