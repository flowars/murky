#include <filesystem>
#include <fstream>
#include <string.h>

#include "../dependencies/json/json.hpp"

#include "Config.h"

template <typename T>
static void Read(const nlohmann::json& src, T& dest)
{
	if (src.is_null())
		return;

	dest = src.get<T>();
}

template <typename T>
static T Read(const nlohmann::json& src)
{
	if (src.is_null())
		return T{};

	return src.get<T>();
}

template <size_t N>
static void Read(const nlohmann::json& src, char(&dest)[N])
{
	if (src.is_null() || !src.is_string()) {
		dest[0] = '\0';
		return;
	}

	std::string str = src.get<std::string>();

	strcpy_s(dest, str.c_str());
}

template <typename T>
static void Write(nlohmann::json& dest, const T& src)
{
	dest = src;
}

static void WriteChars(nlohmann::json& dest, std::string pointer)
{
	dest = pointer;
}

namespace Config
{
	bool Create_Directory()
	{
		if (!std::filesystem::exists(path))
			 return std::filesystem::create_directory(path);
		else {
			Update_Configs();
			return true;
		}
	}

	void Update_Configs()
	{
		configs.clear();

		for (const auto& entry : std::filesystem::directory_iterator{ path })
		{
			if (!entry.is_regular_file() || entry.path().extension() != (CS_XOR(".json")))
				continue;

			const auto& file_name = entry.path().stem().string();
			configs.emplace_back(file_name);
		}
	}

	void Create_File(const std::string_view name)
	{
		if (name.empty() || name.find_first_not_of(' ') == std::string_view::npos)
			return;
		if (std::find(configs.cbegin(), configs.cend(), name) != configs.cend())
			return;

		configs.emplace_back(name);
		Save(configs.size() - 1);
	}

	void Delete_File(const std::size_t index)
	{
		if (configs.size() <= index)
			return;

		temp.append(configs.at(index));
		temp.append(CS_XOR(".json"));

		std::filesystem::remove(path);

		temp.erase(path.size() - configs.at(index).size() - 5);

		configs.erase(configs.cbegin() + index);
		configs.shrink_to_fit();
		Update_Configs;
	}

