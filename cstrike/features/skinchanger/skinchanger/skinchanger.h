#pragma once
//https://www.unknowncheats.me/forum/counter-strike-2-a/750659-knife-gloves-skins-changer-src.html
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

class C_EconEntity;
class C_EconItemView;
class C_CSPlayerPawn;
class C_BaseEntity;

class c_skin_changer {
public:
	void run(C_CSPlayerPawn* observer_target, engine_data current);
	void KillFeedIcon(void* Event, const uint32_t& EventHash);
	bool should_update = false;

private:
	Config::SkinChanger::knife_changer_t knife_backup_cfg;
	Config::SkinChanger::skin_changer_t skin_backup_cfg;
	engine_data backup_engine_data;
	std::vector<uint16_t> m_last_weapon_indices;

	int m_update_frames = 0;
	int m_clear_frames = 0;

	C_BaseEntity* get_hud_weapon(C_BaseEntity* weapon, C_CSPlayerPawn* local_pawn);
	void apply_skin(C_EconEntity* weapon, C_EconItemView* item, int paint_kit_id, float wear, int seed, const char* custom_name, C_CSPlayerPawn* local_pawn, uint16_t def_index = 0, const char* model = {});
	void process_weapon(C_EconEntity* weapon, C_EconItemView* item, C_CSPlayerPawn* local_pawn, bool force_update, bool& did_update, uint64_t local_steam_id);
	void process_knife(C_EconEntity* weapon, C_EconItemView* item, C_CSPlayerPawn* local_pawn, bool force_update, bool& did_update, uint64_t local_steam_id);
};

inline const auto g_skin_changer = std::make_unique<c_skin_changer>();
