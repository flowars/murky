#include "c_prediction.h"

// used: sdk entity
#include "../../sdk/entity.h"
// used: cusercmd
#include "../../sdk/datatypes/usercmd.h"
// used: activation button
#include "../../utilities/inputsystem.h"
// used: convars
#include "../../core/convars.h"
#include "../../sdk/interfaces/ienginecvar.h"

#include "../../sdk/interfaces/cgametracemanager.h"
#include "../../sdk/interfaces/inetworkclientservice.h"
#include "../../utilities/mathematica.h"
#include "../../core/sdk.h"
#include "../prediction/prediction.h"

#define	MAX_CLIP_PLANES		5
const Vector_t vec3_origin(0, 0, 0);

inline void VectorCopy(const Vector_t& src, Vector_t& dst)
{
	dst.x = src.x;
	dst.y = src.y;
	dst.z = src.z;
}

inline void VectorMA(const Vector_t& start, float scale, const Vector_t& direction, Vector_t& dest, float& acc_error)
{
	dest.x = start.x + scale * direction.x;
	dest.y = start.y + scale * direction.y;
	
	if (CONVAR::sv_jump_precision_enable->value.i32 && scale != 0.f)
	{
		float acc_error_velo = direction.z * scale + acc_error;
		float v42 = (direction.z * TICK_INTERVAL + 196608.0f) - 196608.0f;
		dest.z = ((acc_error_velo - v42) + (v42 + 196608.0f) + start.z) - 196608.0f;

		acc_error = acc_error_velo - (dest.z - start.z);
	}
	else
	{
		dest.z = start.z + scale * direction.z;
	}
}

void CustomPrediction::SetCmd(CUserCmd* cmd)
{
	this->custom_cmd = cmd;

	this->max_velocity = g_Prediction->GetPredictionData()->m_flMaxVelocity;

	this->m_flAccumulatedJumpError = g_Prediction->GetPredictionData()->m_flAccumulatedJumpError;
	this->m_bJumpApexPending = g_Prediction->GetPredictionData()->m_bJumpApexPending;
	this->m_flsurfacefraction = g_Prediction->GetPredictionData()->m_flSurfaceFriction;
}

void CustomPrediction::TracePlayerBBox(Vector_t& start, Vector_t& end, GameTrace_t& pm, TraceFilter_t& filter, Ray_t& ray)
{
	static BBox_t traceBBox{};
	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

	traceBBox.m_vMin = bounds->m_vMin;
	traceBBox.m_vMax = bounds->m_vMax;

	I::GameTraceManager->TraceShape(&ray, start, end, &filter, &pm);

	//this->SetupMovementBounds(start, velocity);
	//I::GameTraceManager->TracePlayerBbox(&this->bounds_bbox, &pm, &start, &end, &traceBBox, &filter);
}

void CustomPrediction::SetupMovementBounds(Vector_t& origin)
{
	float m_flStepSize = 18.f;
	float radius = 24.f;

	Vector_t bloat;
	bloat = { radius, radius, radius };
	bloat.z += m_flStepSize;

	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

	this->bounds_bbox.m_vMax = origin + bounds->m_vMax + bloat;
	this->bounds_bbox.m_vMin = origin + bounds->m_vMin - bloat;
}

