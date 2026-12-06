#pragma once

// used: [d3d] api
#include <d3d11.h>
#include <dxgi1_2.h>

// used: chookobject
#include "../utilities/detourhook.h"

// used: viewmatrix_t
#include "../sdk/datatypes/matrix.h"
#include "../include/google/protobuf/message.h"

class CEntityInstance;
class CBaseHandle;

namespace VTABLE
{
	namespace D3D
	{
		enum
		{
			PRESENT = 8U,
			RESIZEBUFFERS = 13U,
			RESIZEBUFFERS_CSTYLE = 39U,
		};
	}

	namespace DXGI
	{
		enum
		{
			CREATESWAPCHAIN = 10U,
		};
	}

	namespace CLIENT
	{
		enum
		{
			CREATEMOVE = 21U, // Outdated (Using pattern for now)
			MOUSEINPUTENABLED = 20U,
			FRAMESTAGENOTIFY = 36U,
		};
	}

	namespace INPUT
	{
		enum
		{
			VALID_VIEWANGLE = 7U,
		};
	}

	namespace INPUTSYSTEM
	{
		enum
		{
			ISRELATIVEMOUSEMODE = 76U,
		};
	}

	namespace ENTITYSYSTEM
	{
		enum
		{
			ONADDENTITY = 15U,
			ONREMOVEENTITY = 16U,
		};
	}
}

class CRenderGameSystem;
class C_CSWeaponBase;
class IViewRender;
class CCSGOInput;
class CViewSetup;
class CUserCmd;
class CMeshData;
class ObjectData;
class CLightBinnerGpu;
class CAggregateSceneObject;
class CSceneObjectInfo;
class CGlowProperty;
class CDrawMesh;
class CAggregateObjectArray;

