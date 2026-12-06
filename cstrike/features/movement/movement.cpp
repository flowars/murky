#include "movement.h"

// used: sdk entity
#include "../../sdk/entity.h"
// used: cusercmd
#include "../../sdk/datatypes/usercmd.h"
// used: activation button
#include "../../utilities/inputsystem.h"
// used: convars
#include "../../core/convars.h"
#include "../../sdk/interfaces/ienginecvar.h"

// used: cheat sdk
#include "../prediction/prediction.h"
#include "../../sdk/bypass/CL_Bypass.h"
#include "../../sdk/interfaces/cgametracemanager.h"
#include "../../sdk/interfaces/inetworkclientservice.h"
#include "../../utilities/mathematica.h"

// used: draw for edgebug path
#include "../../utilities/draw.h"
#include "../../common.h"

#include "../custom_prediction/c_prediction.h"

using namespace F;

// movement correction angles
static QAngle_t angCorrectionView = {};

void AdjustFraction(float& flFraction)
{
	if (flFraction < 0.0 || flFraction >= 1.0)
	{

		int currenttick = I::GlobalVars->m_nTickCount;
		float integralPart = flFraction;
		float modff_fraction = std::modff(currenttick, &integralPart);

		if (integralPart < 0.0f)
		{
			integralPart += 1.0f;
			if (modff_fraction < 1.0f) {
				integralPart -= 1.0f;
			}
			else {
				modff_fraction = 0.0f;
			}
		}

		flFraction = modff_fraction;
	}
}

bool CheckGround(GameTrace_t& trace, /*BBox_t MovementBounds,*/ Vector_t& vStartPos, Vector_t& vEndPos)
{
	TraceFilter_t filter{};
	filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);
	//TraceFilter_t filter = TraceFilter_t(SDK::LocalPawn->GetPlayerSolidMask(), SDK::LocalPawn, 11);

	Ray_t ray{};
	static BBox_t traceBBox{};
	BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

	traceBBox.m_vMin = bounds->m_vMin;
	traceBBox.m_vMax = bounds->m_vMax;

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, vStartPos, vEndPos, &filter, &trace);
	//I::GameTraceManager->TracePlayerBbox(&SDK::LocalPawn->GetMovementServices()->MovementBounds, &trace, &vStartPos, &vEndPos, bounds, &filter);
	if (trace.vecNormal.z >= 0.7f && trace.flFraction > 0.f && trace.flFraction < 1.0f)
	{
		return true;
	}

	traceBBox.m_vMin = { 0.f, 0.f, 0.f };
	traceBBox.m_vMax = bounds->m_vMax;
	
	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, vStartPos, vEndPos, &filter, &trace);
	//I::GameTraceManager->TracePlayerBbox(&MovementBounds, &trace, &vStartPos, &vEndPos, &traceBBox, &filter);
	if (trace.vecNormal.z >= 0.7f && trace.flFraction > 0.f && trace.flFraction < 1.0f)
	{
		return true;
	}

	traceBBox.m_vMin = Vector_t(bounds->m_vMin.x, 0.f, 0.f);
	traceBBox.m_vMax = Vector_t(0.f, bounds->m_vMax.y, bounds->m_vMax.z);

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, vStartPos, vEndPos, &filter, &trace);
	//I::GameTraceManager->TracePlayerBbox(&MovementBounds, &trace, &vStartPos, &vEndPos, &traceBBox, &filter);

	if (trace.vecNormal.z >= 0.7f && trace.flFraction > 0.f && trace.flFraction < 1.0f)
	{
		return true;
	}

	traceBBox.m_vMin = Vector_t(0.f, bounds->m_vMin.y, 0.f);
	traceBBox.m_vMax = Vector_t(bounds->m_vMax.x, 0.f, bounds->m_vMax.z);

	ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	I::GameTraceManager->TraceShape(&ray, vStartPos, vEndPos, &filter, &trace);

	//I::GameTraceManager->TracePlayerBbox(&MovementBounds, &trace, &vStartPos, &vEndPos, &traceBBox, &filter);

	if (trace.vecNormal.z >= 0.7f && trace.flFraction > 0.f && trace.flFraction < 1.0f)
	{
		return true;
	}

	return false;
}

bool IsValidGround(GameTrace_t& trace)
{
	//if (g_Prediction->Check())
	//	return false;

	Vector_t vStartPos;
	Vector_t vEndPos;

	vStartPos = g_Prediction->GetPredictionData()->m_vPreVecOrigin;
	Vector_t vStartVelocity = g_Prediction->GetPredictionData()->m_vVelocityBackup;
	AddGravity(vStartVelocity);
	g_customprediction->StartGravity(vStartVelocity);
	float acc_jump = g_Prediction->GetPredictionData()->m_flAccumulatedJumpError;
	VectorMA(vStartPos, TICK_INTERVAL, vStartVelocity, vEndPos, acc_jump);
	vEndPos -= Vector_t(0.f, 0.f, 2.0f);

	/*Vector_t vStartVelocity = g_Prediction->GetPredictionData()->m_vVelocityBackup;
	vStartPos = g_Prediction->GetPredictionData()->m_vPreVecOrigin;
	vEndPos = g_Prediction->GetPredictionData()->m_vPreVecOrigin;

	g_customprediction->Reset();
	g_customprediction->bounds_bbox = SDK::LocalPawn->GetMovementServices()->MovementBounds;

	g_customprediction->SetCmd(SDK::Cmd);
	g_customprediction->AirMoveCust(vEndPos, vStartVelocity);
	float acc_jump = g_Prediction->GetPredictionData()->m_flAccumulatedJumpError;
	VectorMA(vStartPos, TICK_INTERVAL, vStartVelocity, vEndPos, acc_jump);
	vEndPos -= Vector_t(0.f, 0.f, 2.0f);*/

	if (CheckGround(trace, vStartPos, vEndPos))
	{
		trace.flFraction = (trace.flFraction + 131072.0f) - 131072.0f;
		AdjustFraction(trace.flFraction);
		return true;
	}

	AdjustFraction(trace.flFraction);

	return false;
}

//48 89 5C 24 ? 55 56 57 48 81 EC ? ? ? ? F3 0F 10 82 ? ? ? ? 48 8B F2 F3 0F 5C 82
float FractionFromModernJump(float predicted_position)
{
	//Vector_t vecorigin = g_Prediction->moveData.VecOrigin;
	//Vector_t vecvelocity = g_Prediction->moveData.VecVelocity;
	//float predictedpos = g_Prediction->moveData.flSavedLastZPos;

	float negative_sv_gravity = -CONVAR::sv_gravity->value.fl;

	Vector_t vecorigin = g_Prediction->GetPredictionData()->m_vPreVecOrigin;
	Vector_t vecvelocity = g_Prediction->GetPredictionData()->m_vVelocityBackup;
	float predictedpos = predicted_position;

	float DeltaZ = (predictedpos) - (vecorigin.z); // position_z - last_position
	float flFraction = 1.f;
	if (DeltaZ < 0.0)
	{
		//float v7 = 0.f;
		float v10 = (negative_sv_gravity * 2.f * DeltaZ) + (vecvelocity.z * vecvelocity.z);
		float v11 = 0.f;
		float v12 = 0.f;
		if (v10 >= 0.0)
		{
			v11 = (-vecvelocity.z - std::sqrtf(v10)) / negative_sv_gravity;
			v12 = 0.f;
			if (v11 >= 0.0)
				v12 = fminf(TICK_INTERVAL, v11);// globals + 13 -> interval_per_tick
			//float v13 = v12;
			//v7 = (float)(v12 * negative_sv_gravity) + vecvelocity.z;
			flFraction = (float)(v12 / TICK_INTERVAL); //+ *(float*)(MoveData + 0xDC); MoveData + 0xDC - always 0
		}


		L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("predictedpos.z: ") << predicted_position 
		<< (" delta_z: ") << DeltaZ 
		<< (" v10: ") << v10 << (" v11: ") << v11 << (" v12: ") << v12;
	}


	return flFraction;
}

