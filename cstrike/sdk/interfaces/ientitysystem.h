#pragma once
#include "../../utilities/memory.h"

class C_BaseEntity;

class IEntitySystem
{
public:

	template <class C = C_BaseEntity>
	C* GetBaseEntity(int index)
	{
		static auto GetClientEntityfn = reinterpret_cast<C*(__fastcall*)(IEntitySystem*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("4C 8D 49 ? 81 FA")));
		
		if (!GetClientEntityfn)
			return nullptr;

		return GetClientEntityfn(this, index);
	}

	//@ida str: "Attempted to spawn a not-spawnable entity classname \"%s\"!\n"
	template <class C>
	C* CreateEntityByClassName(const char* name)
	{
		static auto CreateEntityByClassNamefn = reinterpret_cast<C * (__fastcall*)(IEntitySystem*, int, const char*, int, int, int, char)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 56 48 83 EC ? 49 8B F8")));

		if (!CreateEntityByClassNamefn)
			return nullptr;

		int group = *reinterpret_cast<int*>(this + 0x1F40);

		return reinterpret_cast<C*>(CreateEntityByClassNamefn(this, group, name, 0, -1, -1, 1));
	}
};
