#pragma once
#include <cstring>
#include <string.h>

// @test: using interfaces in the header | not critical but could blow up someday with thousands of errors or affect to compilation time etc
// used: cgameentitysystem, ischemasystem
#include "../core/interfaces.h"
#include "interfaces/igameresourceservice.h"
#include "interfaces/ischemasystem.h"

// used: schema field
#include "../core/schema.h"

// used: l_print
#include "../utilities/log.h"
// used: vector_t
#include "datatypes/vector.h"
// used: qangle_t
#include "datatypes/qangle.h"
// used: ctransform
#include "datatypes/transform.h"

// used: cbasehandle
#include "entity_handle.h"
// used: game's definitions
#include "const.h"
// used: entity vdata
#include "vdata.h"

#include <vector>

#include "datatypes/usercmd.h"

#include "interfaces/ieconitemsystem.h"

#include "datatypes/stronghandle.h"

using GameTime_t = std::float_t;
using GameTick_t = std::int32_t;

class C_CSWeaponBase;
class CEntityInstance;
class CCSWeaponBaseVData;

struct CMoveData;

enum EItemQuality : int
{
	QUALITY_DEFAULT = 0,
	QUALITY_GENUINE = 1,
	QUALITY_VINTAGE = 2,
	QUALITY_UNUSUAL = 3,
	QUALITY_UNIQUE = 4,
	QUALITY_COMMUNITY = 5,
	QUALITY_DEVELOPER = 6,
	QUALITY_SELFMADE = 7,
	QUALITY_CUSTOMIZED = 8,
	QUALITY_STRANGE = 9,
	QUALITY_COMPLETED = 10,
	QUALITY_HAUNTED = 11,
	QUALITY_TOURNAMENT = 12,
};

enum EntityFlags_t : uint32_t
{
	EF_IS_INVALID_EHANDLE = 0x1,
	EF_SPAWN_IN_PROGRESS = 0x2,
	EF_IN_STAGING_LIST = 0x4,
	EF_IN_POST_DATA_UPDATE = 0x8,
	EF_DELETE_IN_PROGRESS = 0x10,
	EF_IN_STASIS = 0x20,
	EF_IS_ISOLATED_ALLOCATION_NETWORKABLE = 0x40,
	EF_IS_DORMANT = 0x80,
	EF_IS_PRE_SPAWN = 0x100,
	EF_MARKED_FOR_DELETE = 0x200,
	EF_IS_CONSTRUCTION_IN_PROGRESS = 0x400,
	EF_IS_ISOLATED_ALLOCATION = 0x800,
	EF_HAS_BEEN_UNSERIALIZED = 0x1000,
	EF_IS_SUSPENDED = 0x2000,
	EF_IS_ANONYMOUS_ALLOCATION = 0x4000,
	EF_SUSPEND_OUTSIDE_PVS = 0x8000,
};

struct BoneData_t
{
	Vector_t vecPosition;
	float flScale;
	Vector4D_t vecRotation;
};

struct HitboxData_t
{
	Vector_t m_vMins;
	Vector_t m_vMaxs;
	Vector_t m_vCenter;
	float m_flRadius;
	int m_nHitboxIndex;
	int m_nShapeType;
	bool m_bMultipoint;

	bool SegmentIntersectsCapsule(Vector_t vStart, Vector_t vPoint)
	{

		Vector_t capsuleStart = m_vMins;
		Vector_t capsuleEnd = m_vMaxs;

		Vector_t d1 = vPoint - vStart;
		Vector_t d2 = capsuleEnd - capsuleStart;
		Vector_t r = vStart - capsuleStart;

		float a = d1.DotProduct(d1);
		float e = d2.DotProduct(d2);
		float f = d2.DotProduct(r);

		float s, t;
		float c = d1.DotProduct(r);
		float b = d1.DotProduct(d2);
		float denom = a * e - b * b;

		if (denom != 0.0f)
		{
			s = (b * f - c * e) / denom;
		}
		else
		{
			s = 0.0f;
		}

		s = std::clamp(s, 0.0f, 1.0f);

		t = (b * s + f) / e;
		t = std::clamp(t, 0.0f, 1.0f);

		Vector_t closestPoint1 = vStart + d1 * s;
		Vector_t closestPoint2 = capsuleStart + d2 * t;

		float distSqr = (closestPoint1 - closestPoint2).LengthSqr();

		return distSqr <= (m_flRadius * m_flRadius);

	}

};

class CHitBox
{
public:
	const char* m_name;
	const char* m_sSurfaceProperty;
	const char* m_sBoneName;
	Vector_t m_vecMinBounds;
	Vector_t m_vecMaxBounds;
	float m_flShapeRadius;
	std::uint32_t m_nBoneNameHash;
	std::int32_t m_nGroupId;
	std::uint8_t m_nShapeType;
	bool m_bTranslationOnly;
	uint8_t __pad003e[0x2];
	std::uint32_t m_CRC;
	Color_t m_cRenderColor;
	std::uint16_t m_nHitboxIndex;
	MEM_PAD(0x26);

	HitboxData_t ConstructHitboxData(BoneData_t boneData, bool multipoint)
	{
		HitboxData_t returnData = {};
		returnData.m_nShapeType = this->m_nShapeType;
		returnData.m_flRadius = this->m_flShapeRadius;
		returnData.m_nHitboxIndex = this->m_nHitboxIndex;
		returnData.m_vMins = boneData.vecRotation.RotateVector(this->m_vecMinBounds * boneData.flScale) + boneData.vecPosition;
		returnData.m_vMaxs = boneData.vecRotation.RotateVector(this->m_vecMaxBounds * boneData.flScale) + boneData.vecPosition;
		returnData.m_vCenter = (returnData.m_vMins + returnData.m_vMaxs) / 2.f;
		returnData.m_bMultipoint = multipoint;
		return returnData;
	}
};

class CHitBoxSets
{
public:
	MEM_PAD(0x20);
	std::uint32_t m_nNameHash;
	MEM_PAD(0x4);
	std::int32_t m_nHitboxCount;
	MEM_PAD(0x4);
	CHitBox* m_pHitBox;
	MEM_PAD(0x18);
};

class CRenderMesh
{
public:
	char pad_0000[360]; //0x0000
	CHitBoxSets* m_pHitboxSets; //0x0168
	std::int32_t	m_nHitboxSets; //0x0170
};

class CRenderMeshes
{
public:
	CRenderMesh* m_pMeshes;
};

class CUtlString
{
public:
	const char* m_pName;
};

class CModel
{
public:
	CHitBox* GetHitBox(const std::int32_t nIndex);
	const char* GetHitBoxName(const std::int32_t nIndex);
	int GetHitBoxCount();
public:
	MEM_PAD(0x70);
	std::int32_t m_nRendermeshCount;
	MEM_PAD(0x4);
	CRenderMeshes* m_pRenderMeshes;
	char pad_0080[120]; //0x0080
	CUtlVector<CUtlString> m_MeshGroups; //0x00F8
};
enum { LOOSE_VAR_COLOR4 = 9 };
struct CompositeMaterialInputLooseVariable_t
{
	char* m_strName; // CUtlString
	std::uint8_t pad_008[0x38];
	std::int32_t m_nVariableType;
	std::uint8_t pad_044[0x48];
	std::uint32_t m_cValueColor4; // rgba
	std::uint8_t pad_090[0x288 - 0x90];
};

class CEntityIdentity
{
public:
	//CS_CLASS_NO_INITIALIZER(CEntityIdentity);

	// @note: handle index is not entity index
	SCHEMA_ADD_OFFSET(std::uint32_t, GetIndex, 0x10);
	SCHEMA_ADD_FIELD(const char*, GetDesignerName, "CEntityIdentity->m_designerName");
	SCHEMA_ADD_FIELD(std::uint32_t, GetFlags, "CEntityIdentity->m_flags");
	SCHEMA_ADD_FIELD(CEntityIdentity*, m_pEntity, "CEntityIdentity->m_pEntity");

	[[nodiscard]] bool IsValid()
	{
		return GetIndex() != INVALID_EHANDLE_INDEX;
	}

	[[nodiscard]] int GetEntryIndex()
	{
		if (!IsValid())
			return ENT_ENTRY_MASK;

		return GetIndex() & ENT_ENTRY_MASK;
	}

	[[nodiscard]] int GetSerialNumber()
	{
		return GetIndex() >> NUM_SERIAL_NUM_SHIFT_BITS;
	}

	[[nodiscard]] CBaseHandle GetRefEHandle()
	{
		CEntityIdentity* pIdentity = m_pEntity();
		if (pIdentity == nullptr)
			return CBaseHandle();

		return CBaseHandle(pIdentity->GetEntryIndex(), pIdentity->GetSerialNumber() - (pIdentity->GetFlags() & 1));
	}

	bool IsSaveToModify()
	{
		uint32_t flags = GetFlags();
		uint32_t unsafe_flags = EF_IN_STAGING_LIST | EF_DELETE_IN_PROGRESS |
			EF_SPAWN_IN_PROGRESS | EF_IN_POST_DATA_UPDATE |
			EF_IS_CONSTRUCTION_IN_PROGRESS | EF_MARKED_FOR_DELETE;
		return (flags & unsafe_flags) == 0;
	}


	CEntityInstance* pInstance; // 0x00
};

class CEntityInstance
{
public:
	CS_CLASS_NO_INITIALIZER(CEntityInstance);

	void GetSchemaClassInfo(SchemaClassInfoData_t** pReturn)
	{
		return MEM::CallVFunc<void, 47>(this, pReturn);
	}

	[[nodiscard]] CBaseHandle GetRefEHandle()
	{
		CEntityIdentity* pIdentity = GetIdentity();
		if (pIdentity == nullptr)
			return CBaseHandle();

		return CBaseHandle(pIdentity->GetEntryIndex(), pIdentity->GetSerialNumber() - (pIdentity->GetFlags() & 1));
	}

	SCHEMA_ADD_FIELD(CEntityIdentity*, GetIdentity, "CEntityInstance->m_pEntity");
};

class VPhysicsCollisionAttribute_t
{
	MEM_PAD(0x10);
	std::uint64_t m_nInteractsWith;
};

class CCollisionProperty
{
public:
	std::uint16_t CollisionMask()
	{
		return *reinterpret_cast<std::uint16_t*>(reinterpret_cast<std::uintptr_t>(this) + 0x38);
	}

	CS_CLASS_NO_INITIALIZER(CCollisionProperty);

	SCHEMA_ADD_FIELD(Vector_t, GetMins, "CCollisionProperty->m_vecMins");
	SCHEMA_ADD_FIELD(Vector_t, GetMaxs, "CCollisionProperty->m_vecMaxs");

	SCHEMA_ADD_FIELD(std::uint8_t, GetSolidFlags, "CCollisionProperty->m_usSolidFlags");
	SCHEMA_ADD_FIELD(std::uint8_t, GetCollisionGroup, "CCollisionProperty->m_CollisionGroup");
	SCHEMA_ADD_FIELD(VPhysicsCollisionAttribute_t, m_collisionAttribute, "CCollisionProperty->m_collisionAttribute");

};

class CSkeletonInstance;

class CGameSceneNode
{
public:
	CS_CLASS_NO_INITIALIZER(CGameSceneNode);

	SCHEMA_ADD_FIELD(CTransform, GetNodeToWorld, "CGameSceneNode->m_nodeToWorld");
	SCHEMA_ADD_FIELD(CEntityInstance*, GetOwner, "CGameSceneNode->m_pOwner");
	SCHEMA_ADD_FIELD(Vector_t, GetVecOrigin, "CGameSceneNode->m_vecOrigin");
	SCHEMA_ADD_FIELD(Vector_t, GetAbsOrigin, "CGameSceneNode->m_vecAbsOrigin");
	//SCHEMA_ADD_FIELD(Vector_t, GetRenderOrigin, "CGameSceneNode->m_vRenderOrigin");
	SCHEMA_ADD_FIELD(CGameSceneNode*, GetChild, "CGameSceneNode->m_pChild");
	SCHEMA_ADD_FIELD(CGameSceneNode*, GetNextSibling, "CGameSceneNode->m_pNextSibling");
	SCHEMA_ADD_FIELD(QAngle_t, GetAngleRotation, "CGameSceneNode->m_angRotation");
	SCHEMA_ADD_FIELD(QAngle_t, GetAbsAngleRotation, "CGameSceneNode->m_angAbsRotation");