int CustomPrediction::CheckTryPlayerMove(Vector_t& origin, Vector_t& velocity)
{
	int			bumpcount, numbumps;
	Vector_t		planes[5], dir, primal_velocity;
	int			i, j;
	float		d;

	GameTrace_t trace{};

	TraceFilter_t filter;
	filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);

	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

	Ray_t ray{};
	ray.Init(bounds->m_vMin, bounds->m_vMax);

	numbumps = 4;
	int blocked = 0;
	int numplanes = 0;

	float allFraction = 0.f;

	float vel_length = fmaxf(1.0f, velocity.Length());

	Vector_t vStartPos, vCachedPos;
	Vector_t vEndPos;

	Vector_t original_velocity{}, new_velocity{};
	original_velocity = velocity;
	primal_velocity = velocity;

	vStartPos = origin;

	float time_left = TICK_INTERVAL;
	Vector_t Saved_Velocity = velocity;

	for (bumpcount = 0; bumpcount < numbumps; bumpcount++)
	{
		if (velocity.Length() == 0.0)
			break;

		VectorMA(origin, time_left, velocity, vEndPos, this->m_flAccumulatedJumpError);

		if (numplanes == 1)
		{
			vEndPos += (trace.vecNormal * DIST_EPSILON);
		}

		if (!(vCachedPos == vEndPos))
			this->TracePlayerBBox(origin, vEndPos, trace, filter, ray);

		{
			if (this->Should_EdgeBug && numplanes > 0 && trace.flFraction == 1.f && velocity.z > Saved_Velocity.z)
				this->Should_EdgeBug = true;
			else
				this->Should_EdgeBug = false;

			if (trace.flFraction < 1.f && numplanes == 0 && (trace.vecNormal.z <= 1.f && trace.vecNormal.z > 0.7))
				this->Should_EdgeBug = true;
		}

		if (allFraction == 0.f)
		{
			allFraction += trace.flFraction;
			float velo_per_tick = velocity.Length() * time_left;

			if (trace.flFraction < 1.0 && velo_per_tick >= DIST_EPSILON && (trace.flFraction * velo_per_tick) < DIST_EPSILON)
			{
				allFraction = 0.f;
			}
		}
		else
		{
			allFraction += trace.flFraction;
		}

		if ((trace.flFraction * vel_length) > DIST_EPSILON)
		{
			origin = trace.vecEnd;
			VectorCopy(velocity, original_velocity);
			numplanes = 0;
		}

		if (trace.flFraction == 1.f)
			break;

		time_left -= time_left * trace.flFraction;

		if (numplanes >= MAX_CLIP_PLANES)
		{
			VectorCopy(vec3_origin, velocity);
			break;
		}

		VectorCopy(trace.vecNormal, planes[numplanes]);
		numplanes++;

		if (numplanes == 1)
		{

			for (i = 0; i < numplanes; i++)
			{
				if (planes[i][2] > 0.7)
				{
					// floor or slope
					ClipVelocity(original_velocity, planes[i], new_velocity, 1.f);
					VectorCopy(new_velocity, original_velocity);
				}
				else
				{
					ClipVelocity(original_velocity, planes[i], new_velocity, (((1.0f - this->m_flsurfacefraction) * 0.f) + 1.0f));
				}
			}

			VectorCopy(new_velocity, velocity);
			VectorCopy(new_velocity, original_velocity);
		}
		else
		{
			for (i = 0; i < numplanes; i++)
			{
				ClipVelocity(original_velocity, planes[i], velocity, 1);

				for (j = 0; j < numplanes; j++)
				{
					if (j != i)
					{
						// Are we now moving against this plane?
						if (velocity.DotProduct(planes[j]) < 0)
							break;	// not ok
					}
				}

				if (j == numplanes)  // Didn't have to clip, so we're ok
					break;
			}

			// Did we go all the way through plane set
			if (i != numplanes)
			{	// go along this plane
				// pmove.velocity is set in clipping call, no need to set again.
				;
			}
			else
			{	// go along the crease
				if (numplanes != 2)
				{
					VectorCopy(vec3_origin, velocity);
					break;
				}
				CrossProduct(planes[0], planes[1], dir);
				dir.NormalizeInPlace();
				d = dir.DotProduct(velocity);
				VectorScale(dir, d, velocity);
			}

			//
			// if original velocity is against the original velocity, stop dead
			// to avoid tiny occilations in sloping corners
			//
			d = velocity.DotProduct(primal_velocity);
			if (d <= 0)
			{
				VectorCopy(vec3_origin, velocity);
				break;
			}
		}
	}

	if (allFraction == 0.f && numplanes > 0)
	{
		VectorCopy(vec3_origin, velocity);
	}

	//float old_speed_sqr = original_velocity.Length2DSqr();
	//float new_speed_sqr = velocity.Length2DSqr();
	//float speed_delta = old_speed_sqr - new_speed_sqr;

	//if (speed_delta > 1160.0 || speed_delta > 580.0)
	//{
	//	//sub_1808DFBA0(pMovementService, CMoveData);
	//}

	return 0;
}

