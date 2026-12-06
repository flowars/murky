#pragma once

#include "../../core/interfaces.h"
#include "../../sdk/datatypes/qangle.h"
#include "../../sdk/interfaces/cgametracemanager.h"

class CUserCmd;
class CBaseUserCmdPB;
class CCSGOInputHistoryEntryPB;

class CCSPlayerController;
class C_CSPlayerPawn;
class GameTrace_t;

inline float DotProduct(const Vector_t& a, const Vector_t& b)
{
	return(a.x * b.x + a.y * b.y + a.z * b.z);
}

inline int ClipVelocity(Vector_t& in, Vector_t& normal, Vector_t& out, float overbounce)
{
	float	backoff;
	float	change;
	float angle;
	int		i, blocked;

	angle = normal[2];

	blocked = 0x00;
	if (angle > 0)
		blocked |= 0x01;
	if (!angle)
		blocked |= 0x02;

	backoff = -DotProduct(in, normal) * overbounce;
	float adjust = fmaxf(backoff, 0.0) + DIST_EPSILON;

	for (i = 0; i < 3; i++)
	{
		change = normal[i] * adjust;
		out[i] = in[i] + change;
	}
	
	return blocked;
}

//inline int ClipVelocity(Vector_t& in, Vector_t& normal, Vector_t& out, float overbounce)
//{
//	float	backoff;
//	float	change;
//	float angle;
//	int		i, blocked;
//
//	angle = normal[2];
//
//	blocked = 0x00;         // Assume unblocked.
//	if (angle > 0)			// If the plane that is blocking us has a positive z component, then assume it's a floor.
//		blocked |= 0x01;	// 
//	if (!angle)				// If the plane has no Z, it is vertical (wall/step)
//		blocked |= 0x02;	// 
//
//
//	// Determine how far along plane to slide based on incoming direction.
//	backoff = DotProduct(in, normal) * overbounce;
//
//	for (i = 0; i < 3; i++)
//	{
//		change = normal[i] * backoff;
//		out[i] = in[i] - change;
//	}
//
//	// iterate once to make sure we aren't still moving through the plane
//	float adjust = DotProduct(out, normal);
//	if (adjust < 0.0f)
//	{
//		// min this against a small number (but no further from zero than -DIST_EPSILON) to account for crossing a plane with a near-parallel normal
//		adjust = MIN(adjust, -DIST_EPSILON);
//		out -= (normal * adjust);
//		//		Msg( "Adjustment = %lf\n", adjust );
//	}
//
//	// Return blocking flags.
//	return blocked;
//}

inline void VectorMA(const Vector_t& start, float scale, const Vector_t& direction, Vector_t& dest, float& acc_error);

inline void AddGravity(Vector_t& velocity);

class CustomPrediction
{
public:
	float sv_airaccelerate = 0.f;
	float sv_maxvelocity = 0.f;
	float fall_velocity = 0.f;
	float max_velocity = 0.f;
	float sv_staminarecoveryrate = 0.f;
	float stamina = 0.f;
	float m_flAccumulatedJumpError = 0.f;
	float m_flsurfacefraction = 0.f;


	bool ground = false;
	bool should_break = false;
	bool was_ducked = false;
	bool Should_EdgeBug = false;
	bool Was_Aligned = false;
	bool Stuck = false;
	bool was_uncrouched = false;
	bool m_bJumpApexPending = false;

	Vector_t			saved_maxs;
	Vector_t			m_vecForward;
	Vector_t			m_vecRight;
	Vector_t			m_vecUp;
	Vector_t			saved_pos;
	Vector_t			Normal_wall;
	Vector_t			VelocityHalfGravity;
	Vector_t			VelocityGravity;
	BBox_t				bounds_bbox;

	CUserCmd* custom_cmd = nullptr;
	GameTrace_t game_trace{};

	void SetCmd(CUserCmd* cmd);

	void ResetCmd()
	{
		this->custom_cmd = nullptr;
	}

	void Reset()
	{
		this->ResetCmd();
		this->ground = false;
		this->should_break = false;
		this->was_ducked = false;
		this->was_uncrouched = false;
		this->Should_EdgeBug = false;
		this->m_bJumpApexPending =false;
		this->Stuck = false;

		this->max_velocity = 0.f;
		this->m_flAccumulatedJumpError = 0.f;
		this->m_flsurfacefraction = 0.f;

		this->saved_maxs = { 0.f, 0.f, 0.f };
		this->Normal_wall = { 0.f, 0.f, 0.f };

		this->bounds_bbox.m_vMax = { 0.f, 0.f, 0.f };
		this->bounds_bbox.m_vMin = { 0.f, 0.f, 0.f };

		this->VelocityHalfGravity = { 0.f, 0.f, 0.f };
		this->VelocityGravity = { 0.f, 0.f, 0.f };
	}

	void GetCvars(CUserCmd* cmd);
	void TracePlayerBBox(Vector_t& start, Vector_t& end, GameTrace_t& pm, TraceFilter_t& filter, Ray_t& ray);
	void SetupMovementBounds(Vector_t& origin);
	int CheckTryPlayerMove(Vector_t& origin, Vector_t& velocity);
	int CheckTryPlayerMoveCust(Vector_t& origin, Vector_t& velocity);
	void AirAccelerate(Vector_t& wishdir, float wishspeed, float accel, Vector_t& velocity);
	void AirMove(Vector_t& origin, Vector_t& velocity);
	void AirMoveCust(Vector_t& origin, Vector_t& velocity);
	bool CategorizePosition(Vector_t& velocity, Vector_t& origin);
	bool CategorizePositionCust(Vector_t& velocity, Vector_t& origin, Vector_t& origin_end);
	void StartGravity(Vector_t& velocity);
	void FinishGravity(Vector_t& velocity);
	void Duck(Vector_t& origin);
	void RunPrediction(Vector_t& velocity, Vector_t& origin);
	inline float GetDuckSpeedModifier(float duckFraction) const { return 0.34f * duckFraction + 1.0f - duckFraction; }
};

inline const auto g_customprediction = std::make_unique<CustomPrediction>();