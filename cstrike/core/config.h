#pragma once

#include <vector>
#include <string>

#include "../common.h"
#include "../features/aimbot/aim.h"

namespace Config
{
	bool Create_Directory();
	void Update_Configs();
	void Create_File(const std::string_view name);
	void Delete_File(const std::size_t index);
	void Save(const std::size_t index);
	void Load(const std::size_t index);

	inline std::string path = CS_XOR("C:/murky/");
	inline std::string temp = path; // temp path for deleting cfgs

	namespace Aimbot
	{
		inline bool bLegitbot = false;
		inline unsigned int kLegitbot = 0x01; // VK_MOUSE1
		inline bool Input = true;
		inline bool bVisibilityCheck = true;
		inline bool bNonSticky = true;
		inline int iWeaponSelection = 0;
		inline std::map<short, F::LEGITBOT::aimbot_settings> Settings;
	}

	namespace Visuals
	{
		inline bool bVisuals = false;
		inline float cEspColor[4] = { 1.f, 1.f, 1.f, 1.f };

		inline bool bBoxEsp = false;
		inline int	iBoxEspType = 0; // 0 - default, 1 - corners, 2 - filled
		inline float cBoxEspColorSecondary[4] = { 0.f, 0.f, 0.f, 0.2f };
		inline float flCornerLengthEsp = 5.f;

		inline bool bNameEsp = false;
		inline bool bWeaponEsp = false;
		inline bool bHealthEsp = false;

		inline bool bHealthBar = false;
		inline int	iHealthBarColorType = 1; // 0 - static, 1 - health based
		inline float cHealthBarColor[4] = { 1.f, 1.f, 1.f, 1.f };

		inline bool bArmorBar = false;

		inline bool bDroppedEsp = false;
		inline float cDroppedColor[4] = { 1.f, 1.f, 1.f, 1.f };
		inline bool bDroppedBox = false;
		inline int	iDroppedBoxType = 0;
		inline float cDroppedColorSecondary[4] = { 0.f, 0.f, 0.f, 0.2f };
		inline float flCornerLengthDropped = 5.f;
		inline bool bDroppedName = false;
		inline float flDroppedDistance = 3000.f;

		inline bool bScreen = false;
		inline bool bSpectatorList = false;
		inline bool bOnlyLocal = false;
		inline int iSpectatorListPos = 320;

		inline bool bIndicators = true;

		inline bool bVelocity = true;
		inline int iVelocityPos = 130;
		inline bool bVelocityShowPre = true;
		inline bool bVelocityCustomColor = false;
		inline float cVelocityColor[4] = { 1.f, 1.f, 1.f, 0.f };
		inline float cVelocityColorSecondary[4] = { 1.f, 1.f, 1.f, 1.f };

		inline bool bBinds = true;
		inline int iBindsPos = 60;
		inline bool bBindShow[6] = { false, false, false, false, false, false };
		inline float cBindsColor[4] = { 1.f, 1.f, 1.f, 1.f };
		inline float cBindsColorSecondary[4] = { 0.11765f, 1.00000f, 0.42745f, 1.f };

		inline bool bWorldParticle = false;
		inline int iWorldParticle = 0;
		inline float fWorldParticleDensity = 80.f;
		inline float fWorldParticleScale = 100.f;

		inline bool bChangeShadowDir = false;
		inline float fShadowPitch = 0.f;
		inline float fShadowYaw = 0.f;
		inline float fShadowRoll = 0.f;

		inline bool bChangeLightColor = false;
		inline float cLightColor[4] = { 1.f, 1.f, 1.f, 1.f };

		inline bool bSkeletonEsp = false;

		inline bool bGlow = false;
		inline float cGlowColor[4] = { 1.f, 1.f, 1.f, 1.f };

		inline bool bWorldColor = true;
		inline float cWorldColor[4] = { 1.f, 1.f, 1.f, 1.f };

		inline bool bSkyBoxChanger = true;
		inline int iSkyBoxSelected = 0;

		inline bool bSkyBoxColor = true;
		inline float cSkyBoxColor[3] = { 1.f, 1.f, 1.f };

		inline bool bFogChanger = true;

		inline float fStartDistance = 0.f;
		inline float fEndDistance = 400.f;
		inline float fFogStrength = 1.f;
		inline float fFogFalloffExponent = 1.f;

