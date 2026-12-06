// used: [stl] vector
#include <vector>
// used: [stl] sort
#include <algorithm>
// used: format
#include <format>
// used: [stl] variant
#include <variant>
// used: [stl] map
#include <map>

#include "overlay.h"

// used: cheat variables
#include "../../../core/config.h"

// used: entity
#include "../../../sdk/entity.h"
#include "../../../sdk/interfaces/cgameentitysystem.h"
#include "../../../sdk/interfaces/iengineclient.h"
#include "../../../sdk/interfaces/cgametracemanager.h"
#include "../../../sdk/interfaces/igameevent.h"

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

// used: g_Entities->m_vecPlayersOnly
#include "../../../sdk/entitycache/EntityCache.h"

using namespace F::VISUALS;

std::string WeaponName(C_CSWeaponBase* pWeapon)
{
	static std::string buffer;

	const auto weapon_data = pWeapon->GetWeaponVData();
	if (!weapon_data)
		return CS_XOR("");

	auto weapon_entity = reinterpret_cast<C_EconEntity*>(pWeapon);

	auto* identity = weapon_entity->GetIdentity();
	if (!identity || !identity->IsValid() || !identity->IsSaveToModify())
		return CS_XOR("");

	auto* attr_mgr = weapon_entity->GetAttributeManager();
	if (!attr_mgr)
		return CS_XOR("");

	auto* item = attr_mgr->GetItem();
	if (!item)
		return CS_XOR("");

	buffer = item->GetWeaponName();

	if (buffer.empty() || buffer == CS_XOR(""))
		buffer = weapon_data->GetName();

	if (buffer.empty() || buffer == CS_XOR(""))
		return CS_XOR("");

	const int bullet_count = pWeapon->GetClip1();

	if (item->IsKnife(false) || item->IsGrenade() || item->IsC4() || bullet_count < 0)
	{
		return buffer;
	}
	else
	{
		return buffer += CS_XOR("-") + std::to_string(bullet_count);
	}
}

bool OVERLAY::GetEntityBoundingBox(C_BaseEntity* pEntity, ImVec4* pVecOut, int type)
{
	CCollisionProperty* pCollision = pEntity->GetCollision();
	if (pCollision == nullptr)
		return false;

	CGameSceneNode* pGameSceneNode = pEntity->GetGameSceneNode();
	if (pGameSceneNode == nullptr)
		return false;

	const Vector_t absOrigin = pGameSceneNode->GetAbsOrigin();
	if (absOrigin.IsZero() || !absOrigin.IsValid())
		return false;

	Vector_t min, max;
	switch (type)
	{
	case 0: // collision
		min = pCollision->GetMins() + absOrigin;
		max = pCollision->GetMaxs() + absOrigin;
		break;
	case 1: // ??? // ideal fucking bbox
		pEntity->ComputeHitboxSurroundingBox(min, max);
		break;
	case 2: // hitbox
		CSkeletonInstance * pSkeletonCheck = pGameSceneNode->GetSkeletonInstance();
		if (!pSkeletonCheck || !pSkeletonCheck->m_bone_cache)
			return false;

		CModel* pModel = pSkeletonCheck->GetModelState().m_modelHandle();
		if (!pModel)
			return false;

		CHitBox* Hitbox = pModel->GetHitBox(0);

		min = Hitbox->m_vecMinBounds + absOrigin;
		max = Hitbox->m_vecMaxBounds + absOrigin;
		break;
	}

	pVecOut->x = pVecOut->y = std::numeric_limits<float>::max();
	pVecOut->z = pVecOut->w = -std::numeric_limits<float>::max();

	for (int i = 0; i < 8; ++i)
	{
		const Vector_t point_list[8] =
		{
		  Vector_t(min.x, min.y, min.z), Vector_t(min.x, max.y, min.z),
		  Vector_t(max.x, max.y, min.z), Vector_t(max.x, min.y, min.z),
		  Vector_t(max.x, max.y, max.z), Vector_t(min.x, max.y, max.z),
		  Vector_t(min.x, min.y, max.z), Vector_t(max.x, min.y, max.z)
		};

		const Vector_t Point = point_list[i];

		ImVec2 Screen;

		if (!Render.WorldToScreen(Point, &Screen))
			return false;

		pVecOut->x = static_cast<int>(std::min(pVecOut->x, Screen.x));
		pVecOut->y = static_cast<int>(std::min(pVecOut->y, Screen.y));
		pVecOut->z = static_cast<int>(std::max(pVecOut->z, Screen.x));
		pVecOut->w = static_cast<int>(std::max(pVecOut->w, Screen.y));
	}

	pVecOut->z = pVecOut->z - pVecOut->x;
	pVecOut->w = pVecOut->w - pVecOut->y;

	return true;
}

