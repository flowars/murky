#include "world_visuals.h"

#include <filesystem>
#include <imgui/imgui.h>

// used: config system
#include "../../../core/config.h"
// used: particle manager
#include "particle_manager/particle_manager.h"
// used: sv_skyname
#include "../../../core/convars.h"


// used: source sdk
#include "../../../core/sdk.h"
#include "../../../sdk/entity.h"
#include "../../../sdk/interfaces/iengineclient.h"
#include "../../../sdk/interfaces/iresourcesystem.h"
#include "../../../sdk/interfaces/igameparticles.h"
#include "../../../sdk/interfaces/imaterialsystem.h"
#include "../../../sdk/interfaces/ientitysystem.h"
#include "../../../sdk/interfaces/igamerules.h"
#include "../../../sdk/interfaces/ienginecvar.h"

using namespace F::VISUALS;

void WORLD_VISUALS::UpdateWeather()
{
	if (!SDK::LocalPawn || !I::game_particles || !Config::Visuals::bWorldParticle)
	{
		g_ParticleManager->DestroyAll();
		return;
	}

	int selected_effect = Config::Visuals::iWorldParticle;
	if (selected_effect < 1)
	{
		g_ParticleManager->DestroyAll();
		return;
	}

	float cur_round_start_time = I::GameRules->RoundStartTime();

	Vector_t abs_origin = SDK::LocalPawn->GetSceneOrigin();

	Vector_t position{ abs_origin.x, abs_origin.y, abs_origin.z };
	float density_slider = Config::Visuals::fWorldParticleDensity;
	Vector_t density(density_slider, 0.f, 0.f);
	float scale_slider = Config::Visuals::fWorldParticleScale;
	Vector_t scale{ scale_slider, scale_slider, scale_slider };

	if (selected_effect != g_ParticleManager->last_effect_cached || cur_round_start_time != g_ParticleManager->last_reload_time)
	{
		g_ParticleManager->DestroyAll();

		g_ParticleManager->last_effect_cached = selected_effect;
		g_ParticleManager->last_reload_time = cur_round_start_time;

		std::uint64_t effect_index = 0;
		switch (selected_effect)
		{
		case 1:
			g_ParticleManager->CreateParticle(effect_index, CS_XOR("bin/falling_ember1.vpcf"));
			break;
		case 2:
			g_ParticleManager->CreateParticle(effect_index, CS_XOR("bin/falling_snow1.vpcf"));
			break;
		case 3:
			g_ParticleManager->CreateParticle(effect_index, CS_XOR("bin/nomove_stars.vpcf"));
			break;
		}
	}

	for (std::uint64_t& u_effect_index : g_ParticleManager->effect_indexes)
	{
		if (u_effect_index != 0)
		{
			I::game_particles->SetEffect(u_effect_index, PARTICLE_SETTING_POSITION, &position);
			I::game_particles->SetEffect(u_effect_index, PARTICLE_SETTING_DENSITY, &density);
		}
	}
}

void WORLD_VISUALS::RemoveFog()
{
	if (FogController)
	{
		FogController->Remove();
		FogController = nullptr;
	}
}

std::filesystem::path GetSkyBoxFolder()
{
	if (!SDK::GameDir)
		return CS_XOR("");

	const static std::filesystem::path Path = std::string(SDK::GameDir) + CS_XOR("\\csgo\\materials\\skybox\\");
	return Path;
}

bool WORLD_VISUALS::SkyBoxParser()
{
	for (int i = 0; i < IM_ARRAYSIZE(SkyBoxPaths) /*or IM_ARRAYSIZE(SkyBoxNames)*/; ++i)
		SkyBoxesArray.emplace(SkyBoxNames[i], SkyBoxPaths[i]);

	const std::filesystem::path folder = GetSkyBoxFolder();
	if (folder == CS_XOR(""))
		return false;

	if (!std::filesystem::exists(folder))
		return std::filesystem::create_directory(folder); // if there was no folder, then there is nothing to parse, right?

	for (const auto& entry : std::filesystem::directory_iterator{ folder }) {
		if (!entry.is_regular_file() || entry.path().string().find(CS_XOR(".vmat")) == std::string::npos) continue;

		const auto FileName = entry.path().stem().string();
		const auto FilePath = CS_XOR("materials/skybox/") + FileName + CS_XOR(".vmat"); // u can prob grab filename using filename() so u dont need to add .vmat

		SkyBoxesArray.emplace(FileName, FilePath);
	}

	return true;
}