	SCHEMA_ADD_FIELD(bool, IsDormant, "CGameSceneNode->m_bDormant");


	CSkeletonInstance* GetSkeletonInstance()
	{
		return MEM::CallVFunc<CSkeletonInstance*, 13U>(this);
	}

	void SetMeshGroupMask(uint64_t mask)
	{
		static auto SetMeshGroupMaskfn = reinterpret_cast<void(__fastcall*)(void*, uint64_t)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? 48 8D 99 ? ? ? ? 48 8B 71")));
		SetMeshGroupMaskfn(this, mask);
	}

	bool GetBonePositionAndRotation(const std::int32_t eBoneIndex, Vector_t& vecBonePositionOut, Vector4D_t& vecBoneRotationOut);
	Vector_t GetBonePosition(const std::int32_t eBoneIndex);
};

class ResourceId_t
{
public:
	std::uint64_t m_Value;
};

class CBaseAnimGraphController
{
public:
	SCHEMA_ADD_FIELD(ResourceId_t, GetResourceID, "CBaseAnimGraphController->m_primaryGraphId");
};

class CBodyComponent
{
public:

	SCHEMA_ADD_FIELD(CBaseAnimGraphController, GetAnimController, "CBodyComponentBaseAnimGraph->m_animationController");
};

class C_BaseEntity : public CEntityInstance
{
public:
	CS_CLASS_NO_INITIALIZER(C_BaseEntity);

	[[nodiscard]] bool IsBasePlayerController()
	{
		SchemaClassInfoData_t* pClassInfo;
		GetSchemaClassInfo(&pClassInfo);
		if (pClassInfo == nullptr)
			return false;

		return FNV1A::Hash(pClassInfo->szName) == FNV1A::HashConst("C_CSPlayerController");
	}

	static C_BaseEntity* GetLocalPlayer();

	// get entity origin on scene
	[[nodiscard]] const Vector_t& GetSceneOrigin();
	int GetBoneIdByName(const char* szName);

	SCHEMA_ADD_FIELD(CGameSceneNode*, GetGameSceneNode, "C_BaseEntity->m_pGameSceneNode");
	SCHEMA_ADD_FIELD(CCollisionProperty*, GetCollision, "C_BaseEntity->m_pCollision");
	SCHEMA_ADD_FIELD(std::uint8_t, GetTeam, "C_BaseEntity->m_iTeamNum");
	SCHEMA_ADD_FIELD(CBaseHandle, GetOwnerHandle, "C_BaseEntity->m_hOwnerEntity");
	SCHEMA_ADD_FIELD(Vector_t, GetBaseVelocity, "C_BaseEntity->m_vecBaseVelocity");
	SCHEMA_ADD_FIELD(Vector_t, GetAbsVelocity, "C_BaseEntity->m_vecAbsVelocity");
	SCHEMA_ADD_FIELD(Vector_t, GetVecVelocity, "C_BaseEntity->m_vecVelocity");
	SCHEMA_ADD_FIELD(bool, IsTakingDamage, "C_BaseEntity->m_bTakesDamage");
	SCHEMA_ADD_FIELD(std::uint32_t, GetFlags, "C_BaseEntity->m_fFlags");
	SCHEMA_ADD_FIELD(std::int32_t, GetEflags, "C_BaseEntity->m_iEFlags");
	SCHEMA_ADD_FIELD(std::uint8_t, GetMoveType, "C_BaseEntity->m_nActualMoveType"); // m_nActualMoveType returns CSGO style movetype, m_nMoveType returns bitwise shifted move type
	SCHEMA_ADD_FIELD(std::uint8_t, GetLifeState, "C_BaseEntity->m_lifeState");
	SCHEMA_ADD_FIELD(std::int32_t, GetHealth, "C_BaseEntity->m_iHealth");
	SCHEMA_ADD_FIELD(std::int32_t, GetMaxHealth, "C_BaseEntity->m_iMaxHealth");
	SCHEMA_ADD_FIELD(float, GetWaterLevel, "C_BaseEntity->m_flWaterLevel");
	SCHEMA_ADD_FIELD(float, GetGravityScale, "C_BaseEntity->m_flActualGravityScale");
	SCHEMA_ADD_FIELD(std::uint32_t, GetSubClass, "C_BaseEntity->m_nSubclassID");
	SCHEMA_ADD_FIELD(CBodyComponent*, GetBodyComponent, "C_BaseEntity->m_CBodyComponent");
	SCHEMA_ADD_FIELD(std::uint32_t, m_nSimulationTick, "C_BaseEntity->m_nSimulationTick");
	SCHEMA_ADD_FIELD(CHandle<C_BaseEntity>, m_hGroundEntity, "C_BaseEntity->m_hGroundEntity");
	SCHEMA_ADD_FIELD_OFFSET(void*, GetVData, "C_BaseEntity->m_nSubclassID", 0x8);
	SCHEMA_ADD_OFFSET(bool, bShouldPrediction, 0x608);
	SCHEMA_ADD_OFFSET(std::uint32_t, GetFlagsServer, 0x388);
	// #STR: "SetInterpolationPhase->C_BaseEntity::SetInterpolationPhase->Interpolation Phase '%s'"
	void SetInterpolationPhase(void* rcx, float phase = 0.f)
	{
		static auto SetInterpolationPhasefn = reinterpret_cast<void(__fastcall*)(void*, float)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 48 89 58 08 48 89 68 10 48 89 70 18 57 48 81 EC ? ? ? ? 8B 35")));
		SetInterpolationPhasefn(rcx, phase);
	}

	bool ComputeHitboxSurroundingBox(Vector_t& mins, Vector_t& maxs)
	{
		static auto ComputeHitboxSurroundingBox = reinterpret_cast<bool(__fastcall*)(C_BaseEntity*, Vector_t&, Vector_t&)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 55 41 56 41 57 48 8D AC 24 ? ? ? ? B8 ? ? ? ? E8 ? ? ? ? 48 2B E0 48 8B FA")));
		return ComputeHitboxSurroundingBox(this, mins, maxs);
	}

	void* ForPrediction_1()
	{

		return MEM::CallVFunc<void*, 58U>(this);
	}

	void* CustomPrediction()
	{
		return MEM::CallVFunc<void*, 144U>(this);
	}

	void* PrePredictionSetup()
	{
		return MEM::CallVFunc<void*, 239U>(this);
	}

	void* PostPrediction()
	{
		return MEM::CallVFunc<void*, 240U>(this);
	}

	void ForPrediction_2(int a1)
	{
		MEM::CallVFunc<void*, 112U>(this, a1);
	}