int CustomPrediction::CheckTryPlayerMoveCust(Vector_t& origin, Vector_t& velocity)
{
	int			bumpcount, numbumps;
	Vector_t		planes[5], dir, primal_velocity;
	int			i, j;
	float		d;

	GameTrace_t trace{};

	TraceFilter_t filter;
	filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);

	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

	Ray_t ray{};
	ray.Init(bounds->m_vMin, bounds->m_vMax);

	numbumps = 4;
	int blocked = 0;
	int numplanes = 0;

	float allFraction = 0.f;

	float vel_length = fmaxf(1.0f, velocity.Length());

	Vector_t vStartPos, vCachedPos;
	Vector_t vEndPos;

	Vector_t original_velocity{}, new_velocity{};
	original_velocity = velocity;
	primal_velocity = velocity;

	vStartPos = origin;

	float time_left = TICK_INTERVAL;
	Vector_t Saved_Velocity = velocity;

	for (bumpcount = 0; bumpcount < numbumps; bumpcount++)
	{
		if (velocity.Length() == 0.0)
			break;

		/*if (numplanes == 1)
		{
			vEndPos += (trace.vecNormal * DIST_EPSILON);
		}*/

		VectorMA(origin, time_left, velocity, vEndPos, this->m_flAccumulatedJumpError);

		this->TracePlayerBBox(origin, vEndPos, trace, filter, ray);

		if (allFraction == 0.f)
		{
			allFraction += trace.flFraction;
			float velo_per_tick = velocity.Length() * time_left;

			if (trace.flFraction < 1.0 && velo_per_tick >= DIST_EPSILON && (trace.flFraction * velo_per_tick) < DIST_EPSILON)
			{
				allFraction = 0.f;
			}
		}
		else
		{
			allFraction += trace.flFraction;
		}

		if ((trace.flFraction * vel_length) > DIST_EPSILON)
		{
			origin = trace.vecEnd;
			VectorCopy(velocity, original_velocity);
			numplanes = 0;
		}

		if (trace.flFraction == 1.f)
			break;

		time_left -= time_left * trace.flFraction;

		if (numplanes >= MAX_CLIP_PLANES)
		{
			VectorCopy(vec3_origin, velocity);
			break;
		}

		VectorCopy(trace.vecNormal, planes[numplanes]);
		numplanes++;

		if (numplanes == 1)
		{

			for (i = 0; i < numplanes; i++)
			{
				if (planes[i][2] > 0.7)
				{
					// floor or slope
					ClipVelocity(original_velocity, planes[i], new_velocity, 1.f);
					VectorCopy(new_velocity, original_velocity);
				}
				else
				{
					ClipVelocity(original_velocity, planes[i], new_velocity, (((1.0f - this->m_flsurfacefraction) * 0.f) + 1.0f));
				}
			}

			VectorCopy(new_velocity, velocity);
			VectorCopy(new_velocity, original_velocity);
		}
		else
		{
			for (i = 0; i < numplanes; i++)
			{
				ClipVelocity(original_velocity, planes[i], velocity, 1);

				for (j = 0; j < numplanes; j++)
				{
					if (j != i)
					{
						// Are we now moving against this plane?
						if (velocity.DotProduct(planes[j]) < 0)
							break;	// not ok
					}
				}

				if (j == numplanes)  // Didn't have to clip, so we're ok
					break;
			}

			// Did we go all the way through plane set
			if (i != numplanes)
			{	// go along this plane
				// pmove.velocity is set in clipping call, no need to set again.
				;
			}
			else
			{	// go along the crease
				if (numplanes != 2)
				{
					VectorCopy(vec3_origin, velocity);
					break;
				}
				CrossProduct(planes[0], planes[1], dir);
				dir.NormalizeInPlace();
				d = dir.DotProduct(velocity);
				VectorScale(dir, d, velocity);
			}

			//
			// if original velocity is against the original velocity, stop dead
			// to avoid tiny occilations in sloping corners
			//
			d = velocity.DotProduct(primal_velocity);
			if (d <= 0)
			{
				VectorCopy(vec3_origin, velocity);
				break;
			}
		}
	}

	if (allFraction == 0.f && numplanes > 0)
	{
		VectorCopy(vec3_origin, velocity);
	}

	//float old_speed_sqr = original_velocity.Length2DSqr();
	//float new_speed_sqr = velocity.Length2DSqr();
	//float speed_delta = old_speed_sqr - new_speed_sqr;

	//if (speed_delta > 1160.0 || speed_delta > 580.0)
	//{
	//	//sub_1808DFBA0(pMovementService, CMoveData);
	//}

	return 0;
}

