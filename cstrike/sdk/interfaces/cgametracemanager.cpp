// used: game trace manager
#include "cgametracemanager.h"
// used: c_csplayerpawn
#include "../../sdk/entity.h"
#include "../interfaces/igameresourceservice.h"
#include "../interfaces/cgameentitysystem.h"


//SurfaceData_t* GameTrace_t::GetSurfaceData()
//{
//	using fnGetSurfaceData = std::uint64_t(__fastcall*)(void*);
//	static fnGetSurfaceData oGetSurfaceData = reinterpret_cast<fnGetSurfaceData>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 85 C0 74 ? 44 38 60")), 0x1, 0x0));
//
//#ifdef CS_PARANOID
//	CS_ASSERT(oGetSurfaceData != nullptr);
//#endif
//
//	return reinterpret_cast<SurfaceData_t*>(oGetSurfaceData(m_pSurface));
//}
//
//int GameTrace_t::GetHitboxId()
//{
//	if (m_pHitboxData)
//		return m_pHitboxData->m_nHitboxId;
//	return 0;
//}
//
//int GameTrace_t::GetHitgroup()
//{
//	if (m_pHitboxData)
//		return m_pHitboxData->m_nHitGroup;
//	return 0;
//}
//
//bool GameTrace_t::IsVisible() const
//{
//	return (m_flFraction > 0.97f);
//}

TraceFilter_t::TraceFilter_t(uint64_t mask, C_CSPlayerPawn* entity, C_CSPlayerPawn* player, int layer)
{
	this->m_uTraceMask = mask;
	this->m_v1[0] = this->m_v1[1] = 0;
	this->m_v2 = 7;
	this->m_v3 = layer;
	this->m_v4 = 0x49;
	this->m_v5 = 0;

	this->collision = 0;

	if (entity)
	{
		m_arrSkipHandles[0] = entity->GetRefEHandle().GetEntryIndex();
		m_arrSkipHandles[2] = entity->GetOwnerHandleIndex();
		m_arrCollisions[0] = entity->GetCollisionMask();
	}

	if (player)
	{
		m_arrSkipHandles[0] = player->GetRefEHandle().GetEntryIndex();
		m_arrSkipHandles[2] = player->GetOwnerHandleIndex();
		m_arrCollisions[0] = player->GetCollisionMask();
	}
}
//InitPlayerMovementTraceFilter
TraceFilter_t::TraceFilter_t(uint64_t mask, C_CSPlayerPawn* player, char collisionGroup)
{
	uintptr_t filter = reinterpret_cast<uintptr_t>(this);
	uint8_t v4 = *reinterpret_cast<uint8_t*>(filter + 0x39);
	uint64_t v5 = 0;

	*reinterpret_cast<uint32_t*>(filter + 0x34) = 0xF00FFFF;
	*reinterpret_cast<uint16_t*>(filter + 0x37) = 783;
	*reinterpret_cast<uint8_t*>(filter + 0x39) = (v4 & 0x80) | 0x49;
	*reinterpret_cast<uint64_t*>(filter + 0x10) = 0;
	*reinterpret_cast<uint64_t*>(filter + 0x18) = 0;
	*reinterpret_cast<int64_t*>(filter + 0x20) = -1;
	*reinterpret_cast<int64_t*>(filter + 0x28) = -1;
	*reinterpret_cast<uint32_t*>(filter + 0x30) = 0;

	this->m_v3 = collisionGroup;
	this->m_uTraceMask = mask;


	if (player)
	{
		this->m_arrSkipHandles[0] = player->GetRefEHandle().GetEntryIndex();
		this->m_arrCollisions[0] = player->GetCollisionMask();
	}
	else
	{
		this->m_arrSkipHandles[0] = -1;
		this->m_arrCollisions[0] = 0;
	}
	this->m_arrSkipHandles[1] = 0;
	this->m_arrCollisions[1] = 0;

	int v11 = -1;
	if (player)
	{
		v11 = player->GetOwnerHandleIndex();
	}

	*reinterpret_cast<int*>(filter + 0x28) = v11;
	*reinterpret_cast<uint8_t*>(filter + 0x39) |= 2u;
	*reinterpret_cast<int*>(filter + 0x2C) = -1;
	*reinterpret_cast<uint8_t*>(filter + 0x40) = 1;
	*reinterpret_cast<uint64_t*>(filter + 0x18) = 0x40000;
}

bool GameTrace_t::DidHitWorld() const
{
	C_BaseEntity* pWorldEntity = I::GameResourceService->pGameEntitySystem->Get(0);
	if (!pWorldEntity)
		return false;

	return reinterpret_cast<C_BaseEntity*>(this->pHitEntity) == pWorldEntity;
}
