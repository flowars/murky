#include "particle_manager.h"

// used: source sdk
#include "../../../../core/sdk.h"
#include "../../../../sdk/entity.h"
#include "../../../../sdk/interfaces/iengineclient.h"
#include "../../../../sdk/interfaces/iresourcesystem.h"
#include "../../../../sdk/interfaces/igameparticles.h"
#include "../../../../sdk/interfaces/imaterialsystem.h"
#include "../../../../sdk/interfaces/ientitysystem.h"
#include "../../../../sdk/interfaces/igamerules.h"

void CParticleManager::CreateParticle(std::uint64_t& effect_index, const char* particle_path)
{
	if (!particle_path || !I::ResourceSystem || !I::game_particles)
		return;

	I::ResourceSystem->BlockingLoadResourceByName(particle_path, 'fcpv');
	std::uint64_t u_effect_index = 0;
	I::game_particles->CreateParticleEffect(&u_effect_index, particle_path);

	if (u_effect_index != 0)
	{
		effect_indexes.push_back(u_effect_index);
		effect_index = u_effect_index;
	}
}

void CParticleManager::DestroyAll()
{
	if (!I::game_particles)
		return;

	for (std::uint64_t& effect_index : effect_indexes)
	{
		if (effect_index != 0)
		{
			I::game_particles->ReleaseParticle(effect_index, true, true);
			I::game_particles->ReleaseIndexParticle(effect_index);
		}
	}

	if (!effect_indexes.empty())
		effect_indexes.clear();
}