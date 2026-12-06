#pragma once
// used: pad and findpattern
#include "../../utilities/memory.h"
// used: vector
#include "../../sdk/datatypes/vector.h"
// used: array
#include <array>

enum ERayType : std::uint8_t
{
	RAY_TYPE_LINE = 0,
	RAY_TYPE_SPHERE,
	RAY_TYPE_HULL,
	RAY_TYPE_CAPSULE,
	RAY_TYPE_MESH,
};

enum ECollisionGroup
{
	COLLISION_GROUP_NONE = 0,
	COLLISION_GROUP_DEBRIS, // Collides with nothing but world and static stuff
	COLLISION_GROUP_DEBRIS_TRIGGER, // Same as debris, but hits triggers
	COLLISION_GROUP_INTERACTIVE_DEBRIS, // Collides with everything except other interactive debris or debris
	COLLISION_GROUP_INTERACTIVE, // Collides with everything except interactive debris or debris
	COLLISION_GROUP_PLAYER,
	COLLISION_GROUP_BREAKABLE_GLASS,
	COLLISION_GROUP_VEHICLE,
	COLLISION_GROUP_PLAYER_MOVEMENT, // For HL2, same as Collision_Group_Player, for
	// TF2, this filters out other players and CBaseObjects
	COLLISION_GROUP_NPC, // Generic NPC group
	COLLISION_GROUP_IN_VEHICLE, // for any entity inside a vehicle
	COLLISION_GROUP_WEAPON, // for any weapons that need collision detection
	COLLISION_GROUP_VEHICLE_CLIP, // vehicle clip brush to restrict vehicle movement
	COLLISION_GROUP_PROJECTILE, // Projectiles!
	COLLISION_GROUP_DOOR_BLOCKER, // Blocks entities not permitted to get near moving doors
	COLLISION_GROUP_PASSABLE_DOOR, // Doors that the player shouldn't collide with
	COLLISION_GROUP_DISSOLVING, // Things that are dissolving are in this group
	COLLISION_GROUP_PUSHAWAY, // Nonsolid on client and server, pushaway in player code

	COLLISION_GROUP_NPC_ACTOR, // Used so NPCs in scripts ignore the player.
	COLLISION_GROUP_NPC_SCRIPTED, // USed for NPCs in scripts that should not collide with each other

	LAST_SHARED_COLLISION_GROUP
};

struct Ray_t
{
public:
	Ray_t() { Init(Vector_t(0.0f, 0.0f, 0.0f)); }
	Ray_t(const Vector_t& vStartOffset) { Init(vStartOffset); }
	Ray_t(const Vector_t& vCenter, float flRadius) { Init(vCenter, flRadius); }
	Ray_t(const Vector_t& vMins, const Vector_t& vMaxs) { Init(vMins, vMaxs); }
	Ray_t(const Vector_t& vCenterA, const Vector_t& vCenterB, float flRadius) { Init(vCenterA, vCenterB, flRadius); }
	Ray_t(const Vector_t& vMins, const Vector_t& vMaxs, const Vector_t* pVertices, int nNumVertices) { Init(vMins, vMaxs, pVertices, nNumVertices); }

	void Init(const Vector_t& vStartOffset)
	{
		m_Line.m_vStartOffset = vStartOffset;
		m_Line.m_flRadius = 0.0f;
		m_eType = RAY_TYPE_LINE;
	}

	void Init(const Vector_t& vCenter, float flRadius)
	{
		if (flRadius > 0.0f)
		{
			m_Sphere.m_vCenter = vCenter;
			m_Sphere.m_flRadius = flRadius;
			m_eType = RAY_TYPE_SPHERE;
		}
		else
			Init(vCenter);
	}

	void Init(const Vector_t& vMins, const Vector_t& vMaxs)
	{
		if (vMins != vMaxs)
		{
			m_Hull.m_vMins = vMins;
			m_Hull.m_vMaxs = vMaxs;
			m_eType = RAY_TYPE_HULL;
		}
		else
			Init(vMins);
	}

	void Init(const Vector_t& vCenterA, const Vector_t& vCenterB, float flRadius)
	{
		if (vCenterA != vCenterB)
		{
			if (flRadius > 0.0f)
			{
				m_Capsule.m_vCenter[0] = vCenterA;
				m_Capsule.m_vCenter[1] = vCenterB;
				m_Capsule.m_flRadius = flRadius;
				m_eType = RAY_TYPE_CAPSULE;
			}
			else
				Init(vCenterA, vCenterB);
		}
		else
			Init(vCenterA, flRadius);
	}