inline void AddGravity(Vector_t& velocity)
{
	Vector_t pBaseVelocity = SDK::LocalPawn->GetBaseVelocity();
	float gravity_force = (CONVAR::sv_gravity->value.fl * SDK::LocalPawn->GetGravityScale());

	velocity.z -= (float)(gravity_force * TICK_INTERVAL);
	g_customprediction->VelocityGravity.z = -gravity_force;

	velocity.z += (pBaseVelocity.z * TICK_INTERVAL);
	g_customprediction->VelocityGravity.z += pBaseVelocity.z;

	SDK::LocalPawn->GetBaseVelocity().z = 0.f;
}

void CustomPrediction::AirAccelerate(Vector_t& wishdir, float wishspeed, float accel, Vector_t& velocity)
{
	int i;
	float addspeed, accelspeed, currentspeed;
	float wishspd;

	wishspd = std::fminf(wishspeed, 30.f);

	if (wishspd > 30.f)
		wishspd = 30.f;

	addspeed = wishspd - velocity.DotProduct(wishdir);

	if (addspeed <= 0)
		return;

	accelspeed = (wishspeed * accel) * this->m_flsurfacefraction * TICK_INTERVAL;
	float HalfAccelSpeed = accelspeed * 0.5f;
	if (HalfAccelSpeed <= addspeed)
	{
		if (accelspeed <= addspeed)
		{
			this->VelocityHalfGravity += wishdir * HalfAccelSpeed;
		}
		else
		{
			float speedToDistribute = addspeed - HalfAccelSpeed;
			this->VelocityHalfGravity += wishdir * speedToDistribute;
		}
	}
	else
	{
		HalfAccelSpeed = accelspeed;
	}

	for (i = 0; i < 3; i++)
	{
		velocity[i] += HalfAccelSpeed * wishdir[i];
	}

}

void CustomPrediction::AirMove(Vector_t& origin, Vector_t& velocity)
{
	int			i;
	Vector_t forward, right, up, wishvel, wishdir;
	float		fmove, smove, wishspeed;

	QAngle_t viewAngles;
	viewAngles.x = this->custom_cmd->cmd.mutable_base()->mutable_viewangles()->x();
	viewAngles.y = this->custom_cmd->cmd.mutable_base()->mutable_viewangles()->y();
	viewAngles.z = this->custom_cmd->cmd.mutable_base()->mutable_viewangles()->z();

	Math::AngleVectors(viewAngles, &forward, &right, &up);

	fmove = this->custom_cmd->cmd.mutable_base()->forwardmove() * this->max_velocity;
	smove = this->custom_cmd->cmd.mutable_base()->leftmove() * this->max_velocity;

	bool v5 = false;

	if (this->m_bJumpApexPending)
	{
		if (!this->ground && velocity.z <= 0.0)
		{
			v5 = velocity.z > -(TICK_INTERVAL * CONVAR::sv_gravity->value.fl * 0.5f);
			if (this->m_bJumpApexPending)
				this->m_bJumpApexPending = false;
		}
	}

	forward.z = right.z = 0.0f;
	VectorNormalize(forward);
	VectorNormalize(right);

	wishdir.x = right.x * smove + forward.x * fmove;
	wishdir.y = right.y * smove + forward.y * fmove;
	wishdir.z = 0.0f;

	wishspeed = VectorNormalize(wishdir);
	if (wishspeed != 0.0f) {
		wishspeed = fminf(this->max_velocity, wishspeed);
	}

	this->AirAccelerate(wishdir, wishspeed, CONVAR::sv_airaccelerate->value.fl, velocity);

	AddGravity(velocity);
	this->StartGravity(velocity);

	if (v5)
	{
		Vector_t VecVelocity = velocity;
		Vector_t Velocity_gravity = this->VelocityGravity;
		Vector_t VelocityHalfGravity = this->VelocityHalfGravity;

		float SqrtHorizontal_Speed = std::sqrtf((VecVelocity.x * VecVelocity.x) + (VecVelocity.y * VecVelocity.y));
		float Horizontal_Speed = (VecVelocity.x * VecVelocity.x) + (VecVelocity.y * VecVelocity.y);
		if (Horizontal_Speed > 0.0)
		{
			float saved_velocity_z = velocity.z;
			velocity.z = 0.f;
			if ((Horizontal_Speed * TICK_INTERVAL) < 0.09375f)
			{
				float GetTick = 1.0f / TICK_INTERVAL;
				float speed_scale = GetTick * 0.09375f;

				velocity.x = wishdir.x * speed_scale;
				velocity.y = wishdir.y * speed_scale;
				velocity.z = wishdir.z * speed_scale;
			}

			this->CheckTryPlayerMove(origin, velocity);
			velocity.x = 0.0f;
			velocity.y = 0.0f;
			velocity.z = VecVelocity.z;
			this->CheckTryPlayerMove(origin, velocity);
		}

		velocity = VecVelocity;
		this->VelocityGravity = Velocity_gravity;
		this->VelocityHalfGravity = VelocityHalfGravity;
	}
	else
	{
		this->CheckTryPlayerMove(origin, velocity);
	}

	this->FinishGravity(velocity);
}

