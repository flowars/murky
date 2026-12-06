#pragma once
#include "Item_schema.h"
#include "../../../sdk/entity.h"
#include "../../../core/config.h"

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

class C_EconItemView;

struct engine_data {
	float m_spawn_time = 0.f;
	int m_team = 0;
	uint64_t m_steam_id = 0;

	bool need_engine_reset(C_EconItemView* item) {
		return item->GetItemDefinitionIndex() != g_item_schema->gloves[Config::SkinChanger::glove_changer.m_glove].definition_index || !item->bInitialized();
	}

	bool state_changed(const engine_data& backup) {
		return (this->m_spawn_time != backup.m_spawn_time) || (this->m_team != backup.m_team && backup.m_team != 0);
	}

	bool data_changed(const engine_data& backup, C_EconItemView* item) {
		return (this->m_spawn_time != backup.m_spawn_time || this->m_team != backup.m_team) || need_engine_reset(item);
	}
}; inline engine_data general_engine_backup;