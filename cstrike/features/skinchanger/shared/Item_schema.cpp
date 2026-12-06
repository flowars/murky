#include "Item_schema.h"
#include "../../../sdk/entity.h"
#include "../../../sdk/interfaces/ilocalize.h"
#include "../../../sdk/interfaces/ifilesystem.h"
#include "../../../sdk/interfaces/ientitysystem.h"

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

std::string c_item_schema::get_skin_image_path(const std::string& simple_name, const char* paint_kit_name, bool check) {
	static std::string path; // buffer

	if (simple_name.empty())
		return CS_XOR("");

	// Check if this is an agent (customplayer_*)
	if (simple_name.find(CS_XOR("customplayer_")) == 0) {
		// Agent image path
		check ? path = CS_XOR("panorama/images/econ/characters/") : path = CS_XOR("s2r://panorama/images/econ/characters/");
		path += simple_name;
		path += CS_XOR("_png.vtex");
		if (check)
			path += CS_XOR("_c");
		return path;
	}

	// For weapons, skins, gloves, etc. - need skinToken
	if (!paint_kit_name || paint_kit_name[0] == '\0')
		return CS_XOR("");

	// Build image path similar to inventory.cpp
	check ? path = CS_XOR("panorama/images/econ/default_generated/") : path = CS_XOR("s2r://panorama/images/econ/default_generated/");
	path += simple_name;
	path += CS_XOR("_");
	path += paint_kit_name;
	path += CS_XOR("_light_png.vtex");
	if (check)
		path += CS_XOR("_c");

	return path;
}

CImageProxySource* c_item_schema::get_skin_image(const std::string& simple_name, const char* paint_kit_name, bool check) {
	CImageProxySource* image = nullptr;

	CUIEngineSource2* ui_engine = I::Panorama->AccessUIEngine();
	CImageResourceManager* resource_manager = ui_engine ? ui_engine->GetResourceManager() : nullptr;
	const std::string skin_image_path = get_skin_image_path(simple_name, paint_kit_name, check);

	if (resource_manager && !skin_image_path.empty()) {
		image = resource_manager->LoadImageInternal(skin_image_path.c_str(), EImageFormat::RGBA8888);
	}

	if (image == nullptr)
		if (paint_kit_name)
			L_PRINT(LOG_ERROR) << CS_XOR("Image for ") << simple_name.c_str() << CS_XOR(" | ") << paint_kit_name << CS_XOR(" is nullptr");
		else
			L_PRINT(LOG_ERROR) << CS_XOR("Image for '%s' is nullptr ") << simple_name.c_str();

	return image;
}

bool c_item_schema::is_paint_kit_for_item(const char* simple_weapon_name, c_paint_kit* paint_kit) {
	if (!simple_weapon_name || !paint_kit || !paint_kit->m_name)
		return false;

	return I::file_system->Exists(get_skin_image_path(simple_weapon_name, paint_kit->m_name, true).c_str(), CS_XOR("GAME"));
}

c_econ_item_definition* c_item_schema::get_item_definition(const uint16_t& def_index, c_utl_map<int, c_econ_item_definition*>& items) {
	for (int i = 0; i < items.count(); i++) {
		auto& node = items.element(i);
		if (node.m_value && node.m_value->m_definition_index == def_index) {
			return node.m_value;
		}
	}
	return nullptr;
}

