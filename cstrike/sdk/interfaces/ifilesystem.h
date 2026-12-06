#pragma once
#include "../../utilities/memory.h"


class IFilesystem
{
public:
	bool Exists(const char* file_name, const char* path_id)
	{
		return MEM::CallVFunc<bool, 21U>(this, file_name, path_id);
	}
};