void DrawName(ImVec4& bbox, const std::string& Text = CS_XOR("test"), const Color_t& Color = Color_t(255, 255, 255)) {

	const ImVec2 Size = Render.MeasureText(Text, FONT::pVisual, FONT::pVisual->FontSize);

	Render.Text(bbox.x + (bbox.z / 2), bbox.y - static_cast<int>(Size.y) - 2, FONT::pVisual->FontSize, FONT::pVisual, Text, true, Color, true, false);
}

void DrawWeapon(ImVec4& bbox, const std::string& Text = CS_XOR("test"), const Color_t& Color = Color_t(255, 255, 255)) {

	const ImVec2 Size = Render.MeasureText(Text, FONT::pVisual, FONT::pVisual->FontSize);
	const float Padding = Config::Visuals::bArmorBar ? 5 : 0;

	Render.Text(bbox.x + (bbox.z / 2), bbox.w + bbox.y + Padding, FONT::pVisual->FontSize, FONT::pVisual, Text, true, Color, true, false);
}

void DrawHpBar(ImVec4& bbox, const float& Value = 0.f, const Color_t& Color = Color_t(255, 255, 255)) {

	Render.DrawRectFilled(bbox.x - 6, bbox.y - 1, 3, bbox.w + 2, Color_t(0, 0, 0));
	Render.DrawRectFilled(bbox.x - 5, bbox.y + (bbox.w - bbox.w * Value), 1, bbox.w * Value, Color);
}

void DrawArmorBar(ImVec4& bbox, const float& Value = 0.f, const Color_t& Color = Color_t(255, 255, 255)) {

	Render.DrawRectFilled(bbox.x - 1, bbox.y + bbox.w + 3, bbox.z + 2, 3, Color_t(0, 0, 0));
	Render.DrawRectFilled(bbox.x, bbox.y + bbox.w + 4, bbox.z * Value, 1, Color);
}

void DrawBox(const ImVec4& vecBox, const int& nType = DEFAULT, const Color_t& Color = Color_t(255, 255, 255), const Color_t& SecondaryColor = Color_t(255, 255, 255))
{
	switch (nType)
	{
	case DEFAULT:
	{
		// outline
		Render.DrawRect(vecBox.x - 1, vecBox.y - 1, vecBox.z + 2, vecBox.w + 2, Color_t(0.f, 0.f, 0.f, Color.a()));
		Render.DrawRect(vecBox.x + 1, vecBox.y + 1, vecBox.z - 2, vecBox.w - 2, Color_t(0.f, 0.f, 0.f, Color.a()));

		// box
		Render.DrawRect(vecBox.x, vecBox.y, vecBox.z, vecBox.w, Color);
		break;
	}
	case CORNER:
	{
		// outline
		Render.DrawCornerBox(vecBox.x - 1, vecBox.y - 1, vecBox.z + 2, vecBox.w + 2 - 1, Color_t(0.f, 0.f, 0.f, Color.a()));
		Render.DrawCornerBox(vecBox.x + 1, vecBox.y + 1, vecBox.z - 2, vecBox.w - 2 - 1, Color_t(0.f, 0.f, 0.f, Color.a()));

		// box
		Render.DrawCornerBox(vecBox.x, vecBox.y, vecBox.z, vecBox.w - 1, Color);
		break;
	}
	case FILLED:
	{
		// outline
		Render.DrawRect(vecBox.x - 1, vecBox.y - 1, vecBox.z + 2, vecBox.w + 2, Color_t(0.f, 0.f, 0.f, Color.a()));
		Render.DrawRect(vecBox.x + 1, vecBox.y + 1, vecBox.z - 2, vecBox.w - 2, Color_t(0.f, 0.f, 0.f, Color.a()));

		// box
		Render.DrawRectFilled(vecBox.x, vecBox.y, vecBox.z, vecBox.w, SecondaryColor);
		Render.DrawRect(vecBox.x, vecBox.y, vecBox.z, vecBox.w, Color);
		break;
	}
	default:
		break;
	}
}