void CustomPrediction::AirMoveCust(Vector_t& origin, Vector_t& velocity)
{
	int			i;
	Vector_t forward, right, up, wishvel, wishdir;
	float		fmove, smove, wishspeed;

	QAngle_t viewAngles;
	viewAngles.x = this->custom_cmd->cmd.mutable_base()->mutable_viewangles()->x();
	viewAngles.y = this->custom_cmd->cmd.mutable_base()->mutable_viewangles()->y();
	viewAngles.z = this->custom_cmd->cmd.mutable_base()->mutable_viewangles()->z();

	Math::AngleVectors(viewAngles, &forward, &right, &up);

	fmove = this->custom_cmd->cmd.mutable_base()->forwardmove() * this->max_velocity;
	smove = this->custom_cmd->cmd.mutable_base()->leftmove() * this->max_velocity;

	forward.z = right.z = 0.0f;
	VectorNormalize(forward);
	VectorNormalize(right);

	wishdir.x = right.x * smove + forward.x * fmove;
	wishdir.y = right.y * smove + forward.y * fmove;
	wishdir.z = 0.0f;

	wishspeed = VectorNormalize(wishdir);
	if (wishspeed != 0.0f) {
		wishspeed = fminf(this->max_velocity, wishspeed);
	}

	this->AirAccelerate(wishdir, wishspeed, CONVAR::sv_airaccelerate->value.fl, velocity);

	AddGravity(velocity);
	this->StartGravity(velocity);

	//this->CheckTryPlayerMoveCust(origin, velocity);

	//this->FinishGravity(velocity);
}

inline bool CheckValidStandableGroundCandidate(GameTrace_t& pm, float flStandableZ)
{
	if (!pm.DidHitWorld() || !pm.pHitEntity)
		return false;
	if (pm.pHitEntity->IsPlayer())
		return true;
	return (pm.vecNormal[2] >= flStandableZ);
}

