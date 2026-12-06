#include "visuals.h"

// used: xor
#include "../core.h"
// used: logs
#include "../utilities/log.h"
// used: config system
#include "../core/config.h"

// used: render esp and indicators
#include "overlay/overlay.h"
// used: render chams
#include "chams/chams.h"
// used: render world visuals
#include "world_visuals/world_visuals.h"

// used: local player
#include "../../core/sdk.h"

// used: to render watermark
#include "../core/menu.h"
// used: to render notifications
#include "../utilities/notify.h"
// used: to render edgebug paths
#include "../movement/movement.h"

using namespace F;

bool VISUALS::Setup()
{
	if (!CHAMS::Initialize())
	{
		L_PRINT(LOG_ERROR) << CS_XOR("failed to initialize chams");
		return false;
	}

	if (!WORLD_VISUALS::SkyBoxParser()) {
		L_PRINT(LOG_ERROR) << CS_XOR("failed to initialize custom skyboxes");
		return false;
	}

	return true;
}

void VISUALS::Destroy()
{
	CHAMS::Destroy();
	//WORLD_VISUALS::RemoveFog();
	WORLD_VISUALS::RestoreSkybox();
	WORLD_VISUALS::RestoreSkyboxColor();
}

bool VISUALS::OnDrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk)
{
	return CHAMS::OnDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);
}

void VISUALS::OnFrameStage(int nFrameStage)
{
	WORLD_VISUALS::SkyBoxChanger();

	if (nFrameStage == 7) // FRAME_NET_UPDATE_END
	{
		WORLD_VISUALS::UpdateWeather();
		//WORLD_VISUALS::FogChanger();
	}

	//if (nFrameStage == 11) // FRAME_SIMULATE_END
}

void VISUALS::OnClientOutput()
{
	// check is render initialized
	if (!D::bInitialized)
		return;

	Render.AddToRender([]() {
		if (SDK::LocalController)
			OVERLAY::OnFrameStageNotify(SDK::LocalController);

		F::MOVEMENT::VisualiseEdgeBug();
		MENU::RenderWatermark();
		NOTIFY::Notifications();
	});
}

void VISUALS::OnLevelInit() {
	WORLD_VISUALS::SetupSkybox();
}

void VISUALS::OnLevelShutDown() {
	//WORLD_VISUALS::RemoveFog();
	WORLD_VISUALS::DestroySkybox();
}