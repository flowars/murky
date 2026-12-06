#pragma once

#include "../../../common.h"

// used: draw system
#include "../../../utilities/draw.h"

#include "../shared/data.h"

/* This file is part of Nerv by remelt and flowars, licensed under the MIT license:
*
* MIT License
*
* Copyright(c) 2026 remelt and flowars
*
* Permission is hereby granted, free of charge, to any person obtaining a copy
* of this software and associated documentation files(the "Software"), to deal
* in the Software without restriction, including without limitation the rights
* to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
* copies of the Software, and to permit persons to whom the Software is
* furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in all
* copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
* SOFTWARE.
*/

struct CustomModelVectors {
	std::vector<const char*> MeshNames;
	bool MeshBools[128];

	bool IsEmpty()
	{
		if (this->MeshNames.empty())
			return true;

		return false;
	}

	size_t GetSize()
	{
		return this->MeshNames.size();
	}

	void Clear()
	{
		std::memset(MeshBools, false, sizeof(MeshBools));
		this->MeshNames.clear();
	}
};

class c_agent_changer {
public:
	void run(C_CSPlayerPawn* observer_target, engine_data current);
	void custom_model(C_CSPlayerPawn* observer_target, engine_data current);

	bool should_update = false;

	CustomModelVectors custom_model_groups;
	CustomModelVectors custom_viewmodel_groups;

private:
	void agent_model(C_CSPlayerPawn* observer_target, engine_data current);
	C_BaseEntity* getarms(C_CSPlayerPawn* observer_target);

	Config::SkinChanger::agent_changer_t agent_backup_cfg;
	engine_data backup_engine_data;

	std::string model_name = {};

	int m_update_frames = 0;
	uint64_t saved_last_model = 0ULL;
};

inline const auto g_agent_changer = std::make_unique<c_agent_changer>();
