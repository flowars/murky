#include "glove_changer.h"
#include "../shared/econ_item_attribute_manager.h"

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

void c_glove_changer::run(C_CSPlayerPawn* observer_target, engine_data current)
{
	if (!Config::SkinChanger::glove_changer.m_enabled)
		return;

	auto* identity = observer_target->GetIdentity();
	if (!identity || !identity->IsValid())
		return;

	if (!identity->IsSaveToModify())
		return;

	auto* glove_item = observer_target->EconGloves();
	if (!glove_item)
		return;

	if (Config::SkinChanger::glove_changer.m_glove >= (int)g_item_schema->gloves.size())
		return;

	const bool config_changed = memcmp(&glove_backup_cfg, &Config::SkinChanger::glove_changer, sizeof(glove_backup_cfg)) != 0;

	const uint16_t def_index = g_item_schema->gloves[Config::SkinChanger::glove_changer.m_glove].definition_index;
	if (def_index == 0)
		return;

	const int paint_kit_id = g_item_schema->get_paint_kit_id_for_item(def_index, Config::SkinChanger::glove_changer.m_paint_kit);

	if (config_changed || current.data_changed(backup_engine_data, glove_item) || should_update || observer_target->NeedToReApplyGloves())
		m_update_frames = 4;

	if (m_update_frames <= 0) {
		should_update = false;
		return;
	}

	auto* paint_kit = glove_item->ConstructPaintKit(); // bugs if u apply a wrong skin to a wrong type of glove
	
	glove_item->bDisallowSOC() = false;
	glove_item->GetItemIDHigh() = 0xFFFFFFFF;
	glove_item->bRestoreCustomMaterialAfterPrecache() = true;
	glove_item->GetItemDefinitionIndex() = def_index;
	glove_item->bInitialized() = true;
	glove_item->GetItemQuality() = QUALITY_UNUSUAL;

	if (paint_kit && paint_kit_id > 0) {
		if (auto* desired_pk = I::Client->GetEconItemSystem()->get_econ_item_schema()->get_paint_kits().find_by_key(paint_kit_id))
			paint_kit->m_name = desired_pk->m_name;
	}

	econ_item_attribute_manager::remove(glove_item);
	if (paint_kit_id > 0)
		econ_item_attribute_manager::create(glove_item, paint_kit_id, Config::SkinChanger::glove_changer.m_wear, Config::SkinChanger::glove_changer.m_seed);

	observer_target->SetBodyGroup();
	observer_target->UpdateBodyGroupChoice();
	observer_target->NeedToReApplyGloves() = true;

	glove_backup_cfg = Config::SkinChanger::glove_changer;
	backup_engine_data = current;

	m_update_frames--;
	should_update = false;
}