static float GetFraction()
{
	static float flSavedFract = 0.f;

	if (g_Prediction->Check())
		return flSavedFract;

	//GameTrace_t trace;
	//TraceFilter_t filter{};
	//filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);

	//Vector_t vStartPos;
	//Vector_t vEndPos;

	//Vector_t vStartVelocity = g_Prediction->GetPredictionData()->m_vVelocityBackup;
	//vStartPos = g_Prediction->GetPredictionData()->m_vPreVecOrigin;
	//vEndPos = g_Prediction->GetPredictionData()->m_vPreVecOrigin;

	//g_customprediction->Reset();
	//g_customprediction->bounds_bbox = SDK::LocalPawn->GetMovementServices()->MovementBounds;

	////1
	//g_customprediction->SetCmd(SDK::Cmd);
	//g_customprediction->AirMoveCust(vEndPos, vStartVelocity);
 //
	////2
	////AddGravity(vStartVelocity);
	////g_customprediction->StartGravity(vStartVelocity);
	////VectorMA(vStartPos, TICK_INTERVAL, vStartVelocity, vEndPos, g_Prediction->GetPredictionData()->m_flAccumulatedJumpError);

	//vEndPos.z -= 2.f;

	//Ray_t ray;
	//BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();
	//static BBox_t traceBBox{};
	//traceBBox.m_vMin = bounds->m_vMin;
	//traceBBox.m_vMax = bounds->m_vMax;
	//ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);
	//I::GameTraceManager->TraceShape(&ray, vStartPos, vEndPos, &filter, &trace);
	//vEndPos = trace.vecEnd;
	//vEndPos.z += DIST_EPSILON;

	Vector_t vEndPos = g_Prediction->GetPredictionData()->m_vPostVecOrigin; 

	flSavedFract = ((FractionFromModernJump(vEndPos.z)) + 131072.0f) - 131072.0f;

	AdjustFraction(flSavedFract);
	//flSavedFract = g_Prediction->GetPredictionData()->modern_jump;



	return flSavedFract;
}

bool ShouldQuit(CUserCmd* pCmd)
{
	static int saved_ncommandnumber = 0;
	static bool was_on_ladder = false;

	const int32_t nPreMoveType = g_Prediction->GetPredictionData()->m_nPreMoveType;
	const int32_t nPostMoveType = g_Prediction->GetPredictionData()->m_nPostMoveType;

	if (g_Prediction->GetPostFlags() & FL_ONGROUND || g_Prediction->GetPreFlags() & FL_ONGROUND)
	{
		saved_ncommandnumber = 0;
		was_on_ladder = false;
		return false;
	}

	if(nPreMoveType == MOVETYPE_NOCLIP)
		return true;

	if (nPreMoveType == MOVETYPE_NOCLIP || nPreMoveType == MOVETYPE_LADDER || nPostMoveType == MOVETYPE_LADDER || SDK::LocalPawn->GetWaterLevel() >= WL_WAIST)
	{
		was_on_ladder = true;
		return true;
	}

	if (was_on_ladder)
	{
		saved_ncommandnumber = pCmd->m_nCommandNumber;
		was_on_ladder = false;
	}

	if (pCmd->m_nCommandNumber - saved_ncommandnumber >= 0 && pCmd->m_nCommandNumber - saved_ncommandnumber <= 4)
	{ 
		return true;
	}

	return false;

}


void MOVEMENT::OnPreMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd)
{
	SavedViewangle = Input->GetViewAngles();

	FireMan(pCmd, pBaseCmd);
	EdgeBug(pCmd, pBaseCmd);
}

void MOVEMENT::OnMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd)
{
	LadderJump(pCmd, pBaseCmd);

	if (ShouldQuit(pCmd))
		return;

	EdgeJump(pCmd);

	if (SDK::Cmd->nButtons.nValue & IN_JUMP)
	{
		IsValidGround(TraceMovement);

		bool bIsValidGround = !EdgeBug_data.Ticks_Left && TraceMovement.vecNormal.z > 0.7f && TraceMovement.flFraction > 0.f && TraceMovement.flFraction < 1.f;

		JumpBug(pCmd, bIsValidGround);
		BunnyHop(pCmd, bIsValidGround);

	}

	MiniJump(pCmd);
}

void MOVEMENT::BunnyHop(CUserCmd* pCmd, bool isValidGround)
{
	if (!Config::Movement::bAutoBhop || CONVAR::sv_autobunnyhopping->value.i1 || m_fireman_data.detected)
		return;

	if (pCmd->nButtons.nValue & IN_JUMP)
	{
		if (g_Prediction->GetPreFlags() & FL_ONGROUND)
			return;

		if (g_Prediction->GetPostFlags() & FL_ONGROUND || isValidGround)
		{
			L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("trace: ") << TraceMovement.flFraction
				<< CS_XOR(" predicted pos: ") << SDK::LocalPawn->GetSceneOrigin().z << CS_XOR(" trace endpos ") << TraceMovement.vecEnd.z;

			if (TraceMovement.flFraction > 0.015625f && TraceMovement.flFraction < 0.96875f)
			{
				GetCL_Bypass()->AddProcessSubTick(IN_JUMP, true, TraceMovement.flFraction);
			}
			else if (TraceMovement.flFraction <= 0.015625f)
			{
				pCmd->nButtons.SetButtonState(IN_JUMP, CInButtonState::EButtonState::IN_BUTTON_DOWN);
			}
			else
			{
				GetCL_Bypass()->AddProcessSubTick(IN_JUMP, true, 1.f);
			}
		}
		else
		{
			pCmd->nButtons.SetButtonState(IN_JUMP, CInButtonState::EButtonState::IN_BUTTON_UP);
		}
	}
}

void MOVEMENT::JumpBug(CUserCmd* pCmd, bool isValidGround)
{
	if (!Config::Movement::bJumpBug || !IPT::IsKeyDown(Config::Movement::kJumpBug)) {
		Detection[1] = false;
		return;
	}

	bool should_jump = false;

	if (pCmd->nButtons.nValue & IN_JUMP)
	{
		if (g_Prediction->GetPostFlags() & FL_ONGROUND || isValidGround)
		{
			if(TraceMovement.flFraction > 0.015625f && TraceMovement.flFraction < 0.96875f)
			{
				//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("JB FROM TRACE");

				GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_DUCK, false, TraceMovement.flFraction);
			}
			else if(TraceMovement.flFraction >= 0.96875f)
			{
				//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("JB 1.f fraction");

				GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_DUCK, false, 1.f);
			}
			else
			{
				//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("JB FLT_TRUE_MIN fraction");

				GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_DUCK, false, 0.f);
			}

			should_jump = true;
		}
	}

	Detection[1] = should_jump ? true : false;
}