	bool sub_180B026B0(int a2, void* a3)
	{
		return MEM::CallVFunc<void*, 122U>(this, a2, a3);
	}
	//ida@: Called func: sub_180920690(a1, "models/inventory_items/dogtags.vmdl");
	void SetModel(const char* model_path)
	{
		static auto SetModelfn = reinterpret_cast<void(__fastcall*)(void*, const char*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC ? 48 8B D9 4C 8B C2 48 8B 0D ? ? ? ? 48 8D 54 24 40")));
		SetModelfn(this, model_path);
	}

	void RestoreData(int delta)
	{
		static auto RestoreDatafn = reinterpret_cast<void(__fastcall*)(void*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 40 48 83 B9 ? ? ? ? ? 48 8B D9 0F 84 ? ? ? ? C7 44 24 ? ? ? ? ? 85 D2 7E")));
		RestoreDatafn(this, delta);
	}

	void AnimGraphRebuild(uintptr_t animcontrols, char a2)
	{
		static auto AnimGraphRebuildfn = reinterpret_cast<void(__fastcall*)(uintptr_t, char)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 55 57 48 83 EC ? 4C 89 74 24 ? 48 8B F9 80 FA FF 75 ? 0F B6 51 18 33 ED")));
		AnimGraphRebuildfn(animcontrols, a2);
	}

	//bool IsWeapon()
	//{
	//	static SchemaClassInfoData_t* pWeaponBaseClass = nullptr;
	//	if (!pWeaponBaseClass)
	//		I::SchemaSystem->FindTypeScopeForModule(CS_XOR("client.dll"))->FindDeclaredClass(&pWeaponBaseClass, CS_XOR("C_CSWeaponBase"));

	//	SchemaClassInfoData_t* pClassInfo = nullptr;
	//	GetSchemaClassInfo(&pClassInfo);
	//	if (pClassInfo == nullptr)
	//		return false;

	//	return (pClassInfo->InheritsFrom(pWeaponBaseClass));
	//}

	bool IsWeapon()
	{
		const auto Identity = this->GetIdentity();
		if (!Identity)
			return false;

		const auto Name = Identity->GetDesignerName();
		if (!Name)
			return false;

		return strstr(Name, "weapon_");
	}
	//@ida str: "deferred", "prematch:"
	bool SetPlayerReady(void* rcx, const char* szReadyType)
	{
		static auto SetPlayerReadyfn = reinterpret_cast<bool(__fastcall*)(void*, const char*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 48 8B DA 48 8D 15 ? ? ? ? 48 8B CB FF 15 ? ? ? ? 85 C0 75 14 BA 02 00")));
		return SetPlayerReadyfn(rcx, szReadyType);
	}

	// #STR: "!player"
	//
	//if (v6 == "!player")
	//	return (*(__int64(__fastcall**)(_QWORD*, const char*))(*a3 + 1240i64))(a3, v7); <- IsPlayer
	bool IsPlayer()
	{
		return MEM::CallVFunc<bool, 158U>(this);
	}

	void Remove()
	{
		return MEM::CallVFunc<void, 151U>(this);
	}
};

class C_GradientFog : public C_BaseEntity
{
public:
	SCHEMA_ADD_FIELD(bool&, bIsEnabled, "C_GradientFog->m_bIsEnabled");
	SCHEMA_ADD_FIELD(float&, flFogStartDistance, "C_GradientFog->m_flFogStartDistance");
	SCHEMA_ADD_FIELD(float&, flFogEndDistance, "C_GradientFog->m_flFogEndDistance");
	SCHEMA_ADD_FIELD(float&, flFogStrength, "C_GradientFog->m_flFogStrength");
	SCHEMA_ADD_FIELD(float&, flFogFalloffExponent, "C_GradientFog->m_flFogFalloffExponent");
	SCHEMA_ADD_FIELD(Color_B&, fogColor, "C_GradientFog->m_fogColor");
	SCHEMA_ADD_FIELD(float&, flFogMaxOpacity, "C_GradientFog->m_flFogMaxOpacity");

	void Update(int reason, int unk)
	{
		return MEM::CallVFunc<void, 10U>(this, reason, unk);
	}
};

class C_CSPlayerPawn;

class CGlowProperty
{
public:
	SCHEMA_ADD_FIELD(bool, m_bFlashing, "CGlowProperty->m_bFlashing");
	SCHEMA_ADD_FIELD(bool, m_bGlowing, "CGlowProperty->m_bGlowing");

	SCHEMA_ADD_FIELD(std::int32_t, m_iGlowType, "CGlowProperty->m_iGlowType");
	SCHEMA_ADD_FIELD(std::int32_t, m_iGlowTeam, "CGlowProperty->m_iGlowTeam");
	SCHEMA_ADD_FIELD(std::int32_t, m_nGlowRange, "CGlowProperty->m_nGlowRange");
	SCHEMA_ADD_FIELD(std::int32_t, m_nGlowRangeMin, "CGlowProperty->m_nGlowRangeMin");

	SCHEMA_ADD_FIELD(float, m_flGlowTime, "CGlowProperty->m_flGlowTime");
	SCHEMA_ADD_FIELD(float, m_flGlowStartTime, "CGlowProperty->m_flGlowStartTime");

	SCHEMA_ADD_FIELD(Vector_t, m_fGlowColor, "CGlowProperty->m_fGlowColor");

	SCHEMA_ADD_FIELD(Color_B, m_glowColorOverride, "CGlowProperty->m_glowColorOverride");

	MEM_PAD(0x18);
	C_CSPlayerPawn* m_pOwner;
};

class C_BaseModelEntity : public C_BaseEntity
{
public:
	CS_CLASS_NO_INITIALIZER(C_BaseModelEntity);

	SCHEMA_ADD_FIELD(CCollisionProperty, GetCollisionInstance, "C_BaseModelEntity->m_Collision");
	SCHEMA_ADD_FIELD(CGlowProperty, GetGlowProperty, "C_BaseModelEntity->m_Glow");
	SCHEMA_ADD_FIELD(Vector_t, GetViewOffset, "C_BaseModelEntity->m_vecViewOffset");
	SCHEMA_ADD_FIELD(GameTime_t, GetCreationTime, "C_BaseModelEntity->m_flCreateTime");
	SCHEMA_ADD_FIELD(GameTick_t, GetCreationTick, "C_BaseModelEntity->m_nCreationTick");
	SCHEMA_ADD_FIELD(CBaseHandle, GetMoveParent, "C_BaseModelEntity->m_hOldMoveParent");
	SCHEMA_ADD_FIELD(std::float_t, GetAnimTime, "C_BaseModelEntity->m_flAnimTime");
	SCHEMA_ADD_FIELD(std::float_t, GetSimulationTime, "C_BaseModelEntity->m_flSimulationTime");
};

class CPlayer_ItemServices;
class CPlayer_CameraServices;

class CPlayer_WeaponServices
{
public:
	SCHEMA_ADD_FIELD(CBaseHandle, GetActiveWeapon, "CPlayer_WeaponServices->m_hActiveWeapon");
	SCHEMA_ADD_FIELD(CUtlVector<CBaseHandle>, GetMyWeapons, "CPlayer_WeaponServices->m_hMyWeapons");


	[[nodiscard]] Vector_t GetWeaponShootPosition()
	{
		Vector_t ret = {};
		MEM::CallVFunc<void, 26>(this, &ret);
		return ret;
	}
};

class CCSPlayer_WeaponServices : public CPlayer_WeaponServices
{
public:
	CS_CLASS_NO_INITIALIZER(CCSPlayer_WeaponServices);

	SCHEMA_ADD_FIELD(GameTime_t, GetNextAttack,
	"CCSPlayer_WeaponServices->m_flNextAttack");

	SCHEMA_ADD_FIELD(bool, IsLookingAtWeapon,
	"CCSPlayer_WeaponServices->m_bIsLookingAtWeapon");

	SCHEMA_ADD_FIELD(bool, IsHoldingLookAtWeapon,
	"CCSPlayer_WeaponServices->m_bIsHoldingLookAtWeapon");

	SCHEMA_ADD_FIELD(uint32_t, GetOldTotalShootPositionHistoryCount,
	"CCSPlayer_WeaponServices->m_nOldTotalShootPositionHistoryCount");

	SCHEMA_ADD_FIELD(uint32_t, GetOldTotalInputHistoryCount,
	"CCSPlayer_WeaponServices->m_nOldTotalInputHistoryCount");

	SCHEMA_ADD_FIELD(void*, GetNetworkAnimTiming,
	"CCSPlayer_WeaponServices->m_networkAnimTiming");

	SCHEMA_ADD_FIELD(bool, IsBlockInspectUntilNextGraphUpdate,
	"CCSPlayer_WeaponServices->m_bBlockInspectUntilNextGraphUpdate");

};

struct CCSPlayerModernJump
{
	char pad_0000[16]; //0x0000
	int32_t m_nLastActualJumpPressTick; //0x0010
	float m_flLastActualJumpPressFrac; //0x0014
	int32_t m_nLastUsableJumpPressTick; //0x0018
	float m_flLastUsableJumpPressFrac; //0x001C
	int32_t m_nLastLandedTick; //0x0020
	float m_flLastLandedFrac; //0x0024
	Vector_t m_flLastLandedVelocity; //0x0028
};

class CPlayer_MovementServices
{
public:
	CS_CLASS_NO_INITIALIZER(CPlayer_MovementServices);

	// Getters
	SCHEMA_ADD_FIELD(float, m_flDuckAmount, "CCSPlayer_MovementServices->m_flDuckAmount");
	SCHEMA_ADD_FIELD(float, m_flStamina, "CCSPlayer_MovementServices->m_flStamina");
	SCHEMA_ADD_FIELD(bool, m_bOldJumpPressed, "CCSPlayer_MovementServices->m_bOldJumpPressed");
	SCHEMA_ADD_FIELD(float, m_flForwardMove, "CPlayer_MovementServices->m_flForwardMove");
	SCHEMA_ADD_FIELD(float, m_flLeftMove, "CPlayer_MovementServices->m_flLeftMove");
	SCHEMA_ADD_FIELD(float, m_flUpMove, "CPlayer_MovementServices->m_flUpMove");
	SCHEMA_ADD_FIELD(float, m_flCmdForwardMove, "CPlayer_MovementServices->m_flCmdForwardMove");
	SCHEMA_ADD_FIELD(float, m_flCmdLeftMove, "CPlayer_MovementServices->m_flCmdLeftMove");
	SCHEMA_ADD_FIELD(float, m_flCmdUpMove, "CPlayer_MovementServices->m_flCmdUpMove");
	//SCHEMA_ADD_FIELD(Vector& m_vecLastFinishTickViewAngles, "CPlayer_MovementServices->m_vecLastFinishTickViewAngles");
	SCHEMA_ADD_FIELD(float, m_flOffsetTickCompleteTime, "CCSPlayer_MovementServices->m_flOffsetTickCompleteTime");
	SCHEMA_ADD_FIELD(float, m_flOffsetTickStashedSpeed, "CCSPlayer_MovementServices->m_flOffsetTickStashedSpeed");
	SCHEMA_ADD_FIELD(int, m_nGameCodeHasMovedPlayerAfterCommand, "CCSPlayer_MovementServices->m_nGameCodeHasMovedPlayerAfterCommand");
	SCHEMA_ADD_FIELD(uint64_t, m_nQueuedButtonDownMask, "CCSPlayer_MovementServices->m_nGameCodeHasMovedPlayerAfterCommand");
	SCHEMA_ADD_FIELD(uint64_t, m_nQueuedButtonChangeMask, "CCSPlayer_MovementServices->m_nGameCodeHasMovedPlayerAfterCommand");
	SCHEMA_ADD_FIELD(uint64_t, m_nButtonDoublePressed, "CCSPlayer_MovementServices->m_nGameCodeHasMovedPlayerAfterCommand");
	SCHEMA_ADD_FIELD(uint64_t, m_nToggleButtonDownMask, "CCSPlayer_MovementServices->m_nGameCodeHasMovedPlayerAfterCommand");
	SCHEMA_ADD_FIELD(uint64_t, m_nButtonDownMaskPrev, "CCSPlayer_MovementServices->m_nGameCodeHasMovedPlayerAfterCommand");
	SCHEMA_ADD_FIELD(float, m_flMaxJumpHeightThisJump, "CCSPlayer_MovementServices->m_flMaxJumpHeightThisJump");
	SCHEMA_ADD_FIELD(float, m_flHeightAtJumpStart, "CCSPlayer_MovementServices->m_flHeightAtJumpStart");
	SCHEMA_ADD_FIELD(Vector_t, m_vecLastFinishTickViewAngles, "CPlayer_MovementServices->m_vecLastFinishTickViewAngles");
	SCHEMA_ADD_FIELD(CCSPlayerModernJump, GetModernJump, "CCSPlayer_MovementServices->m_ModernJump");
	SCHEMA_ADD_FIELD(float, m_flSurfaceFriction, "CPlayer_MovementServices_Humanoid->m_flSurfaceFriction");
	SCHEMA_ADD_FIELD(float, m_flAccumulatedJumpError, "CCSPlayer_MovementServices->m_flAccumulatedJumpError");
	SCHEMA_ADD_FIELD(bool, m_bJumpApexPending, "CCSPlayer_MovementServices->m_bJumpApexPending");

	//SCHEMA_ADD_OFFSET(C_CSPlayerPawn*, m_pPawn, 0x30);
	//SCHEMA_ADD_OFFSET(CInButtonState&, m_ButtonState, 0x50);
	SCHEMA_ADD_OFFSET(CInButtonState&, m_ButtonState, 0x50);

	void UpdateButtonState(CUserCmd* cmd)
	{
		MEM::CallVFunc<void, 30>(this, cmd);
	}

	void* SetCurrentCommand(CUserCmd* cmd)
	{
		return MEM::CallVFunc<void*, 47U>(this, cmd);
	}

	void* ResetCurrentCommand()
	{
		return MEM::CallVFunc<void*, 48U>(this);
	}

	void* SetMoveData(CUserCmd* cmd, CMoveData* movedata)
	{
		//return MEM::CallVFunc<__int64, 39U>(this, cmd, movedata);
		static auto ResetMoveDatafn = reinterpret_cast<void* (__fastcall*)(void*, CUserCmd*, CMoveData*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 56 57 41 54 41 56 41 57 48 83 EC 40 48 83 79 ? ? 49 8B F0 4C 8B FA 48 8B F9")));
		return ResetMoveDatafn(this, cmd, movedata);
	}

	CMoveData* ResetMoveData()
	{
		static auto ResetMoveDatafn = reinterpret_cast<CMoveData * (__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 57 48 83 EC 50 48 8B DA 48 8B F9 E8 ? ? ? ? 33")));
		return ResetMoveDatafn(this);
	}

	CMoveData* ResetMoveData2()
	{
		return MEM::CallVFunc<CMoveData*, 38U>(this);
	}

	void* SetupMove(CUserCmd* cmd, CMoveData* data)
	{
		return MEM::CallVFunc<void*, 39U>(this, cmd, data);
	}
	//"CPlayer_MovementServices::DoMovement::Subtick"
	void ProcessMovementMain(CUserCmd* cmd, CMoveData* data)
	{
		static auto ProcessMovementMainfn = reinterpret_cast<void(__fastcall*)(void*, CUserCmd*, CMoveData*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 53 56 48 81 EC ? ? ? ? 0F 29 78 A8 49 8B F0 48 89 68 10")));
		return ProcessMovementMainfn(this, cmd, data);
	}

	void* CheckGround(double interval_per_tick)
	{
		return MEM::CallVFunc<void*, 50U>(this, interval_per_tick);
	}

	void FinishMove(CUserCmd* cmd, CMoveData* data)
	{
		return MEM::CallVFunc<void, 43U>(this, cmd, data);
	}

	void process_input_buttons(CUserCmd* cmd, CMoveData* move_data);

	void RunCommand(CUserCmd* pCmd)
	{
		MEM::CallVFunc<void, 32U>(this, pCmd);
	}

	bool ShouldCorrectTickCount()
	{
		return MEM::CallVFunc<bool, 49U>(this);
	}
	//"CPlayer_MovementServices->DoMovement()"
	void ProcessMovement(CUserCmd* cmd)
	{
		static auto ProcessMovementfn = reinterpret_cast<void(__fastcall*)(void*, CUserCmd*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 53 55 56 57 41 54 41 55 41 56 41 57 48 81 EC ? ? ? ? 8B AA")));
		ProcessMovementfn(this, cmd);
	}

	void ProcessMovementRecoded(CUserCmd* cmd, CMoveData& move_data);


	BBox_t* GetCollistionBounds()
	{
		if (!this)
			return NULL;
		static auto GetBboxFn = reinterpret_cast<BBox_t * (__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 48 83 79 ? ? 48 8B D9 75 05 E8 ? ? ? ? 48 8B 4B 38 E8 ? ? ? ? 84 C0 74 0F E8 ? ? ? ? 48 83 C0 48 48 83 C4 20 5B C3 80 BB")));
		return GetBboxFn(this);
	}

	BBox_t* GetCollistionBounds2()
	{
		if (!this)
			return NULL;
		static auto GetBbox2Fn = reinterpret_cast<BBox_t * (__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 48 83 79 ? ? 48 8B D9 75 05 E8 ? ? ? ? 48 8B 4B 38 E8 ? ? ? ? 84 C0 74 0F E8 ? ? ? ? 48 83 C0 54 48 83 C4 20 5B C3 80 BB")));
		return GetBbox2Fn(this);
	}

	void* GetPtr_1(int& saved_tickcount)
	{
		static auto GetPtr_1fn = reinterpret_cast<void*(__fastcall*)(void*, int&)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B 41 38 48 8B 48 10 8B 41 38 89 02 48 8B C2 C3")));
		return GetPtr_1fn(this, saved_tickcount);
	}

	void* vTable; //0x0000
	void* playerpawn; //0x0008
	char pad_0010[40]; //0x0010
	void* playerpawn2; //0x0038
	void* waterservice; //0x0040
	char pad_0048[8]; //0x0048
	void* buttonstate; //0x0050
	uint64_t m_nValue; //0x0058
	uint64_t nValueChanged; //0x0060
	uint64_t nValueScroll; //0x0068
	char pad_0070[1496]; //0x0070
	int32_t SomeVariable; //0x0648
	char pad_064C[356]; //0x064C
	BBox_t MovementBounds; //0x07B0



};

class CPlayer_ObserverServices {
public:
	SCHEMA_ADD_FIELD(CBaseHandle, GetTargetHandle, "CPlayer_ObserverServices->m_hObserverTarget");
	SCHEMA_ADD_FIELD(std::uint8_t, GetObserverMode, "CPlayer_ObserverServices->m_iObserverMode");
};

class CPlayer_MovementServicesServer
{
public:
	//"CPlayer_MovementServices->DoMovement()"
	void ProcessMovement(CUserCmd* cmd)
	{
		static auto ProcessMovementfn = reinterpret_cast<void(__fastcall*)(void*, CUserCmd*)>(MEM::FindPattern(SERVER_DLL, CS_XOR("48 8B C4 48 89 58 18 55 56 57 41 54 41 55 41 56 41 57 48 81 EC")));
		ProcessMovementfn(this, cmd);
	}
};

class C_BasePlayerPawn : public C_BaseModelEntity
{
public:
	CS_CLASS_NO_INITIALIZER(C_BasePlayerPawn);
	SCHEMA_ADD_FIELD(CPlayer_MovementServices*, GetMovementServices, "C_BasePlayerPawn->m_pMovementServices");
	SCHEMA_ADD_FIELD(CPlayer_ObserverServices*, GetObserverServices, "C_BasePlayerPawn->m_pObserverServices");
	SCHEMA_ADD_FIELD(CBaseHandle, GetControllerHandle, "C_BasePlayerPawn->m_hController");
	SCHEMA_ADD_FIELD(CBaseHandle, GetDefaultControllerHandle, "C_BasePlayerPawn->m_hDefaultController");
	/*SCHEMA_ADD_FIELD(GameTime_t, GetNextAttack, "CCSPlayer_WeaponServices->m_flNextAttack");
	SCHEMA_ADD_FIELD(CBaseHandle, GetControllerHandle, "C_BasePlayerPawn->m_hController");
	SCHEMA_ADD_FIELD(CCSPlayer_WeaponServices*, GetWeaponServices, "C_BasePlayerPawn->m_pWeaponServices");
	SCHEMA_ADD_FIELD(CPlayer_ItemServices*, GetItemServices, "C_BasePlayerPawn->m_pItemServices");
	SCHEMA_ADD_FIELD(CPlayer_CameraServices*, GetCameraServices, "C_BasePlayerPawn->m_pCameraServices");
	SCHEMA_ADD_FIELD(Vector_t, GetOldOrigin, "C_BasePlayerPawn->m_vOldOrigin");*/
	SCHEMA_ADD_OFFSET(CPlayer_MovementServicesServer*, GetMovementServicesServer, 0xB50);
};

class CCSPlayer_ViewModelServices;

class C_CSPlayerPawnBase : public C_BasePlayerPawn

{
public:
	[[nodiscard]] C_CSWeaponBase* GetActiveWeapon();
	CS_CLASS_NO_INITIALIZER(C_CSPlayerPawnBase);

	SCHEMA_ADD_FIELD(CCSPlayer_ViewModelServices*, GetViewModelServices, "C_CSPlayerPawnBase->m_pViewModelServices");
	SCHEMA_ADD_FIELD(float, GetLowerBodyYawTarget, "C_CSPlayerPawnBase->m_flLowerBodyYawTarget");
	SCHEMA_ADD_FIELD(float, GetFlashMaxAlpha, "C_CSPlayerPawnBase->m_flFlashMaxAlpha");
	SCHEMA_ADD_FIELD(float, GetFlashDuration, "C_CSPlayerPawnBase->m_flFlashDuration");
	SCHEMA_ADD_FIELD(Vector_t, GetLastSmokeOverlayColor, "C_CSPlayerPawnBase->m_vLastSmokeOverlayColor");
	SCHEMA_ADD_FIELD(int, GetSurvivalTeam, "C_CSPlayerPawnBase->m_nSurvivalTeam"); // danger zone
	SCHEMA_ADD_FIELD(float, LastSpawnTimeIndex, "C_CSPlayerPawnBase->m_flLastSpawnTimeIndex");


	void RunCommandMovement(CUserCmd* pCmd, CMoveData& move_data);
	SCHEMA_ADD_OFFSET(std::uint64_t, GetPlayerSolidMask, 0xD50);
};

class CModelState
{
public:
	MEM_PAD(0x80);
	uintptr_t m_pBoneArray;
	MEM_PAD(0x18);
	//CStrongHandle<CModel> m_modelHandle;

	SCHEMA_ADD_FIELD(uintptr_t, GetBoneArray, "CModelState->m_pBoneArray");
	SCHEMA_ADD_FIELD(C_NetworkUtlVectorBase<int32_t>, m_nBodyGroupChoices, "CModelState->m_nBodyGroupChoices");
	SCHEMA_ADD_FIELD(std::uint64_t, GetMeshGroupMask, "CModelState->m_MeshGroupMask");
	SCHEMA_ADD_FIELD(CUtlString, m_ModelName, "CModelState->m_ModelName");
	SCHEMA_ADD_FIELD(CStrongHandle<CModel>, m_modelHandle, "CModelState->m_hModel");
};

class CSkeletonInstance
{
public:
	SCHEMA_ADD_FIELD(CModelState, GetModelState, "CSkeletonInstance->m_modelState");

	SCHEMA_ADD_FIELD(bool, IsAnimationEnabled, "CSkeletonInstance->m_bIsAnimationEnabled");
	SCHEMA_ADD_FIELD(bool, UseParentRenderBounds, "CSkeletonInstance->m_bUseParentRenderBounds");
	SCHEMA_ADD_FIELD(bool, DisableSolidCollisionsForHierarchy, "CSkeletonInstance->m_bDisableSolidCollisionsForHierarchy");

	SCHEMA_ADD_FIELD(bool, IsDirtyMotionType, "CSkeletonInstance->m_bDirtyMotionType");
	SCHEMA_ADD_FIELD(bool, IsGeneratingLatchedParentSpaceState, "CSkeletonInstance->m_bIsGeneratingLatchedParentSpaceState");

	SCHEMA_ADD_FIELD(uint8_t, GetHitboxSet, "CSkeletonInstance->m_nHitboxSet");

	char pad_0000[344]; //0x0000
	void* dwadawd; //0x0158
	char pad_0160[40]; //0x0160
	void* wadawd; //0x0188
	char pad_0190[32]; //0x0190
	void* N00000085; //0x01B0
	char pad_01B8[8]; //0x01B8
	Matrix2x4_t* m_bone_cache; //0x01C0

public:
	void CalcWorldSpaceBones(unsigned int Mask)
	{
		static auto CalcWorldSpaceBones = reinterpret_cast<void(__fastcall*)(void*, unsigned int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 4C 24 ? 55 53 56 57 41 54 41 55 41 56 41 57 B8 ? ? ? ? E8 ? ? ? ? 48 2B E0 48 8D 6C 24 ? 48 8B 81")));
		CalcWorldSpaceBones(this, Mask);
	}
};

struct C_UtlVector_Punch
{
	uint32_t Count;
	char pad[4];
	uint64_t Data;
};

// https://www.unknowncheats.me/forum/4693558-post1.html
class CCSPlayer_AimPunchServices
{
public:
	SCHEMA_ADD_FIELD_OFFSET(C_UtlVector_Punch, m_aimPunchCache, "CCSPlayer_AimPunchServices->m_unpredictableBaseTick", -0x18);

	QAngle_t GetAimPuchAngle()
	{
		auto Cache = this->m_aimPunchCache();
		if (Cache.Count > 0 && Cache.Count < 0xFFFF && Cache.Data != 0)
		{
			uint64_t lastElementAddr = Cache.Data + (static_cast<uint64_t>(Cache.Count) - 1) * 12;
			return *reinterpret_cast<QAngle_t*>(lastElementAddr);
		}
	}
};

class C_EconItemView;

class C_CSPlayerPawn : public C_CSPlayerPawnBase
{
public:
	CS_CLASS_NO_INITIALIZER(C_CSPlayerPawn);
	[[nodiscard]] C_CSWeaponBase* GetActiveWeapon();
	[[nodiscard]] bool IsOtherEnemy(C_CSPlayerPawn*);
	[[nodiscard]] bool CanSeePlayer(C_CSPlayerPawn* player, const Vector_t& pos);
	[[nodiscard]] int GetAssociatedTeam();
	[[nodiscard]] bool CanAttack(const float);
	[[nodiscard]] std::uint32_t GetOwnerHandleIndex();
	[[nodiscard]] std::uint16_t GetCollisionMask();
	[[nodiscard]] std::uint32_t GetEntityHandle();
	[[nodiscard]] Vector_t GetEyePosition(bool bLocal = false);
	SCHEMA_ADD_FIELD(std::ptrdiff_t, GetBulletServices, "C_CSPlayerPawn->m_pBulletServices");
	SCHEMA_ADD_FIELD(CCSPlayer_AimPunchServices*, GetAimPunchServices, "C_CSPlayerPawn->m_pAimPunchServices");
	SCHEMA_ADD_FIELD(bool, IsScoped, "C_CSPlayerPawn->m_bIsScoped");
	SCHEMA_ADD_FIELD(bool, IsDefusing, "C_CSPlayerPawn->m_bIsDefusing");
	SCHEMA_ADD_FIELD(bool, IsGrabbingHostage, "C_CSPlayerPawn->m_bIsGrabbingHostage");
	SCHEMA_ADD_FIELD(bool, IsWaitForNoAttack, "C_CSPlayerPawn->m_bWaitForNoAttack");
	SCHEMA_ADD_FIELD(bool, IsBuyMenuOpen, "C_CSPlayerPawn->m_bIsBuyMenuOpen");
	SCHEMA_ADD_FIELD(int, GetShotsFired, "C_CSPlayerPawn->m_iShotsFired");
	SCHEMA_ADD_FIELD(std::int32_t, GetArmorValue, "C_CSPlayerPawn->m_ArmorValue");
	SCHEMA_ADD_FIELD(bool, HasGunGameImmunity, "C_CSPlayerPawn->m_bGunGameImmunity");
	SCHEMA_ADD_FIELD(CCSPlayer_WeaponServices*, GetWeaponServices, "C_BasePlayerPawn->m_pWeaponServices");
	SCHEMA_ADD_FIELD(CBaseHandle, HudModelArms, "C_CSPlayerPawn->m_hHudModelArms");
	SCHEMA_ADD_FIELD(bool, NeedToReApplyGloves, "C_CSPlayerPawn->m_bNeedToReApplyGloves");
	SCHEMA_ADD_ARRAY(C_EconItemView, EconGloves, "C_CSPlayerPawn->m_EconGloves");

	[[nodiscard]] bool IsLocalPlayerPawn();

	bool IsAlive()
	{
		if (!this)
			return false;

		return this->GetHealth() > 0; //m_lifeState() == LIFE_ALIVE;
	}

	void SetBodyGroup(const char* name = CS_XOR("first_or_third_person"))
	{
		static auto SetBodyGroupFn = reinterpret_cast<void(__fastcall*)(void*, const char*, unsigned int)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? EB 0C 48 8B CF")), 0x1));
		SetBodyGroupFn(this, name, 1);
	}

	void UpdateBodyGroupChoice()
	{
		static auto UpdateBodyGroupChoiceFn = reinterpret_cast<void(__fastcall*)(void*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B 9C 24 ? ? ? ? 4C 8B B4 24 ? ? ? ? 48 83 C4 60 5F")), 0x1));
		UpdateBodyGroupChoiceFn(this);
	}

	bool EntityThinks()
	{
		return MEM::CallVFunc<bool, 320U>(this);
	}

};

class CBaseAnimGraph : public C_BaseModelEntity
{
public:
	CS_CLASS_NO_INITIALIZER(CBaseAnimGraph);

	SCHEMA_ADD_FIELD(bool, IsClientRagdoll, "CBaseAnimGraph->m_bClientRagdoll");
};

class C_BaseFlex : public CBaseAnimGraph
{
public:
	CS_CLASS_NO_INITIALIZER(C_BaseFlex);
	/* not implemented */
};

// Add this to entity.h after the C_Inferno class definition
class C_SmokeGrenadeProjectile : public C_BaseFlex
{
public:
	CS_CLASS_NO_INITIALIZER(C_SmokeGrenadeProjectile);

	// Smoke effect timing
	SCHEMA_ADD_FIELD(std::int32_t, GetSmokeEffectTickBegin, "C_SmokeGrenadeProjectile->m_nSmokeEffectTickBegin");
	SCHEMA_ADD_FIELD(bool, DidSmokeEffect, "C_SmokeGrenadeProjectile->m_bDidSmokeEffect");
	SCHEMA_ADD_FIELD(std::int32_t, GetRandomSeed, "C_SmokeGrenadeProjectile->m_nRandomSeed");

	// Smoke color and detonation
	SCHEMA_ADD_FIELD(Vector_t, GetSmokeColor, "C_SmokeGrenadeProjectile->m_vSmokeColor");
	SCHEMA_ADD_FIELD(Vector_t, GetSmokeDetonationPos, "C_SmokeGrenadeProjectile->m_vSmokeDetonationPos");

	// Voxel data for smoke volume
	SCHEMA_ADD_FIELD(void*, GetVoxelFrameData, "C_SmokeGrenadeProjectile->m_VoxelFrameData");
	SCHEMA_ADD_FIELD(std::int32_t, GetVoxelFrameDataSize, "C_SmokeGrenadeProjectile->m_nVoxelFrameDataSize");
	SCHEMA_ADD_FIELD(std::int32_t, GetVoxelUpdate, "C_SmokeGrenadeProjectile->m_nVoxelUpdate");

	// Smoke state
	SCHEMA_ADD_FIELD(bool, IsSmokeVolumeDataReceived, "C_SmokeGrenadeProjectile->m_bSmokeVolumeDataReceived");
	SCHEMA_ADD_FIELD(bool, IsSmokeEffectSpawned, "C_SmokeGrenadeProjectile->m_bSmokeEffectSpawned");

	// Helper methods for ESP
	[[nodiscard]] bool IsActive()
	{
		return DidSmokeEffect() && IsSmokeEffectSpawned();
	}

	[[nodiscard]] float GetRadius()
	{
		// Smoke radius is typically around 150-180 units
		// You can make this configurable via a convar or variable
		return 160.f; // Standard CS2 smoke radius
	}

	[[nodiscard]] Vector_t GetSmokeOrigin()
	{
		Vector_t detonationPos = GetSmokeDetonationPos();
		if (!detonationPos.IsZero())
			return detonationPos;

		// Fallback to entity origin
		CGameSceneNode* pNode = GetGameSceneNode();
		if (pNode)
			return pNode->GetAbsOrigin();

		return Vector_t{};
	}

};

class CBasePlayerController : public C_BaseModelEntity
{
public:
	CS_CLASS_NO_INITIALIZER(CBasePlayerController);

	SCHEMA_ADD_FIELD(std::uint64_t, GetSteamId, "CBasePlayerController->m_steamID");
	SCHEMA_ADD_FIELD(std::uint32_t, GetTickBase, "CBasePlayerController->m_nTickBase");
	SCHEMA_ADD_FIELD(CBaseHandle, GetPawnHandle, "CBasePlayerController->m_hPawn");
	SCHEMA_ADD_FIELD(bool, IsLocalPlayerController, "CBasePlayerController->m_bIsLocalPlayerController");
};

// forward decleration
class C_CSWeaponBaseGun;
class C_BasePlayerWeapon;

class CCSPlayerController : public CBasePlayerController
{
public:
	CS_CLASS_NO_INITIALIZER(CCSPlayerController);

	[[nodiscard]] static CCSPlayerController* GetLocalPlayerController();
	// @note: always get origin from pawn not controller
	[[nodiscard]] const Vector_t& GetPawnOrigin();

	SCHEMA_ADD_FIELD(CBaseHandle, GetObserverPawn, "CCSPlayerController->m_hObserverPawn");
	SCHEMA_ADD_FIELD(std::uint32_t, GetPing, "CCSPlayerController->m_iPing");
	SCHEMA_ADD_FIELD(const char*, GetSanitizedPlayerName, "CCSPlayerController->m_sSanitizedPlayerName"); // CUtlString !!!
	SCHEMA_ADD_FIELD(std::int32_t, GetPawnHealth, "CCSPlayerController->m_iPawnHealth");
	SCHEMA_ADD_FIELD(std::int32_t, GetPawnArmor, "CCSPlayerController->m_iPawnArmor");
	SCHEMA_ADD_FIELD(bool, IsPawnHasDefuser, "CCSPlayerController->m_bPawnHasDefuser");
	SCHEMA_ADD_FIELD(bool, IsPawnHasHelmet, "CCSPlayerController->m_bPawnHasHelmet");
	SCHEMA_ADD_FIELD(bool, IsPawnAlive, "CCSPlayerController->m_bPawnIsAlive");
	SCHEMA_ADD_FIELD(CBaseHandle, GetPlayerPawnHandle, "CCSPlayerController->m_hPlayerPawn");
	SCHEMA_ADD_FIELD_OFFSET(CUserCmd*, GetCurrentCommand, "CBasePlayerController->m_steamID", -0x8);
	SCHEMA_ADD_OFFSET(void*, pPredSomeData, 0x16D);

	void SetPlayerTickBase(int nTickBase);
	void PhysicsRunThink();

	void CustomPredictionRecoded(CUserCmd* pCmd, CMoveData& move_data);
};

class C_AttributeList
{
public:
	SCHEMA_ADD_FIELD(std::uintptr_t, Attributes, "CAttributeList->m_Attributes");
};

class C_EconItemView
{
public:
	CS_CLASS_NO_INITIALIZER(C_EconItemView);

	SCHEMA_ADD_FIELD(std::uint16_t, GetItemDefinitionIndex, "C_EconItemView->m_iItemDefinitionIndex");
	SCHEMA_ADD_FIELD(std::uint64_t, GetItemID, "C_EconItemView->m_iItemID");
	SCHEMA_ADD_FIELD(std::uint32_t, GetItemIDHigh, "C_EconItemView->m_iItemIDHigh");
	SCHEMA_ADD_FIELD(std::uint32_t, GetItemIDLow, "C_EconItemView->m_iItemIDLow");
	SCHEMA_ADD_FIELD(std::uint32_t, GetAccountID, "C_EconItemView->m_iAccountID");
	SCHEMA_ADD_FIELD(std::uint32_t, GetItemQuality, "C_EconItemView->m_iEntityQuality");
	SCHEMA_ADD_FIELD(bool, bInitialized, "C_EconItemView->m_bInitialized");
	SCHEMA_ADD_FIELD(bool, bDisallowSOC, "C_EconItemView->m_bDisallowSOC");
	SCHEMA_ADD_FIELD(bool, bRestoreCustomMaterialAfterPrecache, "C_EconItemView->m_bRestoreCustomMaterialAfterPrecache");
	SCHEMA_ADD_ARRAY(char, CustomName, "C_EconItemView->m_szCustomName");
	SCHEMA_ADD_ARRAY(C_AttributeList, GetAttributeList, "C_EconItemView->m_AttributeList");
	SCHEMA_ADD_OFFSET(std::uintptr_t, NameDescriptor_ptr, 0x200);

	bool IsKnife(bool exclude_default)
	{
		const auto ItemDefinition = this->GetItemDefinitionIndex();
		return exclude_default ? ItemDefinition >= WEAPON_BAYONET && ItemDefinition <= WEAPON_KNIFEKUKRI : (ItemDefinition >= WEAPON_BAYONET && ItemDefinition <= WEAPON_KNIFEKUKRI) || ItemDefinition == WEAPON_KNIFE || ItemDefinition == WEAPON_KNIFE_T;
	}

	bool IsGrenade()
	{
		const auto ItemDefinition = this->GetItemDefinitionIndex();
		return ItemDefinition >= WEAPON_FLASHBANG && ItemDefinition <= WEAPON_INCDENDIARY;
	}

	bool IsC4()
	{
		return this->GetItemDefinitionIndex() == WEAPON_C4;
	}

	std::string GetWeaponName() noexcept
	{
		if (!this)
			return CS_XOR("");

		const int DefinitionIndex = this->GetItemDefinitionIndex();

		switch (DefinitionIndex)
		{
		case WEAPON_DEAGLE:
			return CS_XOR("DesertEagle");
		case WEAPON_AUG:
			return CS_XOR("Aug");
		case WEAPON_G3SG1:
			return CS_XOR("G3SG1");
		case WEAPON_MAC10:
			return CS_XOR("MAC10");
		case WEAPON_P90:
			return CS_XOR("P90");
		case WEAPON_SSG08:
			return CS_XOR("SSG08");
		case WEAPON_SCAR20:
			return CS_XOR("SCAR20");
		case WEAPON_UMP:
			return CS_XOR("UMP45");
		case WEAPON_DUAL_BERETTAS:
			return CS_XOR("Elites");
		case WEAPON_FAMAS:
			return CS_XOR("Famas");
		case WEAPON_FIVE_SEVEN:
			return CS_XOR("FiveSeven");
		case WEAPON_GALIL:
			return CS_XOR("GalilAR");
		case WEAPON_M4A1_S:
			return CS_XOR("M4_SILENCER");
		case WEAPON_M4A4:
			return CS_XOR("M4A1");
		case WEAPON_P250:
			return CS_XOR("P250");
		case WEAPON_M249:
			return CS_XOR("M249");
		case WEAPON_XM1024:
			return CS_XOR("XM1014");
		case WEAPON_GLOCK:
			return CS_XOR("Glock18");
		case WEAPON_USP_S:
			return CS_XOR("USP_SILENCER");
		case WEAPON_HKP2000:
			return CS_XOR("HKP2000");
		case WEAPON_AK47:
			return CS_XOR("AK47");
		case WEAPON_AWP:
			return CS_XOR("AWP");
		case WEAPON_BIZON:
			return CS_XOR("Bizon");
		case WEAPON_MAG7:
			return CS_XOR("Mag7");
		case WEAPON_NEGEV:
			return CS_XOR("Negev");
		case WEAPON_SAWEDOFF:
			return CS_XOR("SawedOff");
		case WEAPON_TEC9:
			return CS_XOR("Tec9");
		case WEAPON_TASER:
			return CS_XOR("Taser");
		case WEAPON_NOVA:
			return CS_XOR("Nova");
		case WEAPON_CZ75:
			return CS_XOR("CZ75");
		case WEAPON_SG553:
			return CS_XOR("SG556");
		case WEAPON_REVOLVER:
			return CS_XOR("REVOLVER");
		case WEAPON_MP7:
			return CS_XOR("MP7");
		case WEAPON_MP9:
			return CS_XOR("MP9");
		case WEAPON_MP5SD:
			return CS_XOR("MP5SD");
		case WEAPON_HEGRENADE:
			return CS_XOR("HE_Grenade");
		case WEAPON_SMOKE:
			return CS_XOR("Smoke_Grenade");
		case WEAPON_MOLOTOV:
			return CS_XOR("MOLOTOV");
		case WEAPON_INCDENDIARY:
			return CS_XOR("IncGrenade");
		case WEAPON_FLASHBANG:
			return CS_XOR("FLASHBANG");
		case WEAPON_DECOY:
			return CS_XOR("DECOY");
		case WEAPON_C4:
			return CS_XOR("C4");
		case WEAPON_KNIFE_T:
		case WEAPON_KNIFE:
		case WEAPON_BAYONET:
		case WEAPON_KNIFECSS:
		case WEAPON_KNIFEFLIP:
		case WEAPON_KNIFEGUT:
		case WEAPON_KNIFEKARAMBIT:
		case WEAPON_KNIFEM9BAYONET:
		case WEAPON_KNIFETACTICAL:
		case WEAPON_KNIFEFALCHION:
		case WEAPON_KNIFESURVIVALBOWIE:
		case WEAPON_KNIFEBUTTERFLY:
		case WEAPON_KNIFEPUSH:
		case WEAPON_KNIFECORD:
		case WEAPON_KNIFECANIS:
		case WEAPON_KNIFEURSUS:
		case WEAPON_KNIFEGYPSYJACKKNIFE:
		case WEAPON_KNIFEOUTDOOR:
		case WEAPON_KNIFESTILETTO:
		case WEAPON_KNIFEWIDOWMAKER:
		case WEAPON_KNIFESKELETON:
		case WEAPON_KNIFEKUKRI:
			return CS_XOR("Knife");
		default:
			return CS_XOR("");
		}
		return CS_XOR("");
	}

	c_paint_kit* ConstructPaintKit()
	{
		static auto ConstructPaintKitFn = reinterpret_cast<c_paint_kit * (__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 56 48 83 EC ? 48 8B 01 FF 50")));

		if (ConstructPaintKitFn)
		{
			return ConstructPaintKitFn(this);
		}

		return nullptr;
	}

};

static std::uint32_t murmur_hash2(const void* key, int len, std::uint32_t seed)
{
	const std::uint32_t m = 0x5bd1e995;
	const int r = 24;
	std::uint32_t h = seed ^ len;
	const unsigned char* data = (const unsigned char*)key;

	while (len >= 4)
	{
		std::uint32_t k = *(std::uint32_t*)data;
		k *= m;
		k ^= k >> r;
		k *= m;
		h *= m;
		h ^= k;
		data += 4;
		len -= 4;
	}

	switch (len)
	{
	case 3:
		h ^= data[2] << 16;
		[[fallthrough]];
	case 2:
		h ^= data[1] << 8;
		[[fallthrough]];
	case 1:
		h ^= data[0];
		h *= m;
	}

	h ^= h >> 13;
	h *= m;
	h ^= h >> 15;
	return h;
}

static std::uint32_t string_token_hash(const char* str)
{
	if (!str)
		return 0;
	int len = (int)strlen(str);
	char* lower = (char*)_malloca(len + 1);
	if (!lower)
		return 0;
	for (int i = 0; i < len; i++)
	{
		char c = str[i];
		lower[i] = (c >= 'A' && c <= 'Z') ? (c + 32) : c;
	}
	lower[len] = '\0';
	std::uint32_t hash = murmur_hash2(lower, len, 0x31415926);
	_freea(lower);
	return hash;
}

class C_AttributeContainer
{
public:
	SCHEMA_ADD_ARRAY(C_EconItemView, GetItem, "C_AttributeContainer->m_Item");
};

class C_EconEntity : public C_BaseEntity
{
public:
	SCHEMA_ADD_ARRAY(C_AttributeContainer, GetAttributeManager, "C_EconEntity->m_AttributeManager");
	SCHEMA_ADD_FIELD(int, FallbackPaintKit, "C_EconEntity->m_nFallbackPaintKit");
	SCHEMA_ADD_FIELD(int, FallbackSeed, "C_EconEntity->m_nFallbackSeed");
	SCHEMA_ADD_FIELD(float, flFallbackWear, "C_EconEntity->m_flFallbackWear");
	SCHEMA_ADD_FIELD(int, nFallbackStatTrak, "C_EconEntity->m_nFallbackStatTrak");
	SCHEMA_ADD_FIELD(std::uint32_t, m_OriginalOwnerXuidLow, "C_EconEntity->m_OriginalOwnerXuidLow");
	SCHEMA_ADD_FIELD(std::uint32_t, m_OriginalOwnerXuidHigh, "C_EconEntity->m_OriginalOwnerXuidHigh");
	SCHEMA_ADD_FIELD(CBaseHandle, GetViewModelAttachmentHandle, "C_EconEntity->m_hViewmodelAttachment");

	uint64_t get_original_owner_xuid() {
		return (static_cast<uint64_t>(m_OriginalOwnerXuidHigh()) << 32) | m_OriginalOwnerXuidLow();
	}

	void UpdateSubclass(uint16_t def_index = 0)
	{
		static auto UpdateSubclassfn = reinterpret_cast<void(__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("4C 8B DC 53 48 81 EC ?? ?? ?? ?? 48 8B 41")));

		if (def_index != 0)
		{
			char buf[16];
			sprintf_s(buf, "%d", def_index);
			uint32_t hash = string_token_hash(buf);
			GetSubClass() = hash;
		}

		UpdateSubclassfn(this);
	}

	void UpdateSkin(bool force = true)
	{
		MEM::CallVFunc<void, 113U>(this, force);
	}

	// #STR: "Re-creating weapon hudmodel due to vdata subclass model ch
	void UpdateWeaponData()
	{
		MEM::CallVFunc<void*, 200U>(this);
	}

	void UpdateComposite(bool force = true)
	{
		MEM::CallVFunc<void, 10U>(this, force);
	}

	C_EconItemView* get_econ_item_view() {
		return this->GetAttributeManager()->GetItem();
	}

	void AddNametagEntity() {
		static auto AddNametagEntityfn = reinterpret_cast<void(__fastcall*)(void*, void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 55 53 41 56 48 8D AC 24 ? ? ? ? 48 81 EC ? ? ? ? 48 8B DA 4C 8B")));

		if (AddNametagEntityfn) {
			AddNametagEntityfn(this, this->get_econ_item_view());
		}
	}
};

class C_BasePlayerWeapon : public C_EconEntity
{
public:
	CS_CLASS_NO_INITIALIZER(C_BasePlayerWeapon);

	SCHEMA_ADD_FIELD(GameTick_t, GetNextPrimaryAttackTick, "C_BasePlayerWeapon->m_nNextPrimaryAttackTick");
	SCHEMA_ADD_FIELD(float, GetNextPrimaryAttackTickRatio, "C_BasePlayerWeapon->m_flNextPrimaryAttackTickRatio");
	SCHEMA_ADD_FIELD(GameTick_t, GetNextSecondaryAttackTick, "C_BasePlayerWeapon->m_nNextSecondaryAttackTick");
	SCHEMA_ADD_FIELD(float, GetNextSecondaryAttackTickRatio, "C_BasePlayerWeapon->m_flNextSecondaryAttackTickRatio");
	SCHEMA_ADD_FIELD(std::int32_t, GetClip1, "C_BasePlayerWeapon->m_iClip1");
	SCHEMA_ADD_FIELD(std::int32_t, GetClip2, "C_BasePlayerWeapon->m_iClip2");
};

class C_Inferno : public C_BaseModelEntity
{
public:
	CS_CLASS_NO_INITIALIZER(C_Inferno);

	// Fire effect & particles
	SCHEMA_ADD_FIELD(std::uint32_t, GetFireDamageEffect, "C_Inferno->m_nfxFireDamageEffect"); // ParticleIndex_t
	SCHEMA_ADD_FIELD(void*, GetInfernoPointsSnapshot, "C_Inferno->m_hInfernoPointsSnapshot"); // CStrongHandle<InfoForResourceTypeIParticleSnapshot>
	SCHEMA_ADD_FIELD(void*, GetInfernoFillerPointsSnapshot, "C_Inferno->m_hInfernoFillerPointsSnapshot");
	SCHEMA_ADD_FIELD(void*, GetInfernoOutlinePointsSnapshot, "C_Inferno->m_hInfernoOutlinePointsSnapshot");
	SCHEMA_ADD_FIELD(void*, GetInfernoClimbingOutlinePointsSnapshot, "C_Inferno->m_hInfernoClimbingOutlinePointsSnapshot");
	SCHEMA_ADD_FIELD(void*, GetInfernoDecalsSnapshot, "C_Inferno->m_hInfernoDecalsSnapshot");

	// Fire positions (array of 64 vectors)
	// Note: SCHEMA doesn't directly support arrays, so we'll use offset directly
	Vector_t* GetFirePositions()
	{
		return reinterpret_cast<Vector_t*>(reinterpret_cast<std::uintptr_t>(this) + 0x1018);
	}

	Vector_t* GetFireParentPositions()
	{
		return reinterpret_cast<Vector_t*>(reinterpret_cast<std::uintptr_t>(this) + 0x1318);
	}

	bool* GetFireIsBurning()
	{
		return reinterpret_cast<bool*>(reinterpret_cast<std::uintptr_t>(this) + 0x1618);
	}

	Vector_t* GetBurnNormal()
	{
		return reinterpret_cast<Vector_t*>(reinterpret_cast<std::uintptr_t>(this) + 0x1658);
	}

	SCHEMA_ADD_FIELD(std::int32_t, GetFireCount, "C_Inferno->m_fireCount");
	SCHEMA_ADD_FIELD(std::int32_t, GetInfernoType, "C_Inferno->m_nInfernoType");
	SCHEMA_ADD_FIELD(float, GetFireLifetime, "C_Inferno->m_nFireLifetime");
	SCHEMA_ADD_FIELD(bool, IsInPostEffectTime, "C_Inferno->m_bInPostEffectTime");
	SCHEMA_ADD_FIELD(std::int32_t, GetLastFireCount, "C_Inferno->m_lastFireCount");
	SCHEMA_ADD_FIELD(std::int32_t, GetFireEffectTickBegin, "C_Inferno->m_nFireEffectTickBegin");

	// Drawable & bounds
	SCHEMA_ADD_FIELD(std::int32_t, GetDrawableCount, "C_Inferno->m_drawableCount");
	SCHEMA_ADD_FIELD(bool, GetBlosCheck, "C_Inferno->m_blosCheck");
	SCHEMA_ADD_FIELD(std::int32_t, GetLosPeriod, "C_Inferno->m_nlosperiod");
	SCHEMA_ADD_FIELD(float, GetMaxFireHalfWidth, "C_Inferno->m_maxFireHalfWidth");
	SCHEMA_ADD_FIELD(float, GetMaxFireHeight, "C_Inferno->m_maxFireHeight");
	SCHEMA_ADD_FIELD(Vector_t, GetMinBounds, "C_Inferno->m_minBounds");
	SCHEMA_ADD_FIELD(Vector_t, GetMaxBounds, "C_Inferno->m_maxBounds");
	SCHEMA_ADD_FIELD(float, GetLastGrassBurnThink, "C_Inferno->m_flLastGrassBurnThink");

	// Helper methods for ESP
	[[nodiscard]] float GetRadius()
	{
		Vector_t minBounds = GetMinBounds();
		Vector_t maxBounds = GetMaxBounds();

		// Calculate approximate radius from bounds
		float width = maxBounds.x - minBounds.x;
		float height = maxBounds.y - minBounds.y;

		return (width + height) / 4.0f;
	}

	[[nodiscard]] Vector_t GetFireOrigin(int index)
	{
		if (index < 0 || index >= GetFireCount())
			return Vector_t{};

		return GetFirePositions()[index];
	}

	[[nodiscard]] bool IsFireBurning(int index)
	{
		if (index < 0 || index >= GetFireCount())
			return false;

		return GetFireIsBurning()[index];
	}

	[[nodiscard]] int GetActiveFireCount()
	{
		int count = 0;
		int fireCount = GetFireCount();

		for (int i = 0; i < fireCount; i++)
		{
			if (IsFireBurning(i))
				count++;
		}

		return count;
	}

	// Get the main fire origin (first burning fire point)
	[[nodiscard]] Vector_t GetMainFireOrigin()
	{
		int fireCount = GetFireCount();

		for (int i = 0; i < fireCount; i++)
		{
			if (IsFireBurning(i))
				return GetFirePositions()[i];
		}

		// Fallback to entity origin
		CGameSceneNode* pNode = GetGameSceneNode();
		if (pNode)
			return pNode->GetAbsOrigin();

		return Vector_t{};
	}
};

class CCSWeaponBaseVData
{
public:
	CS_CLASS_NO_INITIALIZER(CCSWeaponBaseVData);

	// Weapon Type & Category
	SCHEMA_ADD_FIELD(int, GetWeaponType, "CCSWeaponBaseVData->m_WeaponType");
	SCHEMA_ADD_FIELD(int, GetWeaponCategory, "CCSWeaponBaseVData->m_WeaponCategory");

	// Animation
	SCHEMA_ADD_FIELD(const char*, GetAnimSkeleton, "CCSWeaponBaseVData->m_szAnimSkeleton");

	// Muzzle positions
	SCHEMA_ADD_FIELD(Vector_t, GetMuzzlePos0, "CCSWeaponBaseVData->m_vecMuzzlePos0");
	SCHEMA_ADD_FIELD(Vector_t, GetMuzzlePos1, "CCSWeaponBaseVData->m_vecMuzzlePos1");

	// Tracer particle
	SCHEMA_ADD_FIELD(const char*, GetTracerParticle, "CCSWeaponBaseVData->m_szTracerParticle");

	// Gear & Loadout
	SCHEMA_ADD_FIELD(int, GetGearSlot, "CCSWeaponBaseVData->m_GearSlot");
	SCHEMA_ADD_FIELD(int, GetGearSlotPosition, "CCSWeaponBaseVData->m_GearSlotPosition");
	SCHEMA_ADD_FIELD(int, GetDefaultLoadoutSlot, "CCSWeaponBaseVData->m_DefaultLoadoutSlot");

	// Economy
	SCHEMA_ADD_FIELD(int, GetPrice, "CCSWeaponBaseVData->m_nPrice");
	SCHEMA_ADD_FIELD(int, GetKillAward, "CCSWeaponBaseVData->m_nKillAward");

	// Ammo
	SCHEMA_ADD_FIELD(int, GetPrimaryReserveAmmoMax, "CCSWeaponBaseVData->m_nPrimaryReserveAmmoMax");
	SCHEMA_ADD_FIELD(int, GetSecondaryReserveAmmoMax, "CCSWeaponBaseVData->m_nSecondaryReserveAmmoMax");

	// Weapon flags
	SCHEMA_ADD_FIELD(bool, IsMeleeWeapon, "CCSWeaponBaseVData->m_bMeleeWeapon");
	SCHEMA_ADD_FIELD(bool, HasBurstMode, "CCSWeaponBaseVData->m_bHasBurstMode");
	SCHEMA_ADD_FIELD(bool, IsRevolver, "CCSWeaponBaseVData->m_bIsRevolver");
	SCHEMA_ADD_FIELD(bool, CannotShootUnderwater, "CCSWeaponBaseVData->m_bCannotShootUnderwater");

	// Weapon name
	SCHEMA_ADD_FIELD(const char*, GetName, "CCSWeaponBaseVData->m_szName");

	// Silencer
	SCHEMA_ADD_FIELD(int, GetSilencerType, "CCSWeaponBaseVData->m_eSilencerType");

	// Crosshair
	SCHEMA_ADD_FIELD(int, GetCrosshairMinDistance, "CCSWeaponBaseVData->m_nCrosshairMinDistance");
	SCHEMA_ADD_FIELD(int, GetCrosshairDeltaDistance, "CCSWeaponBaseVData->m_nCrosshairDeltaDistance");

	// Fire mode
	SCHEMA_ADD_FIELD(bool, IsFullAuto, "CCSWeaponBaseVData->m_bIsFullAuto");
	SCHEMA_ADD_FIELD(int, GetNumBullets, "CCSWeaponBaseVData->m_nNumBullets");
	SCHEMA_ADD_FIELD(bool, ReloadsSingleShells, "CCSWeaponBaseVData->m_bReloadsSingleShells");

	// Timing
	SCHEMA_ADD_FIELD(float, GetCycleTime, "CCSWeaponBaseVData->m_flCycleTime");
	SCHEMA_ADD_FIELD(float, GetMaxSpeed, "CCSWeaponBaseVData->m_flMaxSpeed");

	// Spread & Inaccuracy
	SCHEMA_ADD_FIELD(float, GetSpread, "CCSWeaponBaseVData->m_flSpread");
	SCHEMA_ADD_FIELD(float, GetInaccuracyCrouch, "CCSWeaponBaseVData->m_flInaccuracyCrouch");
	SCHEMA_ADD_FIELD(float, GetInaccuracyStand, "CCSWeaponBaseVData->m_flInaccuracyStand");
	SCHEMA_ADD_FIELD(float, GetInaccuracyJump, "CCSWeaponBaseVData->m_flInaccuracyJump");
	SCHEMA_ADD_FIELD(float, GetInaccuracyLand, "CCSWeaponBaseVData->m_flInaccuracyLand");
	SCHEMA_ADD_FIELD(float, GetInaccuracyLadder, "CCSWeaponBaseVData->m_flInaccuracyLadder");
	SCHEMA_ADD_FIELD(float, GetInaccuracyFire, "CCSWeaponBaseVData->m_flInaccuracyFire");
	SCHEMA_ADD_FIELD(float, GetInaccuracyMove, "CCSWeaponBaseVData->m_flInaccuracyMove");

	// Recoil
	SCHEMA_ADD_FIELD(float, GetRecoilAngle, "CCSWeaponBaseVData->m_flRecoilAngle");
	SCHEMA_ADD_FIELD(float, GetRecoilAngleVariance, "CCSWeaponBaseVData->m_flRecoilAngleVariance");
	SCHEMA_ADD_FIELD(float, GetRecoilMagnitude, "CCSWeaponBaseVData->m_flRecoilMagnitude");
	SCHEMA_ADD_FIELD(float, GetRecoilMagnitudeVariance, "CCSWeaponBaseVData->m_flRecoilMagnitudeVariance");

	// Tracer
	SCHEMA_ADD_FIELD(int, GetTracerFrequency, "CCSWeaponBaseVData->m_nTracerFrequency");

	// Inaccuracy special cases
	SCHEMA_ADD_FIELD(float, GetInaccuracyJumpInitial, "CCSWeaponBaseVData->m_flInaccuracyJumpInitial");
	SCHEMA_ADD_FIELD(float, GetInaccuracyJumpApex, "CCSWeaponBaseVData->m_flInaccuracyJumpApex");
	SCHEMA_ADD_FIELD(float, GetInaccuracyReload, "CCSWeaponBaseVData->m_flInaccuracyReload");

	// Deploy	SCHEMA_ADD_FIELD(float, GetDeployDuration, "CCSWeaponBaseVData->m_flDeployDuration");
	SCHEMA_ADD_FIELD(float, GetDisallowAttackAfterReloadStartDuration, "CCSWeaponBaseVData->m_flDisallowAttackAfterReloadStartDuration");

	// Burst
	SCHEMA_ADD_FIELD(int, GetBurstShotCount, "CCSWeaponBaseVData->m_nBurstShotCount");
	SCHEMA_ADD_FIELD(bool, AllowBurstHolster, "CCSWeaponBaseVData->m_bAllowBurstHolster");

	// Seeds
	SCHEMA_ADD_FIELD(int, GetRecoilSeed, "CCSWeaponBaseVData->m_nRecoilSeed");
	SCHEMA_ADD_FIELD(int, GetSpreadSeed, "CCSWeaponBaseVData->m_nSpreadSeed");

	// Movement
	SCHEMA_ADD_FIELD(float, GetAttackMoveSpeedFactor, "CCSWeaponBaseVData->m_flAttackMovespeedFactor");
	SCHEMA_ADD_FIELD(float, GetInaccuracyPitchShift, "CCSWeaponBaseVData->m_flInaccuracyPitchShift");
	SCHEMA_ADD_FIELD(float, GetInaccuracyAltSoundThreshold, "CCSWeaponBaseVData->m_flInaccuracyAltSoundThreshold");

	// Radio
	SCHEMA_ADD_FIELD(const char*, GetUseRadioSubtitle, "CCSWeaponBaseVData->m_szUseRadioSubtitle");

	// Zoom behavior
	SCHEMA_ADD_FIELD(bool, UnzoomsAfterShot, "CCSWeaponBaseVData->m_bUnzoomsAfterShot");
	SCHEMA_ADD_FIELD(bool, HideViewModelWhenZoomed, "CCSWeaponBaseVData->m_bHideViewModelWhenZoomed");
	SCHEMA_ADD_FIELD(int, GetZoomLevels, "CCSWeaponBaseVData->m_nZoomLevels");
	SCHEMA_ADD_FIELD(int, GetZoomFOV1, "CCSWeaponBaseVData->m_nZoomFOV1");
	SCHEMA_ADD_FIELD(int, GetZoomFOV2, "CCSWeaponBaseVData->m_nZoomFOV2");
	SCHEMA_ADD_FIELD(float, GetZoomTime0, "CCSWeaponBaseVData->m_flZoomTime0");
	SCHEMA_ADD_FIELD(float, GetZoomTime1, "CCSWeaponBaseVData->m_flZoomTime1");
	SCHEMA_ADD_FIELD(float, GetZoomTime2, "CCSWeaponBaseVData->m_flZoomTime2");

	// Iron sight
	SCHEMA_ADD_FIELD(float, GetIronSightPullUpSpeed, "CCSWeaponBaseVData->m_flIronSightPullUpSpeed");
	SCHEMA_ADD_FIELD(float, GetIronSightPutDownSpeed, "CCSWeaponBaseVData->m_flIronSightPutDownSpeed");
	SCHEMA_ADD_FIELD(float, GetIronSightFOV, "CCSWeaponBaseVData->m_flIronSightFOV");
	SCHEMA_ADD_FIELD(float, GetIronSightPivotForward, "CCSWeaponBaseVData->m_flIronSightPivotForward");
	SCHEMA_ADD_FIELD(float, GetIronSightLooseness, "CCSWeaponBaseVData->m_flIronSightLooseness");

	// Damage
	SCHEMA_ADD_FIELD(int, GetDamage, "CCSWeaponBaseVData->m_nDamage");
	SCHEMA_ADD_FIELD(float, GetHeadshotMultiplier, "CCSWeaponBaseVData->m_flHeadshotMultiplier");
	SCHEMA_ADD_FIELD(float, GetArmorRatio, "CCSWeaponBaseVData->m_flArmorRatio");
	SCHEMA_ADD_FIELD(float, GetPenetration, "CCSWeaponBaseVData->m_flPenetration");
	SCHEMA_ADD_FIELD(float, GetRange, "CCSWeaponBaseVData->m_flRange");
	SCHEMA_ADD_FIELD(float, GetRangeModifier, "CCSWeaponBaseVData->m_flRangeModifier");

	// Flinch
	SCHEMA_ADD_FIELD(float, GetFlinchVelocityModifierLarge, "CCSWeaponBaseVData->m_flFlinchVelocityModifierLarge");
	SCHEMA_ADD_FIELD(float, GetFlinchVelocityModifierSmall, "CCSWeaponBaseVData->m_flFlinchVelocityModifierSmall");

	// Recovery time
	SCHEMA_ADD_FIELD(float, GetRecoveryTimeCrouch, "CCSWeaponBaseVData->m_flRecoveryTimeCrouch");
	SCHEMA_ADD_FIELD(float, GetRecoveryTimeStand, "CCSWeaponBaseVData->m_flRecoveryTimeStand");
	SCHEMA_ADD_FIELD(float, GetRecoveryTimeCrouchFinal, "CCSWeaponBaseVData->m_flRecoveryTimeCrouchFinal");
	SCHEMA_ADD_FIELD(float, GetRecoveryTimeStandFinal, "CCSWeaponBaseVData->m_flRecoveryTimeStandFinal");
	SCHEMA_ADD_FIELD(int, GetRecoveryTransitionStartBullet, "CCSWeaponBaseVData->m_nRecoveryTransitionStartBullet");
	SCHEMA_ADD_FIELD(int, GetRecoveryTransitionEndBullet, "CCSWeaponBaseVData->m_nRecoveryTransitionEndBullet");

	// Grenade specific
	SCHEMA_ADD_FIELD(float, GetThrowVelocity, "CCSWeaponBaseVData->m_flThrowVelocity");
	SCHEMA_ADD_FIELD(Vector_t, GetSmokeColor, "CCSWeaponBaseVData->m_vSmokeColor");

	// Animation class
	SCHEMA_ADD_FIELD(const char*, GetAnimClass, "CCSWeaponBaseVData->m_szAnimClass");
};

struct WeaponInaccuracyData_t {
	float flTotalInaccuracy;
	float flMoveInaccuracy;
	float flAirInaccuracy;
};

class C_CSWeaponBase : public C_BasePlayerWeapon
{
public:
	CS_CLASS_NO_INITIALIZER(C_CSWeaponBase);

	// --- STATE ---
	SCHEMA_ADD_FIELD(int, GetWeaponAnimState, "C_CSWeaponBase->m_iWeaponGameplayAnimState");
	SCHEMA_ADD_FIELD(float, GetWeaponAnimStateTime, "C_CSWeaponBase->m_flWeaponGameplayAnimStateTimestamp");

	SCHEMA_ADD_FIELD(float, GetInspectCancelTime, "C_CSWeaponBase->m_flInspectCancelCompleteTime");
	SCHEMA_ADD_FIELD(bool, IsInspectPending, "C_CSWeaponBase->m_bInspectPending");
	SCHEMA_ADD_FIELD(bool, ShouldInspectLoop, "C_CSWeaponBase->m_bInspectShouldLoop");

	// --- ACCURACY ---
	SCHEMA_ADD_FIELD(float, GetCrosshairDistance, "C_CSWeaponBase->m_flCrosshairDistance");
	SCHEMA_ADD_FIELD(float, GetAccuracyPenalty, "C_CSWeaponBase->m_fAccuracyPenalty");
	SCHEMA_ADD_FIELD(float, GetLastAccuracyUpdateTime, "C_CSWeaponBase->m_flLastAccuracyUpdateTime");
	SCHEMA_ADD_FIELD(float, GetAccuracyZoom, "C_CSWeaponBase->m_fAccuracySmoothedForZoom");

	SCHEMA_ADD_FIELD(float, GetTurningInaccuracyDelta, "C_CSWeaponBase->m_flTurningInaccuracyDelta");
	SCHEMA_ADD_FIELD(Vector_t, GetTurningEyeDir, "C_CSWeaponBase->m_vecTurningInaccuracyEyeDirLast");
	SCHEMA_ADD_FIELD(float, GetTurningInaccuracy, "C_CSWeaponBase->m_flTurningInaccuracy");

	// --- RECOIL ---
	SCHEMA_ADD_FIELD(int, GetRecoilIndexInt, "C_CSWeaponBase->m_iRecoilIndex");
	SCHEMA_ADD_FIELD(float, GetRecoilIndex, "C_CSWeaponBase->m_flRecoilIndex");

	// --- FIRE ---
	SCHEMA_ADD_FIELD(bool, IsFireOnEmpty, "C_CSWeaponBase->m_bFireOnEmpty");
	SCHEMA_ADD_FIELD(int, GetAmmoLastCheck, "C_CSWeaponBase->m_iAmmoLastCheck");

	SCHEMA_ADD_FIELD(int, GetPostponeFireTicks, "C_CSWeaponBase->m_nPostponeFireReadyTicks");
	SCHEMA_ADD_FIELD(float, GetPostponeFireFrac, "C_CSWeaponBase->m_flPostponeFireReadyFrac");

	SCHEMA_ADD_FIELD(float, GetLastShotTime, "C_CSWeaponBase->m_fLastShotTime");

	SCHEMA_ADD_FIELD(float, GetNextClientFireTime, "C_CSWeaponBase->m_flNextClientFireBulletTime");
	SCHEMA_ADD_FIELD(float, GetNextClientFireTimeRepredict, "C_CSWeaponBase->m_flNextClientFireBulletTime_Repredict");

	// --- BURST / MODE ---
	SCHEMA_ADD_FIELD(int, GetWeaponMode, "C_CSWeaponBase->m_weaponMode");
	SCHEMA_ADD_FIELD(bool, IsBurstMode, "C_CSWeaponBase->m_bBurstMode");
	SCHEMA_ADD_FIELD(float, GetLastBurstChangeTime, "C_CSWeaponBase->m_flLastBurstModeChangeTime");

	// --- RELOAD ---
	SCHEMA_ADD_FIELD(bool, IsInReload, "C_CSWeaponBase->m_bInReload");

	// --- SILENCER ---
	SCHEMA_ADD_FIELD(bool, IsSilencerOn, "C_CSWeaponBase->m_bSilencerOn");
	SCHEMA_ADD_FIELD(float, GetSilencerSwitchTime, "C_CSWeaponBase->m_flTimeSilencerSwitchComplete");

	// --- DROP INFO ---
	SCHEMA_ADD_FIELD(float, GetDroppedTime, "C_CSWeaponBase->m_flDroppedAtTime");
	SCHEMA_ADD_FIELD(bool, IsDroppedNearBuyZone, "C_CSWeaponBase->m_bDroppedNearBuyZone");
	SCHEMA_ADD_FIELD(int, GetDropTick, "C_CSWeaponBase->m_nDropTick");

	SCHEMA_ADD_FIELD(bool, WasActiveWhenDropped, "C_CSWeaponBase->m_bWasActiveWeaponWhenDropped");

	// --- TEAM ---
	SCHEMA_ADD_FIELD(int, GetOriginalTeam, "C_CSWeaponBase->m_iOriginalTeamNumber");
	SCHEMA_ADD_FIELD(int, GetMostRecentTeam, "C_CSWeaponBase->m_iMostRecentTeamNumber");

	SCHEMA_ADD_FIELD(bool, WasOwnedByCT, "C_CSWeaponBase->m_bWasOwnedByCT");
	SCHEMA_ADD_FIELD(bool, WasOwnedByT, "C_CSWeaponBase->m_bWasOwnedByTerrorist");

	// --- MISC ---
	SCHEMA_ADD_FIELD(float, GetPlaybackRate, "C_CSWeaponBase->m_flWeaponActionPlaybackRate");
	SCHEMA_ADD_FIELD(float, GetNextAttackRenderOffset, "C_CSWeaponBase->m_flNextAttackRenderTimeOffset");

	SCHEMA_ADD_FIELD(bool, IsUIWeapon, "C_CSWeaponBase->m_bUIWeapon");
	SCHEMA_ADD_FIELD(bool, HasVisualsData, "C_CSWeaponBase->m_bVisualsDataSet");

	SCHEMA_ADD_FIELD(float, GetLastLOSFailureTime, "C_CSWeaponBase->m_flLastLOSTraceFailureTime");
	SCHEMA_ADD_FIELD(float, GetLastShakeTime, "C_CSWeaponBase->m_flLastShakeTime");

	// --- IRONSIGHT ---
	SCHEMA_ADD_FIELD(int, GetIronSightMode, "C_CSWeaponBase->m_iIronSightMode");

	// --- OWNER ---
	SCHEMA_ADD_FIELD(CBaseHandle, GetPrevOwner, "C_CSWeaponBase->m_hPrevOwner");

	[[nodiscard]] float GetSpread()
	{
		static auto GetSpread = reinterpret_cast<float(__fastcall*)(void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 EC ? 48 63 91 ? ? ? ? 48 8B 81 ? ? ? ? 0F 29 74 24 ? 85 D2")));
		return GetSpread(this);
	}

	__forceinline WeaponInaccuracyData_t GetInaccuracy()
	{
		WeaponInaccuracyData_t ret{};
		static auto Fn = reinterpret_cast<float(__fastcall*)(void*, float*, float*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 10 55 56 57 48 81 EC ? ? ? ? 44 0F 29 84 24 80 00 00 00")));
		ret.flTotalInaccuracy = Fn(this, &ret.flMoveInaccuracy, &ret.flAirInaccuracy);
		return ret;
	}

	__forceinline void UpdateAccuracyPenalty()
	{
		MEM::CallVFunc<void, 414>(this);
	}

	CCSWeaponBaseVData* GetWeaponVData()
	{
		return reinterpret_cast<CCSWeaponBaseVData*>(this->GetVData());
	}

	float GetWeaponSpeed()
	{
		return MEM::CallVFunc<float, 372U>(this);
	}
};

class C_EconWearable : public C_EconEntity
{
public:
	CS_CLASS_NO_INITIALIZER(C_EconWearable);

	SCHEMA_ADD_FIELD(std::int32_t, GetForceSkin, "C_EconWearable->m_nForceSkin");
	SCHEMA_ADD_FIELD(bool, IsAlwaysAllow, "C_EconWearable->m_bAlwaysAllow");
};

class C_CSWeaponBaseGun : public C_CSWeaponBase
{
public:
	CS_CLASS_NO_INITIALIZER(C_CSWeaponBaseGun);

	SCHEMA_ADD_FIELD(std::int32_t, GetZoomLevel, "C_CSWeaponBaseGun->m_zoomLevel");
	SCHEMA_ADD_FIELD(std::int32_t, GetBurstShotsRemaining, "C_CSWeaponBaseGun->m_iBurstShotsRemaining");
	SCHEMA_ADD_FIELD(bool, IsBurstMode, "C_CSWeaponBase->m_bBurstMode");
	SCHEMA_ADD_FIELD(float, GetPostponeFireReadyFrac, "C_CSWeaponBase->m_flPostponeFireReadyFrac");

	[[nodiscard]] bool CanPrimaryAttack(const int nWeaponType, const float flServerTime);
	[[nodiscard]] bool CanSecondaryAttack(const int nWeaponType, const float flServerTime);
};

class C_BaseCSGrenade : public C_CSWeaponBase
{
public:
	SCHEMA_ADD_FIELD(bool, IsHeldByPlayer, "C_BaseCSGrenade->m_bIsHeldByPlayer");
	SCHEMA_ADD_FIELD(bool, IsPinPulled, "C_BaseCSGrenade->m_bPinPulled");
	SCHEMA_ADD_FIELD(GameTime_t, GetThrowTime, "C_BaseCSGrenade->m_fThrowTime");
	SCHEMA_ADD_FIELD(float, GetThrowStrength, "C_BaseCSGrenade->m_flThrowStrength");
};
class C_CSWeaponBase;
class CCSWeaponBaseVData;
class C_CSPlayerPawn;

class C_BaseGrenade : public C_BaseFlex
{
public:
	CS_CLASS_NO_INITIALIZER(C_BaseGrenade);
};

class c_econ_item_definition
{
public:
	bool is_knife(bool exclude_default)
	{
		static auto csgo_type_knife = FNV1A::Hash(CS_XOR("#CSGO_Type_Knife"));
		if (FNV1A::Hash(m_item_type_name) != csgo_type_knife)
			return false;

		return exclude_default ? m_definition_index >= 500 : true;
	}

	bool is_glove(bool exclude_default)
	{
		static auto type_hands = FNV1A::Hash(CS_XOR("#Type_Hands"));
		if (FNV1A::Hash(m_item_type_name) != type_hands)
			return false;

		const bool default_glove = m_definition_index == 5028 || m_definition_index == 5029;
		return exclude_default ? !default_glove : true;
	}

	bool is_agent()
	{
		static auto type_custom_player = FNV1A::Hash(CS_XOR("#Type_CustomPlayer"));
		return FNV1A::Hash(m_item_type_name) == type_custom_player;
	}

	const char* get_model_name()
	{
		return *reinterpret_cast<const char**>((uintptr_t)(this) + 0x148);
	}

	const char* get_simple_weapon_name()
	{
		return *reinterpret_cast<const char**>((uintptr_t)(this) + 0x230);
	}

	const char* get_weapon_name()
	{
		return *reinterpret_cast<const char**>((uintptr_t)(this) + 0x248);
	}

	const char* get_item_name()
	{
		return *reinterpret_cast<const char**>((uintptr_t)(this) + 0x260);
	}

	const char* get_view_model()
	{
		return *reinterpret_cast<const char**>((uintptr_t)(this) + 0x348);
	}

	const char* get_vo_prefix()
	{
		return *reinterpret_cast<const char**>((uintptr_t)(this) + 0xEB0);
	}

public:
	std::byte pad_001[0x8];
	void* m_kv_item;
	std::uint16_t m_definition_index;
	std::byte pad_002[0x1e];
	bool m_enabled;
	std::byte pad_003[0xf];
	std::uint8_t m_min_item_level;
	std::uint8_t m_max_item_level;
	std::uint8_t m_item_rarity;
	std::uint8_t m_item_quality;
	std::byte pad_004[0x2c];
	char* m_item_base_name;
	std::byte pad_005[0x8];
	char* m_item_type_name;
	std::byte pad_006[0x8];
	char* m_item_desc;
};