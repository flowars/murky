#include "skinchanger.h"

#include "../../../core/config.h"
#include "../../../sdk/entity.h"
#include "../../../core/sdk.h"
#include "../../../sdk/interfaces/ientitysystem.h"
#include "../../../sdk/const.h"
#include "../../../sdk/interfaces/iengineclient.h"
#include "../../../sdk/datatypes/bufferstring.h"
#include "../../../sdk/interfaces/iresourcesystem.h"
#include "../../../sdk/interfaces/inetworkclientservice.h"
#include "../../../sdk/interfaces/igameevent.h"

#include <vector>
#include <utility>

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

C_BaseEntity* c_skin_changer::get_hud_weapon(C_BaseEntity* weapon, C_CSPlayerPawn* local_pawn) {
	auto arms_handle = local_pawn->HudModelArms();
	if (!arms_handle.IsValid())
		return nullptr;

	auto* hud_arms = reinterpret_cast<C_BaseEntity*>(
		I::entity_system->GetBaseEntity(arms_handle.GetEntryIndex()));
	if (!hud_arms)
		return nullptr;

	auto* arms_node = hud_arms->GetGameSceneNode();
	if (!arms_node)
		return nullptr;

	for (auto* vm = arms_node->GetChild(); vm; vm = vm->GetNextSibling())
	{
		auto* vm_owner = vm->GetOwner();
		if (!vm_owner)
			continue;

		auto* vm_entity = reinterpret_cast<C_BaseEntity*>(vm_owner);
		auto owner_handle = vm_entity->GetOwnerHandle();
		if (!owner_handle.IsValid())
			continue;

		if (I::entity_system->GetBaseEntity(owner_handle.GetEntryIndex()) == weapon)
			return vm_entity;
	}
	return nullptr;
}

void c_skin_changer::apply_skin(C_EconEntity* weapon, C_EconItemView* item, int paint_kit_id, float wear, int seed, const char* custom_name, C_CSPlayerPawn* local_pawn, uint16_t def_index, const char* model)
{
	//if (!def_index) // crashes if we remove a knife lol
	//	econ_item_attribute_manager::remove(item);

	if (def_index)
		item->GetItemDefinitionIndex() = def_index;

	item->GetItemIDHigh() = 0xFFFFFFFF;
	item->bInitialized() = true;           //m_bInitialized
	item->bDisallowSOC() = false;		//m_bRestoreCustomMaterialAfterPrecache
	item->bRestoreCustomMaterialAfterPrecache() = true;

	if (model) {
		weapon->SetModel(model);

		if (auto* hud_weapon = get_hud_weapon(weapon, local_pawn)) {
			hud_weapon->SetModel(model);
		}
	}

	if ((def_index && def_index != WEAPON_KNIFE_T && def_index != WEAPON_KNIFE) || (!def_index)) {
		weapon->FallbackPaintKit() = paint_kit_id;
		weapon->flFallbackWear() = wear;
		weapon->FallbackSeed() = seed;
	}

	weapon->UpdateComposite(true);

	//if (paint_kit_id > 0)
	//	econ_item_attribute_manager::create(item, paint_kit_id, wear, seed);

	if (custom_name && custom_name[0] != '\0')
	{
		strcpy_s(item->CustomName(), 161, custom_name);
		item->NameDescriptor_ptr() = 0;
		weapon->AddNametagEntity();
	}

	else
	{
		item->CustomName()[0] = '\0';
	}

	bool uses_old_model = false;
	if (paint_kit_id > 0)
		if (auto* pk = I::Client->GetEconItemSystem()->get_econ_item_schema()->get_paint_kits().find_by_key(paint_kit_id))
			uses_old_model = pk->uses_old_model();

	uint64_t mesh_mask = uses_old_model ? 2 : 1;

	if (auto* scene_node = weapon->GetGameSceneNode())
		scene_node->SetMeshGroupMask(mesh_mask);
	if (auto* hud_weapon = get_hud_weapon(weapon, local_pawn))
		if (auto* hud_node = hud_weapon->GetGameSceneNode())
			hud_node->SetMeshGroupMask(mesh_mask);

	if (def_index)
		weapon->UpdateSubclass(def_index);
	weapon->UpdateSkin(true);
	weapon->UpdateWeaponData();
}