void MOVEMENT::EdgeJump(CUserCmd* pCmd)
{
	static int saved_lj_tick = 0;

	if (!Config::Movement::bEdgeJump || !IPT::IsKeyDown(Config::Movement::kEdgeJump)) {
		Detection[0] = false;
		saved_lj_tick = 0;
		return;
	}

	bool should_jump = false;
	bool should_setfraction = false;

	if (!(g_Prediction->GetPostFlags() & FL_ONGROUND) && (g_Prediction->GetPreFlags() & FL_ONGROUND))
	{
		//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("Set jump fr EJ");
		//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("velo: ") << SDK::LocalPawn->GetVecVelocity().z;

		if (!(g_Prediction->GetPostFlags() & FL_ONGROUND) && (g_Prediction->GetPreFlags() & FL_ONGROUND))
			saved_lj_tick = pCmd->m_nCommandNumber;

		if (!(pCmd->nButtons.nValue & IN_JUMP))
		{
			GetCL_Bypass()->AddProcessSubTick(IN_JUMP, true, 0.0f);
			GetCL_Bypass()->AddProcessSubTick(IN_JUMP, false, 0.0f);

		}

		should_jump = true;
	}
	else if ((pCmd->nButtons.nValue & IN_JUMP) && Config::Movement::bLongJump)
	{
		if (g_Prediction->GetPostFlags() & FL_ONGROUND && TraceMovement.flFraction > 0.015625f && TraceMovement.flFraction < 0.96875f)
			saved_lj_tick = pCmd->m_nCommandNumber;

		should_setfraction = g_Prediction->GetPostFlags() & FL_ONGROUND;
	}

	if (Config::Movement::bLongJump && pCmd->m_nCommandNumber - saved_lj_tick <= 2 && pCmd->m_nCommandNumber - saved_lj_tick >= 0)
	{
		float tracefraction = should_setfraction ? TraceMovement.flFraction - TICK_INTERVAL : 0.f;

		GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, tracefraction);

		should_jump = true;
	}


	Detection[0] = should_jump ? true : false;
}

void MOVEMENT::MiniJump(CUserCmd* pCmd)
{
	if (!Config::Movement::bMiniJump || !IPT::IsKeyDown(Config::Movement::kMiniJump))
	{
		Detection[2] = false;
		return;
	}

	bool should_jump = false;

	if (!(g_Prediction->GetPostFlags() & FL_ONGROUND) && (g_Prediction->GetPreFlags() & FL_ONGROUND))	//for edge jumps
	{

		//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("Set duck");

		if (!(pCmd->nButtons.nValue & IN_JUMP))
		{
			GetCL_Bypass()->AddProcessSubTick(IN_JUMP, true, 0.0f);
			GetCL_Bypass()->AddProcessSubTick(IN_JUMP, false, 0.0f);

			GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, 0.f);
			GetCL_Bypass()->AddProcessSubTick(IN_DUCK, false, 0.01f);
		}
		/*else 
		{
			GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, TraceMovement.flFraction);
		}*/

		should_jump = true;
	}
	else if (pCmd->nButtons.nValue & IN_JUMP && g_Prediction->GetPostFlags() & FL_ONGROUND)		//for bhop
	{
		GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, TraceMovement.flFraction);
		should_jump = true;
	}

	Detection[2] = should_jump;
}

void MOVEMENT::LadderJump(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd)
{
	static int saved_nCommandnumber;
	static bool found_edjeladderjump = false;

	if (g_Prediction->m_nLastSequenceProcessed == pCmd->m_nCommandNumber && !found_edjeladderjump)
		return;

	if (!Config::Movement::bEdgeJump || !IPT::IsKeyDown(Config::Movement::kEdgeJump))
	{
		Detection[3] = false;
		found_edjeladderjump = false;
		return;
	}

	bool should_jump = false;

	if (Config::Movement::bEdgeJumpLadder)
	{
		if(!found_edjeladderjump)
		{
			const int pre = g_Prediction->GetPredictionData()->m_nPreMoveType;
			if (pre == MOVETYPE_LADDER)
			{
				g_Prediction->StartPrediction(pCmd, true);
				g_Prediction->FinishPrediction(pCmd, true);

				const int post = SDK::LocalPawn->GetMoveType();

				if (pre == MOVETYPE_LADDER && post != MOVETYPE_LADDER)
				{
					saved_nCommandnumber = pCmd->m_nCommandNumber;
					found_edjeladderjump = true;
				}

			}
		}

		if (pCmd->m_nCommandNumber - saved_nCommandnumber > 1 && pCmd->m_nCommandNumber - saved_nCommandnumber < 15)
		{
			should_jump = true;

			pBaseCmd->set_forwardmove(0.f);
			pBaseCmd->set_leftmove(0.f);

			pCmd->nButtons.SetButtonState(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT, CInButtonState::EButtonState::IN_BUTTON_UP);

			pCmd->nButtons.SetButtonState(IN_DUCK, CInButtonState::EButtonState::IN_BUTTON_DOWN);

			pBaseCmd->mutable_buttons_pb()->set_buttonstate1(pCmd->nButtons.nValue);
			pBaseCmd->mutable_buttons_pb()->set_buttonstate2(pCmd->nButtons.nValueChanged);
			pBaseCmd->mutable_buttons_pb()->set_buttonstate3(pCmd->nButtons.nValueScroll);

			GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, 0.f);
		}
		else if (pCmd->m_nCommandNumber - saved_nCommandnumber >= 0 && pCmd->m_nCommandNumber - saved_nCommandnumber <= 1)
		{
			should_jump = true;

			pBaseCmd->set_forwardmove(0.f);
			pBaseCmd->set_leftmove(0.f);

			pCmd->nButtons.SetButtonState(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT, CInButtonState::EButtonState::IN_BUTTON_UP);

			pCmd->nButtons.SetButtonState(IN_JUMP, CInButtonState::EButtonState::IN_BUTTON_DOWN);

			pBaseCmd->mutable_buttons_pb()->set_buttonstate1(pCmd->nButtons.nValue);
			pBaseCmd->mutable_buttons_pb()->set_buttonstate2(pCmd->nButtons.nValueChanged);
			pBaseCmd->mutable_buttons_pb()->set_buttonstate3(pCmd->nButtons.nValueScroll);

			GetCL_Bypass()->AddProcessSubTick(IN_JUMP, true, 0.f);
		}

	}

	Detection[3] = should_jump;
}

