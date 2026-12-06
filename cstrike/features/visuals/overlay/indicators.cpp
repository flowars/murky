// used: [stl] vector
#include <vector>
// used: [stl] sort
#include <algorithm>
// used: std::setprecision 
#include <iomanip>
// used: std::stringstream
#include <sstream>

#include "overlay.h"

// used: cheat variables
#include "../../../core/config.h"

// used: entity
#include "../../../sdk/entity.h"
#include "../../../sdk/interfaces/cgameentitysystem.h"
#include "../../../sdk/interfaces/iengineclient.h"
#include "../../../sdk/interfaces/cgametracemanager.h"

// used: sdk variables
#include "../../../core/sdk.h"

// used: l_print
#include "../../../utilities/log.h"
// used: inputsystem
#include "../../../utilities/inputsystem.h"
// used: draw system
#include "../../../utilities/draw.h"

// used: mainwindowopened
#include "../../../core/menu.h"
// used g_Prediction
#include "../../prediction/prediction.h"

// used: convars
#include "../../../core/convars.h"
#include "../../../sdk/interfaces/ienginecvar.h"

// used: edgebug data
#include "../../movement/movement.h"

using namespace F::VISUALS;

const static float cWhiteColor[3] = { 1.f, 1.f, 1.f };
const static float cVelocityPositiveColor[3] = { 0.11765f, 1.00000f, 0.42745f };
const static float cVelocityNegativeColor[3] = { 1.00000f, 0.46667f, 0.46667f };
const static float cVelocityNeutralColor[3] = { 1.00000f, 0.78039f, 0.34902f };

Color_t Interpolate(const Color_t first_color, const Color_t& second_color, const float multiplier)
{
	return Color_t(first_color.r() + std::clamp(multiplier, 0.f, 1.f) * (second_color.r() - first_color.r()),
		first_color.g() + std::clamp(multiplier, 0.f, 1.f) * (second_color.g() - first_color.g()),
		first_color.b() + std::clamp(multiplier, 0.f, 1.f) * (second_color.b() - first_color.b()),
		first_color.a() + std::clamp(multiplier, 0.f, 1.f) * (second_color.a() - first_color.a()));
}

void RenderIndicators(unsigned int key, int& alpha, Color_t& clr, const char* text, bool tick_count, bool should_detect, int& position, int saved_tick = 0)
{

	if (!Config::Visuals::bBinds)
		return;

	int x, y;
	x = D::Width;
	y = D::Height;
	y -= static_cast<int>(FONT::pExtra->FontSize) + Config::Visuals::iBindsPos;

	const int DisplayTicks = 5;

	const Color_t default_clr(Config::Visuals::cBindsColor[0], Config::Visuals::cBindsColor[1], Config::Visuals::cBindsColor[2], Config::Visuals::cBindsColor[3]);
	const Color_t detect_clr(Config::Visuals::cBindsColorSecondary[0], Config::Visuals::cBindsColorSecondary[1], Config::Visuals::cBindsColorSecondary[2], Config::Visuals::cBindsColorSecondary[3]);

	if (tick_count)
		clr = I::GlobalVars->m_nTickCount - saved_tick < DisplayTicks ? detect_clr : default_clr;
	else
		clr = should_detect ? detect_clr : default_clr;

	if (IPT::IsKeyDown(key))
	{
		Render.Text(x / 2, y + position, FONT::pExtra->FontSize, FONT::pExtra, text, true, clr, true, false);
		position += static_cast<int>(FONT::pExtra->FontSize);
	}
	else
	{
		if (tick_count)
			should_detect = false;
	}
}