void c_item_schema::build_paint_kits_for_item(uint16_t def_index, c_utl_map<int, c_econ_item_definition*>& items, c_utl_map<int, c_paint_kit*>& paint_kit_map) {
	c_econ_item_definition* item_def = get_item_definition(def_index, items);

	if (!item_def)
		return;

	const char* simple_name = item_def->get_item_name();
	if (!simple_name || simple_name[0] == '\0')
		return;

	const int kits_n = paint_kit_map.count();

	for (int i = 0; i < kits_n; i++) {
		m_init_progress.m_skins_count = kits_n;
		m_init_progress.m_skins_left = i;
		m_init_progress.m_weapon_name = simple_name;

		auto& node = paint_kit_map.element(i);
		if (!node.m_value)
			continue;

		c_paint_kit* kit = node.m_value;
		if (!kit->m_name || kit->m_id <= 0)
			continue;

		if (is_paint_kit_for_item(simple_name, kit)) {
			const char* display = I::localize->find_safe(kit->m_description_tag);
			if (!display || !*display)
				display = kit->m_name;

			uint32_t item_rarity = item_def->m_item_rarity;

			uint32_t paint_kit_rarity = kit->m_rarity;

			int final_rarity = (int)item_rarity + (int)paint_kit_rarity - 1;
			if (final_rarity < 0) final_rarity = 0;

			if (paint_kit_rarity == 7) {
				if (final_rarity > 7) final_rarity = 7;
			}
			else {
				if (final_rarity > 6) final_rarity = 6;
			}

			CImageProxySource* image = get_skin_image(simple_name, kit->m_name);
			item_paint_kits[def_index].push_back({
				kit->m_id,
				std::string(display),
				std::string(kit->m_name),
				final_rarity,
				image
				});
		}
	}

	auto& kits = item_paint_kits[def_index];
	if (kits.size() > 1) {
		std::sort(kits.begin(), kits.end(), [](const paint_kit_info_t& a, const paint_kit_info_t& b) {
			if (a.rarity != b.rarity)
				return a.rarity > b.rarity;
			return a.name < b.name;
			});
	}

	if (!item_def->is_glove(false))
		item_paint_kits[def_index].insert(item_paint_kits[def_index].begin(), { 0, CS_XOR("Default"), CS_XOR("Default"), 0 });
}
void c_item_schema::initialize() {
	if (m_initialized)
		return;

	auto* item_system = I::Client->GetEconItemSystem();
	if (!item_system)
		return;

	auto* item_schema = item_system->get_econ_item_schema();
	if (!item_schema)
		return;

	auto& items = item_schema->get_sorted_item_definition_map();
	auto& paint_kit_map = item_schema->get_paint_kits();

	const int items_n = items.count();

	//LOG_INFO("Initializing item types...");

	for (int i = 0; i < items_n; i++) {
		m_init_progress.m_types_left = i;
		m_init_progress.m_types_count = items_n;

		auto& node = items.element(i);
		if (!node.m_value || !node.m_value->m_item_type_name)
			continue;

		c_econ_item_definition* item_def = node.m_value;

		std::string item_name;
		if (item_def->m_item_base_name && item_def->m_item_base_name[0] != '\0') {
			const char* localized = I::localize->find_safe(item_def->m_item_base_name);
			item_name = (localized && *localized) ? localized : item_def->m_item_base_name;
		}
		else {
			item_name = "Item " + std::to_string(item_def->m_definition_index);
		}

		const char* model_path = item_def->get_model_name();

		if (item_def->is_knife(false)) {
			if (item_def->m_definition_index == WEAPON_KNIFE) {
				knives.push_back({ item_def->m_definition_index, std::string(CS_XOR("CT ") + item_name), model_path });
			}
			else if (item_def->m_definition_index == WEAPON_KNIFE_T) {
				knives.push_back({ item_def->m_definition_index, std::string(CS_XOR("T ") + item_name), model_path });
			}
			else {
				knives.push_back({ item_def->m_definition_index, item_name, model_path });
			}
		}
		else if (item_def->is_glove(false)) {
			if (item_def->m_definition_index == 5028) {
				gloves.push_back({ item_def->m_definition_index, std::string(CS_XOR("T ") + item_name), model_path });
			}
			else if (item_def->m_definition_index == 5029) {
				gloves.push_back({ item_def->m_definition_index, std::string(CS_XOR("CT ") + item_name), model_path });
			}
			else {
				gloves.push_back({ item_def->m_definition_index, item_name, model_path });
			}
		}
		else if (item_def->is_agent())
		{
			CImageProxySource* image = get_skin_image(item_def->get_item_name());
			agents.push_back({ item_def->m_definition_index, item_name, model_path, image });
		}
		else {
			const char* type_name = item_def->m_item_type_name;
			bool is_weapon = strstr(type_name, CS_XOR("Pistol")) || strstr(type_name, CS_XOR("Rifle")) ||
				strstr(type_name, CS_XOR("SMG")) || strstr(type_name, CS_XOR("Sniper")) ||
				strstr(type_name, CS_XOR("Shotgun")) || strstr(type_name, CS_XOR("Machine")) ||
				strstr(type_name, CS_XOR("SubMachinegun"));

			if (is_weapon && item_def->m_definition_index > 0 && item_def->m_definition_index <= 70)
				weapons.push_back({ item_def->m_definition_index, item_name, model_path });
		}
	}

	std::sort(weapons.begin(), weapons.end(), [](const item_info_t& a, const item_info_t& b) {
		return a.definition_index < b.definition_index;
		});

	//sort by model path
	std::sort(agents.begin(), agents.end(), [](const item_info_t& a, const item_info_t& b) {
		return std::strcmp(a.model_path, b.model_path) < 0;
		});

	//erase duplicate elements with same model paths
	agents.erase(std::unique(agents.begin(), agents.end(), [](const item_info_t& a, const item_info_t& b) {
		return std::strcmp(a.model_path, b.model_path) == 0;
		}), agents.end());

	L_PRINT(LOG_INFO) << CS_XOR("Initializing skins...");

	for (auto& knife : knives)
		if (knife.definition_index != 0)
			build_paint_kits_for_item(knife.definition_index, items, paint_kit_map);

	for (auto& glove : gloves)
		if (glove.definition_index != 0)
			build_paint_kits_for_item(glove.definition_index, items, paint_kit_map);

	for (auto& weapon : weapons)
		if (weapon.definition_index != 0)
			build_paint_kits_for_item(weapon.definition_index, items, paint_kit_map);

	for (auto& knife : knives)
		knife_names_cstr.push_back(knife.name.c_str());
	for (auto& glove : gloves)
		glove_names_cstr.push_back(glove.name.c_str());
	for (auto& weapon : weapons)
		weapon_names_cstr.push_back(weapon.name.c_str());
	for (auto& agent : agents)
		agent_names_cstr.push_back(agent.name.c_str());

	for (auto& [def_index, kits] : item_paint_kits)
		for (auto& kit : kits)
			item_paint_kit_names[def_index].push_back(kit.name.c_str());

	m_initialized = true;
	L_PRINT(LOG_INFO) << CS_XOR("[item_schema] ") << (int)knives.size() - 1 << CS_XOR(" knives, ") << (int)gloves.size() - 1 << CS_XOR(" gloves, ") <<
		(int)weapons.size() << CS_XOR("weapons, ") << (int)agents.size() - 2 << CS_XOR(" agents");
}

