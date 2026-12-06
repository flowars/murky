#include "entity_handle.h"
#include "entity.h"

#include "interfaces/igameresourceservice.h"
#include "interfaces/cgameentitysystem.h"
#include "../core/interfaces.h"

C_BaseEntity* CBaseHandle::Get() const
{
    if (!IsValid())
        return nullptr;

    C_BaseEntity* pEntity = I::GameResourceService->pGameEntitySystem->Get(GetEntryIndex());
    if (!pEntity || pEntity->GetRefEHandle() != *this)
        return nullptr;

    return pEntity;
}