void fix_cmd_buttons(bool should_correct)
{
	if (!(g_Prediction->GetPostFlags() & FL_ONGROUND) && !(g_Prediction->GetPreFlags() & FL_ONGROUND) && should_correct)		//mega ultra duper fix
		return;

	if (SDK::Cmd->cmd.mutable_base()->forwardmove() > 0.0f)
	{
		SDK::Cmd->nButtons.nValue |= IN_FORWARD;
		SDK::Cmd->nButtons.nValueChanged &= ~IN_FORWARD;
		SDK::Cmd->nButtons.nValueScroll &= ~IN_FORWARD;
	}
	else if (SDK::Cmd->cmd.mutable_base()->forwardmove() < 0.0f)
	{
		SDK::Cmd->nButtons.nValue |= IN_BACK;
		SDK::Cmd->nButtons.nValueChanged &= ~IN_BACK;
		SDK::Cmd->nButtons.nValueScroll &= ~IN_BACK;
	}

	if (SDK::Cmd->cmd.mutable_base()->leftmove() > 0.0f)
	{
		SDK::Cmd->nButtons.nValue |= IN_MOVERIGHT;
		SDK::Cmd->nButtons.nValueChanged &= ~IN_MOVERIGHT;
		SDK::Cmd->nButtons.nValueScroll &= ~IN_MOVERIGHT;
	}
	else if (SDK::Cmd->cmd.mutable_base()->leftmove() < 0.0f)
	{
		SDK::Cmd->nButtons.nValue |= IN_MOVELEFT;
		SDK::Cmd->nButtons.nValueChanged &= ~IN_MOVELEFT;
		SDK::Cmd->nButtons.nValueScroll &= ~IN_MOVELEFT;
	}
}

void MOVEMENT::MovementCorrection(CBaseUserCmdPB* pUserCmd, const QAngle_t& angDesiredViewPoint, QAngle_t& angSavedViewangle, bool should_correct)
{
	if (pUserCmd == nullptr)
		return;

	Vector_t vecForward, vecRight, vecUp;
	Math::AngleVectors(angSavedViewangle, &vecForward, &vecRight, &vecUp);

	Vector_t forward_2d = Vector_t(vecForward.x, vecForward.y, 0.0f);
	Vector_t right_2d = Vector_t(vecRight.x, vecRight.y, 0.0f);

	vecUp.z = 0.0f;
	vecUp.NormalizeInPlace();

	if (forward_2d.Length2D() < 0.001f) {
		float yaw = angSavedViewangle.y;
		float rad = Math::Deg2Rad(yaw);
		forward_2d.x = cos(rad);
		forward_2d.y = sin(rad);
		forward_2d.z = 0.0f;

		right_2d.x = -sin(rad);
		right_2d.y = cos(rad);
		right_2d.z = 0.0f;
	}

	forward_2d.NormalizeInPlace();
	right_2d.NormalizeInPlace();

	Vector_t vecOldForward, vecOldRight, vecOldUp;
	Math::AngleVectors(angDesiredViewPoint, &vecOldForward, &vecOldRight, &vecOldUp);

	Vector_t old_forward_2d = Vector_t(vecOldForward.x, vecOldForward.y, 0.0f);
	Vector_t old_right_2d = Vector_t(vecOldRight.x, vecOldRight.y, 0.0f);

	vecOldUp.z = 0.0f;
	vecOldUp.NormalizeInPlace();

	if (old_forward_2d.Length2D() < 0.001f) {
		float yaw = angDesiredViewPoint.y;
		float rad = Math::Deg2Rad(yaw);
		old_forward_2d.x = cos(rad);
		old_forward_2d.y = sin(rad);
		old_forward_2d.z = 0.0f;

		old_right_2d.x = -sin(rad);
		old_right_2d.y = cos(rad);
		old_right_2d.z = 0.0f;
	}

	old_forward_2d.NormalizeInPlace();
	old_right_2d.NormalizeInPlace();

	const Vector_t vecScaledForward = forward_2d * SDK::Cmd->cmd.mutable_base()->forwardmove();
	const Vector_t vecScaledRight = right_2d * SDK::Cmd->cmd.mutable_base()->leftmove();
	const Vector_t vecScaledUp = vecUp * SDK::Cmd->cmd.mutable_base()->upmove();

	float flFixedForwardMove = old_forward_2d.DotProduct(vecScaledRight) + old_forward_2d.DotProduct(vecScaledForward) + vecOldUp.DotProduct(vecScaledUp);
	float flFixedSideMove = old_right_2d.DotProduct(vecScaledRight) + old_right_2d.DotProduct(vecScaledForward) + vecOldUp.DotProduct(vecScaledUp);
	float flFixedUpMove = SDK::Cmd->cmd.mutable_base()->upmove();

	SDK::Cmd->cmd.mutable_base()->set_forwardmove(std::clamp(flFixedForwardMove, -1.0f, 1.0f));
	SDK::Cmd->cmd.mutable_base()->set_leftmove(std::clamp(flFixedSideMove, -1.0f, 1.0f));
	SDK::Cmd->cmd.mutable_base()->set_upmove(std::clamp(flFixedUpMove, -1.0f, 1.0f));

	fix_cmd_buttons(should_correct);
}

void MOVEMENT::FixMovement(CUserCmd* cmd, const QAngle_t& angle)
{
	Vector_t move;
	QAngle_t move_angle, dir;

	float delta, len;
	if (!(SDK::LocalPawn->GetFlags() & FL_ONGROUND) && cmd->cmd.mutable_base()->viewangles().z() != 0 && cmd->nButtons.nValue & IN_ATTACK)
		cmd->cmd.mutable_base()->set_leftmove(0.f);

	move = { cmd->cmd.mutable_base()->forwardmove(), cmd->cmd.mutable_base()->leftmove(), 0 };

	len = move.NormalizeMovement();

	if (!len)
		return;

	Math::VectorAngles(move, move_angle);

	delta = (SavedViewangle.y - angle.y);

	move_angle.y += delta;

	Math::AngleVectors(move_angle, &dir);

	dir *= len;

	if (g_Prediction->GetPredictionData()->m_nPreMoveType == MOVETYPE_LADDER)
	{
		if (cmd->cmd.mutable_base()->viewangles().x() >= 45 && angle.x < 45 && std::abs(delta) <= 65)
			dir.x = -dir.x;

		cmd->cmd.mutable_base()->set_forwardmove(dir.x);
		cmd->cmd.mutable_base()->set_leftmove(dir.y);

		if (cmd->cmd.mutable_base()->forwardmove() > 0.44f)
			cmd->nButtons.nValue |= IN_FORWARD;

		else if (cmd->cmd.mutable_base()->forwardmove() < -0.44f)
			cmd->nButtons.nValue |= IN_BACK;

		if (cmd->cmd.mutable_base()->leftmove() > 0.44f)
			cmd->nButtons.nValue |= IN_MOVERIGHT;

		else if (cmd->cmd.mutable_base()->leftmove() < -0.44f)
			cmd->nButtons.nValue |= IN_MOVELEFT;
	}
	else
	{
		if (cmd->cmd.mutable_base()->viewangles().x() < -90 || cmd->cmd.mutable_base()->viewangles().x() > 90)
			dir.x = -dir.x;

		cmd->cmd.mutable_base()->set_forwardmove(dir.x);
		cmd->cmd.mutable_base()->set_leftmove(dir.y);
	}

	float forwardmove = std::clamp(cmd->cmd.mutable_base()->forwardmove(), -1.f, 1.f);
	float sidemove = std::clamp(cmd->cmd.mutable_base()->leftmove(), -1.f, 1.f);
	float upmove = std::clamp(cmd->cmd.mutable_base()->upmove(), -1.f, 1.f);

	cmd->cmd.mutable_base()->set_forwardmove(forwardmove);
	cmd->cmd.mutable_base()->set_leftmove(sidemove);
	cmd->cmd.mutable_base()->set_upmove(upmove);
}