inline void TracePlayerBBoxForGround(const Vector_t& start, const Vector_t& end,
	TraceFilter_t* filter, GameTrace_t& pm, float minGroundNormalZ, bool overwriteEndpos)
{
	float fraction = pm.flFraction;
	Vector_t endpos = pm.vecEnd;

	Ray_t ray{};
	static BBox_t traceBBox{};
	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

	traceBBox.m_vMin = bounds->m_vMin;
	traceBBox.m_vMax = bounds->m_vMax;

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);

	I::GameTraceManager->TraceShape(&ray, start, end, filter, &pm);

	traceBBox.m_vMin = { 0.f, 0.f, 0.f };
	traceBBox.m_vMax = bounds->m_vMax;

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, start, end, filter, &pm);
	if (pm.vecNormal.z >= 0.7f && pm.flFraction > 0.f && pm.flFraction < 1.0f)
	{
		if (overwriteEndpos)
		{
			pm.flFraction = fraction;
			pm.vecEnd = endpos;
		}
		return;
	}

	traceBBox.m_vMin = Vector_t(bounds->m_vMin.x, 0.f, 0.f);
	traceBBox.m_vMax = Vector_t(0.f, bounds->m_vMax.y, bounds->m_vMax.z);

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, start, end, filter, &pm);
	
	if (pm.vecNormal.z >= 0.7f && pm.flFraction > 0.f && pm.flFraction < 1.0f)
	{
		if (overwriteEndpos)
		{
			pm.flFraction = fraction;
			pm.vecEnd = endpos;
		}
		return;
	}

	traceBBox.m_vMin = Vector_t(0.f, bounds->m_vMin.y, 0.f);
	traceBBox.m_vMax = Vector_t(bounds->m_vMax.x, 0.f, bounds->m_vMax.z);

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, start, end, filter, &pm);
	if (pm.vecNormal.z >= 0.7f && pm.flFraction > 0.f && pm.flFraction < 1.0f)
	{
		if (overwriteEndpos)
		{
			pm.flFraction = fraction;
			pm.vecEnd = endpos;
		}
		return;
	}

	if (overwriteEndpos)
	{
		pm.flFraction = fraction;
		pm.vecEnd = endpos;
	}
	return;
}

bool CustomPrediction::CategorizePosition(Vector_t& velocity, Vector_t& origin)
{
	TraceFilter_t filter{};
	filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);

	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();
	Ray_t ray{};
	ray.Init(bounds->m_vMin, bounds->m_vMax);

	Vector_t mins = bounds->m_vMin;
	Vector_t maxs = bounds->m_vMax;

	Vector_t point;

	GameTrace_t pm;
	float flOffset = 2.0f;

	point[0] = origin[0];
	point[1] = origin[1];
	point[2] = origin[2] - flOffset;

	Vector_t bumpOrigin;
	bumpOrigin = origin;

#define NON_JUMP_VELOCITY 140.0f

	float zvel = velocity.z;
	bool bMovingUp = zvel > 0.0f;
	bool bMovingUpRapidly = zvel > NON_JUMP_VELOCITY;
	float flGroundEntityVelZ = 0.0f;

	if (bMovingUpRapidly ||
		(bMovingUp && SDK::LocalPawn->GetMoveType() == MOVETYPE_LADDER))
	{
		this->ground = false;
		//bMoveToEndPos = false;
	}
	else
	{
		this->TracePlayerBBox(bumpOrigin, point, pm, filter, ray);

		float flStandableZ = 0.7;

		if (!CheckValidStandableGroundCandidate(pm, flStandableZ))
		{

			TracePlayerBBoxForGround(bumpOrigin, point, &filter, pm, flStandableZ, true);

			if (!CheckValidStandableGroundCandidate(pm, flStandableZ))
			{
				this->ground = false;
			}
			else
			{
				this->ground = true;
			}
		}
		else
		{
			this->ground = true;
		}
		this->game_trace = pm;
	}

	return false;
}

bool CustomPrediction::CategorizePositionCust(Vector_t& velocity, Vector_t& origin, Vector_t& origin_end)
{
	TraceFilter_t filter{};
	filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);

	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();
	Ray_t ray{};
	ray.Init(bounds->m_vMin, bounds->m_vMax);

	Vector_t mins = bounds->m_vMin;
	Vector_t maxs = bounds->m_vMax;

	Vector_t point;

	GameTrace_t pm;
	float flOffset = 2.0f;

	point[0] = origin_end[0];
	point[1] = origin_end[1];
	point[2] = origin_end[2] - flOffset;

	Vector_t bumpOrigin;
	bumpOrigin = origin;