namespace H
{
	bool Setup();
	void Destroy();
	inline bool init = false;
	/* @section: handlers */
	// d3d11 & wndproc
	HRESULT WINAPI Present(IDXGISwapChain* pSwapChain, UINT uSyncInterval, UINT uFlags);
	HRESULT CS_FASTCALL ResizeBuffers(IDXGISwapChain* pSwapChain, std::uint32_t nBufferCount, std::uint32_t nWidth, std::uint32_t nHeight, DXGI_FORMAT newFormat, std::uint32_t nFlags);
	HRESULT WINAPI CreateSwapChain(IDXGIFactory* pFactory, IUnknown* pDevice, DXGI_SWAP_CHAIN_DESC* pDesc, IDXGISwapChain** ppSwapChain);
	long CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	// game's functions
	ViewMatrix_t* CS_FASTCALL GetMatrixForView(CRenderGameSystem* pRenderGameSystem, IViewRender* pViewRender, ViewMatrix_t* pOutWorldToView, ViewMatrix_t* pOutViewToProjection, ViewMatrix_t* pOutWorldToProjection, ViewMatrix_t* pOutWorldToPixels);
	//bool CS_FASTCALL CreateMove(CCSGOInput* pInput, int nSlot, CUserCmd* cmd);
	bool CS_FASTCALL MouseInputEnabled(void* pThisptr);
	void CS_FASTCALL FrameStageNotify(void* rcx, int nFrameStage);
	bool CS_FASTCALL FireEventClientSide(void* p_game_event_manager, void* p_game_event);
	void* CS_FASTCALL OnClientOutput(void* a1, void* a2);
	__int64* CS_FASTCALL LevelInit(void* pClientModeShared, const char* szNewMap);
	__int64 CS_FASTCALL LevelShutdown(void* pClientModeShared);
	void* CS_FASTCALL OnAddEntity(void* pRcx, CEntityInstance* pInstance, CBaseHandle uHandle);
	void* CS_FASTCALL OnRemoveEntity(void* pRcx, CEntityInstance* pInstance, CBaseHandle uHandle);
	void CS_FASTCALL OverrideView(void* pClientModeCSNormal, CViewSetup* pSetup);
	void** CS_FASTCALL DrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk);
	void* IsRelativeMouseMode(void* pThisptr, bool bActive);
	bool CS_FASTCALL CreateMove(CCSGOInput* a1, int nSlot, bool bActive);
	bool CS_FASTCALL SerializePartialToArray(google::protobuf::Message* pMsg, void* out_buffer, int size);
	bool CS_FASTCALL AntiTamper(void* Src, int a2, __int64 a3, int a4);
	void* CS_FASTCALL AntiTamperReport(void* Src, void* a2, void* a3, unsigned int a4);
	void* CS_FASTCALL EmitSoundByHandle(void* a1, void* a2, void* a3, unsigned int a4, const char** a5);
	void CS_FASTCALL FirstpersonLegsPrepass(void* a1, void* a2, void* a3, void* a4, void* a5);
	void* CS_FASTCALL SmokeVoxelDraw(void* a1, void* a2, int a3, int a4, void* a5, void* a6);
	void CS_FASTCALL FlashbangOverlay(void* a1, int a2, __int64* a3, __int64 a4, __m128* a5);
	void CS_FASTCALL TeamIntro(void* a1, void* a2, char* a3);
	void CS_FASTCALL DrawArrayLight(CLightBinnerGpu* pLightBinnerGPU, CAggregateSceneObject* pAggregateSceneObject, CSceneObjectInfo* a3);
	void* CS_FASTCALL PanoramaEvent(void* rcx, const char* szEventName, void* a3, float a4);
	void* CS_FASTCALL BuildMaterial(void* rcx, void* Weapon, void* Vector);
	void* CS_FASTCALL DrawGlow(CGlowProperty* pGlow);
	void CS_FASTCALL DrawAggregateSceneObject(void* a1, void* a2, CAggregateObjectArray* a3);
	void CS_FASTCALL DrawAggeregateObject(void* rcx, void* rdx, CDrawMesh* pRenderList, int nNumRenderablesToDraw, void* pView, void* pLayer, void* a7);
	bool CS_FASTCALL WantReticleShown(C_CSWeaponBase* weapon);
	void CS_FASTCALL SkyboxDrawArray(void* rcx, void* rdx, void* pSceneData, int iDataCount, int a5, void* a6, void* a7);

	/* @section: managers */
	inline CBaseHookObject<decltype(&Present)> hkPresent = {};
	inline CBaseHookObject<decltype(&ResizeBuffers)> hkResizeBuffers = {};
	inline CBaseHookObject<decltype(&CreateSwapChain)> hkCreateSwapChain = {};
	inline CBaseHookObject<decltype(&WndProc)> hkWndProc = {};

	inline CBaseHookObject<decltype(&GetMatrixForView)> hkGetMatrixForView = {};
	inline CBaseHookObject<decltype(&MouseInputEnabled)> hkMouseInputEnabled = {};
	inline CBaseHookObject<decltype(&IsRelativeMouseMode)> hkIsRelativeMouseMode = {};
	inline CBaseHookObject<decltype(&FrameStageNotify)> hkFrameStageNotify = {};
	inline CBaseHookObject<decltype(&FireEventClientSide)> hkFireEventClientSide = {};
	inline CBaseHookObject<decltype(&OnClientOutput)> hkOnClientOutput = {};
	inline CBaseHookObject<decltype(&LevelInit)> hkLevelInit = {};
	inline CBaseHookObject<decltype(&LevelShutdown)> hkLevelShutdown = {};
	inline CBaseHookObject<decltype(&OnAddEntity)> hkOnAddEntity = {};
	inline CBaseHookObject<decltype(&OnRemoveEntity)> hkOnRemoveEntity = {};
	inline CBaseHookObject<decltype(&OverrideView)> hkOverrideView = {};
	inline CBaseHookObject<decltype(&CreateMove)> hkCreateMove = {};
	inline CBaseHookObject<decltype(&DrawObject)> hkDrawObject = {};
	inline CBaseHookObject<decltype(&SerializePartialToArray)> hkSerializePartialToArray = {};
	inline CBaseHookObject<decltype(&AntiTamper)> hkAntiTamper = {};
	inline CBaseHookObject<decltype(&AntiTamperReport)> hkAntiTamperReport = {};
	inline CBaseHookObject<decltype(&EmitSoundByHandle)> hkEmitSound = {};
	inline CBaseHookObject<decltype(&FirstpersonLegsPrepass)> hkFirstpersonLegsPrepass = {};
	inline CBaseHookObject<decltype(&SmokeVoxelDraw)> hkSmokeVoxelDraw = {};
	inline CBaseHookObject<decltype(&FlashbangOverlay)> hkFlashbangOverlay = {};
	inline CBaseHookObject<decltype(&TeamIntro)> hkTeamIntro = {};
	inline CBaseHookObject<decltype(&DrawArrayLight)> hkDrawArrayLight = {};
	inline CBaseHookObject<decltype(&PanoramaEvent)> hkPanoramaEvent = {};
	inline CBaseHookObject<decltype(&BuildMaterial)> hkBuildMaterial = {};
	inline CBaseHookObject<decltype(&DrawGlow)> hkDrawGlow = {};
	inline CBaseHookObject<decltype(&DrawAggregateSceneObject)> hkDrawAggregateSceneObject = {};
	inline CBaseHookObject<decltype(&DrawAggeregateObject)> hkDrawAggeregateObject = {};
	inline CBaseHookObject<decltype(&WantReticleShown)> hkWantReticleShown = {};
	inline CBaseHookObject<decltype(&SkyboxDrawArray)> hkSkyboxDrawArray = {};
}