bool CheckEdgeBug(float previos_z_vel, float current_z_vel)
{
	if (previos_z_vel < current_z_vel && !Config::Movement::bDetectEdgeBugOnlyVelocity)		//problems with surfs
		return true;
	else if (current_z_vel == -6.21875f)
		return true;

	return false;
}

void MOVEMENT::EdgeBug(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd)
{

	if (g_Prediction->Check() && !EdgeBug_data.Ticks_Left)
		return;


	if (!Config::Movement::bEdgeBug || !IPT::IsKeyDown(Config::Movement::kEdgeBug))
	{
		EdgeBug_data.Reset();
		return;
	}

	if (!SDK::LocalPawn || !SDK::LocalPawn->IsAlive() ||
		g_Prediction->GetPredictionData()->m_vVelocityBackup.z >= 0.f || g_Prediction->GetPostFlags() & FL_ONGROUND || g_Prediction->GetPreFlags() & FL_ONGROUND
		|| SDK::LocalPawn->GetMoveType() == MOVETYPE_LADDER || m_fireman_data.detected)
	{
		EdgeBug_data.Reset();
		return;
	}

	//we found eb but we in 1 of some frames recheck eb
	//if (EdgeBug_data.Ticks_Left && !EdgeBug_data.Strafing && EdgeBug_data.iLastCommandNumber != pCmd->m_nCommandNumber && SavedViewangle != EdgeBug_data.SavedViewang)
	//{
	//	EdgeBug_data.Reset();
	//	//return;
	//}

	if (!EdgeBug_data.Ticks_Left)
	{
		const float m_yaw = CONVAR::m_yaw->value.fl;
		const float sensitivity = CONVAR::sensitivity->value.fl;

		int ticklimit = Config::Movement::iEdgeBugTicks;

		float yawdelta = std::clamp(pBaseCmd->mousedx() * m_yaw * sensitivity * -1.f, -30.f, 30.f);

		int pred_rounds = (Config::Movement::ExtendedEdgeBugPaths && Config::Movement::EdgeBugPaths > 0 && yawdelta != 0.f) ? 4 : 2;
		float originalfmove = pBaseCmd->forwardmove();
		float originalsmove = pBaseCmd->leftmove();
		QAngle_t originalangles = SDK::Input->GetViewAngles();
		EdgeBug_data.SavedViewang = originalangles;
		EdgeBug_data.StartingYaw = originalangles.y;

		EdgeBug_data.EdgeBugPath.clear();
		EdgeBug_data.EdgeBugPos = { 0.f, 0.f, 0.f };
		EdgeBug_data.EdgeBugPath.push_back(SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin());

		for (int rounds = 1; rounds <= pred_rounds; rounds++)
		{
			CUserCmd* CustomCmd = new CUserCmd(*pCmd);
			//edgebug with locked movement

			if (rounds <= 2)
			{
				EdgeBug_data.EdgeBugPath.clear();

				CustomCmd->nButtons.SetButtonState(IN_ATTACK | IN_ATTACK2 | IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT, CInButtonState::EButtonState::IN_BUTTON_UP);

				if (rounds == 1) {
					CustomCmd->nButtons.SetButtonState(IN_DUCK, CInButtonState::EButtonState::IN_BUTTON_UP_DOWN);
				}

				else if (rounds == 2) {
					CustomCmd->nButtons.SetButtonState(IN_DUCK, CInButtonState::EButtonState::IN_BUTTON_UP);
				}

				float y_test = 0.f;

				for (int ticks = 1; ticks <= ticklimit; ticks++)
				{

					float previos_z_vel = SDK::LocalPawn->GetAbsVelocity().z;

					EdgeBug_data.EdgeBugPath.push_back(SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin());

					CustomCmd->cmd.mutable_base()->mutable_viewangles()->set_y(y_test);

					g_Prediction->StartPrediction(CustomCmd, true);
					g_Prediction->FinishPrediction(CustomCmd, true);

					if (SDK::LocalPawn->GetFlags() & FL_ONGROUND || SDK::LocalPawn->GetMoveType() == MOVETYPE_LADDER)
						break;

					if (ticks == 1)
						EdgeBug_data.FirstTickVecOrigin = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();

					if (CheckEdgeBug(previos_z_vel, SDK::LocalPawn->GetAbsVelocity().z))
					{
						//L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << " Velocity: " << SDK::LocalPawn->GetAbsVelocity().z;

						EdgeBug_data.FoundEdgeBug = true;
						EdgeBug_data.Strafing = false;
						EdgeBug_data.Crouched = CustomCmd->nButtons.nValue & IN_DUCK ? true : false;

						EdgeBug_data.Ticks_Left = ticks;
						EdgeBug_data.EbLength = ticks;
						EdgeBug_data.EdgebugTick = pCmd->m_nCommandNumber + ticks;
						EdgeBug_data.Forwardmove = originalfmove;
						EdgeBug_data.SavedCmdCommandNumber_LOCK = pCmd->m_nCommandNumber;
						EdgeBug_data.Sidemove = originalsmove;

						EdgeBug_data.EdgeBugPos = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();
						break;
					}
				}
			}
			else if (rounds > 2)	//"advanced" edge duh
			{
				if (yawdelta == 0.f)
					break;

				float max_delta = yawdelta;

				for (yawdelta = max_delta / Config::Movement::EdgeBugPaths; std::fabs(yawdelta) <= std::fabs(max_delta); yawdelta += max_delta / Config::Movement::EdgeBugPaths)
				{

					EdgeBug_data.EdgeBugPath.clear();

					if (rounds == 3) {
						CustomCmd->nButtons.SetButtonState(IN_DUCK, CInButtonState::EButtonState::IN_BUTTON_UP_DOWN);
					}
					else if (rounds == 4) {
						CustomCmd->nButtons.SetButtonState(IN_DUCK, CInButtonState::EButtonState::IN_BUTTON_UP);
					}

					CustomCmd->cmd.mutable_base()->mutable_viewangles()->set_y(EdgeBug_data.StartingYaw);
					CustomCmd->cmd.mutable_base()->set_forwardmove(originalfmove);
					CustomCmd->cmd.mutable_base()->set_leftmove(originalsmove);

					for (int ticks = 1; ticks <= ticklimit; ticks++)
					{
						float previos_z_vel = SDK::LocalPawn->GetAbsVelocity().z;

						CustomCmd->cmd.mutable_base()->mutable_viewangles()->set_y(Math::NormalizeYaw(originalangles.y + (yawdelta * ticks)));

						if (std::fabs(CustomCmd->cmd.mutable_base()->mutable_viewangles()->y() - EdgeBug_data.StartingYaw) > Config::Movement::EdgeBugAngle)
							break;

						EdgeBug_data.EdgeBugPath.push_back(SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin());

						g_Prediction->StartPrediction(CustomCmd, true);
						g_Prediction->FinishPrediction(CustomCmd, true);

						if (SDK::LocalPawn->GetFlags() & FL_ONGROUND || SDK::LocalPawn->GetMoveType() == MOVETYPE_LADDER)
							break;

						if (CheckEdgeBug(previos_z_vel, SDK::LocalPawn->GetAbsVelocity().z))
						{
							L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << " Velocity: " << SDK::LocalPawn->GetAbsVelocity().z;

							EdgeBug_data.FoundEdgeBug = true;
							EdgeBug_data.Strafing = true;
							EdgeBug_data.YawDelta = yawdelta;
							EdgeBug_data.Crouched = CustomCmd->nButtons.nValue & IN_DUCK ? true : false;
							EdgeBug_data.SavedCmdCommandNumber_LOCK = pCmd->m_nCommandNumber;
							EdgeBug_data.Ticks_Left = ticks;
							EdgeBug_data.EbLength = ticks;
							EdgeBug_data.EdgebugTick = pCmd->m_nCommandNumber + ticks;
							EdgeBug_data.Forwardmove = originalfmove;
							EdgeBug_data.Sidemove = originalsmove;

							EdgeBug_data.EdgeBugPos = SDK::LocalPawn->GetGameSceneNode()->GetVecOrigin();

							break;
						}
					}

					if (EdgeBug_data.Ticks_Left)
						break;

					g_Prediction->RestoreEntity();
				}
			}

			g_Prediction->RestoreEntity();
			delete CustomCmd;

			if (EdgeBug_data.Ticks_Left)
				break;
		}
	}

	if (EdgeBug_data.Ticks_Left)
	{
		if (EdgeBug_data.Crouched)
		{
			pCmd->nButtons.nValue |= IN_DUCK;
			pCmd->nButtons.nValueChanged |= IN_DUCK;
			pCmd->nButtons.nValueScroll |= IN_DUCK;

			GetCL_Bypass()->AddProcessSubTick(IN_DUCK, true, 0.f);
		}
		else
		{
			pCmd->nButtons.nValue &= ~IN_DUCK;
			pCmd->nButtons.nValueChanged &= ~IN_DUCK;
			pCmd->nButtons.nValueScroll &= ~IN_DUCK;

			GetCL_Bypass()->AddProcessSubTick(IN_DUCK, false, 0.f);
		}

		if (EdgeBug_data.Strafing) {

			pCmd->nButtons.SetButtonState(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT, CInButtonState::EButtonState::IN_BUTTON_UP);

			if (EdgeBug_data.Forwardmove > 0.f)
			{
				pCmd->nButtons.SetButtonState(IN_FORWARD, CInButtonState::EButtonState::IN_BUTTON_DOWN);

				GetCL_Bypass()->AddProcessSubTick(IN_FORWARD, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_FORWARD, false, 0.f);
			}
			else if (EdgeBug_data.Forwardmove < 0.f)
			{
				pCmd->nButtons.SetButtonState(IN_BACK, CInButtonState::EButtonState::IN_BUTTON_DOWN);

				GetCL_Bypass()->AddProcessSubTick(IN_BACK, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_BACK, false, 0.f);
			}
			else if (EdgeBug_data.Forwardmove == 0.f)
			{
				GetCL_Bypass()->AddProcessSubTick(IN_FORWARD, false, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_BACK, false, 0.f);
			}

			if (EdgeBug_data.Sidemove > 0.f)
			{
				pCmd->nButtons.SetButtonState(IN_MOVERIGHT, CInButtonState::EButtonState::IN_BUTTON_DOWN);

				GetCL_Bypass()->AddProcessSubTick(IN_MOVERIGHT, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_MOVERIGHT, false, 0.f);
			}
			else if (EdgeBug_data.Sidemove < 0.f)
			{
				pCmd->nButtons.SetButtonState(IN_MOVELEFT, CInButtonState::EButtonState::IN_BUTTON_DOWN);

				GetCL_Bypass()->AddProcessSubTick(IN_MOVELEFT, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_MOVELEFT, false, 0.f);
			}
			else if (EdgeBug_data.Sidemove == 0.f)
			{
				GetCL_Bypass()->AddProcessSubTick(IN_MOVERIGHT, false, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_MOVELEFT, false, 0.f);
			}

			float angle = Math::NormalizeYaw(EdgeBug_data.StartingYaw + (EdgeBug_data.YawDelta * (EdgeBug_data.EbLength - (EdgeBug_data.Ticks_Left - 1))));
			QAngle_t viewangle = EdgeBug_data.SavedViewang;
			viewangle.y = angle;

			GetCL_Bypass()->SetViewAngles(&viewangle, SDK::Input, pCmd, true, false);

			pBaseCmd->set_forwardmove(EdgeBug_data.Forwardmove);
			pBaseCmd->set_leftmove(EdgeBug_data.Sidemove);
		}
		else {
			
			if(Config::Movement::bLockCameraEdgeBug)
			{
				GetCL_Bypass()->SetViewAngles(&EdgeBug_data.SavedViewang, SDK::Input, pCmd, true, false);
			}

			pBaseCmd->set_forwardmove(0.f);
			pBaseCmd->set_leftmove(0.f);

			if(EdgeBug_data.SavedCmdCommandNumber_LOCK - pCmd->m_nCommandNumber == 0)
			{
				pBaseCmd->set_forwardmove(EdgeBug_data.Forwardmove);
				pBaseCmd->set_leftmove(EdgeBug_data.Sidemove);
				GetCL_Bypass()->AddProcessAnalogSubTick(-EdgeBug_data.Forwardmove, -EdgeBug_data.Sidemove, 0.f, 0.f, 0.f);
			}

			pCmd->nButtons.SetButtonState(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT, CInButtonState::EButtonState::IN_BUTTON_UP);
		}

		pBaseCmd->mutable_buttons_pb()->set_buttonstate1(pCmd->nButtons.nValue);
		pBaseCmd->mutable_buttons_pb()->set_buttonstate2(pCmd->nButtons.nValueChanged);
		pBaseCmd->mutable_buttons_pb()->set_buttonstate3(pCmd->nButtons.nValueScroll);

		EdgeBug_data.Ticks_Left = EdgeBug_data.EdgebugTick - pCmd->m_nCommandNumber;
	}
	else
	{
		EdgeBug_data.Reset();
	}
}

