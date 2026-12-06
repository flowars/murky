#include "shared.h"

#include <vector>
#include <utility>

#include "../../../sdk/entity.h"
#include "../../../sdk/interfaces/ilocalize.h"
#include "../../../sdk/interfaces/ifilesystem.h"
#include "../../../sdk/interfaces/ientitysystem.h"

#include "../../../core/sdk.h"
#include "../../../sdk/interfaces/inetworkclientservice.h"
#include "Item_schema.h"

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

void c_changer::run(int Stage) {
	if(Stage == 7 || Stage == 5)
	{
		auto game_client = I::NetworkClientService->GetNetworkGameClient();
		if (!game_client)
			return;

		if (!SDK::LocalPawn || !SDK::LocalPawn->IsAlive() || !I::NetworkClientService)
			return;

		if (SDK::LocalController) {

			engine_data cur_engine_data;
			cur_engine_data.m_spawn_time = SDK::LocalPawn->LastSpawnTimeIndex();
			cur_engine_data.m_team = SDK::LocalPawn->GetTeam();
			cur_engine_data.m_steam_id = SDK::LocalController->GetSteamId();

			if (Stage == 7)
			{
				if (g_item_schema->is_initialized())
				{
					g_skin_changer->run(SDK::LocalPawn, cur_engine_data);
					g_glove_changer->run(SDK::LocalPawn, cur_engine_data);
				}
				general_engine_backup = cur_engine_data;
			}
			else
			{
				g_agent_changer->run(SDK::LocalPawn, cur_engine_data);
				g_agent_changer->custom_model(SDK::LocalPawn, cur_engine_data);
			}
		}

	}
}

static char* tier0_dup(const char* s)
{
	auto* p = (char*)I::MemAlloc->Alloc(strlen(s) + 1);
	memcpy(p, s, strlen(s) + 1);
	return p;
}

inline uint32_t to_hex(float Color[3])
{
	return 0xFF000000 + ((uint32_t)(Color[2] * 255) << 16) | ((uint32_t)(Color[1] * 255) << 8) | (uint32_t)(Color[0] * 255);
}

void process_weapon_color(const uint16_t& def_index, std::vector<uint32_t>& buffer) {

	int config_index = Config::SkinChanger::skin_changer_t::get_config_index(def_index);
	if (config_index == 0)
		return;

	auto& skin = Config::SkinChanger::skin_changer.weapon_skins[config_index];
	if (skin.paint_kit == 0 || !skin.m_custom_color)
		return;

	buffer = {
		to_hex(skin.m_color1),
		to_hex(skin.m_color2),
		to_hex(skin.m_color3),
		to_hex(skin.m_color4)
	};
}

void process_knife_color(const uint16_t& def_index, std::vector<uint32_t>& buffer) {

	const uint16_t selected_knife = g_item_schema->knives[Config::SkinChanger::knife_changer.m_knife].definition_index;
	if (selected_knife == 0)
		return;

	if (Config::SkinChanger::knife_changer.m_paint_kit == 0 || !Config::SkinChanger::knife_changer.m_custom_color)
		return;

	buffer = {
		to_hex(Config::SkinChanger::knife_changer.m_color1),
		to_hex(Config::SkinChanger::knife_changer.m_color2),
		to_hex(Config::SkinChanger::knife_changer.m_color3),
		to_hex(Config::SkinChanger::knife_changer.m_color4)
	};
}

void c_changer::on_build_material_hook(void* vector, C_EconItemView* m_item)
{
	if (!m_item)
		return;

	const uint16_t def_index = m_item->GetItemDefinitionIndex();
	const bool is_knife = (def_index == WEAPON_KNIFE || def_index == WEAPON_KNIFE_T || (def_index >= WEAPON_BAYONET && def_index <= WEAPON_KNIFEKUKRI));

	std::vector<uint32_t> buffer;

	if (is_knife)
		process_knife_color(def_index, buffer);
	else
		process_weapon_color(def_index, buffer);

	if (buffer.empty())
		return;

	for (int i = 0; i < 4; i++)
	{
		char name[16];
		snprintf(name, sizeof(name), CS_XOR("g_vColor%d"), i);

		CompositeMaterialInputLooseVariable_t v{};
		v.m_strName = tier0_dup(name);
		v.m_nVariableType = LOOSE_VAR_COLOR4;
		v.m_cValueColor4 = buffer[i];

		//v125 = sub_180BF5380(v170, "g_nRandomSeed", v124);
		//g_append(&v136, v125);							<--
		static auto g_append = reinterpret_cast<void(__fastcall*)(void*, const CompositeMaterialInputLooseVariable_t*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8D 4D 20 E8 ? ? ? ? 48 8B 07 48 8B CF FF 50 20")), 0x1));
		g_append(vector, &v);
	}
}