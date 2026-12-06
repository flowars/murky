#include "agent_changer.h"
#include "../../../sdk/interfaces/ientitysystem.h"
#include "../../../sdk/interfaces/iresourcesystem.h"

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

void c_agent_changer::custom_model(C_CSPlayerPawn* observer_target, engine_data current)
{
	if (!Config::SkinChanger::custom_model.m_should_update || Config::SkinChanger::custom_model.m_model_path.empty() || Config::SkinChanger::agent_changer.m_enabled)
		return;

	if (!Config::SkinChanger::custom_model.m_enabled) {
		if (!model_name.empty()) {
			observer_target->SetModel(model_name.c_str());
			model_name = {};
		}
		return;
	}

	if (model_name.empty())
		model_name = observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().m_ModelName().m_pName;

	//thirdperson
	CModelState& p_model_state = observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState();
	if (!custom_model_groups.IsEmpty() && p_model_state.m_modelHandle())
	{
		std::uint64_t mesh_group = 0;
		const std::uint64_t mesh_mask_group = p_model_state.GetMeshGroupMask();

		for (int i = 0; i < custom_model_groups.GetSize(); i++)
		{
			if (custom_model_groups.MeshBools[i])
				mesh_group |= 1ULL << i;
		}

		if (mesh_group != mesh_mask_group)
		{
			observer_target->GetGameSceneNode()->SetMeshGroupMask(mesh_group);
		}
	}
	//firstperson
	if (C_BaseEntity* hud_arms = this->getarms(observer_target))
	{
		CModelState& p_viewmodel_state = hud_arms->GetGameSceneNode()->GetSkeletonInstance()->GetModelState();
		if (!custom_viewmodel_groups.IsEmpty() && p_viewmodel_state.m_modelHandle())
		{
			std::uint64_t mesh_group = 0;
			const std::uint64_t mesh_mask_group = p_viewmodel_state.GetMeshGroupMask();

			for (int i = 0; i < custom_viewmodel_groups.GetSize(); i++)
			{
				if (custom_viewmodel_groups.MeshBools[i])
					mesh_group |= 1ULL << i;
			}

			if (mesh_group != mesh_mask_group)
			{
				hud_arms->GetGameSceneNode()->SetMeshGroupMask(mesh_group);
			}
		}
	}

	const char* szPathModel = Config::SkinChanger::custom_model.m_model_path.c_str();

	bool should_update_model = p_model_state.m_modelHandle() ? (strcmp(observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().m_ModelName().m_pName, szPathModel) != 0) : true;
	/*simple workaraound, idk how to actually fix it rn. prob its possible to check the model name and compare it -> https://www.unknowncheats.me/forum/counter-strike-2-a/606375-reading-player-model-name.html*/
	if (!Config::SkinChanger::custom_model.m_should_update && !current.state_changed(backup_engine_data) && !should_update_model)
		return;

	std::uint64_t uPlayerModelHash = FNV1A::Hash(szPathModel);

	I::ResourceSystem->BlockingLoadResourceByName(szPathModel, 0);

	observer_target->SetModel(szPathModel);
	observer_target->UpdateBodyGroupChoice();
	//thirdperson
	CModel* p_model_handle = observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().m_modelHandle();
	if (p_model_handle && uPlayerModelHash != saved_last_model)
	{
		custom_model_groups.Clear();

		const std::uint64_t active_mesh_mask_group = observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().GetMeshGroupMask();

		for (int i = 0; i < p_model_handle->m_MeshGroups.Size(); i++)
		{
			bool is_active = (active_mesh_mask_group & (1ULL << i)) != 0;

			custom_model_groups.MeshNames.push_back(p_model_handle->m_MeshGroups.Element(i).m_pName);
			custom_model_groups.MeshBools[i] = is_active;
		}
	}
	//firstperson
	if (C_BaseEntity* hud_arms = this->getarms(observer_target))
	{
		CModel* p_viewmodel_handle = hud_arms->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().m_modelHandle();
		if (p_viewmodel_handle && uPlayerModelHash != saved_last_model)
		{
			custom_viewmodel_groups.Clear();

			const std::uint64_t active_mesh_mask_group = hud_arms->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().GetMeshGroupMask();

			for (int i = 0; i < p_viewmodel_handle->m_MeshGroups.Size(); i++)
			{
				bool is_active = (active_mesh_mask_group & (1ULL << i)) != 0;

				custom_viewmodel_groups.MeshNames.push_back(p_viewmodel_handle->m_MeshGroups.Element(i).m_pName);
				custom_viewmodel_groups.MeshBools[i] = is_active;
			}
		}
	}
	saved_last_model = uPlayerModelHash;
	backup_engine_data = current;
	Config::SkinChanger::custom_model.m_should_update = false;
}

void c_agent_changer::agent_model(C_CSPlayerPawn* observer_target, engine_data current)
{
	if (!Config::SkinChanger::agent_changer.m_enabled) {
		if (!model_name.empty() && !Config::SkinChanger::custom_model.m_enabled) {
			observer_target->SetModel(model_name.c_str());
			model_name = {};
		}
		return;
	}

	if (model_name.empty())
		model_name = observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().m_ModelName().m_pName;

	if (Config::SkinChanger::agent_changer.m_agent >= (int)g_item_schema->agents.size())
		return;

	const char* agent_model_path = g_item_schema->agents[Config::SkinChanger::agent_changer.m_agent].model_path;
	if (agent_model_path[0] == '\0')
		return;

	bool should_update_model = strcmp(observer_target->GetGameSceneNode()->GetSkeletonInstance()->GetModelState().m_ModelName().m_pName, agent_model_path) != 0;

	const bool config_changed = memcmp(&agent_backup_cfg, &Config::SkinChanger::agent_changer, sizeof(agent_backup_cfg)) != 0;

	if (current.state_changed(backup_engine_data) || config_changed || should_update_model /*current.m_demo_tick < general_engine_backup.m_demo_tick simple workaraound, idk how to actually fix it rn. prob its possible to check the model name and compare it -> https://www.unknowncheats.me/forum/counter-strike-2-a/606375-reading-player-model-name.html*/)
		should_update = true;

	if (!should_update)
		return;

	observer_target->SetModel(agent_model_path);

	agent_backup_cfg = Config::SkinChanger::agent_changer;
	backup_engine_data = current;

	should_update = false;
}

C_BaseEntity* c_agent_changer::getarms(C_CSPlayerPawn* observer_target)
{
	auto arms_handle = observer_target->HudModelArms();

	auto* hud_arms = reinterpret_cast<C_BaseEntity*>(
		I::entity_system->GetBaseEntity(arms_handle.GetEntryIndex())
	);

	if (!hud_arms)
		return nullptr;

	return hud_arms;
}

void c_agent_changer::run(C_CSPlayerPawn* observer_target, engine_data current) {
	this->custom_model(observer_target, current);
	this->agent_model(observer_target, current);
}