	void Save(const std::size_t index)
	{
		nlohmann::json json;

		const char* group_names[] = { CS_XOR("pistol"), CS_XOR("rifle"), CS_XOR("sniper"), CS_XOR("shotgun"), CS_XOR("mg"), CS_XOR("smg") };

		// AIMBOT
		Write(json[CS_XOR("Aimbot")][CS_XOR("bLegitbot")], Aimbot::bLegitbot);
		Write(json[CS_XOR("Aimbot")][CS_XOR("kLegitbot")], Aimbot::kLegitbot);
		Write(json[CS_XOR("Aimbot")][CS_XOR("Input")], Aimbot::Input);
		Write(json[CS_XOR("Aimbot")][CS_XOR("iWeaponSelection")], Aimbot::iWeaponSelection);
		Write(json[CS_XOR("Aimbot")][CS_XOR("bVisibilityCheck")], Aimbot::bVisibilityCheck);
		Write(json[CS_XOR("Aimbot")][CS_XOR("bNonSticky")], Aimbot::bNonSticky);

		for (int i = 0; i < 6; i++)
		{
			auto settings = &Config::Aimbot::Settings[i];

			Write(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("fov")], settings->fov);
			Write(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("silent")], settings->silent);
			Write(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("smooth")], settings->smooth);
			for (int a = 0; a < 4; a++)
				Write(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("hitboxes")][std::to_string(a)], settings->hitboxes[a]);
			Write(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("rcs")], settings->rcs);
			Write(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("rcs_p")], settings->rcs_p);
		}

		// PLAYER ESP
		Write(json[CS_XOR("Visuals")][CS_XOR("bVisuals")], Visuals::bVisuals);
		Write(json[CS_XOR("Visuals")][CS_XOR("bBoxEsp")], Visuals::bBoxEsp);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cEspColor")][std::to_string(i)], Visuals::cEspColor[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cBoxEspColorSecondary")][std::to_string(i)], Visuals::cBoxEspColorSecondary[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("iBoxEspType")], Visuals::iBoxEspType);
		Write(json[CS_XOR("Visuals")][CS_XOR("flCornerLengthEsp")], Visuals::flCornerLengthEsp);
		Write(json[CS_XOR("Visuals")][CS_XOR("bNameEsp")], Visuals::bNameEsp);
		Write(json[CS_XOR("Visuals")][CS_XOR("bWeaponEsp")], Visuals::bWeaponEsp);
		Write(json[CS_XOR("Visuals")][CS_XOR("bHealthEsp")], Visuals::bHealthEsp);
		Write(json[CS_XOR("Visuals")][CS_XOR("bHealthBar")], Visuals::bHealthBar);
		Write(json[CS_XOR("Visuals")][CS_XOR("iHealthBarColorType")], Visuals::iHealthBarColorType);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cHealthBarColor")][std::to_string(i)], Visuals::cHealthBarColor[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("bArmorBar")], Visuals::bArmorBar);
		Write(json[CS_XOR("Visuals")][CS_XOR("bSkeletonEsp")], Visuals::bSkeletonEsp);

		// GLOW ESP
		Write(json[CS_XOR("Visuals")][CS_XOR("bGlow")], Visuals::bGlow);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cGlowColor")][std::to_string(i)], Visuals::cGlowColor[i]);

		// DROPPED WEAPON ESP
		Write(json[CS_XOR("Visuals")][CS_XOR("bDroppedEsp")], Visuals::bDroppedEsp);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cDroppedColor")][std::to_string(i)], Visuals::cDroppedColor[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("bDroppedBox")], Visuals::bDroppedBox);
		Write(json[CS_XOR("Visuals")][CS_XOR("iDroppedBoxType")], Visuals::iDroppedBoxType);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cDroppedColorSecondary")][std::to_string(i)], Visuals::cDroppedColorSecondary[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("flCornerLengthDropped")], Visuals::flCornerLengthDropped);
		Write(json[CS_XOR("Visuals")][CS_XOR("bDroppedName")], Visuals::bDroppedName);
		Write(json[CS_XOR("Visuals")][CS_XOR("flDroppedDistance")], Visuals::flDroppedDistance);

		// INDICATORS
		Write(json[CS_XOR("Visuals")][CS_XOR("bIndicators")], Visuals::bIndicators);

		Write(json[CS_XOR("Visuals")][CS_XOR("bVelocity")], Visuals::bVelocity);
		Write(json[CS_XOR("Visuals")][CS_XOR("iVelocityPos")], Visuals::iVelocityPos);
		Write(json[CS_XOR("Visuals")][CS_XOR("bVelocityCustomColor")], Visuals::bVelocityCustomColor);
		Write(json[CS_XOR("Visuals")][CS_XOR("bVelocityShowPre")], Visuals::bVelocityShowPre);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cVelocityColor")][std::to_string(i)], Visuals::cVelocityColor[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cVelocityColorSecondary")][std::to_string(i)], Visuals::cVelocityColorSecondary[i]);

		Write(json[CS_XOR("Visuals")][CS_XOR("bBinds")], Visuals::bBinds);
		Write(json[CS_XOR("Visuals")][CS_XOR("iBindsPos")], Visuals::iBindsPos);
		for (int i = 0; i < 6; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("bBindShow")][std::to_string(i)], Visuals::bBindShow[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cBindsColor")][std::to_string(i)], Visuals::cBindsColor[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cBindsColorSecondary")][std::to_string(i)], Visuals::cBindsColorSecondary[i]);

		// SCREEN
		Write(json[CS_XOR("Visuals")][CS_XOR("bScreen")], Visuals::bScreen);
		Write(json[CS_XOR("Visuals")][CS_XOR("bSpectatorList")], Visuals::bSpectatorList);
		Write(json[CS_XOR("Visuals")][CS_XOR("bOnlyLocal")], Visuals::bOnlyLocal);
		Write(json[CS_XOR("Visuals")][CS_XOR("iSpectatorListPos")], Visuals::iSpectatorListPos);

		// CHARMS
		Write(json[CS_XOR("Chams")][CS_XOR("bChams")], Chams::bChams);
		Write(json[CS_XOR("Chams")][CS_XOR("iChamsMaterial")], Chams::iChamsMaterial);
		Write(json[CS_XOR("Chams")][CS_XOR("bInvisChams")], Chams::bInvisChams);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Chams")][CS_XOR("cChams")][std::to_string(i)], Chams::cChams[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Chams")][CS_XOR("cInvisChams")][std::to_string(i)], Chams::cInvisChams[i]);

		// MISC
		Write(json[CS_XOR("Misc")][CS_XOR("bAntiUntrusted")], Misc::bAntiUntrusted);
		Write(json[CS_XOR("Misc")][CS_XOR("bWatermark")], Misc::bWatermark);
		Write(json[CS_XOR("Misc")][CS_XOR("bRemoveLegs")], Misc::bRemoveLegs);
		Write(json[CS_XOR("Misc")][CS_XOR("bRemoveSmoke")], Misc::bRemoveSmoke);
		Write(json[CS_XOR("Misc")][CS_XOR("bRemoveFlash")], Misc::bRemoveFlash);
		Write(json[CS_XOR("Misc")][CS_XOR("bRemoveTeamIntro")], Misc::bRemoveTeamIntro);
		Write(json[CS_XOR("Misc")][CS_XOR("bEnableForceCrosshair ")], Misc::bEnableForceCrosshair);
		Write(json[CS_XOR("Misc")][CS_XOR("bMouseFix")], Misc::bMouseFix);
		Write(json[CS_XOR("Misc")][CS_XOR("bAutoAccept")], Misc::bAutoAccept);
		Write(json[CS_XOR("Misc")][CS_XOR("bHitMarkerSound")], Misc::bHitMarkerSound);
		Write(json[CS_XOR("Misc")][CS_XOR("iHitmarkerSoundType")], Misc::iHitmarkerSoundType);

		// WEATHER
		Write(json[CS_XOR("Visuals")][CS_XOR("bWorldParticle")], Visuals::bWorldParticle);
		Write(json[CS_XOR("Visuals")][CS_XOR("iWorldParticle")], Visuals::iWorldParticle);
		Write(json[CS_XOR("Visuals")][CS_XOR("fWorldParticleDensity")], Visuals::fWorldParticleDensity);
		Write(json[CS_XOR("Visuals")][CS_XOR("fWorldParticleScale")], Visuals::fWorldParticleScale);

		// WORLD
		Write(json[CS_XOR("Visuals")][CS_XOR("bChangeShadowDir")], Visuals::bChangeShadowDir);
		Write(json[CS_XOR("Visuals")][CS_XOR("fShadowPitch")], Visuals::fShadowPitch);
		Write(json[CS_XOR("Visuals")][CS_XOR("fShadowYaw")], Visuals::fShadowYaw);
		Write(json[CS_XOR("Visuals")][CS_XOR("fShadowRoll")], Visuals::fShadowRoll);
		Write(json[CS_XOR("Visuals")][CS_XOR("bChangeLightColor")], Visuals::bChangeLightColor);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cLightColor")][std::to_string(i)], Visuals::cLightColor[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("bWorldColor")], Visuals::bWorldColor);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cWorldColor")][std::to_string(i)], Visuals::cWorldColor[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("bSkyBoxColor")], Visuals::bSkyBoxColor);
		for (int i = 0; i < 3; i++)
			Write(json[CS_XOR("Visuals")][CS_XOR("cvColor")][std::to_string(i)], Visuals::cSkyBoxColor[i]);
		Write(json[CS_XOR("Visuals")][CS_XOR("iSkyBoxSelected")], Visuals::iSkyBoxSelected);

		// GENERAL (REGION CHANGER)
		Write(json[CS_XOR("Misc")][CS_XOR("bChangeRegion")], Misc::bChangeRegion);
		Write(json[CS_XOR("Misc")][CS_XOR("iCustomRegion")], Misc::iCustomRegion);

		// MOVEMENT
		Write(json[CS_XOR("Movement")][CS_XOR("bAutoBhop")], Movement::bAutoBhop);
		Write(json[CS_XOR("Movement")][CS_XOR("bAutoStrafe")], Movement::bAutoStrafe);
		Write(json[CS_XOR("Movement")][CS_XOR("bEdgeJump")], Movement::bEdgeJump);
		Write(json[CS_XOR("Movement")][CS_XOR("kEdgeJump")], Movement::kEdgeJump);
		Write(json[CS_XOR("Movement")][CS_XOR("bJumpBug")], Movement::bJumpBug);
		Write(json[CS_XOR("Movement")][CS_XOR("kJumpBug")], Movement::kJumpBug);
		Write(json[CS_XOR("Movement")][CS_XOR("bLongJump")], Movement::bLongJump);
		Write(json[CS_XOR("Movement")][CS_XOR("bMiniJump")], Movement::bMiniJump);
		Write(json[CS_XOR("Movement")][CS_XOR("kMiniJump")], Movement::kMiniJump);
		Write(json[CS_XOR("Movement")][CS_XOR("bEdgeBug")], Movement::bEdgeBug);
		Write(json[CS_XOR("Movement")][CS_XOR("kEdgeBug")], Movement::kEdgeBug);
		Write(json[CS_XOR("Movement")][CS_XOR("iEdgeBugTicks")], Movement::iEdgeBugTicks);
		Write(json[CS_XOR("Movement")][CS_XOR("bDetectEdgeBugOnlyVelocity")], Movement::bDetectEdgeBugOnlyVelocity);
		Write(json[CS_XOR("Movement")][CS_XOR("bLockCameraEdgeBug")], Movement::bLockCameraEdgeBug);
		Write(json[CS_XOR("Movement")][CS_XOR("ExtendedEdgeBugPaths")], Movement::ExtendedEdgeBugPaths);
		//Write(json[("Movement")]["bFakeSilent"], Movement::bFakeSilent);
		Write(json[CS_XOR("Movement")][CS_XOR("EdgeBugPaths")], Movement::EdgeBugPaths);
		Write(json[CS_XOR("Movement")][CS_XOR("EdgeBugAngle")], Movement::EdgeBugAngle);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("Movement")][CS_XOR("cEdgeBugPathColor")][std::to_string(i)], Movement::cEdgeBugPathColor[i]);
		Write(json[CS_XOR("Movement")][CS_XOR("bDrawEdgebugPaths")], Movement::bDrawEdgebugPaths);
		Write(json[CS_XOR("Movement")][CS_XOR("bFireMan")], Movement::bFireMan);
		Write(json[CS_XOR("Movement")][CS_XOR("kFireManKey")], Movement::kFireManKey);
		Write(json[CS_XOR("Movement")][CS_XOR("bFireManManualJump")], Movement::bFireManManualJump);

		// SETTINGS (CHILD GDE CFG SAVE)
		Write(json[CS_XOR("Menu")][CS_XOR("kMenuKey")], Menu::kMenuKey);
		Write(json[CS_XOR("Menu")][CS_XOR("kPanicKey")], Menu::kPanicKey);

		// SKINCHANGER
		Write(json[CS_XOR("Changer")][CS_XOR("bSkinChanger")], SkinChanger::bSkinChanger);

		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_enabled")], SkinChanger::knife_changer.m_enabled);
		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_knife")], SkinChanger::knife_changer.m_knife);
		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_paint_kit")], SkinChanger::knife_changer.m_paint_kit);
		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_wear")], SkinChanger::knife_changer.m_wear);
		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_seed")], SkinChanger::knife_changer.m_seed);
		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_custom_name")], std::string(SkinChanger::knife_changer.m_custom_name));

		Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_custom_color")], SkinChanger::knife_changer.m_custom_color);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_color1")][std::to_string(i)], SkinChanger::knife_changer.m_color1[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_color2")][std::to_string(i)], SkinChanger::knife_changer.m_color2[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("KnifeChanger")][CS_XOR("m_color3")][std::to_string(i)], SkinChanger::knife_changer.m_color3[i]);

		Write(json[CS_XOR("GloveChanger")][CS_XOR("m_enabled")], SkinChanger::glove_changer.m_enabled);
		Write(json[CS_XOR("GloveChanger")][CS_XOR("m_knife")], SkinChanger::glove_changer.m_glove);
		Write(json[CS_XOR("GloveChanger")][CS_XOR("m_paint_kit")], SkinChanger::glove_changer.m_paint_kit);
		Write(json[CS_XOR("GloveChanger")][CS_XOR("m_wear")], SkinChanger::glove_changer.m_wear);
		Write(json[CS_XOR("GloveChanger")][CS_XOR("m_seed")], SkinChanger::glove_changer.m_seed);
		Write(json[CS_XOR("GloveChanger")][CS_XOR("m_custom_color")], SkinChanger::glove_changer.m_custom_color);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("GloveChanger")][CS_XOR("m_color1")][std::to_string(i)], SkinChanger::glove_changer.m_color1[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("GloveChanger")][CS_XOR("m_color2")][std::to_string(i)], SkinChanger::glove_changer.m_color2[i]);
		for (int i = 0; i < 4; i++)
			Write(json[CS_XOR("GloveChanger")][CS_XOR("m_color3")][std::to_string(i)], SkinChanger::glove_changer.m_color3[i]);

		Write(json[CS_XOR("AgentChanger")][CS_XOR("m_enabled")], SkinChanger::agent_changer.m_enabled);
		Write(json[CS_XOR("AgentChanger")][CS_XOR("m_agent")], SkinChanger::agent_changer.m_agent);

		Write(json[CS_XOR("CustomModelChanger")][CS_XOR("m_enabled")], SkinChanger::custom_model.m_enabled);
		Write(json[CS_XOR("CustomModelChanger")][CS_XOR("m_model_path")], std::string(SkinChanger::custom_model.m_model_path));

		Write(json[CS_XOR("SkinChanger")][CS_XOR("m_enabled")], SkinChanger::skin_changer.m_enabled);
		Write(json[CS_XOR("SkinChanger")][CS_XOR("m_selected_weapon")], SkinChanger::skin_changer.m_selected_weapon);

		for (int i = 0; i < 100; i++)
		{
			Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("paint_kit")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].paint_kit);
			Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("wear")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].wear);
			Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("seed")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].seed);
			Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("custom_name")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].custom_name);
			Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_custom_color")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].m_custom_color);

			for (int i_c = 0; i_c < 4; i_c++)
				Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_color1")][std::to_string(i + i_c)], SkinChanger::skin_changer.weapon_skins[i].m_color1[i_c]);
			for (int i_c = 0; i_c < 4; i_c++)
				Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_color2")][std::to_string(i + i_c)], SkinChanger::skin_changer.weapon_skins[i].m_color2[i_c]);
			for (int i_c = 0; i_c < 4; i_c++)
				Write(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_color3")][std::to_string(i + i_c)], SkinChanger::skin_changer.weapon_skins[i].m_color3[i_c]);
		}

		path.append(configs.at(index));

		const bool has_json_in_filename = path.rfind(CS_XOR(".json")) != std::string::npos;
		if (!has_json_in_filename)
		{
			path.append(CS_XOR(".json"));
		}

		if (std::ofstream output_file{ path }; output_file.good())
		{
			output_file << std::setw(4) << json;
		}

		path.erase(path.size() - configs.at(index).size() - (!has_json_in_filename ? 5 : 0));
	}

	void Load(const std::size_t index)
	{
		path.append(configs.at(index));
		path.append((CS_XOR(".json")));

		if (std::ifstream input_file{ path }; input_file.good())
		{
			nlohmann::json json;
			input_file >> json;

			const char* group_names[] = { CS_XOR("pistol"), CS_XOR("rifle"), CS_XOR("sniper"), CS_XOR("shotgun"), CS_XOR("mg"), CS_XOR("smg") };

			// AIMBOT
			Read(json[CS_XOR("Aimbot")][CS_XOR("bLegitbot")], Aimbot::bLegitbot);
			Read(json[CS_XOR("Aimbot")][CS_XOR("kLegitbot")], Aimbot::kLegitbot);
			Read(json[CS_XOR("Aimbot")][CS_XOR("Input")], Aimbot::Input);
			Read(json[CS_XOR("Aimbot")][CS_XOR("iWeaponSelection")], Aimbot::iWeaponSelection);
			Read(json[CS_XOR("Aimbot")][CS_XOR("bVisibilityCheck")], Aimbot::bVisibilityCheck);
			Read(json[CS_XOR("Aimbot")][CS_XOR("bNonSticky")], Aimbot::bNonSticky);

			for (int i = 0; i < 6; i++)
			{
				auto settings = &Config::Aimbot::Settings[i];

				Read(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("fov")], settings->fov);
				Read(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("silent")], settings->silent);
				Read(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("smooth")], settings->smooth);
				for (int a = 0; a < 4; a++)
					Read(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("hitboxes")][std::to_string(a)], settings->hitboxes[a]);
				Read(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("rcs")], settings->rcs);
				Read(json[CS_XOR("LegitBot")][(group_names[i])][CS_XOR("rcs_p")], settings->rcs_p);
			}

			// PLAYER ESP
			Read(json[CS_XOR("Visuals")][CS_XOR("bVisuals")], Visuals::bVisuals);
			Read(json[CS_XOR("Visuals")][CS_XOR("bBoxEsp")], Visuals::bBoxEsp);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cEspColor")][std::to_string(i)], Visuals::cEspColor[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cBoxEspColorSecondary")][std::to_string(i)], Visuals::cBoxEspColorSecondary[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("iBoxEspType")], Visuals::iBoxEspType);
			Read(json[CS_XOR("Visuals")][CS_XOR("flCornerLengthEsp")], Visuals::flCornerLengthEsp);
			Read(json[CS_XOR("Visuals")][CS_XOR("bNameEsp")], Visuals::bNameEsp);
			Read(json[CS_XOR("Visuals")][CS_XOR("bWeaponEsp")], Visuals::bWeaponEsp);
			Read(json[CS_XOR("Visuals")][CS_XOR("bHealthEsp")], Visuals::bHealthEsp);
			Read(json[CS_XOR("Visuals")][CS_XOR("bHealthBar")], Visuals::bHealthBar);
			Read(json[CS_XOR("Visuals")][CS_XOR("iHealthBarColorType")], Visuals::iHealthBarColorType);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cHealthBarColor")][std::to_string(i)], Visuals::cHealthBarColor[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("bArmorBar")], Visuals::bArmorBar);
			Read(json[CS_XOR("Visuals")][CS_XOR("bSkeletonEsp")], Visuals::bSkeletonEsp);

			// GLOW ESP
			Read(json[CS_XOR("Visuals")][CS_XOR("bGlow")], Visuals::bGlow);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cGlowColor")][std::to_string(i)], Visuals::cGlowColor[i]);

			// DROPPED WEAPON ESP
			Read(json[CS_XOR("Visuals")][CS_XOR("bDroppedEsp")], Visuals::bDroppedEsp);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cDroppedColor")][std::to_string(i)], Visuals::cDroppedColor[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("bDroppedBox")], Visuals::bDroppedBox);
			Read(json[CS_XOR("Visuals")][CS_XOR("iDroppedBoxType")], Visuals::iDroppedBoxType);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cDroppedColorSecondary")][std::to_string(i)], Visuals::cDroppedColorSecondary[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("flCornerLengthDropped")], Visuals::flCornerLengthDropped);
			Read(json[CS_XOR("Visuals")][CS_XOR("bDroppedName")], Visuals::bDroppedName);
			Read(json[CS_XOR("Visuals")][CS_XOR("flDroppedDistance")], Visuals::flDroppedDistance);

			// INDICATORS
			Read(json[CS_XOR("Visuals")][CS_XOR("bIndicators")], Visuals::bIndicators);

			Read(json[CS_XOR("Visuals")][CS_XOR("bVelocity")], Visuals::bVelocity);
			Read(json[CS_XOR("Visuals")][CS_XOR("iVelocityPos")], Visuals::iVelocityPos);
			Read(json[CS_XOR("Visuals")][CS_XOR("bVelocityCustomColor")], Visuals::bVelocityCustomColor);
			Read(json[CS_XOR("Visuals")][CS_XOR("bVelocityShowPre")], Visuals::bVelocityShowPre);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cVelocityColor")][std::to_string(i)], Visuals::cVelocityColor[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cVelocityColorSecondary")][std::to_string(i)], Visuals::cVelocityColorSecondary[i]);

			Read(json[CS_XOR("Visuals")][CS_XOR("bBinds")], Visuals::bBinds);
			Read(json[CS_XOR("Visuals")][CS_XOR("iBindsPos")], Visuals::iBindsPos);
			for (int i = 0; i < 6; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("bBindShow")][std::to_string(i)], Visuals::bBindShow[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cBindsColor")][std::to_string(i)], Visuals::cBindsColor[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cBindsColorSecondary")][std::to_string(i)], Visuals::cBindsColorSecondary[i]);

			// SCREEN
			Read(json[CS_XOR("Visuals")][CS_XOR("bScreen")], Visuals::bScreen);
			Read(json[CS_XOR("Visuals")][CS_XOR("bSpectatorList")], Visuals::bSpectatorList);
			Read(json[CS_XOR("Visuals")][CS_XOR("bOnlyLocal")], Visuals::bOnlyLocal);
			Read(json[CS_XOR("Visuals")][CS_XOR("iSpectatorListPos")], Visuals::iSpectatorListPos);

			// CHARMS
			Read(json[CS_XOR("Chams")][CS_XOR("bChams")], Chams::bChams);
			Read(json[CS_XOR("Chams")][CS_XOR("iChamsMaterial")], Chams::iChamsMaterial);
			Read(json[CS_XOR("Chams")][CS_XOR("bInvisChams")], Chams::bInvisChams);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Chams")][CS_XOR("cChams")][std::to_string(i)], Chams::cChams[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Chams")][CS_XOR("cInvisChams")][std::to_string(i)], Chams::cInvisChams[i]);

			// MISC
			Read(json[CS_XOR("Misc")][CS_XOR("bAntiUntrusted")], Misc::bAntiUntrusted);
			Read(json[CS_XOR("Misc")][CS_XOR("bWatermark")], Misc::bWatermark);
			Read(json[CS_XOR("Misc")][CS_XOR("bRemoveLegs")], Misc::bRemoveLegs);
			Read(json[CS_XOR("Misc")][CS_XOR("bRemoveSmoke")], Misc::bRemoveSmoke);
			Read(json[CS_XOR("Misc")][CS_XOR("bRemoveFlash")], Misc::bRemoveFlash);
			Read(json[CS_XOR("Misc")][CS_XOR("bRemoveTeamIntro")], Misc::bRemoveTeamIntro);
			Read(json[CS_XOR("Misc")][CS_XOR("bEnableForceCrosshair ")], Misc::bEnableForceCrosshair);
			Read(json[CS_XOR("Misc")][CS_XOR("bMouseFix")], Misc::bMouseFix);
			Read(json[CS_XOR("Misc")][CS_XOR("bAutoAccept")], Misc::bAutoAccept);
			Read(json[CS_XOR("Misc")][CS_XOR("bHitMarkerSound")], Misc::bHitMarkerSound);
			Read(json[CS_XOR("Misc")][CS_XOR("iHitmarkerSoundType")], Misc::iHitmarkerSoundType);

			// WEATHER
			Read(json[CS_XOR("Visuals")][CS_XOR("bWorldParticle")], Visuals::bWorldParticle);
			Read(json[CS_XOR("Visuals")][CS_XOR("iWorldParticle")], Visuals::iWorldParticle);
			Read(json[CS_XOR("Visuals")][CS_XOR("fWorldParticleDensity")], Visuals::fWorldParticleDensity);
			Read(json[CS_XOR("Visuals")][CS_XOR("fWorldParticleScale")], Visuals::fWorldParticleScale);

			// WORLD
			Read(json[CS_XOR("Visuals")][CS_XOR("bChangeShadowDir")], Visuals::bChangeShadowDir);
			Read(json[CS_XOR("Visuals")][CS_XOR("fShadowPitch")], Visuals::fShadowPitch);
			Read(json[CS_XOR("Visuals")][CS_XOR("fShadowYaw")], Visuals::fShadowYaw);
			Read(json[CS_XOR("Visuals")][CS_XOR("fShadowRoll")], Visuals::fShadowRoll);
			Read(json[CS_XOR("Visuals")][CS_XOR("bChangeLightColor")], Visuals::bChangeLightColor);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cLightColor")][std::to_string(i)], Visuals::cLightColor[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("bWorldColor")], Visuals::bWorldColor);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cWorldColor")][std::to_string(i)], Visuals::cWorldColor[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("bSkyBoxColor")], Visuals::bSkyBoxColor);
			for (int i = 0; i < 3; i++)
				Read(json[CS_XOR("Visuals")][CS_XOR("cvColor")][std::to_string(i)], Visuals::cSkyBoxColor[i]);
			Read(json[CS_XOR("Visuals")][CS_XOR("iSkyBoxSelected")], Visuals::iSkyBoxSelected);

			// GENERAL (REGION CHANGER)
			Read(json[CS_XOR("Misc")][CS_XOR("bChangeRegion")], Misc::bChangeRegion);
			Read(json[CS_XOR("Misc")][CS_XOR("iCustomRegion")], Misc::iCustomRegion);

			// MOVEMENT
			Read(json[CS_XOR("Movement")][CS_XOR("bAutoBhop")], Movement::bAutoBhop);
			Read(json[CS_XOR("Movement")][CS_XOR("bAutoStrafe")], Movement::bAutoStrafe);
			Read(json[CS_XOR("Movement")][CS_XOR("bEdgeJump")], Movement::bEdgeJump);
			Read(json[CS_XOR("Movement")][CS_XOR("kEdgeJump")], Movement::kEdgeJump);
			Read(json[CS_XOR("Movement")][CS_XOR("bJumpBug")], Movement::bJumpBug);
			Read(json[CS_XOR("Movement")][CS_XOR("kJumpBug")], Movement::kJumpBug);
			Read(json[CS_XOR("Movement")][CS_XOR("bLongJump")], Movement::bLongJump);
			Read(json[CS_XOR("Movement")][CS_XOR("bMiniJump")], Movement::bMiniJump);
			Read(json[CS_XOR("Movement")][CS_XOR("kMiniJump")], Movement::kMiniJump);
			Read(json[CS_XOR("Movement")][CS_XOR("bEdgeBug")], Movement::bEdgeBug);
			Read(json[CS_XOR("Movement")][CS_XOR("kEdgeBug")], Movement::kEdgeBug);
			Read(json[CS_XOR("Movement")][CS_XOR("iEdgeBugTicks")], Movement::iEdgeBugTicks);
			Read(json[CS_XOR("Movement")][CS_XOR("bDetectEdgeBugOnlyVelocity")], Movement::bDetectEdgeBugOnlyVelocity);
			Read(json[CS_XOR("Movement")][CS_XOR("bLockCameraEdgeBug")], Movement::bLockCameraEdgeBug);
			Read(json[CS_XOR("Movement")][CS_XOR("ExtendedEdgeBugPaths")], Movement::ExtendedEdgeBugPaths);
			//Read(json[("Movement")]["bFakeSilent"], Movement::bFakeSilent);
			Read(json[CS_XOR("Movement")][CS_XOR("EdgeBugPaths")], Movement::EdgeBugPaths);
			Read(json[CS_XOR("Movement")][CS_XOR("EdgeBugAngle")], Movement::EdgeBugAngle);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("Movement")][CS_XOR("cEdgeBugPathColor")][std::to_string(i)], Movement::cEdgeBugPathColor[i]);
			Read(json[CS_XOR("Movement")][CS_XOR("bDrawEdgebugPaths")], Movement::bDrawEdgebugPaths);
			Read(json[CS_XOR("Movement")][CS_XOR("bFireMan")], Movement::bFireMan);
			Read(json[CS_XOR("Movement")][CS_XOR("kFireManKey")], Movement::kFireManKey);
			Read(json[CS_XOR("Movement")][CS_XOR("bFireManManualJump")], Movement::bFireManManualJump);

			// SETTINGS (CHILD GDE CFG SAVE)
			Read(json[CS_XOR("Menu")][CS_XOR("kMenuKey")], Menu::kMenuKey);
			Read(json[CS_XOR("Menu")][CS_XOR("kPanicKey")], Menu::kPanicKey);

			// SKINCHANGER
			Read(json[CS_XOR("Changer")][CS_XOR("bSkinChanger")], SkinChanger::bSkinChanger);

			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_enabled")], SkinChanger::knife_changer.m_enabled);
			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_knife")], SkinChanger::knife_changer.m_knife);
			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_paint_kit")], SkinChanger::knife_changer.m_paint_kit);
			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_wear")], SkinChanger::knife_changer.m_wear);
			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_seed")], SkinChanger::knife_changer.m_seed);
			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_custom_name")], SkinChanger::knife_changer.m_custom_name);

			Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_custom_color")], SkinChanger::knife_changer.m_custom_color);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_color1")][std::to_string(i)], SkinChanger::knife_changer.m_color1[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_color2")][std::to_string(i)], SkinChanger::knife_changer.m_color2[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("KnifeChanger")][CS_XOR("m_color3")][std::to_string(i)], SkinChanger::knife_changer.m_color3[i]);

			Read(json[CS_XOR("GloveChanger")][CS_XOR("m_enabled")], SkinChanger::glove_changer.m_enabled);
			Read(json[CS_XOR("GloveChanger")][CS_XOR("m_knife")], SkinChanger::glove_changer.m_glove);
			Read(json[CS_XOR("GloveChanger")][CS_XOR("m_paint_kit")], SkinChanger::glove_changer.m_paint_kit);
			Read(json[CS_XOR("GloveChanger")][CS_XOR("m_wear")], SkinChanger::glove_changer.m_wear);
			Read(json[CS_XOR("GloveChanger")][CS_XOR("m_seed")], SkinChanger::glove_changer.m_seed);
			Read(json[CS_XOR("GloveChanger")][CS_XOR("m_custom_color")], SkinChanger::glove_changer.m_custom_color);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("GloveChanger")][CS_XOR("m_color1")][std::to_string(i)], SkinChanger::glove_changer.m_color1[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("GloveChanger")][CS_XOR("m_color2")][std::to_string(i)], SkinChanger::glove_changer.m_color2[i]);
			for (int i = 0; i < 4; i++)
				Read(json[CS_XOR("GloveChanger")][CS_XOR("m_color3")][std::to_string(i)], SkinChanger::glove_changer.m_color3[i]);

			Read(json[CS_XOR("AgentChanger")][CS_XOR("m_enabled")], SkinChanger::agent_changer.m_enabled);
			Read(json[CS_XOR("AgentChanger")][CS_XOR("m_agent")], SkinChanger::agent_changer.m_agent);

			Read(json[CS_XOR("CustomModelChanger")][CS_XOR("m_enabled")], SkinChanger::custom_model.m_enabled);
			Read(json[CS_XOR("CustomModelChanger")][CS_XOR("m_model_path")], SkinChanger::custom_model.m_model_path);

			Read(json[CS_XOR("SkinChanger")][CS_XOR("m_enabled")], SkinChanger::skin_changer.m_enabled);
			Read(json[CS_XOR("SkinChanger")][CS_XOR("m_selected_weapon")], SkinChanger::skin_changer.m_selected_weapon);

			for (int i = 0; i < 100; i++)
			{
				Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("paint_kit")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].paint_kit);
				Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("wear")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].wear);
				Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("seed")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].seed);
				Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("custom_name")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].custom_name);
				Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_custom_color")][std::to_string(i)], SkinChanger::skin_changer.weapon_skins[i].m_custom_color);

				for (int i_c = 0; i_c < 4; i_c++)
					Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_color1")][std::to_string(i + i_c)], SkinChanger::skin_changer.weapon_skins[i].m_color1[i_c]);
				for (int i_c = 0; i_c < 4; i_c++)
					Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_color2")][std::to_string(i + i_c)], SkinChanger::skin_changer.weapon_skins[i].m_color2[i_c]);
				for (int i_c = 0; i_c < 4; i_c++)
					Read(json[(CS_XOR("weapon_") + std::to_string(i))][CS_XOR("m_color3")][std::to_string(i + i_c)], SkinChanger::skin_changer.weapon_skins[i].m_color3[i_c]);
			}

			path.erase(path.size() - configs.at(index).size() - 5);
		}
	}
}
