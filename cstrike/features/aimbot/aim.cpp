#include "aim.h"

#include "../../utilities/notify.h"

// used: sdk entity
#include "../../sdk/entity.h"
#include "../../sdk/interfaces/cgameentitysystem.h"
#include "../../sdk/interfaces/iengineclient.h"
// used: cusercmd
#include "../../sdk/datatypes/usercmd.h"
// used: prediction
#include "../prediction/prediction.h"

// used: activation button
#include "../../utilities/inputsystem.h"

#include "../../sdk/interfaces/cgametracemanager.h"
#include "../../core/sdk.h"

#include "../../utilities/mathematica.h"
#include "../../sdk/entitycache/EntityCache.h"

// used: convars
#include "../../core/convars.h"
#include "../sdk/interfaces/ienginecvar.h"

using namespace F;

void LEGITBOT::OnMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn)
{
	AimBot(Input, pBaseCmd, pLocalPawn, pLocalController);
}

constexpr int HitboxToBoneIndex(int hitboxIndex)
{
	switch (hitboxIndex)
	{
	case HITBOX_HEAD: return HEAD;
	case HITBOX_NECK: return NECK;
	case HITBOX_CHEST: return SPINE;
	case HITBOX_PELVIS: return PELVIS;
	default: return -1;
	}
}

bool LEGITBOT::GetSettings(aimbot_settings& settings, std::vector<int>& hitboxes, int weapon_type)
{
	for (int i = 0; i < IM_ARRAYSIZE(weapon_groups); i++)
	{
		if (weapon_groups[i] == weapon_type)
		{
			settings = Config::Aimbot::Settings[i];

			for (int o = 0; o < IM_ARRAYSIZE(hitbox_groups); o++)
			{
				if (settings.hitboxes[o])
				{
					hitboxes.emplace_back(hitbox_groups[o]);
				}
			}
			return true;
		}
	}
	return false;
}

struct c_transform
{
	Vector4D_t m_position;
	Vector4D_t m_rotation;

	void to_matrix(Matrix3x4_t& out) const
	{
		float x = m_rotation.x;
		float y = m_rotation.y;
		float z = m_rotation.z;
		float w = m_rotation.w;

		out[0][0] = 1.0f - 2.0f * (y * y + z * z);
		out[0][1] = 2.0f * (x * y - z * w);
		out[0][2] = 2.0f * (x * z + y * w);
		out[0][3] = m_position.x;

		out[1][0] = 2.0f * (x * y + z * w);
		out[1][1] = 1.0f - 2.0f * (x * x + z * z);
		out[1][2] = 2.0f * (y * z - x * w);
		out[1][3] = m_position.y;

		out[2][0] = 2.0f * (x * z - y * w);
		out[2][1] = 2.0f * (y * z + x * w);
		out[2][2] = 1.0f - 2.0f * (x * x + y * y);
		out[2][3] = m_position.z;
	}
};