void c_skin_changer::process_weapon(C_EconEntity* weapon, C_EconItemView* item, C_CSPlayerPawn* local_pawn, bool force_update, bool& did_update, uint64_t local_steam_id) {

	if (weapon->get_original_owner_xuid() != local_steam_id)
		return;

	uint16_t def_index = item->GetItemDefinitionIndex();
	int config_index = Config::SkinChanger::skin_changer.get_config_index(def_index);
	if (config_index == 0)
		return;

	auto& skin = Config::SkinChanger::skin_changer.weapon_skins[config_index];
	if (skin.paint_kit == 0)
		return;

	int paint_kit_id = g_item_schema->get_paint_kit_id_for_item(def_index, skin.paint_kit);
	if (paint_kit_id == 0)
		return;

	apply_skin(weapon, item, paint_kit_id, skin.wear, skin.seed, skin.custom_name, local_pawn);

	if (weapon->FallbackPaintKit() == paint_kit_id && !force_update)
		return;

	c_hud::clear_hud_weapon_icon_for(weapon);
	did_update = true;
}

void c_skin_changer::process_knife(C_EconEntity* weapon, C_EconItemView* item, C_CSPlayerPawn* local_pawn, bool force_update, bool& did_update, uint64_t local_steam_id) {

	const uint16_t def_index = item->GetItemDefinitionIndex();
	const uint16_t selected_knife = g_item_schema->knives[Config::SkinChanger::knife_changer.m_knife].definition_index;
	if (selected_knife == 0 || Config::SkinChanger::knife_changer.m_knife == 0)
		return;

	int paint_kit_id;
	if (selected_knife != WEAPON_KNIFE_T && selected_knife != WEAPON_KNIFE)
		paint_kit_id = g_item_schema->get_paint_kit_id_for_item(selected_knife, Config::SkinChanger::knife_changer.m_paint_kit);
	else
		paint_kit_id = 0;

	if (selected_knife != WEAPON_KNIFE_T && selected_knife != WEAPON_KNIFE)
		item->GetItemQuality() = QUALITY_UNUSUAL;
	else
		item->GetItemQuality() = QUALITY_DEFAULT;

	apply_skin(weapon, item, paint_kit_id, Config::SkinChanger::knife_changer.m_wear, Config::SkinChanger::knife_changer.m_seed, Config::SkinChanger::knife_changer.m_custom_name, local_pawn, selected_knife, g_item_schema->knives[Config::SkinChanger::knife_changer.m_knife].model_path);

	if (def_index == selected_knife && weapon->FallbackPaintKit() == paint_kit_id && !force_update)
		return;

	c_hud::clear_hud_weapon_icon_for(weapon);
	did_update = true;
}