void OVERLAY::SpectatorList(CCSPlayerController* pLocal, CCSPlayerController* pPlayer, int& y)
{
	if (!Config::Visuals::bScreen)
		return;

	if (!Config::Visuals::bSpectatorList)
		return;

	if (!pPlayer || pPlayer->IsPawnAlive())
		return;

	const auto pPlayerPawn = (C_CSPlayerPawn*)(pPlayer->GetObserverPawn().Get());
	if (!pPlayerPawn || !pPlayerPawn->IsPlayer() || pLocal == pPlayer)
		return;

	const auto ObserverServices = pPlayerPawn->GetObserverServices();
	if (!ObserverServices)
		return;

	if (ObserverServices->GetObserverMode() == 0) // OBSERVER_MODE_NONE = 0x0 // crashes here because ObserverServices ptr is sometimes invalid LOL // fixed ?
		return;

	C_CSPlayerPawn* pObserverTarget = (C_CSPlayerPawn*)(ObserverServices->GetTargetHandle().Get());
	if (!pObserverTarget)
		return;

	CCSPlayerController* pTargetController = (CCSPlayerController*)(pObserverTarget->GetDefaultControllerHandle().Get());
	if (!pTargetController)
		return;

	if (Config::Visuals::bOnlyLocal && pTargetController != SDK::LocalController) // hmm... some problems can appear because we get m_hDefaultController, not standart m_hController // needs to be tested
		return;

	const auto PlayerName = pPlayer->GetSanitizedPlayerName();
	const auto TargetName = pTargetController->GetSanitizedPlayerName();

	if (!PlayerName || !TargetName || TargetName == PlayerName)
		return;

	const auto str = std::format(("{} >> {}"), PlayerName, TargetName);
	static const int padding{ 2 }; // x

	Render.Text(padding, Config::Visuals::iSpectatorListPos + y, FONT::pSpectatorList->FontSize, FONT::pSpectatorList, str, false, Color_t(255, 255, 255), false, true);
	y += Render.MeasureText(str, FONT::pSpectatorList, FONT::pSpectatorList->FontSize).y + 2;
}

void OVERLAY::Esp(CCSPlayerController* pLocal)
{
	int Padding = 0; // for spectatorlist

	for (auto& pEntity : g_Entities->m_vecEntities)
	{
		if (pEntity.m_pEntity == nullptr)
			continue;

		if (pEntity.m_eType == ENTITY_PLAYER)
		{
			CCSPlayerController* pController = (CCSPlayerController*)pEntity.m_pEntity;
			if (!pController)
				continue;

			Player(pLocal, pController);
			SpectatorList(pLocal, pController, Padding);
			continue;
		}
		else if (pEntity.m_eType == ENTITY_WEAPON)
		{
			if (pEntity.m_pEntity->GetOwnerHandle().IsValid())
				continue;

			Weapon(pLocal, pEntity.m_pEntity);
		}
	}
}

void DrawSkeleton(C_CSPlayerPawn* Target, const Color_t& Color)
{
	if (!Config::Visuals::bSkeletonEsp)
		return;

	// TODO:
	// FIND A WAY TO ITERATE THROUGH
	// BONES USED BY HITBOX

	// https://github.com/remelt/delusional-fix/blob/main/features/visuals/player.cpp#L464
	// like in csgo
	static const std::vector<std::pair<int, int>> Bones = {
	  { HEAD, NECK },
	  { NECK, UPPERCHEST },
	  { UPPERCHEST, PELVIS },

	  { NECK, LEFTSHOULDER },
	  { LEFTSHOULDER, LEFTELBOW },
	  { LEFTELBOW, LEFTARM },

	  { NECK, RIGHTSHOULDER },
	  { RIGHTSHOULDER, RIGHTELBOW },
	  { RIGHTELBOW, RIGHTARM },

	  { PELVIS, LEFTTHIGH },
	  { LEFTTHIGH, LEFTKNEE },
	  { LEFTKNEE, LEFTLEG },

	  { PELVIS, RIGHTTHIGH },
	  { RIGHTTHIGH, RIGHTKNEE },
	  { RIGHTKNEE, RIGHTLEG }
	};

	const auto GameSceneNode = Target->GetGameSceneNode();
	if (!GameSceneNode)
		return;

	CSkeletonInstance* pSkeletonCheck = GameSceneNode->GetSkeletonInstance();
	if (!pSkeletonCheck || !pSkeletonCheck->m_bone_cache)
		return;

	for (int i = 0; i < Bones.size(); i++)
	{
		const std::pair CurrentBoneConnection = Bones[i];
		const std::pair<Vector_t, Vector_t> Positions{
		  GameSceneNode->GetBonePosition(CurrentBoneConnection.first),
		  GameSceneNode->GetBonePosition(CurrentBoneConnection.second)
		};

		if (Positions.first.IsZero() || Positions.second.IsZero())
			continue;

		if (!Positions.first.IsValid() || !Positions.second.IsValid())
			continue;

		std::pair<ImVec2, ImVec2> Screen;
		if (Render.WorldToScreen(Positions.first, &Screen.first) && Render.WorldToScreen(Positions.second, &Screen.second))
		{
			Render.DrawLine(Screen.first.x, Screen.first.y, Screen.second.x, Screen.second.y, Color);
		}
	}
}