void LEGITBOT::AimBot(CCSGOInput* Input, CBaseUserCmdPB* pUserCmd, C_CSPlayerPawn* pLocalPawn, CCSPlayerController* pLocalController)
{
	if (!Config::Aimbot::bLegitbot || !pLocalController->IsPawnAlive())
		return;

	if (!IPT::IsKeyDown(Config::Aimbot::kLegitbot))
		return;

	// check CCSGOInput
	// nKeyboardPressed / buttons_data
	if (!(SDK::Cmd->nButtons.nValue & IN_ATTACK) && Config::Aimbot::bNonSticky)
		return;

	auto weapon = pLocalPawn->GetActiveWeapon();
	if (!weapon)
		return;

	auto data = weapon->GetWeaponVData();

	if (data == nullptr)
		return;

	if (/*!CanPrimaryAttack(weapon, data->GetWeaponType(), I::GlobalVars->m_flCurrentTime) || */weapon->GetClip1() <= 0)
		return;

	aimbot_settings settings;
	std::vector<int> hitboxes;

	if (!GetSettings(settings, hitboxes, data->GetWeaponType()))
		return;

	float MaxFov = settings.fov == 180 ? 360 : settings.fov;

	Vector_t FinalPosition = {};
	C_CSPlayerPawn* FinalTarget = nullptr;

	Vector_t ClientEyePos = SDK::RealEyePos;
	//Vector_t ClientEyePos = SDK::LocalPawn->GetEyePosition(false);
	const Vector_t AimPunch = { 0.f, 0.f, 0.f };

	QAngle_t vAngle;
	QAngle_t ClientViewAngles;

	QAngle_t viewAngles;
	viewAngles.x = pUserCmd->mutable_viewangles()->x();
	viewAngles.y = pUserCmd->mutable_viewangles()->y();
	viewAngles.z = pUserCmd->mutable_viewangles()->z();

	ClientViewAngles = viewAngles /*+ GetRecoil(pUserCmd, pLocalPawn)*/;
	Math::AngleVectors(ClientViewAngles, &vAngle);

	for (auto& entity : g_Entities->m_vecPlayersOnly)
	{
		CCSPlayerController* pController = (CCSPlayerController*)entity.m_pEntity;
		if (!pController)
			continue;

		C_CSPlayerPawn* pTargetPawn = I::GameResourceService->pGameEntitySystem->Get<C_CSPlayerPawn>(pController->GetPawnHandle());
		if (!pTargetPawn)
			continue;

		if (pTargetPawn == SDK::LocalPawn || !pTargetPawn->IsAlive() || !SDK::LocalPawn->IsOtherEnemy(pTargetPawn) || pTargetPawn->HasGunGameImmunity())
			continue;

		CSkeletonInstance* pSkeletonCheck = pTargetPawn->GetGameSceneNode()->GetSkeletonInstance();
		if (!pSkeletonCheck || !pSkeletonCheck->m_bone_cache)
			continue;

		CModel* pModel = pSkeletonCheck->GetModelState().m_modelHandle();
		if (!pModel)
			continue;

		for (const auto HitBoxes : hitboxes)
		{
			CHitBox* TargetHitbox = pModel->GetHitBox(HitBoxes);

			// checking if pointer doesnt exist wtf
			if (!TargetHitbox)
				continue;

			// checking if pointer is invalid
			//uintptr_t ptrValue = reinterpret_cast<uintptr_t>(TargetHitbox);
			//if (ptrValue < 0x10000 || ptrValue > 0x7FFFFFFFFFFF)
			//	continue;

			// hitbox final pos
			Vector_t vHitboxPos;

			// setup bones
			Vector_t BonePos;
			Vector4D_t BoneRot;
			pTargetPawn->GetGameSceneNode()->GetBonePositionAndRotation(HitboxToBoneIndex(HitBoxes), BonePos, BoneRot);
			if (!BonePos.IsValid() || BonePos.IsZero())
				continue;

			// tf is wrong with this game ... if i use m_vecMinBounds/rotation from neck/spine and etc hitbox it breaks everything ...
			if (HitBoxes == HITBOX_HEAD)
			{
				c_transform tf;
				tf.m_position = Vector4D_t(BonePos.x, BonePos.y, BonePos.z + 0.f, 0.0f);
				tf.m_rotation = BoneRot;
				Matrix3x4_t bone_matrix;
				tf.to_matrix(bone_matrix);

				// transform
				Vector_t min, max;
				Math::TransformVector(TargetHitbox->m_vecMinBounds, bone_matrix, min);
				Math::TransformVector(TargetHitbox->m_vecMaxBounds, bone_matrix, max);

				vHitboxPos = (min + max) * 0.5f; // final hitbox pos
			}
			else
			{
				vHitboxPos = BonePos;
			}
			// tbh something can wrong with this func
			// or the hitboxes are too broken idk
			const auto Angle = Math::GetFov(ClientEyePos, vHitboxPos, vAngle); // fov angle

			if (!SDK::LocalPawn->CanSeePlayer(pTargetPawn, vHitboxPos) && Config::Aimbot::bVisibilityCheck)
				continue;

			if (Angle < MaxFov)
			{
				MaxFov = Angle;
				FinalTarget = pTargetPawn;
				FinalPosition = vHitboxPos;
			}
		}
	}

	if (!FinalPosition.IsValid() || FinalPosition.IsZero())
		return;

	QAngle_t AimAngles = Math::CalcAngle(ClientEyePos, FinalPosition);
	if (!AimAngles.IsValid() || AimAngles.IsZero())
		return;

	// TODO:
	// 1 shot further than needed
	if (settings.rcs && pLocalPawn->GetShotsFired() > 1)
		AimAngles -= (pLocalPawn->GetAimPunchServices()->GetAimPuchAngle() * 2.0f * settings.rcs_p / 100.f).Normalize();

	// test
	for (auto i = 0; i < SDK::Cmd->cmd.input_history_size(); i++)
	{
		auto pInputHistory = SDK::Cmd->cmd.mutable_input_history(i);

		if (pInputHistory)
		{
			pInputHistory->set_player_tick_count(pLocalController->GetTickBase());
			pInputHistory->set_render_tick_count(FinalTarget->GetSimulationTime());

			pInputHistory->set_player_tick_fraction(0.f);
			pInputHistory->set_render_tick_fraction(0.f);

			if (pInputHistory->has_cl_interp())
				pInputHistory->mutable_cl_interp()->set_frac(0.f);

			if (pInputHistory->has_sv_interp0()) {
				pInputHistory->mutable_sv_interp0()->set_frac(0.f);
				pInputHistory->mutable_sv_interp0()->set_src_tick(0);
				pInputHistory->mutable_sv_interp0()->set_dst_tick(0);
			}

			if (pInputHistory->has_sv_interp1()) {
				pInputHistory->mutable_sv_interp1()->set_frac(0.f);
				pInputHistory->mutable_sv_interp1()->set_src_tick(0);
				pInputHistory->mutable_sv_interp1()->set_dst_tick(0);
			}
		}
	}

	if (!settings.silent)
	{
		if (settings.smooth > 0)
			AimAngles = (AimAngles - ClientViewAngles.Normalize() / (float)settings.smooth).Normalize();

		GetCL_Bypass()->SetViewAngles(&AimAngles, Input, SDK::Cmd, Config::Aimbot::Input, settings.silent);
	}
	else
	{
		GetCL_Bypass()->SetViewAngles(&AimAngles, Input, SDK::Cmd, Config::Aimbot::Input, settings.silent);
	}
}