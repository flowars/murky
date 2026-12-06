#include "hooks.h"

// used: variables
#include "config.h"

// used: game's sdk
#include "../sdk/interfaces/iswapchaindx11.h"
#include "../sdk/interfaces/iviewrender.h"
#include "../sdk/interfaces/cgameentitysystem.h"
#include "../sdk/interfaces/ccsgoinput.h"
#include "../sdk/interfaces/iinputsystem.h"
#include "../sdk/interfaces/iengineclient.h"
#include "../sdk/interfaces/inetworkclientservice.h"
#include "../sdk/interfaces/iglobalvars.h"
#include "../sdk/interfaces/imaterialsystem.h"
#include "../sdk/interfaces/ipvs.h"
#include "../sdk/interfaces/igameevent.h"
#include "../sdk/interfaces/iscenesystem.h"

// used: viewsetup
#include "../sdk/datatypes/viewsetup.h"

// used: entity
#include "../sdk/entity.h"

// used: get virtual function, find pattern, ...
#include "../utilities/memory.h"
// used: inputsystem
#include "../utilities/inputsystem.h"
// used: draw
#include "../utilities/draw.h"

// used: features callbacks
#include "../features/features.h"
// used: CRC rebuild
#include "../features/CRC.h"

// used: game's interfaces
#include "interfaces.h"
#include "sdk.h"

// used: menu
#include "menu.h"

// used: prediction
#include "../features/prediction/prediction.h"

#include "../sdk/bypass/CL_Bypass.h"
#include "../sdk/entitycache/EntityCache.h"

// used: skinchanger
#include "../features/skinchanger/shared/shared.h"
#include "../utilities/mathematica.h"

