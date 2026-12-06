#pragma once

// used: mem_pad
#include "../../utilities/memory.h"

class CGameEntitySystem;

class IGameResourceService
{
public:
	MEM_PAD(0x58);
	CGameEntitySystem* pGameEntitySystem;
	char pad_0060[88]; //0x0060
	CGameEntitySystem* pGameEntitySystemServer; //0x00B8
};