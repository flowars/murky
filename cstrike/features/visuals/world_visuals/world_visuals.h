#pragma once

#include <memory>
#include <vector>

#include "world_particle.h"
#include "skyboxes.h"

#include "../../../common.h"
#include "../../../sdk/datatypes/vector.h"

class CMeshData;
class CSceneSkyBoxObject;
class C_GradientFog;
class CSceneSkyBoxData;

namespace F::VISUALS::WORLD_VISUALS
{
	// weather
	void UpdateWeather();

	// skybox
	void SetupSkybox();
	void RestoreSkybox();
	void RestoreSkyboxColor();
	void DestroySkybox();
	void SkyBoxChanger();
	bool SkyBoxParser();

	inline CSkyBoxClass SkyBoxesArray;
	inline CSceneSkyBoxData* pDefaultSkyboxData = nullptr;
	inline CSceneSkyBoxObject* pDefaultSkyBox = nullptr;
	inline int SavedSkyboxIndex = 0;

	// fog
	void FogChanger();
	void RemoveFog();

	inline C_GradientFog* FogController;
};