void MOVEMENT::VisualiseEdgeBug()
{
	if (!Config::Movement::bDrawEdgebugPaths || EdgeBug_data.EdgeBugPath.empty() || !EdgeBug_data.Ticks_Left)
		return;

	for (int i = 0; i < EdgeBug_data.EdgeBugPath.size() - 1; i++) {
		ImVec2 cur;
		ImVec2 next;
		if (Render.WorldToScreen(EdgeBug_data.EdgeBugPath.at(i), &cur) && Render.WorldToScreen(EdgeBug_data.EdgeBugPath.at(i + 1), &next)) {
			Render.DrawLine(cur.x, cur.y, next.x, next.y, Color_t(Config::Movement::cEdgeBugPathColor[0], Config::Movement::cEdgeBugPathColor[1], Config::Movement::cEdgeBugPathColor[2]));
		}
	}

	ImVec2 endpoints[4];
	if (Render.WorldToScreen(Vector_t{ EdgeBug_data.EdgeBugPos.x - 16.f, EdgeBug_data.EdgeBugPos.y - 16.f, EdgeBug_data.EdgeBugPos.z }, &endpoints[0]) &&
		Render.WorldToScreen(Vector_t{ EdgeBug_data.EdgeBugPos.x - 16.f, EdgeBug_data.EdgeBugPos.y + 16.f, EdgeBug_data.EdgeBugPos.z }, &endpoints[1]) &&
		Render.WorldToScreen(Vector_t{ EdgeBug_data.EdgeBugPos.x + 16.f, EdgeBug_data.EdgeBugPos.y - 16.f, EdgeBug_data.EdgeBugPos.z }, &endpoints[2]) &&
		Render.WorldToScreen(Vector_t{ EdgeBug_data.EdgeBugPos.x + 16.f, EdgeBug_data.EdgeBugPos.y + 16.f, EdgeBug_data.EdgeBugPos.z }, &endpoints[3]))
	{
		Render.DrawLine(endpoints[0].x, endpoints[0].y, endpoints[1].x, endpoints[1].y, Color_t(Config::Movement::cEdgeBugPathColor[0], Config::Movement::cEdgeBugPathColor[1], Config::Movement::cEdgeBugPathColor[2]));
		Render.DrawLine(endpoints[1].x, endpoints[1].y, endpoints[3].x, endpoints[3].y, Color_t(Config::Movement::cEdgeBugPathColor[0], Config::Movement::cEdgeBugPathColor[1], Config::Movement::cEdgeBugPathColor[2]));
		Render.DrawLine(endpoints[3].x, endpoints[3].y, endpoints[2].x, endpoints[2].y, Color_t(Config::Movement::cEdgeBugPathColor[0], Config::Movement::cEdgeBugPathColor[1], Config::Movement::cEdgeBugPathColor[2]));
		Render.DrawLine(endpoints[2].x, endpoints[2].y, endpoints[0].x, endpoints[0].y, Color_t(Config::Movement::cEdgeBugPathColor[0], Config::Movement::cEdgeBugPathColor[1], Config::Movement::cEdgeBugPathColor[2]));
	}
}

