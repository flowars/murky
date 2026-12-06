#pragma once
#include "../../utilities/memory.h"

enum particle_setting : int
{
	PARTICLE_SETTING_POSITION = 0,
	PARTICLE_SETTING_DENSITY = 2,
	PARTICLE_SETTING_INFO = 3,
	PARTICLE_SETTING_COLOR = 16
};

class CParticleInformation
{
public:
	float m_flTime;
	float m_flWidth;
	float m_flAlpha;
};

class IGameParticles
{
public:
	void ReleaseParticle(std::uint64_t index, bool a2, bool a3)
	{
		static auto ReleaseParticlefn = reinterpret_cast<void(__fastcall*)(void*, std::uint64_t, char, char)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("83 FA ? 0F 84 ? ? ? ? 41 54")));
		ReleaseParticlefn(this, index, a2, a3);
	}
	void ReleaseIndexParticle(std::uint64_t index)
	{
		return MEM::CallVFunc<void, 3U>(this, index);
	}
	void CreateParticleEffect(std::uint64_t* effect_index, const char* name)
	{
		static auto CreateParticleEffectfn = reinterpret_cast<void(__fastcall*)(void*, std::uint64_t*, const char*, int, void*, void*, void*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("4C 8B DC 53 48 81 EC ? ? ? ? F2 0F 10 05 ? ? ? ? 48 8B DA")));
		return CreateParticleEffectfn(this, effect_index, name, 2, nullptr, nullptr, nullptr, 0);
	}
	void SetEffect(unsigned int effect_index, int unk, void* clr)
	{
		static auto SetEffectfn = reinterpret_cast<void(__fastcall*)(void*, unsigned int, int, void*, int)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? F3 0F 10 1D ? ? ? ? 41 8B F8 8B DA 4C 8D 05")));
		SetEffectfn(this, effect_index, unk, clr, 0);
	}

};
