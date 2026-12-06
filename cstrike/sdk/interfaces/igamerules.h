#pragma once
#include "../../core/schema.h"


class IGameRules
{
public:
	SCHEMA_ADD_FIELD(bool, FreezePeriod, ("C_CSGameRules->m_bFreezePeriod"));
	SCHEMA_ADD_FIELD(bool, WarmupPeriod, ("C_CSGameRules->m_bWarmupPeriod"));
	SCHEMA_ADD_FIELD(bool, TeamIntroPeriod, ("C_CSGameRules->m_bTeamIntroPeriod"));
	SCHEMA_ADD_FIELD(bool, IsValveDS, ("C_CSGameRules->m_bIsValveDS"));
	SCHEMA_ADD_FIELD(bool, HasMatchStarted, ("C_CSGameRules->m_bHasMatchStarted"));
	SCHEMA_ADD_FIELD(float, RoundStartTime, ("C_CSGameRules->m_fRoundStartTime"));
};
