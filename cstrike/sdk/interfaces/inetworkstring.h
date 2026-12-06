#pragma once
#include "../../utilities/memory.h"

class INetworkStringTable
{
public:
	int AddString(bool bIsServer, const char* value, const void* userdata = 0)
	{
		return MEM::CallVFunc<int, 7U>(this, bIsServer, value, userdata);
	}
};

class CNetworkStringTableContainer
{
public:

	INetworkStringTable* FindTable(const char* name)
	{
		return MEM::CallVFunc<INetworkStringTable*, 14U>(this, name);
	}

};