void MOVEMENT::FireMan_s::set_detected(float viewangle_yaw, int ticks_on_ladder, int max_ladder_ticks)
{
	if (ticks_on_ladder > max_ladder_ticks)
		return;

	this->detected = true;
	this->ladder_yaw = viewangle_yaw;
	// OnStartMoveTypeLadder() - "F3 0F 58 35 ? ? ? ? 75 1C E8 ? ? ? ?"
	this->ticks_on_ladder = SDK::Cmd->m_nCommandNumber + max_ladder_ticks;
}

bool MOVEMENT::FireMan_s::in_glide()
{
	if (!detected)
		return false;

	if ((SDK::LocalPawn->GetFlags() & FL_ONGROUND || SDK::LocalPawn->GetVecVelocity().z >= 0.f) && SDK::LocalPawn->GetMoveType() == MOVETYPE_LADDER)
		return false;

	if (SDK::Cmd->m_nCommandNumber > this->ticks_on_ladder)
		return false;

	return true;
}

bool MOVEMENT::FireMan_s::should_strip_jump()
{
	if (!detected)
		return false;

	if (SDK::Cmd->m_nCommandNumber > this->ticks_on_ladder)
		return false;

	return true;
}


struct get_wall_data
{
	bool touching = false;
	bool touching_ladder = false;
	bool prop = false;
	float wall_angle = 0.f;
	Vector_t normal_wall, wall_pos, end_pos;

	void reset()
	{
		this->touching = false;
		this->touching_ladder = false;
		this->prop = false;
		this->wall_angle = 0.f;
		this->wall_pos = { 0.f, 0.f, 0.f };
		this->normal_wall = { 0.f, 0.f, 0.f };
	}

	void FindWall(float dist = 0.04f)
	{
		GameTrace_t Trace{};

		TraceFilter_t filter{};
		filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, SDK::LocalPawn->GetPlayerSolidMask(), 11);

		Ray_t ray{};

		static BBox_t traceBBox{};
		BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

		traceBBox.m_vMin = bounds->m_vMin;
		traceBBox.m_vMax = bounds->m_vMax;

		const Vector_t dirs[] = {
				{ dist, 0.f, 0.f },
				{ -dist, 0.f, 0.f },
				{ 0.f, dist, 0.f },
				{ 0.f, -dist, 0.f }
		};

		Vector_t origin = g_Prediction->GetPredictionData()->m_vPreAbsOrigin;
		Vector_t end_pos = g_Prediction->GetPredictionData()->m_vPreAbsOrigin;

		ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);

		for (const auto& dir : dirs) {
			Vector_t src = origin - dir;
			Vector_t end = end_pos + dir;

			I::GameTraceManager->TraceShape(&ray, src, end, &filter, &Trace);

			if (Trace.flFraction < 1 && Trace.vecNormal.IsValid() && Trace.vecNormal.z >= -0.1f && Trace.vecNormal.z <= 0.1f)
			{
				this->touching = true;
				this->wall_angle = Math::Rad2Deg(std::atan2f(-Trace.vecNormal.y, -Trace.vecNormal.x));
				this->normal_wall = Trace.vecNormal;
				this->wall_pos = Trace.vecEnd;

				Vector_t angles = { (Trace.vecNormal.x) * -0.03125f, (Trace.vecNormal.y) * -0.03125f, 0.f };
				this->end_pos = this->wall_pos + angles;

				filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, 256, 11);		//ladder clip check
				I::GameTraceManager->TraceShape(&ray, src, end, &filter, &Trace);

				if (Trace.flFraction != 1.0f)	//if ( (*(_DWORD *)(pm + 0x28) & 0x100i64) == 0 ) "48 83 EC 28 F3 0F 10 82 ? ? ? ? 0F 2E 05 ? ? ? ? 7A 02 74 23"
				{
					this->touching_ladder = true;
					this->touching = false;
					this->wall_angle = Math::Rad2Deg(atan2f(-Trace.vecNormal.y, -Trace.vecNormal.x));
					this->normal_wall = Trace.vecNormal;
					this->wall_pos = Trace.vecEnd;
				}

				break;
			}
		}
	}

	get_wall_data FindLadder(float dist = 0.04f)
	{
		get_wall_data wall_data{};
		GameTrace_t Trace{};
		TraceFilter_t filter{};

		filter.InitPlayerMovementTraceFilter(SDK::LocalPawn, 256, 11);

		Ray_t ray{};

		static BBox_t traceBBox{};
		BBox_t* bounds = SDK::LocalPawn->GetMovementServices()->GetCollistionBounds();

		traceBBox.m_vMin = bounds->m_vMin;
		traceBBox.m_vMax = bounds->m_vMax;

		const Vector_t dirs[] = {
				{ dist, 0.f, 0.f },
				{ -dist, 0.f, 0.f },
				{ 0.f, dist, 0.f },
				{ 0.f, -dist, 0.f }
		};

		Vector_t origin = g_Prediction->GetPredictionData()->m_vPreAbsOrigin;
		Vector_t end_pos = g_Prediction->GetPredictionData()->m_vPreAbsOrigin;

		ray.Init(traceBBox.m_vMin, traceBBox.m_vMax);

		for (const auto& dir : dirs) {
			Vector_t src = origin - dir;
			Vector_t end = end_pos + dir;

			I::GameTraceManager->TraceShape(&ray, src, end, &filter, &Trace);

			if (Trace.flFraction < 1 && Trace.vecNormal.IsValid())
			{
				wall_data.touching_ladder = true;
				wall_data.touching = false;
				wall_data.wall_angle = Math::Rad2Deg(atan2f(-Trace.vecNormal.y, -Trace.vecNormal.x));
				wall_data.normal_wall = Trace.vecNormal;
				wall_data.wall_pos = Trace.vecEnd;

				return wall_data;
			}
		}

		return wall_data;
	}
} inline wall_data;