#define NON_JUMP_VELOCITY 140.0f

	float zvel = velocity.z;
	bool bMovingUp = zvel > 0.0f;
	bool bMovingUpRapidly = zvel > NON_JUMP_VELOCITY;
	float flGroundEntityVelZ = 0.0f;

	if (bMovingUpRapidly ||
		(bMovingUp && SDK::LocalPawn->GetMoveType() == MOVETYPE_LADDER))
	{
		this->ground = false;
	}
	else
	{
		this->TracePlayerBBox(bumpOrigin, point, pm, filter, ray);

		float flStandableZ = 0.7;

		if (!CheckValidStandableGroundCandidate(pm, flStandableZ))
		{

			TracePlayerBBoxForGround(bumpOrigin, point, &filter, pm, flStandableZ, true);

			if (!CheckValidStandableGroundCandidate(pm, flStandableZ))
			{
				this->ground = false;
			}
			else
			{
				this->ground = true;
			}
		}
		else
		{
			this->ground = true;
		}
		this->game_trace = pm;
	}

	return false;
}

void CustomPrediction::StartGravity(Vector_t& velocity)
{
	Vector_t pBaseVelocity = SDK::LocalPawn->GetBaseVelocity();

	float vel_x = (float)(TICK_INTERVAL * this->VelocityGravity.x) * 0.5f;
	float vel_y = (float)(TICK_INTERVAL * this->VelocityGravity.y) * 0.5f;
	float vel_z = (float)(TICK_INTERVAL * this->VelocityGravity.z) * 0.5f;

	velocity.x -= vel_x;
	velocity.y -= vel_y;
	velocity.z -= vel_z;

	this->VelocityHalfGravity.x = vel_x;
	this->VelocityHalfGravity.y = vel_y;
	this->VelocityHalfGravity.z = vel_z;

	velocity += pBaseVelocity;
}

void CustomPrediction::FinishGravity(Vector_t& velocity)
{
	const float interval = TICK_INTERVAL;
	Vector_t pawnBaseVel = SDK::LocalPawn->GetBaseVelocity();

	float vel_x = velocity.x - pawnBaseVel.x;
	float vel_y = velocity.y - pawnBaseVel.y;
	float vel_z = pawnBaseVel.z;

	velocity.x = vel_x;
	velocity.y = vel_y;
	velocity.z -= vel_z;

	velocity.x = vel_x + this->VelocityHalfGravity.x;
	velocity.y += this->VelocityHalfGravity.y;
	velocity.z += this->VelocityHalfGravity.z;

}

void CustomPrediction::Duck(Vector_t& origin)
{
	if (!this->was_ducked && (this->custom_cmd->nButtons.nValue & IN_DUCK) && !(SDK::Cmd->nButtons.nValue & IN_DUCK))
	{
		this->saved_maxs = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds()->m_vMax;

		SDK::LocalPawn->GetMovementServices()->GetCollistionBounds()->m_vMax.z =  54.f;

		//origin.z += 9.f;
		this->was_ducked = true;
	}
	else if (!this->was_uncrouched && !(this->custom_cmd->nButtons.nValue & IN_DUCK) && SDK::Cmd->nButtons.nValue & IN_DUCK)
	{
		this->saved_maxs = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds()->m_vMax;

		SDK::LocalPawn->GetMovementServices()->GetCollistionBounds()->m_vMax.z = 72.f;

		//origin.z -= 9.f;
		this->was_uncrouched = true;
	}

	if (this->custom_cmd->nButtons.nValue & IN_DUCK)
	{
		float duckSpeedModifier = GetDuckSpeedModifier(g_Prediction->GetPredictionData()->m_flDuckAmount);
		SDK::LocalPawn->GetMovementServices()->m_flCmdForwardMove() *= duckSpeedModifier;
		SDK::LocalPawn->GetMovementServices()->m_flCmdLeftMove() *= duckSpeedModifier;
	}
}

void CustomPrediction::RunPrediction(Vector_t& velocity, Vector_t& origin)
{
	this->SetupMovementBounds(origin);

	if (velocity.z > 250.0f)
	{
		this->ground = false;
	}

	if (ground)
	{
		velocity.z = 0.f;
		fall_velocity = 0.f;
		should_break = true;
	}

	this->AirMove(origin, velocity);

	this->CategorizePosition(velocity, origin);


	if (ground)
	{
		velocity.z = 0;
		this->Should_EdgeBug = false;
	}

}