	void Init(const Vector_t& vMins, const Vector_t& vMaxs, const Vector_t* pVertices, int nNumVertices)
	{
		m_Mesh.m_vMins = vMins;
		m_Mesh.m_vMaxs = vMaxs;
		m_Mesh.m_pVertices = pVertices;
		m_Mesh.m_nNumVertices = nNumVertices;
		m_eType = RAY_TYPE_MESH;
	}

	struct Line_t
	{
		Vector_t m_vStartOffset;
		float m_flRadius;
	};

	struct Sphere_t
	{
		Vector_t m_vCenter;
		float m_flRadius;
	};

	struct Hull_t
	{
		Vector_t m_vMins;
		Vector_t m_vMaxs;
	};

	struct Capsule_t
	{
		Vector_t m_vCenter[2];
		float m_flRadius;
	};

	struct Mesh_t
	{
		Vector_t m_vMins;
		Vector_t m_vMaxs;
		const Vector_t* m_pVertices;
		int m_nNumVertices;
	};

	union
	{
		Line_t         m_Line;
		Sphere_t     m_Sphere;
		Hull_t         m_Hull;
		Capsule_t     m_Capsule;
		Mesh_t         m_Mesh;
	};

	ERayType m_eType;
};

static_assert(sizeof(Ray_t) == 0x30);

struct SurfaceData_t
{
public:
	MEM_PAD(0x8)
	float m_flPenetrationModifier;
	float m_flDamageModifier;
	MEM_PAD(0x4)
	int m_iMaterial;
};

static_assert(sizeof(SurfaceData_t) == 0x18);

struct TraceHitboxData_t
{
public:
	MEM_PAD(0x38);
	int m_nHitGroup;
	MEM_PAD(0x4);
	int m_nHitboxId;
};

static_assert(sizeof(TraceHitboxData_t) == 0x44);

class C_CSPlayerPawn;

struct GameTrace_t
{
public:
	GameTrace_t() = default;
	bool DidHitWorld() const;
	SurfaceData_t* pSurfaceProperties;
	C_CSPlayerPawn* pHitEntity;
	TraceHitboxData_t* pHitBox;
	char pad01[8];
	int				contents;
	char pad02[44];
	std::uint32_t nSurfaceFlags;
	MEM_PAD(0x24);
	Vector_t vecStart;
	Vector_t vecEnd;
	Vector_t vecNormal;
	Vector_t m_vecPosition;
	MEM_PAD(0x4);
	float flFraction;
	MEM_PAD(0x5);
	ERayType m_eRayType;
	bool bStartSolid;
	char pad05[0x4D];

}; // Size: 0x108
static_assert(sizeof(GameTrace_t) == 0x108);

struct TraceFilter_t
{
public:
	void* __vfptr;
	uint64_t m_uTraceMask;
	std::array<int64_t, 2> m_v1{};
	std::array<int32_t, 4> m_arrSkipHandles{};
	std::array<int16_t, 2> m_arrCollisions{};
	int16_t m_unk1;
	int16_t m_v2; //0x0034
	int8_t m_v3; //0x0038
	int8_t m_v4; //0x0039
	int8_t m_v5; //0x003A
	char pad_003B[5]; //0x003B
	int8_t collision; //0x0040

	TraceFilter_t() = default;
	TraceFilter_t(uint64_t mask, C_CSPlayerPawn* entity, C_CSPlayerPawn* player, int layer);
	TraceFilter_t(uint64_t mask, C_CSPlayerPawn* player, char collisionGroup);

	TraceFilter_t& InitPlayerMovementTraceFilter(C_CSPlayerPawn* pHandleEntity_CEntityInstance, uint64_t interactWith, int collisionGroup)
	{
		using func_t = TraceFilter_t&(__fastcall*)(TraceFilter_t*, C_CSPlayerPawn*, uint64_t, int);

		static func_t fn = (func_t)MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 20 0F B6 41 39 33 FF C7 41 ? ? ? ? ? 24 C9 66 C7"));

		return fn(this, pHandleEntity_CEntityInstance, interactWith, collisionGroup);
	}

