#pragma once

#include <functional>
#include <memory>
#include <vector>
#include "../entity_handle.h"
#include "../../utilities/fnv1a.h"

class C_BaseEntity;
class CBaseHandle;
class CEntityInstance;

enum EEntityType : unsigned int
{
	ENTITY_INVALID = 0,
	ENTITY_PLAYER,
	ENTITY_GRENADE,
	ENTITY_INFERNO,
	ENTITY_WEAPON,
	ENTITY_PLANTED_C4,
	ENTITY_CHICKEN,
	ENTITY_FISH,
	ENTITY_POSTPROCESSING,
	ENTITY_SKY,
	ENTITY_FOG,
	ENTITY_GRADIENT_FOG
};

struct EntityObject_t
{
	EntityObject_t(C_BaseEntity* pEntity, CBaseHandle uHandle, int nIndex, EEntityType eEntityType, FNV1A_t uHashedName, float flSpawnTime = 0.0f) :
		m_pEntity(pEntity), m_nIndex(nIndex), m_eType(eEntityType), m_uHashedName(uHashedName), m_flSpawnTime(flSpawnTime)
	{}

	C_BaseEntity* m_pEntity = nullptr;
	CBaseHandle   m_uHandle = CBaseHandle();
	int			  m_nIndex = 0;
	EEntityType	  m_eType = EEntityType::ENTITY_INVALID;
	FNV1A_t       m_uHashedName = FNV1A::Hash("");
	float         m_flSpawnTime = 0.0f;

};

class CEntities
{
public:
	void OnAddEntity(CEntityInstance* pInstance, CBaseHandle uHandle);
	void OnRemoveEntity(CEntityInstance* pInstance, CBaseHandle uHandle);
	void ForceUpdateEntityList();

	std::vector<EntityObject_t> m_vecEntities;
	std::vector<EntityObject_t> m_vecPlayersOnly;
};

inline const auto g_Entities = std::make_unique<CEntities>();