void OVERLAY::Player(CCSPlayerController* pLocal, CCSPlayerController* pPlayer)
{
	if (!Config::Visuals::bVisuals)
		return;

	C_CSPlayerPawn* pPlayerPawn = I::GameResourceService->pGameEntitySystem->Get<C_CSPlayerPawn>(pPlayer->GetPawnHandle());

	if (SDK::LocalPawn == nullptr || pPlayerPawn == nullptr)
		return;

	if (pPlayerPawn == SDK::LocalPawn || !pPlayerPawn->IsPlayer() || !pPlayerPawn->IsAlive() || !SDK::LocalPawn->IsOtherEnemy(pPlayerPawn))
		return;

	ImVec4 vecBox = {};
	if (!GetEntityBoundingBox(pPlayerPawn, &vecBox, 0))
		return;

	if (Config::Visuals::bBoxEsp)
	{
		switch (Config::Visuals::iBoxEspType) {
		case 0:
			DrawBox(vecBox, DEFAULT, Config::Visuals::cEspColor);
			break;
		case 1:
			DrawBox(vecBox, CORNER, Config::Visuals::cEspColor);
			break;
		case 2:
			DrawBox(vecBox, FILLED, Config::Visuals::cEspColor, Config::Visuals::cBoxEspColorSecondary);
			break;
		}
	}

	DrawSkeleton(pPlayerPawn, Config::Visuals::cEspColor);

	// bar
	if (Config::Visuals::bArmorBar)
	{
		DrawArmorBar(vecBox, float(pPlayerPawn->GetArmorValue() / 100), Color_t(60.f / 255.f, 130.f / 255.f, 255.f / 255.f, Config::Visuals::cEspColor[3]));
	}
	if (Config::Visuals::bHealthBar)
	{
		Color_t HealthColor{};

		switch (Config::Visuals::iHealthBarColorType) {
		case 0:
			HealthColor = Config::Visuals::cHealthBarColor;
			break;
		case 1:
			HealthColor = Color_t::HealthBased(pPlayerPawn->GetHealth());
			break;
		}

		DrawHpBar(vecBox, float(pPlayerPawn->GetHealth() / 100.f), Color_t(HealthColor.r(), HealthColor.g(), HealthColor.b(), Config::Visuals::cEspColor[3]));
	}

	// text
	if (Config::Visuals::bNameEsp)
	{
		DrawName(vecBox, pPlayer->GetSanitizedPlayerName(), Config::Visuals::cEspColor);
	}
	if (Config::Visuals::bHealthEsp) {
		// ask claude
	}
	if (Config::Visuals::bWeaponEsp)
	{
		auto weapon = pPlayerPawn->GetActiveWeapon();
		if (weapon) {
			const std::string name(WeaponName(weapon));
			if (!name.empty() && name != CS_XOR("")) {
				DrawWeapon(vecBox, name, Config::Visuals::cEspColor);
			}
		}
	}
}

void OVERLAY::Weapon(CCSPlayerController* pLocal, C_BaseEntity* pWeapon)
{
	if (!Config::Visuals::bDroppedEsp)
		return;

	C_CSWeaponBase* pBasePlayerWeapon = (C_CSWeaponBase*)pWeapon;
	if (SDK::LocalPawn == nullptr || !pBasePlayerWeapon)
		return;

	const float Distance = SDK::LocalPawn->GetSceneOrigin().DistTo(pBasePlayerWeapon->GetSceneOrigin());
	if (Distance > Config::Visuals::flDroppedDistance)
		return;

	ImVec4 vecBox = {};
	if (!GetEntityBoundingBox(pWeapon, &vecBox))
		return;

	if (Config::Visuals::bDroppedBox)
	{
		switch (Config::Visuals::iDroppedBoxType) {
		case 0:
			DrawBox(vecBox, DEFAULT, Config::Visuals::cDroppedColor);
			break;
		case 1:
			DrawBox(vecBox, CORNER, Config::Visuals::cDroppedColor);
			break;
		case 2:
			DrawBox(vecBox, FILLED, Config::Visuals::cDroppedColor, Config::Visuals::cDroppedColorSecondary);
			break;
		}
	}
	if (Config::Visuals::bDroppedName)
	{
		const std::string name(WeaponName(pBasePlayerWeapon));
		if (!name.empty() && name != CS_XOR(""))
			DrawName(vecBox, name, Config::Visuals::cDroppedColor);
	}
}

void F::VISUALS::OVERLAY::OnFrameStageNotify(CCSPlayerController* pLocal)
{
	if (!I::Engine->IsConnected() || !I::Engine->IsInGame() || !pLocal || !SDK::LocalPawn)
		return;

	Esp(pLocal);
	Indicators(pLocal);
	BindIndicators(pLocal);
}