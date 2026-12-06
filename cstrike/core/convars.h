#pragma once

class CConVar;

namespace CONVAR
{
	// setup convars
	bool Setup();

	inline CConVar* m_pitch = nullptr;

	inline CConVar* m_yaw = nullptr;
	inline CConVar* sensitivity = nullptr;

	inline CConVar* game_type = nullptr;
	inline CConVar* game_mode = nullptr;

	inline CConVar* mp_teammates_are_enemies = nullptr;

	inline CConVar* sv_autobunnyhopping = nullptr;

	inline CConVar* weapon_debug_spread_show = nullptr;

	inline CConVar* sv_gravity = nullptr;

	inline CConVar* sv_airaccelerate = nullptr;

	inline CConVar* sv_jump_precision_enable = nullptr;

	inline CConVar* cl_pred_optimize = nullptr;
}