void Velocity(C_CSPlayerPawn* pLocal)
{
	if (!Config::Visuals::bVelocity)
		return;

	int x, y;
	x = D::Width;
	y = D::Height;
	y -= static_cast<int>(FONT::pExtra->FontSize) + Config::Visuals::iVelocityPos;

	static bool on_ground = false;
	static int take_off = 0;
	static float take_off_time = 0.0f;
	static bool last_on_ground = false;
	static int last_tick = 0;
	static int last_delta = 0;
	static int last_vel = 0;

	int vel = round(pLocal->GetVecVelocity().Length2D());
	on_ground = pLocal->GetFlags() & FL_ONGROUND || g_Prediction->GetPreFlags() & FL_ONGROUND || g_Prediction->GetPostFlags() & FL_ONGROUND;

	if (last_on_ground && !on_ground)
	{
		take_off = vel;
		take_off_time = I::GlobalVars->m_flCurrentTime + 3.5f;
	}

	last_on_ground = on_ground;

	static float velocity_alpha = 0.0f;
	velocity_alpha = 1.f * (float(roundf(vel)) / 255.f);

	auto velocity_color = [](int velocity) -> Color_t
		{
			if (velocity > 0)
				return Color_t(cVelocityPositiveColor[0], cVelocityPositiveColor[1], cVelocityPositiveColor[2], 255.f);
			else if (velocity < 0)
				return Color_t(cVelocityNegativeColor[0], cVelocityNegativeColor[1], cVelocityNegativeColor[2], 255.f);
			else if (velocity > -1 && velocity < 1)
				return Color_t(cVelocityNeutralColor[0], cVelocityNeutralColor[1], cVelocityNeutralColor[2], 255.f);
		};

	Color_t velocity_clr_int = Color_t(Config::Visuals::cVelocityColor[0], Config::Visuals::cVelocityColor[1], Config::Visuals::cVelocityColor[2], Config::Visuals::cVelocityColor[3]);
	Color_t velocity_clr_custom = Color_t(Config::Visuals::cVelocityColorSecondary[0], Config::Visuals::cVelocityColorSecondary[1], Config::Visuals::cVelocityColorSecondary[2], Config::Visuals::cVelocityColorSecondary[3]);

	int tick_count = I::GlobalVars->m_nTickCount;
	last_delta = vel - last_vel;

	const auto should_draw_takeoff = (!on_ground || (take_off_time > I::GlobalVars->m_flCurrentTime)) && Config::Visuals::bVelocityShowPre;

	std::string place_holder = CS_XOR("");

	if (should_draw_takeoff)
		place_holder = std::to_string(vel) + CS_XOR(" (") + std::to_string(take_off) + CS_XOR(")");
	else
		place_holder = std::to_string(vel);

	Render.Text(x / 2, y, FONT::pExtra->FontSize, FONT::pExtra, place_holder.c_str(), true, Config::Visuals::bVelocityCustomColor ? Interpolate(velocity_clr_int, velocity_clr_custom, velocity_alpha) : velocity_color(last_delta), true, false);

	if (fabs(tick_count - last_tick) > 5)
	{
		last_tick = tick_count;
		last_vel = vel;
	}
}

void F::VISUALS::OVERLAY::Indicators(CCSPlayerController* pLocal)
{
	if (!pLocal->IsPawnAlive() || !Config::Visuals::bIndicators)
		return;

	Velocity(SDK::LocalPawn);
}

void F::VISUALS::OVERLAY::BindIndicators(CCSPlayerController* pLocal)
{
	if (!pLocal->IsPawnAlive() || !Config::Visuals::bIndicators)
		return;

	for (int i = 0; i < IM_ARRAYSIZE(DetectTick); i++) {
		if (F::MOVEMENT::Detection[i])
			DetectTick[i] = I::GlobalVars->m_nTickCount;
	}

	Color_t laj_clr, eb_clr, jb_clr, ej_clr, lj_clr, mj_clr, fm_clr;
	static int laj_alpha, eb_alpha, jb_alpha, ej_alpha, lj_alpha, mj_alpha, fm_alpha = 0;

	int position = 0;

	if (Config::Visuals::bBindShow[0] && Config::Movement::bEdgeJump)
		RenderIndicators(Config::Movement::kEdgeJump, ej_alpha, ej_clr, CS_XOR("ej"), true, F::MOVEMENT::Detection[0], position, DetectTick[0]);

	if (Config::Visuals::bBindShow[1] && Config::Movement::bJumpBug)
		RenderIndicators(Config::Movement::kJumpBug, jb_alpha, jb_clr, CS_XOR("jb"), true, F::MOVEMENT::Detection[1], position, DetectTick[1]);

	if (Config::Visuals::bBindShow[2] && Config::Movement::bMiniJump)
		RenderIndicators(Config::Movement::kMiniJump, mj_alpha, mj_clr, CS_XOR("mj"), true, F::MOVEMENT::Detection[2], position, DetectTick[2]);

	if (Config::Visuals::bBindShow[3] && Config::Movement::bEdgeBug)
		RenderIndicators(Config::Movement::kEdgeBug, eb_alpha, eb_clr, CS_XOR("eb"), false, F::MOVEMENT::EdgeBug_data.FoundEdgeBug, position);

	if (Config::Visuals::bBindShow[4] && Config::Movement::bEdgeJumpLadder)
		RenderIndicators(Config::Movement::kEdgeJump, laj_alpha, laj_clr, CS_XOR("laj"), false, F::MOVEMENT::Detection[3], position);

	if (Config::Visuals::bBindShow[5] && Config::Movement::bFireMan)
		RenderIndicators(Config::Movement::kFireManKey, fm_alpha, fm_clr, CS_XOR("fm"), false, F::MOVEMENT::m_fireman_data.detected, position);

	//RenderIndicators(Config::Movement::kLongJump, Config::Movements::kLongJump_s, lj_alpha, lj_clr, "lj", true, Should_LJ, Config::Visuals::iDetectionColorFor[2], position, SavedTick_LJ);
}