bool H::Setup()
{
	if (MH_Initialize() != MH_OK)
	{
		L_PRINT(LOG_ERROR) << CS_XOR("failed to initialize minhook");

		return false;
	}
	L_PRINT(LOG_INFO) << CS_XOR("minhook initialization completed");

	if (!hkPresent.Create(MEM::GetVFunc(I::SwapChain->pDXGISwapChain, VTABLE::D3D::PRESENT), reinterpret_cast<void*>(&Present)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"Present\" hook has been created");

	if (!hkResizeBuffers.Create(MEM::GetVFunc(I::SwapChain->pDXGISwapChain, VTABLE::D3D::RESIZEBUFFERS), reinterpret_cast<void*>(&ResizeBuffers)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"ResizeBuffers\" hook has been created");

	 //reat swap chain hook
	IDXGIDevice* pDXGIDevice = NULL;
	I::Device->QueryInterface(IID_PPV_ARGS(&pDXGIDevice));

	IDXGIAdapter* pDXGIAdapter = NULL;
	pDXGIDevice->GetAdapter(&pDXGIAdapter);

	IDXGIFactory* pIDXGIFactory = NULL;
	pDXGIAdapter->GetParent(IID_PPV_ARGS(&pIDXGIFactory));

	if (!hkCreateSwapChain.Create(MEM::GetVFunc(pIDXGIFactory, VTABLE::DXGI::CREATESWAPCHAIN), reinterpret_cast<void*>(&CreateSwapChain)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"CreateSwapChain\" hook has been created");

	pDXGIDevice->Release();
	pDXGIDevice = nullptr;
	pDXGIAdapter->Release();
	pDXGIAdapter = nullptr;
	pIDXGIFactory->Release();
	pIDXGIFactory = nullptr;

	// @ida: class CViewRender->OnRenderStart call GetMatricesForView
	if (!hkGetMatrixForView.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B C4 48 89 68 08")), reinterpret_cast<void*>(&GetMatrixForView)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"GetMatrixForView\" hook has been created");

	// @ida: #STR: cl: CreateMove clamped invalid attack history index %d in frame history to -1. Was %d, frame history size %d.\n
	// Consider updating I::Input, VTABLE::CLIENT::CREATEMOVE and using that instead.

	if (!hkMouseInputEnabled.Create(MEM::GetVFunc(I::Input, VTABLE::CLIENT::MOUSEINPUTENABLED), reinterpret_cast<void*>(&MouseInputEnabled)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"MouseInputEnabled\" hook has been created");
	//@ida: #STR: ; "FramePostDataUpdate(%.3f %d)"
	if (!hkFrameStageNotify.Create(MEM::GetVFunc(I::Client, VTABLE::CLIENT::FRAMESTAGENOTIFY), reinterpret_cast<void*>(&FrameStageNotify)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"FrameStageNotify\" hook has been created");

	// #STR: "Callback for event \"%s\" is NULL!!!\n", "FireEvent: event '%s' not registered.\n", "Game event \"%s\", Tick %i:\n"
	if (!hkFireEventClientSide.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 56 41 54 48 83 EC 30 48 8B F2 48 8D 99")), reinterpret_cast<void*>(&FireEventClientSide)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"FireEventClientSide\" hook has been created");

	// #STR: "OnClientOutput", "RenderService::OnClientOutput", "Engine2/DisableLoadingPlaque", "fs_report_sync_opens", "OnEngineLevelLoadingFinished", "C:\\buildworker\\csgo_rel_win64\\build\\src\\engine2\\rend
	if (!hkOnClientOutput.Create(MEM::FindPattern(ENGINE2_DLL, CS_XOR("4C 8B DC 49 89 5B ? 49 89 6B ? 49 89 73 ? 57 41 56 41 57 48 83 EC ? 49 C7")), reinterpret_cast<void*>(&OnClientOutput)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"OnClientOutput\" hook has been created");

	// in ida it will go in order as
	// @ida: #STR: ; "game_newmap"
	// @ida: #STR: ; "mapname"
	// @ida: #STR: ; "transition"
	// and the pattern is in the first one "game_newmap"
	if (!hkLevelInit.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 74 24 ? 57 48 83 EC ? 48 8B 0D ? ? ? ? 48 8B FA")), reinterpret_cast<void*>(&LevelInit)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"LevelInit\" hook has been created");

	//// @ida: ClientModeShared -> #STR: "map_shutdown"
	if (!hkLevelShutdown.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 EC ? 48 8B 0D ? ? ? ? 48 8D 15 ? ? ? ? 45 33 C9 45 33 C0 ? ? ? FF 50 ? 48 85 C0 74 ? 48 8B 0D ? ? ? ? 48 8B D0 ? ? ? 41 FF 50 ? 48 83 C4")), reinterpret_cast<void*>(&LevelShutdown)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"LevelShutdown\" hook has been created");

	if (!hkOnAddEntity.Create(MEM::GetVFunc(I::GameResourceService->pGameEntitySystem, VTABLE::ENTITYSYSTEM::ONADDENTITY), reinterpret_cast<void*>(&OnAddEntity)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"OnAddEntity\" hook has been created");

	if (!hkOnRemoveEntity.Create(MEM::GetVFunc(I::GameResourceService->pGameEntitySystem, VTABLE::ENTITYSYSTEM::ONREMOVEENTITY), reinterpret_cast<void*>(&OnRemoveEntity)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"OnRemoveEntity\" hook has been created");

	//// @note: seems to do nothing for now...
	//// @ida: ClientModeCSNormal->OverrideView idx 15
	////v21 = flSomeWidthSize * 0.5;
	////v22 = *flSomeHeightSize * 0.5;
	////*(float*)(pSetup + 0x49C) = v21; // m_OrthoRight
	////*(float*)(pSetup + 0x494) = -v21; // m_OrthoLeft
	////*(float*)(pSetup + 0x498) = -v22; // m_OrthoTop
	////*(float*)(pSetup + 0x4A0) = v22; // m_OrthoBottom
	/*if (!hkOverrideView.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 41 56 41 57 48 83 EC ? 48 8B FA E8 20 1E ED FF")), reinterpret_cast<void*>(&OverrideView)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"OverrideView\" hook has been created");*/

	// Credit: https://www.unknowncheats.me/forum/4253223-post6185.html
	// class CAnimatableSceneObjectDesc: CSceneObjectDesc, ISceneObjectDesc; -> 1 index
	if (!hkDrawObject.Create(MEM::FindPattern(SCENESYSTEM_DLL, CS_XOR("48 8B C4 48 89 50 10 48 89 48 08 53 56 41 57")), reinterpret_cast<void*>(&DrawObject)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"DrawObject\" hook has been created");
	
	if (!hkIsRelativeMouseMode.Create(MEM::GetVFunc(I::InputSystem, VTABLE::INPUTSYSTEM::ISRELATIVEMOUSEMODE), reinterpret_cast<void*>(&IsRelativeMouseMode)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"IsRelativeMouseMode\" hook has been created");

	if (!hkSerializePartialToArray.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 55 56 57 48 81 EC ? ? ? ? 48 8B 05 ? ? ? ? 48 33 C4 48 89 84 24 ? ? ? ? 49 63 F0")), reinterpret_cast<void*>(&SerializePartialToArray)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"SerializePartialToArray\" hook has been created");

	// #STR: "cl: %d: %s\n", "cl: %d ===========================\n"
	if (!hkCreateMove.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("85 D2 0F 85 ? ? ? ? 48 8B C4 44 88 40")), reinterpret_cast<void*>(&CreateMove)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"CreateMovePre\" hook has been created");

	if (!hkAntiTamper.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 41 57 48 83 EC ? 48 89 74 24 ? 48 8B F1")), reinterpret_cast<void*>(&AntiTamper)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"AntiTamper\" hook has been created");

	//if (!hkAntiTamperReport.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 56 48 83 EC 20 41 8B F1 48 63 F9")), reinterpret_cast<void*>(&AntiTamperReport)))
	//	return false;
	//L_PRINT(LOG_INFO) << CS_XOR("\"AntiTamperReport\" hook has been created");

	// #STR: "EmitSoundByHandle", ".Step", "C:\\buildworker\\csgo_rel_win64\\build\\src\\game\\shared\, "volume_mapping_curve"
	if (!hkEmitSound.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("4C 8B DC 4D 89 43 18 55 53 41 54 41 56 41 57 49 8D 6B C8 48 81 EC")), reinterpret_cast<void*>(&EmitSoundByHandle)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"EmitSoundByHandle\" hook has been created");

	// #STR: "FirstpersonLegsPass1", "FirstpersonLegsPass2", "CsgoForward", "Firstperson Legs", "FirstpersonLegsPrepass"
	if (!hkFirstpersonLegsPrepass.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("4C 8B DC 55 53 56 57 41 56 49 8D AB ? ? ? ? 48 81 EC")), reinterpret_cast<void*>(&FirstpersonLegsPrepass)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"FirstpersonLegsPrepass\" hook has been created");

	//	Xrefs from, sub:
	//	#STR: "VolumeMaxs", "VolumeMins", "Priority", "LPVIndex", "`anonymous-namespace'::DynamicLockHelper<struct `anonymous, "`anonymous-namespace'::DynamicLockHelper<struct `anonymous, "LockDynamicConstantBuffer failed in %s\n", "Transform"
	if (!hkSmokeVoxelDraw.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 41 56 41 57 48 83 EC 40 48 8B 9C 24 ? ? ? ? 4D 8B F8 48 8B FA")), reinterpret_cast<void*>(&SmokeVoxelDraw)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"SmokeVoxelDraw\" hook has been created");

	// #STR: "cs_flash_frame_render_target_split_%d", "FlashbangOverlay", "CsgoForward"
	if (!hkFlashbangOverlay.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("85 D2 0F 88 ? ? ? ? 48 89 4C 24 ? 55 56 41 55 41 56 41 57 48 8D AC 24")), reinterpret_cast<void*>(&FlashbangOverlay)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"FlashbangOverlay\" hook has been created");

	// #STR: "team_intro_end", "team_intro_start"
	if (!hkTeamIntro.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 EC 28 45 0F B6 08 44 38 89 ? ? ? ? 74 49 44 88 89")), reinterpret_cast<void*>(&TeamIntro)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"TeamIntro\" hook has been created");

	//@ida: PanoramaEvent(v59, "popup_accept_match_found", 0i64, 4.0)
	if (!hkPanoramaEvent.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 56 57 41 57 48 83 EC 40 48 8B 3D ? ? ? ? 4D 85 C0 48 8B 35 ? ? ? ? 4C 8B FA 49 0F 45 F8")), reinterpret_cast<void*>(&PanoramaEvent)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"PanoramaEvent\" hook has been created");

	//@ida: scenesystem.dll -> class CLightBinnerGPU -> 3 index vtable
	if (!hkDrawArrayLight.Create(MEM::FindPattern(SCENESYSTEM_DLL, CS_XOR("48 89 54 24 ? 55 57 41 56 48 83 EC 50 48 8B 05")), reinterpret_cast<void*>(&DrawArrayLight)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"DrawArrayLight\" hook has been created");

	// sub_180744CF0((__int64)v115, "econ_instance_vars", (int *)&v88);
	if (!hkBuildMaterial.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 54 24 ? 56 57 41 54 41 55 41 57 48 83 EC 20 33 C0 C6 01 01 48 89")), reinterpret_cast<void*>(&BuildMaterial)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"BuildMaterial\" hook has been created");

	if (!hkDrawGlow.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 48 8B 54 24 ? 48 8D 59 30 48 8B CB E8")), reinterpret_cast<void*>(&DrawGlow)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"DrawGlow\" hook has been created");

	// #STR: "%s(%s[%d): MarkInterpolationLatchFlagsDirty:  C_BaseEntity, "%s(%s[%d): MarkInterpolationLatchFlagsDirty:  C_BaseEntity::IsLatchedPermissible() == false\n"
	//if (!hkIsLatchedPermissible.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 56 57 48 83 EC 40 80 3D ? ? ? ? ? 8B F2 8B 3D ? ? ? ? 48 8B")), reinterpret_cast<void*>(&IsLatchedPermissible)))
	//	return false;
	//L_PRINT(LOG_INFO) << CS_XOR("\"IsLatchedPermissible\" hook has been created");

	if (!hkDrawAggregateSceneObject.Create(MEM::FindPattern(SCENESYSTEM_DLL, CS_XOR("48 8B C4 48 89 50 ? 48 89 48 ? 55 53 56 57 41 54 41 55 41 56 41 57 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 0F 29 70")), reinterpret_cast<void*>(&DrawAggregateSceneObject)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"DrawAggregateSceneObject\" hook has been created");

	//@ida: scenesystem.dll -> class CBaseSceneObjectDesc -> 1 index vtable
	if (!hkDrawAggeregateObject.Create(MEM::FindPattern(SCENESYSTEM_DLL, CS_XOR("48 83 EC 48 41 83 F9 01 7C 3C B8 ? ? ? ? 66 41 85 40 ? 48 8B 84 24 ? ? ? ? 48 89")), reinterpret_cast<void*>(&DrawAggeregateObject)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"DrawAggeregateObject\" hook has been created");

	//@ida: scenesystem.dll -> class CSkyBoxObjectDesc -> 1 index vtable
	if (!hkSkyboxDrawArray.Create(MEM::FindPattern(SCENESYSTEM_DLL, CS_XOR("45 85 C9 0F 8E ? ? ? ? 4C 8B DC 55 41 56 49 8D AB ? ? ? ? 48 81 EC")), reinterpret_cast<void*>(&SkyboxDrawArray)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"SkyboxDrawArray\" hook has been created");

	if (!hkWantReticleShown.Create(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 57 48 83 EC ? 48 8B D9 E8 ? ? ? ? 48 85 C0")), reinterpret_cast<void*>(&WantReticleShown)))
		return false;
	L_PRINT(LOG_INFO) << CS_XOR("\"WantReticleShown\" hook has been created");

	return true;
}

void H::Destroy()
{
	MH_DisableHook(MH_ALL_HOOKS);
	MH_RemoveHook(MH_ALL_HOOKS);

	MH_Uninitialize();
}

HRESULT __stdcall H::Present(IDXGISwapChain* pSwapChain, UINT uSyncInterval, UINT uFlags)
{
	const auto oPresent = hkPresent.GetOriginal();

	if (!D::bInitialized)
	{
		D::Setup();
		Render.Setup();
		D::bInitialized = true;
	}

	//recreate it if it's not valid
	if (I::RenderTargetView == nullptr)
		I::CreateRenderTarget();

	// set our render target
	if (I::RenderTargetView != nullptr)
		I::DeviceContext->OMSetRenderTargets(1, &I::RenderTargetView, nullptr);

	F::OnPresent();

	return oPresent(pSwapChain, uSyncInterval, uFlags);
}

HRESULT CS_FASTCALL H::ResizeBuffers(IDXGISwapChain* pSwapChain, std::uint32_t nBufferCount, std::uint32_t nWidth, std::uint32_t nHeight, DXGI_FORMAT newFormat, std::uint32_t nFlags)
{
	const auto oResizeBuffer = hkResizeBuffers.GetOriginal();

	auto hResult = oResizeBuffer(pSwapChain, nBufferCount, nWidth, nHeight, newFormat, nFlags);
	if (SUCCEEDED(hResult))
		I::CreateRenderTarget();

	return hResult;
}

HRESULT __stdcall H::CreateSwapChain(IDXGIFactory* pFactory, IUnknown* pDevice, DXGI_SWAP_CHAIN_DESC* pDesc, IDXGISwapChain** ppSwapChain)
{
	const auto oCreateSwapChain = hkCreateSwapChain.GetOriginal();

	I::DestroyRenderTarget();
	L_PRINT(LOG_INFO) << CS_XOR("render target view has been destroyed");

	return oCreateSwapChain(pFactory, pDevice, pDesc, ppSwapChain);
}

long H::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (D::OnWndProc(hWnd, uMsg, wParam, lParam))
		return 1L;

	return ::CallWindowProcW(IPT::pOldWndProc, hWnd, uMsg, wParam, lParam);
}

ViewMatrix_t* CS_FASTCALL H::GetMatrixForView(CRenderGameSystem* pRenderGameSystem, IViewRender* pViewRender, ViewMatrix_t* pOutWorldToView, ViewMatrix_t* pOutViewToProjection, ViewMatrix_t* pOutWorldToProjection, ViewMatrix_t* pOutWorldToPixels)
{
	const auto oGetMatrixForView = hkGetMatrixForView.GetOriginal();
	ViewMatrix_t* matResult = oGetMatrixForView(pRenderGameSystem, pViewRender, pOutWorldToView, pOutViewToProjection, pOutWorldToProjection, pOutWorldToPixels);

	// get view matrix
	SDK::ViewMatrix = *pOutWorldToProjection;
	// get camera position
	// @note: ida @GetMatrixForView(global_pointer, pRenderGameSystem + 16, ...)
	SDK::CameraPosition = pViewRender->vecOrigin;

	return matResult;
}

bool CS_FASTCALL H::MouseInputEnabled(void* pThisptr)
{
	const auto oMouseInputEnabled = hkMouseInputEnabled.GetOriginal();
	return MENU::bMainWindowOpened ? false : oMouseInputEnabled(pThisptr);
}

void CS_FASTCALL H::FrameStageNotify(void* rcx, int nFrameStage)
{
	const auto oFrameStageNotify = hkFrameStageNotify.GetOriginal();

	F::OnFrameStage(nFrameStage);

	return oFrameStageNotify(rcx, nFrameStage);
}
// #STR: "Callback for event \"%s\" is NULL!!!\n", "FireEvent: event '%s' not registered.\n", "Game event \"%s\", Tick %i:\n"
bool CS_FASTCALL H::FireEventClientSide(void* p_game_event_manager, void* p_game_event)
{
	const auto oFireEventClientSide = hkFireEventClientSide.GetOriginal();

	if (!p_game_event || !IGameEvent::GetName)
		return oFireEventClientSide(p_game_event_manager, p_game_event);

	const char* EventName = IGameEvent::GetName(p_game_event);
	if (!EventName)
		return oFireEventClientSide(p_game_event_manager, p_game_event);

	const uint32_t EventHash = FNV1A::Hash(EventName);

	F::OnGameFireEvent(p_game_event, EventHash);

	return oFireEventClientSide(p_game_event_manager, p_game_event);
}

void* CS_FASTCALL H::OnClientOutput(void* a1, void* a2)
{
	const auto oOnClientOutput = hkOnClientOutput.GetOriginal();

	F::OnClientOutput();

	return oOnClientOutput(a1, a2);
}

__int64* CS_FASTCALL H::LevelInit(void* pClientModeShared, const char* szNewMap)
{
	const auto oLevelInit = hkLevelInit.GetOriginal();
	// if global variables are not captured during I::Setup or we join a new game, recapture it
	// I::GlobalVars -> @ida: #STR: ; "cs_round_start_beep"

	/*.text : 0000000180C4B3EE mov rax, cs:globalsvars <- HERE
	.text : 0000000180C4B3F5 mov ecx, [rax + 30h]
	.text : 0000000180C4B3F8 mov[rdi + 1414h], ecx
	.text : 0000000180C4B3FE jmp loc_180C4CDDC
	.text : 0000000180C4B403;
	.text : 0000000180C4B403
	.text : 0000000180C4B403 loc_180C4B403 :;
	CODE XREF : sub_180C4AB70 + 831↑j
	.text : 0000000180C4B403 mov rdx, rbx
	.text : 0000000180C4B406 lea rcx, aCsRoundStartBe; "cs_round_start_beep"
	*/

	if (Config::SkinChanger::knife_changer.m_enabled || Config::SkinChanger::skin_changer.m_enabled)
	{
		g_skin_changer->should_update = true;
	}

	if (Config::SkinChanger::glove_changer.m_enabled)
	{
		//g_glove_changer->should_update = true;
	}

	if (I::GlobalVars == nullptr)
		I::GlobalVars = *reinterpret_cast<IGlobalVars**>(MEM::ResolveRelativeAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 15 ? ? ? ? 48 89 42")), 0x3, 0x7));
	if (I::game_particles == nullptr)
		I::game_particles = *reinterpret_cast<IGameParticles**>(MEM::ResolveRelativeAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B 0D ? ? ? ? 45 33 C9 45 33 C0 E8 ? ? ? ? F3 0F 10 0D ? ? ? ? 48 8D 4C 24")), 0x3, 0x7));
	if(I::pGameNetWork == nullptr)
		I::pGameNetWork = *reinterpret_cast<IGameNetwork**>(MEM::ResolveRelativeAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B 3D ? ? ? ? FF 15 ? ? ? ? 8B 77 44 8B")), 0x3, 0x7));

	// disable model occlusion
	I::PVS->Set(false);
	//F::OnLevelInit();

	return oLevelInit(pClientModeShared, szNewMap);
}

__int64 CS_FASTCALL H::LevelShutdown(void* pClientModeShared)
{
	const auto oLevelShutdown = hkLevelShutdown.GetOriginal();
	// reset global variables since it got discarded by the game
	I::GlobalVars = nullptr;
	I::game_particles = nullptr;
	I::pGameNetWork = nullptr;

	SDK::LocalController = nullptr;
	SDK::LocalPawn = nullptr;

	WorldVariables::Reset();
	F::OnLevelShutDown();

	return oLevelShutdown(pClientModeShared);
}

void* CS_FASTCALL H::OnAddEntity(void* pRcx, CEntityInstance* pInstance, CBaseHandle uHandle)
{
	const auto oOnAddEntity = hkOnAddEntity.GetOriginal();

	g_Entities->OnAddEntity(pInstance, uHandle);

	return oOnAddEntity(pRcx, pInstance, uHandle);
}
void* CS_FASTCALL H::OnRemoveEntity(void* pRcx, CEntityInstance* pInstance, CBaseHandle uHandle)
{
	const auto oOnRemoveEntity = hkOnRemoveEntity.GetOriginal();

	g_Entities->OnRemoveEntity(pInstance, uHandle);

	return oOnRemoveEntity(pRcx, pInstance, uHandle);
}

void CS_FASTCALL H::OverrideView(void* pClientModeCSNormal, CViewSetup* pSetup)
{
	const auto oOverrideView = hkOverrideView.GetOriginal();
	if (!I::Engine->IsConnected() || !I::Engine->IsInGame())
		return hkOverrideView.GetOriginal()(pClientModeCSNormal, pSetup);

	oOverrideView(pClientModeCSNormal, pSetup);
}

void** CS_FASTCALL H::DrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk)
{
	const auto oDrawObject = hkDrawObject.GetOriginal();
	if (!I::Engine->IsConnected() || !I::Engine->IsInGame())
		return oDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);

	if (SDK::LocalController == nullptr || SDK::LocalPawn == nullptr)
		return oDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);

	if (!F::OnDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk))
		oDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);
}

void* H::IsRelativeMouseMode(void* pThisptr, bool bActive)
{
	const auto oIsRelativeMouseMode = hkIsRelativeMouseMode.GetOriginal();

	MENU::bMainActive = bActive;

	return oIsRelativeMouseMode(pThisptr, bActive);
}

bool CS_FASTCALL H::CreateMove(CCSGOInput* a1, int slot, bool bActive)
{
	static auto original = hkCreateMove.GetOriginal();

	if (!I::Engine->IsConnected() || !I::Engine->IsInGame())
		return original(a1, slot, bActive);

	bool ret = original(a1, slot, bActive);

	SDK::LocalController = CCSPlayerController::GetLocalPlayerController();
	if (SDK::LocalController == nullptr)
		return ret;

	SDK::LocalPawn = I::GameResourceService->pGameEntitySystem->Get<C_CSPlayerPawn>(SDK::LocalController->GetPawnHandle());
	if (SDK::LocalPawn == nullptr)
		return ret;

	SDK::Cmd = CUserCmd::Get2();
	if (!SDK::Cmd)
		return ret;

	CBaseUserCmdPB* pBaseCmd = SDK::Cmd->cmd.mutable_base();
	if (!pBaseCmd)
		return ret;

	SDK::Input = a1;
	if (!SDK::Input)
		return ret;

	if (g_Entities->m_vecEntities.empty())
		g_Entities->ForceUpdateEntityList();

	if (SDK::LocalPawn->IsAlive())
	{
		GetCL_Bypass()->PreClientCreateMove(SDK::Cmd);

		CNetworkGameClientInfo* NetworkData = I::Engine->get_networked_client_info();

		if (NetworkData && NetworkData->m_pLocalData)
			SDK::InterpolatedEyePos = NetworkData->m_pLocalData->m_vecShootPostion;

		g_Prediction->GetPredictionData()->interpolation = I::NetworkClientService->GetNetworkGameClient()->GetClientTick() * TICK_INTERVAL;
		g_Prediction->GetPredictionData()->delta = I::Prediction->pSplit->m_nCurrentTickcount - I::Prediction->pSplit->m_nServerTickCount;

		g_Prediction->NetUpdatePreStart(SDK::Cmd);

		g_Prediction->SetupData(SDK::Cmd);

		F::OnPreMove(a1, SDK::Cmd, pBaseCmd, SDK::LocalController, SDK::LocalPawn);

		g_Prediction->StartPrediction(SDK::Cmd);
		{
			F::OnMove(a1, SDK::Cmd, pBaseCmd, SDK::LocalController, SDK::LocalPawn);
		}
		g_Prediction->FinishPrediction(SDK::Cmd);

		g_Prediction->OnPostCreateMove();


#if DISABLE_PROTOBUF == 0
		GetCL_Bypass()->PostClientCreateMove(a1, SDK::Cmd);
#endif	

	}

	return ret;
}

bool CS_FASTCALL H::SerializePartialToArray(google::protobuf::Message* pMsg, void* out_buffer, int size)
{
	const auto oSerializePartialToArray = hkSerializePartialToArray.GetOriginal();

#if DISABLE_PROTOBUF == 0
	const google::protobuf::Descriptor* descriptor = pMsg->GetDescriptor();
	const std::string message_name = descriptor->name();

	if (message_name == CS_XOR("CBaseUserCmdPB"))
	{
		GetCL_Bypass()->OnCBaseUserCmdPB(reinterpret_cast<CBaseUserCmdPB*>(pMsg));
	}

#endif
	return oSerializePartialToArray(pMsg, out_buffer, size);
}

bool CS_FASTCALL H::AntiTamper(void* Src, int a2, __int64 a3, int a4)
{
	return false;
}

void* CS_FASTCALL H::AntiTamperReport(void* Src, void* a2, void* a3, unsigned int a4)
{
	return NULL;
}

void CS_FASTCALL H::FirstpersonLegsPrepass(void* a1, void* a2, void* a3, void* a4, void* a5)
{
	const auto oFirstpersonLegsPrepass = hkFirstpersonLegsPrepass.GetOriginal();

	if (Config::Misc::bRemoveLegs)
		return;

	oFirstpersonLegsPrepass(a1, a2, a3, a4, a5);
}

void* CS_FASTCALL H::SmokeVoxelDraw(void* a1, void* a2, int a3, int a4, void* a5, void* a6)
{
	const auto oSmokeVoxelDraw = hkSmokeVoxelDraw.GetOriginal();

	if (Config::Misc::bRemoveSmoke)
		return NULL;

	return oSmokeVoxelDraw(a1, a2, a3, a4, a5, a6);
}

void CS_FASTCALL H::FlashbangOverlay(void* a1, int a2, __int64* a3, __int64 a4, __m128* a5)
{
	const auto oFlashbangOverlay = hkFlashbangOverlay.GetOriginal();

	if (Config::Misc::bRemoveFlash)
		return;

	oFlashbangOverlay(a1, a2, a3, a4, a5);
}

void CS_FASTCALL H::TeamIntro(void* a1, void* a2, char* a3)
{
	const auto oTeamIntro = hkTeamIntro.GetOriginal();

	if (Config::Misc::bRemoveTeamIntro)
		return;

	oTeamIntro(a1, a2, a3);
}

void* CS_FASTCALL H::EmitSoundByHandle(void* a1, void* a2, void* a3, unsigned int a4, const char** a5)
{
	const auto oEmitSoundByHandle = hkEmitSound.GetOriginal();

	if (g_Prediction->bInPrediction)
		return NULL;

	return oEmitSoundByHandle(a1, a2, a3, a4, a5);
}

void CS_FASTCALL H::DrawArrayLight(CLightBinnerGpu* pLightBinnerGPU, CAggregateSceneObject* pAggregateSceneObject, CSceneObjectInfo* a3)
{
	const auto oDrawArrayLight = hkDrawArrayLight.GetOriginal();

	if (Config::Visuals::bChangeLightColor)
	{
		if (WorldVariables::LightColor.IsZero())
		{
			WorldVariables::LightColor = pAggregateSceneObject->m_cLightColor;
		}

		Vector_t LColor;
		LColor.x = (Config::Visuals::cLightColor[0]) * (Config::Visuals::cLightColor[3]);
		LColor.y = (Config::Visuals::cLightColor[1]) * (Config::Visuals::cLightColor[3]);
		LColor.z = (Config::Visuals::cLightColor[2]) * (Config::Visuals::cLightColor[3]);

		pAggregateSceneObject->m_cLightColor = LColor;
	}
	else
	{
		if(!WorldVariables::LightColor.IsZero() && WorldVariables::CheckVectors(pAggregateSceneObject->m_cLightColor, WorldVariables::LightColor))
		{
			pAggregateSceneObject->m_cLightColor = WorldVariables::LightColor;
		}
	}

	if (Config::Visuals::bChangeShadowDir)
	{
		if (WorldVariables::ShadowDir.IsZero())
		{
			WorldVariables::ShadowDir = a3->m_pScene->m_pSceneLightObject->m_vDirectionNormalized;
		}

		Vector_t ShadowDir =
		{
			Config::Visuals::fShadowPitch,
			Config::Visuals::fShadowYaw,
			Config::Visuals::fShadowRoll
		};
		ShadowDir.NormalizeInPlace();

		if (CSceneLightObject* pLightObject = a3->m_pScene->m_pSceneLightObject)
		{
			if (WorldVariables::ShadowDir.IsZero())
			{
				WorldVariables::ShadowDir = pLightObject->m_vDirectionNormalized;
			}

			pLightObject->m_vDirectionNormalized = ShadowDir;
		}
	}
	else
	{
		if (!WorldVariables::ShadowDir.IsZero() && WorldVariables::CheckVectors(a3->m_pScene->m_pSceneLightObject->m_vDirectionNormalized, WorldVariables::ShadowDir))
		{
			a3->m_pScene->m_pSceneLightObject->m_vDirectionNormalized = WorldVariables::ShadowDir;
		}
	}

	return oDrawArrayLight(pLightBinnerGPU, pAggregateSceneObject, a3);
}

void* CS_FASTCALL H::PanoramaEvent(void* rcx, const char* szEventName, void* a3, float a4)
{
	const auto oPanoramaEvent = hkPanoramaEvent.GetOriginal();

	if (Config::Misc::bAutoAccept)
	{
		if (FNV1A::Hash(szEventName) == FNV1A::Hash("popup_accept_match_found"))
		{
			SDK::LocalPawn->SetPlayerReady(nullptr, "popup_accept_match_confirmed");
		}
	}

	return oPanoramaEvent(rcx, szEventName, a3, a4);
}
//https://www.unknowncheats.me/forum/counter-strike-2-a/754206-custom-paintkit-colors.html
void* CS_FASTCALL H::BuildMaterial(void* rcx, void* Weapon, void* Vector)
{
	const auto oBuildMaterial = hkBuildMaterial.GetOriginal();
#ifdef SKINS
	int index_entity = *reinterpret_cast<int*>((uintptr_t)Vector + 0x4);
	if (index_entity != INVALID_EHANDLE_INDEX)
		g_changer->on_build_material_hook(Vector, *reinterpret_cast<C_EconItemView**>((uintptr_t)Vector - 0xB8));
#endif
	return oBuildMaterial(rcx, Weapon, Vector);
}

void* CS_FASTCALL H::DrawGlow(CGlowProperty* pGlow)
{
	const auto oDrawGlow = hkDrawGlow.GetOriginal();

	if(!Config::Visuals::bGlow)
	{
		pGlow->m_bGlowing() = false;
		return oDrawGlow(pGlow);
	}

	if (!pGlow || !pGlow->m_pOwner || !pGlow->m_pOwner->IsPlayer() || !SDK::LocalPawn || pGlow->m_pOwner == SDK::LocalPawn)
		return oDrawGlow(pGlow);

	if (!pGlow->m_pOwner->IsAlive() || !SDK::LocalPawn->IsOtherEnemy(pGlow->m_pOwner))
		return oDrawGlow(pGlow);

	auto PlayerColor =
		Color_B(static_cast<std::uint8_t>(Config::Visuals::cGlowColor[0] * 255.f),
			static_cast<std::uint8_t>(Config::Visuals::cGlowColor[1] * 255.f),
			static_cast<std::uint8_t>(Config::Visuals::cGlowColor[2] * 255.f),
			static_cast<std::uint8_t>(Config::Visuals::cGlowColor[3] * 255.f));

	pGlow->m_glowColorOverride() = PlayerColor;
	pGlow->m_bGlowing() = true;
	pGlow->m_bFlashing() = false;

	return oDrawGlow(pGlow);
}

//https://www.unknowncheats.me/forum/4617011-post19.html
bool CS_FASTCALL H::WantReticleShown(C_CSWeaponBase* weapon)
{
	const auto oWantReticleShown = hkWantReticleShown.GetOriginal();

	if(Config::Misc::bEnableForceCrosshair && SDK::LocalPawn->IsAlive() && !SDK::LocalPawn->IsScoped())
	{
		return true;
	}
	
	return oWantReticleShown(weapon);
}

//void CS_FASTCALL H::IsLatchedPermissible(void* entity, unsigned int rdx)
//{
//	const auto oIsLatchedPermissible = hkIsLatchedPermissible.GetOriginal();
//
//	CCSPlayerController* p_entity = reinterpret_cast<CCSPlayerController*>(entity);
//	if (SDK::LocalController && p_entity)
//	{
//		C_CSPlayerPawn* pPawn = I::GameResourceService->pGameEntitySystem->Get<C_CSPlayerPawn>(p_entity->GetPawnHandle());
//
//		if(pPawn->IsPlayer() && pPawn->IsAlive() && pPawn == SDK::LocalPawn)
//			return;
//	}
//
//
//	return oIsLatchedPermissible(entity, rdx);
//}	

//https://yougame.biz/threads/361387/
void CS_FASTCALL H::DrawAggregateSceneObject(void* a1, void* a2, CAggregateObjectArray* a3)
{
	static auto oDrawAggregateSceneObject = hkDrawAggregateSceneObject.GetOriginal();
	oDrawAggregateSceneObject(a1, a2, a3);

	if (SDK::pSceneSkybox) {
		if (Config::Visuals::bSkyBoxColor) {
			if (WorldVariables::SkyColor.IsZero())
			{
				WorldVariables::SkyColor = SDK::pSceneSkybox->SkyBoxColor;
			}

			Vector_t skybox_color;
			skybox_color.x = Config::Visuals::cSkyBoxColor[0];
			skybox_color.y = Config::Visuals::cSkyBoxColor[1];
			skybox_color.z = Config::Visuals::cSkyBoxColor[2];

			SDK::pSceneSkybox->SkyBoxColor = skybox_color;
		}
		else {
			if (!WorldVariables::SkyColor.IsZero() && WorldVariables::CheckVectors(SDK::pSceneSkybox->SkyBoxColor, WorldVariables::SkyColor))
			{
				SDK::pSceneSkybox->SkyBoxColor = WorldVariables::SkyColor;
			}
		}
	}

	if (!Config::Visuals::bWorldColor || !a3->data || !I::SceneSystem || !I::SceneSystem->light_data_queue || !I::SceneSystem->light_data_queue->light_data)
		return;

	for (int i = 0; i < a3->data->count; i++)
	{
		int index = (a3->data->index + i) << 5;

		Color_B world_color;
		world_color.r = Config::Visuals::cWorldColor[0] * 255.f;
		world_color.g = Config::Visuals::cWorldColor[1] * 255.f;
		world_color.b = Config::Visuals::cWorldColor[2] * 255.f;
		world_color.a = Config::Visuals::cWorldColor[3] * 255.f;

		*reinterpret_cast<Color_B*>(reinterpret_cast<uintptr_t>(I::SceneSystem->light_data_queue->light_data) + index) = world_color;
	}
}

//Kinda PropColor
void CS_FASTCALL H::DrawAggeregateObject(void* rcx, void* rdx, CDrawMesh* pRenderList, int nNumRenderablesToDraw, void* pView, void* pLayer, void* a7)
{
	const auto oDrawAggeregateObject = hkDrawAggeregateObject.GetOriginal();

	if(Config::Visuals::bWorldColor && I::Engine->IsInGame() && I::Engine->IsConnected())
	{ 
		for (int i = 0; i < nNumRenderablesToDraw; i++)
		{
			const char* material_name =  pRenderList[i].m_pMaterial->GetName();

			//if (!stricmp(material_name, "sprays") ||
			//	!stricmp(material_name, "stickers") ||
			//	!stricmp(material_name, "patches") ||
			//	!stricmp(material_name, "glass") ||
			//	!stricmp(material_name, "blood") ||
			//	!stricmp(material_name, "materials/models/weapons") ||
			//	!stricmp(material_name, "weapons/models") ||
			//	!stricmp(material_name, "characters/models") ||
			//	!stricmp(material_name, "bombsite_") ||
			//	!stricmp(material_name, "compmat_") ||
			//	!stricmp(material_name, "ignorez"))
			//	continue;

			/*if(Config::Visuals::bSkyWolrdColor && !stricmp(material_name, "sun"))
			{
				Color_B sun_color;
				sun_color.r = Config::Visuals::cSunColor[0] * 255.f;
				sun_color.g = Config::Visuals::cSunColor[1] * 255.f;
				sun_color.b = Config::Visuals::cSunColor[2] * 255.f;
				sun_color.a = Config::Visuals::cSunColor[3] * 255.f;
				pRenderList[i].m_color = sun_color;
			}
			else if (Config::Visuals::bSkyWolrdColor && !stricmp(material_name, "cloud"))
			{
				Color_B clouds_color;
				clouds_color.r = Config::Visuals::cCloudsColor[0] * 255.f;
				clouds_color.g = Config::Visuals::cCloudsColor[1] * 255.f;
				clouds_color.b = Config::Visuals::cCloudsColor[2] * 255.f;
				clouds_color.a = Config::Visuals::cCloudsColor[3] * 255.f;
				pRenderList[i].m_color = clouds_color;
			}
			else*/
			{
				Color_B world_color;
				world_color.r = Config::Visuals::cWorldColor[0] * 255.f;
				world_color.g = Config::Visuals::cWorldColor[1] * 255.f;
				world_color.b = Config::Visuals::cWorldColor[2] * 255.f;
				world_color.a = Config::Visuals::cWorldColor[3] * 255.f;
				pRenderList[i].m_color = world_color;
			}
		}
	}

	return oDrawAggeregateObject(rcx, rdx, pRenderList, nNumRenderablesToDraw, pView, pLayer, a7);
}

void CS_FASTCALL H::SkyboxDrawArray(void* rcx, void* rdx, void* pSceneData, int iDataCount, int a5, void* a6, void* a7)
{
	const auto oSkyboxDrawArray = hkSkyboxDrawArray.GetOriginal();

	if (!I::Engine->IsInGame() || !I::Engine->IsConnected() || !SDK::LocalPawn || !pSceneData)
		return oSkyboxDrawArray(rcx, rdx, pSceneData, iDataCount, a5, a6, a7);

	SDK::pSceneSkybox = *(CSceneSkyBoxObject**)((uintptr_t)pSceneData + 0x18);

	oSkyboxDrawArray(rcx, rdx, pSceneData, iDataCount, a5, a6, a7);
}
