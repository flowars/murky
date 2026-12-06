#pragma once

#include <vector>
#include <string>

class CMeshData;
class CSceneSkyBoxObject;
class C_GradientFog;

namespace F::VISUALS
{
	bool Setup();
	void Destroy();

	void OnClientOutput();
	void OnFrameStage(int nFrameStage);
	bool OnDrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk);
	void OnLevelInit();
	void OnLevelShutDown();
}