std::uintptr_t c_hud::find_hud_element(const char* name) {

	static auto FindHudElementfn = reinterpret_cast<std::uintptr_t(__fastcall*)(const char*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 48 8B 05 ? ? ? ? 48 8B D9 48 85 C0 74 79 48 89 5C 24 ? 48 8D 88")));
	return FindHudElementfn(name);
}

void c_hud::clear_hud_weapon_icon(std::uintptr_t hud_weapons, std::int32_t index, std::int64_t unk) {
	static auto ClearHudWeaponIconfn = reinterpret_cast<std::int64_t(__fastcall*)(std::uintptr_t, std::int32_t, std::int64_t)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 8B F8 C6 84 24")), 0x1));
	ClearHudWeaponIconfn(hud_weapons, index, unk);
}

struct hud_weapon_panel_t {
	std::uintptr_t base = 0;
	std::uintptr_t data = 0;
	std::int32_t   count = 0;
};

static bool resolve_weapon_panel(hud_weapon_panel_t& out) {
	const auto hud = c_hud::find_hud_element(CS_XOR("HudWeaponSelection"));
	if (!hud)
		return false;

	out.base = hud - 0x98;
	out.data = *reinterpret_cast<std::uintptr_t*>(out.base + 0x58);
	out.count = *reinterpret_cast<std::int32_t*>  (out.base + 0x50);
	return out.data && out.count > 0 && out.count <= 64;
}

void c_hud::clear_hud_weapon_icons() {
	__try {
		hud_weapon_panel_t panel;
		if (!resolve_weapon_panel(panel))
			return;
		for (std::int32_t i = panel.count - 1; i >= 0; --i)
			clear_hud_weapon_icon(panel.base, i, 0);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {}
}

void c_hud::clear_hud_weapon_icon_for(C_BaseEntity* weapon) {
	if (!weapon)
		return;
	__try {
		hud_weapon_panel_t panel;
		if (!resolve_weapon_panel(panel))
			return;

		auto* es = I::entity_system;
		for (std::int32_t i = panel.count - 1; i >= 0; --i)
		{
			const auto handle = *reinterpret_cast<std::int32_t*>(panel.data + 72 * i + 0x38);
			if (handle < 0)
				continue;
			if (es->GetBaseEntity(handle & 0x7FFF) == weapon)
			{
				clear_hud_weapon_icon(panel.base, i, 0);
				return;
			}
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {}
}

void c_hud::regenerate_skins() {

	static auto RegenerateSkinsfn = reinterpret_cast<void(__fastcall*)()>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 EC ? E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? 48 8B 10")));
	RegenerateSkinsfn();
}
