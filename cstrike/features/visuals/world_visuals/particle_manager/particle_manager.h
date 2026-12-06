#pragma once

#include <memory>
#include <vector>

class CParticleManager
{
public:
	void CreateParticle(std::uint64_t& effect_index, const char* particle_path);
	void DestroyAll();

	std::vector<std::uint64_t> effect_indexes{};
	float last_reload_time{};
	int8_t last_effect_cached{};
};
inline const auto g_ParticleManager = std::make_unique<CParticleManager>();