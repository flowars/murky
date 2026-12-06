#pragma once
#include "../../utilities/memory.h"

class ILocalize
{
public:
	const char* find_safe(const char* token)
	{
		if (!token)
			return "";
		const auto* result = MEM::CallVFunc<const char*, 18U>(this, token);
		return result ? result : token;
	}
};