void c_skin_changer::run(C_CSPlayerPawn* observer_target, engine_data current) {
	if (Config::SkinChanger::skin_changer.m_selected_weapon >= (int)g_item_schema->weapons.size() || Config::SkinChanger::knife_changer.m_knife >= (int)g_item_schema->knives.size())
		return;

	std::vector<uint16_t> current_weapon_indices;
	auto* weapon_service = observer_target->GetWeaponServices();
	if (!weapon_service) {
		return;
	}

	auto& my_weapons = weapon_service->GetMyWeapons();
	for (unsigned int i = 0; i < my_weapons.Size(); i++) {
		auto* weapon = reinterpret_cast<C_EconEntity*>(I::entity_system->GetBaseEntity(my_weapons.Element(i).GetEntryIndex()));
		if (!weapon) continue;

		auto* item = weapon->GetAttributeManager()->GetItem();
		if (item) {
			current_weapon_indices.push_back(item->GetItemDefinitionIndex());
		}
	}

	const bool weapon_changed = (current_weapon_indices != m_last_weapon_indices);
	m_last_weapon_indices = current_weapon_indices;

	const bool config_changed = memcmp(&knife_backup_cfg, &Config::SkinChanger::knife_changer, sizeof(knife_backup_cfg)) != 0 || memcmp(&skin_backup_cfg, &Config::SkinChanger::skin_changer, sizeof(skin_backup_cfg)) != 0;

	if (config_changed || current.state_changed(backup_engine_data) || should_update || weapon_changed) {
		m_update_frames = 6;
	}

	if (m_update_frames <= 0) {
		should_update = false;
		return;
	}

	bool did_update = false;

	for (unsigned int i = 0; i < my_weapons.Size(); i++) {
		auto* weapon = reinterpret_cast<C_EconEntity*>(I::entity_system->GetBaseEntity(my_weapons.Element(i).GetEntryIndex()));
		if (!weapon) continue;

		auto* item = weapon->GetAttributeManager()->GetItem();
		if (!item)
			continue;

		const uint16_t def_index = item->GetItemDefinitionIndex();
		const bool is_knife = (def_index == WEAPON_KNIFE || def_index == WEAPON_KNIFE_T || (def_index >= WEAPON_BAYONET && def_index <= WEAPON_KNIFEKUKRI));

		if (is_knife && Config::SkinChanger::knife_changer.m_enabled)
			process_knife(weapon, item, observer_target, should_update || config_changed, did_update, current.m_steam_id);
		else if (!is_knife && Config::SkinChanger::skin_changer.m_enabled)
			process_weapon(weapon, item, observer_target, should_update || config_changed, did_update, current.m_steam_id);
	}

	if (did_update)
		c_hud::regenerate_skins();

	knife_backup_cfg = Config::SkinChanger::knife_changer;
	skin_backup_cfg = Config::SkinChanger::skin_changer;
	backup_engine_data = current;

	m_update_frames--;
	should_update = false;
}

void c_skin_changer::KillFeedIcon(void* Event, const uint32_t& EventHash) {
	if (!I::Engine->IsConnected() || !I::Engine->IsInGame())
		return;

	if (!Config::SkinChanger::knife_changer.m_enabled
		|| !Config::SkinChanger::knife_changer.m_knife
		|| !g_item_schema->knives[Config::SkinChanger::knife_changer.m_knife].definition_index)
		return;

	if (!SDK::LocalController || !SDK::LocalController->IsPawnAlive())
		return;

	if (!EventHash || EventHash != IGameEvent::PlayerDeath)
		return;

	IGameEvent::CUtlStringToken AttackerToken(CS_XOR("attacker"));
	AttackerToken.pad = 0xFFFFFFFF;

	CCSPlayerController* AttackerController = reinterpret_cast<CCSPlayerController*>(IGameEvent::GetPlayerController(Event, &AttackerToken));
	if (!AttackerController || AttackerController != SDK::LocalController)
		return;

	IGameEvent::CUtlStringToken WeaponToken(CS_XOR("weapon"));
	WeaponToken.pad = 0xFFFFFFFF;

	const char* WeaponName = IGameEvent::GetString(Event, &WeaponToken, nullptr);
	if (!WeaponName)
		return;

	if (std::string(WeaponName).find(CS_XOR("knife")) != std::string::npos || std::string(WeaponName).find(CS_XOR("bayonet")) != std::string::npos) {
		auto* ItemSystem = I::Client->GetEconItemSystem();
		if (!ItemSystem)
			return;

		auto* item_schema = ItemSystem->get_econ_item_schema();
		if (!item_schema)
			return;

		c_econ_item_definition* ItemDefinition = g_item_schema->get_item_definition(g_item_schema->knives[Config::SkinChanger::knife_changer.m_knife].definition_index, item_schema->get_sorted_item_definition_map());
		if (!ItemDefinition)
			return;

		IGameEvent::SetString(Event, &WeaponToken, ItemDefinition->get_item_name(), 0);
	}
}