		inline float cFogColor[4] = { 1.f, 1.f, 1.f, 1.f };
	}

	namespace Chams
	{
		inline bool bChams = false;
		inline int iChamsMaterial = 0;
		inline bool bInvisChams = false;
		inline float cChams[4] = { 1.f, 1.f, 1.f, 1.f };
		inline float cInvisChams[4] = { 1.f, 1.f, 1.f, 1.f };
	}

	namespace Misc
	{
		inline bool bAntiUntrusted = false;
		inline bool bWatermark = true;

		inline bool bRemoveLegs = false;
		inline bool bRemoveSmoke = true;
		inline bool bRemoveFlash = false;
		inline bool bRemoveTeamIntro = false;

		inline bool bHitMarkerSound = false;
		inline int iHitmarkerSoundType = 0;

		inline bool bEnableForceCrosshair = true;

		inline bool bMouseFix = false;

		inline bool bChangeRegion = false;
		inline int iCustomRegion = 0;

		inline bool bAutoAccept = false;
	}

	namespace Movement
	{
		inline bool bAutoBhop = true;
		inline bool bAutoStrafe = false;
		inline bool bEdgeJump = true;

		inline unsigned int kEdgeJump = 0x12; // VK_MENU

		inline bool bJumpBug = true;
		inline unsigned int kJumpBug = 0x43;

		inline bool bLongJump = false;
		inline bool bEdgeJumpLadder = true;

		inline bool bMiniJump = true;
		inline unsigned int kMiniJump = 0x04;

		inline bool bEdgeBug = true;
		inline unsigned int kEdgeBug = 0x51;
		inline bool bDetectEdgeBugOnlyVelocity = true;
		inline int iEdgeBugTicks = 128;
		inline bool ExtendedEdgeBugPaths = true;
		inline bool bFakeSilent = false;
		inline int EdgeBugPaths = 3;
		inline float EdgeBugAngle = 90.f;
		inline float cEdgeBugPathColor[3] = { 1.f, 1.f, 1.f };
		inline bool bDrawEdgebugPaths = true;
		inline bool bLockCameraEdgeBug = false;

		inline bool bFireMan = true;
		inline unsigned int kFireManKey = 0x46;
		inline bool bFireManManualJump = false;

		inline bool bPixelSurf = true;
		inline unsigned int kPixelSurf = 0x46;
		inline int iPixelSurfTicks = 8;
	}

	namespace Menu
	{
		inline unsigned int kMenuKey = 0x2D; // VK_INSERT
		inline unsigned int kPanicKey = 0x23; // VK_END
	}

	namespace SkinChanger
	{
		inline bool bSkinChanger = false;

		struct knife_changer_t
		{
			bool m_enabled = false;
			int m_knife = 0;
			int m_paint_kit = 0;
			float m_wear = 0.0001f;
			int m_seed = 0;
			char m_custom_name[161] = {};
			bool m_custom_color = false;
			float m_color1[3];
			float m_color2[3];
			float m_color3[3];
			float m_color4[3];

		} inline knife_changer;

		struct glove_changer_t {
			bool m_enabled = false;
			int m_glove = 0;
			int m_paint_kit = 0;
			float m_wear = 0.0001f;
			int m_seed = 0;
			bool m_custom_color = false;
			float m_color1[3];
			float m_color2[3];
			float m_color3[3];
			float m_color4[3];
		} inline glove_changer;

		struct agent_changer_t
		{
			bool m_enabled = false;
			int m_agent = 0;
		} inline agent_changer;

		struct skin_changer_t
		{
			bool m_enabled = false;
			int m_selected_weapon = 0;

			struct weapon_skin_t {
				int paint_kit = 0;
				float wear = 0.0001f;
				int seed = 0;
				char custom_name[161] = {};
				bool m_custom_color = false;
				float m_color1[3];
				float m_color2[3];
				float m_color3[3];
				float m_color4[3];
			};

			weapon_skin_t weapon_skins[100];

			static int get_config_index(uint16_t def_index)
			{
				if (def_index >= 1 && def_index <= 70)
					return def_index;
				return 0;
			}
		} inline skin_changer;

		struct custom_model_t {
			bool m_enabled = false;
			bool m_should_update = false;
			std::string m_model_path = CS_XOR("agents/models/tm_phoenix/tm_phoenix.vmdl");
		} inline custom_model;
		
	}

	inline std::vector<std::string> configs;
}