void MOVEMENT::FireMan(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd)
{
	if (g_Prediction->Check() && !m_fireman_data.detected)
		return;

	auto glide_down_ladder = [](CUserCmd* cmd, const float yaw, const bool simulating = false) {
		cmd->nButtons.nValue &= ~(IN_ATTACK | IN_ATTACK2 | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT);
		cmd->nButtons.nValueChanged &= ~(IN_ATTACK | IN_ATTACK2 | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT);
		cmd->nButtons.nValueScroll &= ~(IN_ATTACK | IN_ATTACK2 | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT);

		cmd->cmd.mutable_base()->set_forwardmove(1.f);
		cmd->nButtons.nValue |= (IN_FORWARD | IN_JUMP);
		cmd->nButtons.nValueChanged |= (IN_FORWARD | IN_JUMP);
		cmd->nButtons.nValueScroll |= (IN_FORWARD | IN_JUMP);

		cmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate1(cmd->nButtons.nValue);
		cmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate2(cmd->nButtons.nValueChanged);
		cmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate3(cmd->nButtons.nValueScroll);

		if (simulating)
		{
			cmd->cmd.mutable_base()->mutable_viewangles()->set_y(yaw);
		}
		else
		{
			const QAngle_t tmp_angles = QAngle_t(cmd->cmd.mutable_base()->viewangles().x(), yaw, 0.f);
			MovementCorrection(cmd->cmd.mutable_base(), tmp_angles, SavedViewangle, false);
		}
	};

	if (!Config::Movement::bFireMan || !IPT::IsKeyDown(Config::Movement::kFireManKey))
	{
		if (m_fireman_data.detected)
			m_fireman_data.set_undetected();
		return;
	}

	if (!m_fireman_data.detected)
	{
		if (!SDK::LocalPawn->IsAlive() || g_Prediction->GetPredictionData()->m_vVelocityBackup.z >= 0.f)
			return;

		if (SDK::LocalPawn->GetMoveType() != MOVETYPE_WALK)
			return;

		CUserCmd* cmd_s = new CUserCmd(*pCmd);

		auto ladder_data = wall_data.FindLadder(0.065f);
		if (!ladder_data.touching_ladder)
			return;

		g_Prediction->RestoreEntity();

		glide_down_ladder(cmd_s, ladder_data.wall_angle, true);

		const bool strip_jump_on_last_tick = Config::Movement::bFireManManualJump || !CONVAR::sv_autobunnyhopping->value.i1;
		const int max_ladder_ticks = ceil(0.2f / TICK_INTERVAL);      // cooldown time without "bounce" from ladder
		const int adjusted_ladder_ticks = max_ladder_ticks - strip_jump_on_last_tick; // just subtract the bool to make the adjustment

		for (int ticks_on_ladder = 1; ticks_on_ladder <= max_ladder_ticks; ticks_on_ladder++)
		{
			g_Prediction->StartPrediction(cmd_s, true);
			g_Prediction->FinishPrediction(cmd_s, true);
			if (SDK::LocalPawn->GetMoveType() != MOVETYPE_LADDER)
				break;

			if (SDK::LocalPawn->GetVecVelocity().z >= 0.f)
			{
				if (SDK::LocalPawn->GetFlags() & FL_ONGROUND)
				{
					m_fireman_data.set_detected(ladder_data.wall_angle, ticks_on_ladder, max_ladder_ticks);
					break;
				}
				else if (SDK::LocalPawn->GetVecVelocity().z > 0.f)
				{
					m_fireman_data.set_detected(ladder_data.wall_angle, ticks_on_ladder, max_ladder_ticks);
					break;
				}
			}
		}

		g_Prediction->RestoreEntity();
		delete cmd_s;
	}

	if (m_fireman_data.detected)
	{

		if (m_fireman_data.in_glide())
			return glide_down_ladder(pCmd, m_fireman_data.ladder_yaw);

		if (SDK::LocalPawn->GetMoveType() != MOVETYPE_LADDER && !m_fireman_data.in_jumping)
			return m_fireman_data.set_undetected();

		if (m_fireman_data.should_strip_jump())
		{
			pCmd->nButtons.nValue &= ~IN_JUMP;
			pCmd->nButtons.nValueChanged &= ~IN_JUMP;
			pCmd->nButtons.nValueScroll &= ~IN_JUMP;

			pBaseCmd->mutable_buttons_pb()->set_buttonstate1(pCmd->nButtons.nValue);
			pBaseCmd->mutable_buttons_pb()->set_buttonstate2(pCmd->nButtons.nValueChanged);
			pBaseCmd->mutable_buttons_pb()->set_buttonstate3(pCmd->nButtons.nValueScroll);
		}
		else
		{
			if (Config::Movement::bFireManManualJump)
			{
				if (pCmd->nButtons.nValue & IN_JUMP)
					return m_fireman_data.set_undetected();

				if (pCmd->nButtons.nValue & IN_FORWARD || pCmd->nButtons.nValue & IN_BACK ||
					pCmd->nButtons.nValue & IN_MOVELEFT || pCmd->nButtons.nValue & IN_MOVERIGHT)
					return m_fireman_data.set_undetected();
			}
			else
			{
				m_fireman_data.in_jumping = true;

				pCmd->nButtons.nValue |= IN_JUMP;
				pCmd->nButtons.nValueChanged |= IN_JUMP;
				pCmd->nButtons.nValueScroll |= IN_JUMP;

				pBaseCmd->mutable_buttons_pb()->set_buttonstate1(pCmd->nButtons.nValue);
				pBaseCmd->mutable_buttons_pb()->set_buttonstate2(pCmd->nButtons.nValueChanged);
				pBaseCmd->mutable_buttons_pb()->set_buttonstate3(pCmd->nButtons.nValueScroll);

				GetCL_Bypass()->AddProcessSubTick(IN_JUMP, true, 0.f);
				GetCL_Bypass()->AddProcessSubTick(IN_JUMP, false, 0.f);

				if (g_Prediction->GetPredictionData()->m_nPreMoveType != MOVETYPE_LADDER)
				{
					m_fireman_data.in_jumping = false;
					return m_fireman_data.set_undetected();
				}

				return;
			}
		}

		pBaseCmd->set_forwardmove(0.f);
		pBaseCmd->set_leftmove(0.f);
		pBaseCmd->set_mousedx(0.f);
		pBaseCmd->set_mousedy(0.f);
		pCmd->nButtons.nValue &= ~(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT);
		pCmd->nButtons.nValueChanged &= ~(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT);
		pCmd->nButtons.nValueScroll &= ~(IN_FORWARD | IN_BACK | IN_MOVERIGHT | IN_MOVELEFT);
		pBaseCmd->mutable_buttons_pb()->set_buttonstate1(pCmd->nButtons.nValue);
		pBaseCmd->mutable_buttons_pb()->set_buttonstate2(pCmd->nButtons.nValueChanged);
		pBaseCmd->mutable_buttons_pb()->set_buttonstate3(pCmd->nButtons.nValueScroll);
	}
}