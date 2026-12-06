#include "chams.h"

// used: cheat variables
#include "../../../core/config.h"

// used: source sdk
#include "../../../core/interfaces.h"
#include "../../../sdk/interfaces/imaterialsystem.h"
#include "../../../sdk/interfaces/igameresourceservice.h"
#include "../../../sdk/interfaces/cgameentitysystem.h"
#include "../../../sdk/interfaces/iresourcesystem.h"
#include "../../../core/sdk.h"
#include "../../../sdk/entity.h"

// used: original call in hooked function
#include "../../../core/hooks.h"

using namespace F::VISUALS;

CStrongHandle<CMaterial2> CHAMS::CreateMaterial(const char* szMaterialName, const char szVmatBuffer[ ])
{
	CKeyValues3* pKeyValues3 = CKeyValues3::CreateMaterialResource();
	pKeyValues3->LoadFromBuffer(szVmatBuffer);

	CStrongHandle<CMaterial2> pCustomMaterial = {};
	MEM::fnCreateMaterial(nullptr, &pCustomMaterial, szMaterialName, pKeyValues3, 0, 1);

	return pCustomMaterial;
}

bool CHAMS::Initialize()
{
	// check if we already initialized materials
	if (bInitialized)
		return bInitialized;

	arrMaterials[VISUAL_MATERIAL_PRIMARY_WHITE] = CustomMaterial_t{
		.pMaterial = CreateMaterial(CS_XOR("materials/dev/primary_white.vmat"), szVMatBufferWhiteVisible),
		.pMaterialInvisible = CreateMaterial(CS_XOR("materials/dev/primary_white.vmat"), szVMatBufferWhiteInvisible)
	};

	arrMaterials[VISUAL_MATERIAL_ILLUMINATE] = CustomMaterial_t{
		.pMaterial = CreateMaterial(CS_XOR("materials/dev/primary_white.vmat"), szVMatBufferIlluminateVisible),
		.pMaterialInvisible = CreateMaterial(CS_XOR("materials/dev/primary_white.vmat"), szVMatBufferIlluminateInvisible)
	};

	arrMaterials[VISUAL_MATERIAL_LATEX] = CustomMaterial_t{
		.pMaterial = CreateMaterial(CS_XOR("generic_latex"), szLatexVmatBuffer),
		.pMaterialInvisible = CreateMaterial(CS_XOR("generic_invis_latex"), szInvisLatexVmatBuffer)
	};

	arrMaterials[VISUAL_MATERIAL_XRAY] = CustomMaterial_t{
		.pMaterial = CreateMaterial(CS_XOR("xray"), szXrayVisible),
		.pMaterialInvisible = CreateMaterial(CS_XOR("xray_invis"), szXrayInvisible)
	};

	arrMaterials[VISUAL_MATERIAL_METALLIC] = CustomMaterial_t{
		.pMaterial = CreateMaterial(CS_XOR("metalness_test"), szMetallicVmatBuffer),
		.pMaterialInvisible = CreateMaterial(CS_XOR("metalness_test"), szInvisMetallicVmatBuffer)
	};

	bInitialized = true;
	for (auto& [pMaterial, pMaterialInvisible] : arrMaterials)
	{
		if (pMaterial == nullptr || pMaterialInvisible == nullptr)
			bInitialized = false;
	}

	return bInitialized;
}

void CHAMS::Destroy()
{
	for (auto& [pVisible, pInvisible] : arrMaterials)
	{
		if (pVisible)
			I::ResourceHandleUtils->DeleteResource(pVisible.pBinding);

		if (pInvisible)
			I::ResourceHandleUtils->DeleteResource(pInvisible.pBinding);
	}
}

bool CHAMS::OnDrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk)
{
	if (!bInitialized)
		return false;

	if (!Config::Chams::bChams)
		return false;

	if (arrMeshDraw == nullptr)
		return false;

	if (arrMeshDraw->pSceneAnimatableObject == nullptr)
		return false;

	CBaseHandle hOwner = arrMeshDraw->pSceneAnimatableObject->hOwner;

	auto pEntity = I::GameResourceService->pGameEntitySystem->Get<C_BaseEntity>(hOwner);
	if (pEntity == nullptr)
		return false;

	SchemaClassInfoData_t* pClassInfo;
	pEntity->GetSchemaClassInfo(&pClassInfo);
	if (pClassInfo == nullptr)
		return false;

	if (CRT::StringCompare(pClassInfo->szName, CS_XOR("C_CSPlayerPawn")) != 0)
		return false;

	auto pPlayerPawn = I::GameResourceService->pGameEntitySystem->Get<C_CSPlayerPawn>(hOwner);
	if (pPlayerPawn == nullptr)
		return false;

	if (!pPlayerPawn->IsOtherEnemy(SDK::LocalPawn))
		return false;

	// alive state
	if (pPlayerPawn->GetHealth() <= 0)
		return false;

	return OverrideMaterial(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);
}

bool CHAMS::OverrideMaterial(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk)
{
	const auto oDrawObject = H::hkDrawObject.GetOriginal();
	const CustomMaterial_t customMaterial = arrMaterials[Config::Chams::iChamsMaterial];

	if (Config::Chams::bInvisChams) // Ignore Invisible
	{
		arrMeshDraw->pMaterial = customMaterial.pMaterialInvisible;
		arrMeshDraw->colValue = Color_B(Config::Chams::cInvisChams[0], Config::Chams::cInvisChams[1], Config::Chams::cInvisChams[2], Config::Chams::cInvisChams[3]);
		oDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);
	}

	arrMeshDraw->pMaterial = customMaterial.pMaterial;
	arrMeshDraw->colValue = Color_B(Config::Chams::cChams[0], Config::Chams::cChams[1], Config::Chams::cChams[2], Config::Chams::cChams[3]);
	oDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);

	return true;
}
