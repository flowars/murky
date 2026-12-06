#pragma once

// used: callvfunc
#include "../../utilities/memory.h"
#include "../datatypes/bufferstring.h"

struct ResourceBinding_t;

class IResourceSystem
{
public:
	void* QueryInterface(const char* szInterfaceName)
	{
		return MEM::CallVFunc<void*, 2U>(this, szInterfaceName);
	}
	//#STR: "Resource \"%s\" was not precached but was loaded by a just", "C:\\buildworker\\csgo_rel_win64\\build\\src\\resourcesyste", "CResourceSystem::BlockingLoadResourceByNameIntoJustInTimeM"
	void* BlockingLoadResourceByName(const char* name, uint64_t extension)
	{
		c_buffer_string_growable<256> buff;
		buff.fixup_resource_name(name, extension);

		return MEM::CallVFunc<void*, 41U>(this, &buff, "");
	}
	void LoadResource(CBufferString path, const char* szName) const
	{
		return MEM::CallVFunc<void, 42U>(this, path, szName);
	}
};

class CResourceHandleUtils
{
public:
	void DeleteResource(const ResourceBinding_t* pBinding)
	{
		MEM::CallVFunc<void, 2U>(this, pBinding);
	}
};
