#include "features.h"

// used: draw callbacks
#include "../utilities/draw.h"

// used: cheat variables
#include "../core/config.h"
// used: menu
#include "../core/menu.h"

// used: features callbacks
#include "visuals/visuals.h"
#include "misc/misc.h"
#include "movement/movement.h"
#include "aimbot/aim.h"
#include "skinchanger/shared/shared.h"

// used: interfaces
#include "../core/interfaces.h"
#include "../sdk/interfaces/iengineclient.h"
#include "../sdk/interfaces/cgameentitysystem.h"
#include "../sdk/datatypes/usercmd.h"
#include "../sdk/entity.h"

using namespace F;

bool F::Setup()
{
	return VISUALS::Setup();
}

void F::Destroy()
{
	VISUALS::Destroy();
}

void F::OnPresent()
{
	if (!D::bInitialized)
		return;

	D::NewFrame();
	{
		// screen x y
		D::Width = ImGui::GetIO().DisplaySize.x;
		D::Height = ImGui::GetIO().DisplaySize.y;

		// main window
		ImGui::PushFont(FONT::pMenu);
		MENU::RenderMainWindow();
		ImGui::PopFont();

		// esp and other stuff
		::Render.RenderPresent(ImGui::GetBackgroundDrawList());
	}

	static bool should_update = true;

	if ((D::Width == 0.f || D::Height == 0.f || should_update) && I::RenderTargetView)
	{
		D::Width = ImGui::GetIO().DisplaySize.x;
		D::Height = ImGui::GetIO().DisplaySize.y;
		should_update = false;
	}
	else if (I::RenderTargetView == nullptr)
	{
		should_update = true;
	}

	D::Render();
}

void F::OnClientOutput()
{
	VISUALS::OnClientOutput();
}

void F::OnPreMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn)
{
	MOVEMENT::OnPreMove(Input, pCmd, pBaseCmd);
}

void F::OnMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd, CCSPlayerController* pLocalController, C_CSPlayerPawn* pLocalPawn)
{
	MOVEMENT::OnMove(Input, pCmd, pBaseCmd);
	LEGITBOT::OnMove(Input, pCmd, pBaseCmd, pLocalController, pLocalPawn);
}

bool F::OnDrawObject(void* pAnimatableSceneObjectDesc, void* pDx11, CMeshData* arrMeshDraw, int nDataCount, void* pSceneView, void* pSceneLayer, void* pUnk)
{
	return VISUALS::OnDrawObject(pAnimatableSceneObjectDesc, pDx11, arrMeshDraw, nDataCount, pSceneView, pSceneLayer, pUnk);
}

void F::OnFrameStage(int nFrameStage)
{
	VISUALS::OnFrameStage(nFrameStage);

#ifdef SKINS
	g_changer->run(nFrameStage);
#endif
}

void F::OnGameFireEvent(void* Event, const uint32_t& EventHash)
{
	MISC::HitSound(Event, EventHash);

#ifdef SKINS
	g_skin_changer->KillFeedIcon(Event, EventHash);
#endif
}

void F::OnLevelInit()
{
	VISUALS::OnLevelInit();
}

void F::OnLevelShutDown()
{
	VISUALS::OnLevelShutDown();
}