	TraceFilter_t& InitFilter(C_CSPlayerPawn* pHandleEntity_CEntityInstance, uint64_t mask, int traceType, int filterType)
	{
		using func_t = TraceFilter_t & (__fastcall*)(TraceFilter_t*, C_CSPlayerPawn*, uint64_t, int, int);
		static func_t fn = (func_t)MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? 0F B6 41 ? 33 FF 24"));

		return fn(this, pHandleEntity_CEntityInstance, mask, traceType, filterType);
	}
};

static_assert(sizeof(TraceFilter_t) == 0x48);

class CGameTraceManager
{
public:
	bool TraceShape(Ray_t* pRay, Vector_t vecStart, Vector_t vecEnd, TraceFilter_t* pFilter, GameTrace_t* pGameTrace)
	{
		using fnTraceShape = bool(__fastcall*)(CGameTraceManager*, Ray_t*, Vector_t*, Vector_t*, TraceFilter_t*, GameTrace_t*);
		// #STR: "Physics/TraceShape (Client)"
		static fnTraceShape oTraceShape = reinterpret_cast<fnTraceShape>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 54 24 ? 48 89 4C 24 ? 55 53 56 57 41 54 41 56 41")));

#ifdef CS_PARANOID
		CS_ASSERT(oTraceShape != nullptr);
#endif

		return oTraceShape(this, pRay, &vecStart, &vecEnd, pFilter, pGameTrace);
	}

	bool ClipRayToEntity(Ray_t* pRay, Vector_t vecStart, Vector_t vecEnd, C_CSPlayerPawn* pPawn, TraceFilter_t* pFilter, GameTrace_t* pGameTrace)
	{
		using fnClipRayToEntity = bool(__fastcall*)(CGameTraceManager*, Ray_t*, Vector_t*, Vector_t*, C_CSPlayerPawn*, TraceFilter_t*, GameTrace_t*);
		static fnClipRayToEntity oClipRayToEntity = reinterpret_cast<fnClipRayToEntity>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 54 41 56 41 57 48 81 EC C0 00 00 00 48 8B 9C")));

#ifdef CS_PARANOID
		CS_ASSERT(oClipRayToEntity != nullptr);
#endif

		return oClipRayToEntity(this, pRay, &vecStart, &vecEnd, pPawn, pFilter, pGameTrace);
	}

	bool TracePlayerBbox(void* MovementBounds, GameTrace_t* pGameTrace, Vector_t* vecStart, Vector_t* vecEnd, BBox_t* bounds, TraceFilter_t* pFilter)
	{
		using fnTracePlayerBbox = bool(__fastcall*)(void*, GameTrace_t*, Vector_t*, Vector_t*, BBox_t*, TraceFilter_t*);
		static fnTracePlayerBbox oTracePlayerBbox = reinterpret_cast<fnTracePlayerBbox>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 74 24 ? 55 57 41 54 41 55 41 56 48 8D AC 24 ? ? ? ? 48 81 EC ? ? ? ? 4C 8B B5")));

#ifdef CS_PARANOID
		CS_ASSERT(oTraceShape != nullptr);
#endif

		return oTracePlayerBbox(MovementBounds, pGameTrace, vecStart, vecEnd, bounds, pFilter);
	}

	//void CheckForGround(void* pMovementService, Vector_t* vecStart, Vector_t* vecEnd, BBox_t* bounds, BBox_t* bounds2, TraceFilter_t* pFilter, GameTrace_t* pGameTrace, float MaxNormalZ, bool Unk1)
	//{
	//	static auto CheckForGroundFn = reinterpret_cast<void(__fastcall*)(void*, Vector_t*, Vector_t*, BBox_t*, BBox_t*, TraceFilter_t*, GameTrace_t*, float, bool)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 48 89 58 20 4C 89 40 18 48 89 50 10 55 56 57 41 54 41 55 41 56 41 57 48 8D 68 C1 48 81 EC")));
	//	return CheckForGroundFn(pMovementService, vecStart, vecEnd, bounds, bounds2, pFilter, pGameTrace, MaxNormalZ, Unk1);
	//}

	void* SetupGameTrace(GameTrace_t* pGameTrace)
	{
		static auto SetupGameTraceFn = reinterpret_cast<void* (__fastcall*)(GameTrace_t*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 55 41 55 41 57 48 83 EC 30 4C 8B 3D ? ? ? ? 45 33 ED 48 8B E9 4D 85 FF 0F 85")));

		return SetupGameTraceFn(pGameTrace);
	}

};