void WORLD_VISUALS::DestroySkybox()
{
	pDefaultSkyBox = nullptr;
	pDefaultSkyboxData = nullptr;

	if (SDK::pSceneSkybox)
		SDK::pSceneSkybox->pSkyBoxDataMaterial = nullptr;

	SDK::pSceneSkybox = nullptr;
}

void WORLD_VISUALS::SetupSkybox()
{
	if (!Config::Visuals::iSkyBoxSelected || !SDK::pSceneSkybox || !SDK::pSceneSkybox->pSkyBoxDataMaterial)
		return;

	if (!pDefaultSkyBox)
		pDefaultSkyBox = SDK::pSceneSkybox;

	if (!pDefaultSkyboxData)
		pDefaultSkyboxData = SDK::pSceneSkybox->pSkyBoxDataMaterial;

	const char* skybox_path = SkyBoxesArray.SkyBoxPath[Config::Visuals::iSkyBoxSelected].c_str();

	I::ResourceSystem->BlockingLoadResourceByName(skybox_path, 0);
	CMaterial2** pSkyBoxMat = I::MaterialSystem2->FindMaterial(skybox_path);
	if (pSkyBoxMat && SDK::pSceneSkybox)
		SDK::pSceneSkybox->pSkyBoxDataMaterial = (CSceneSkyBoxData*)pSkyBoxMat;

	SavedSkyboxIndex = Config::Visuals::iSkyBoxSelected;
}

void WORLD_VISUALS::RestoreSkybox()
{
	if (!SDK::pSceneSkybox || !SDK::pSceneSkybox->pSkyBoxDataMaterial || pDefaultSkyBox != SDK::pSceneSkybox)
		return;

	SDK::pSceneSkybox->pSkyBoxDataMaterial = pDefaultSkyboxData;
}

void WORLD_VISUALS::RestoreSkyboxColor()
{
	if (!SDK::pSceneSkybox || !SDK::pSceneSkybox->pSkyBoxDataMaterial || WorldVariables::SkyColor.IsZero())
		return;

	SDK::pSceneSkybox->SkyBoxColor = WorldVariables::SkyColor;
}

void WORLD_VISUALS::SkyBoxChanger()
{
	if (!I::Engine->IsInGame() || !I::Engine->IsConnected() || !SDK::LocalPawn || !SDK::pSceneSkybox)
		return;

	if (Config::Visuals::iSkyBoxSelected) {
		if (SavedSkyboxIndex != Config::Visuals::iSkyBoxSelected || pDefaultSkyBox != SDK::pSceneSkybox)
			SetupSkybox();
	}
	else if (SavedSkyboxIndex)
	{
		if (SDK::pSceneSkybox->pSkyBoxDataMaterial != pDefaultSkyboxData)
			RestoreSkybox();

		SavedSkyboxIndex = 0;
	}
}

void WORLD_VISUALS::FogChanger()
{
	if (!Config::Visuals::bFogChanger || !I::Engine->IsInGame() || !I::Engine->IsConnected() || !SDK::LocalPawn)
	{
		RemoveFog();
		return;
	}

	if (!FogController)
		FogController = I::entity_system->CreateEntityByClassName<C_GradientFog>(CS_XOR("env_gradient_fog"));

	{
		Color_B color;
		color.r = Config::Visuals::cFogColor[0];
		color.g = Config::Visuals::cFogColor[1];
		color.b = Config::Visuals::cFogColor[2];
		color.a = Config::Visuals::cFogColor[3];

		FogController->bIsEnabled() = true;
		FogController->flFogStartDistance() = Config::Visuals::fStartDistance;
		FogController->flFogEndDistance() = Config::Visuals::fEndDistance;
		FogController->flFogStrength() = Config::Visuals::fFogStrength;
		FogController->flFogFalloffExponent() = Config::Visuals::fFogFalloffExponent;
		FogController->flFogMaxOpacity() = color.a;

		FogController->fogColor() = color;

		FogController->Update(10, 1);
	}
}
