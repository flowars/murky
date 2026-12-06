#include "menu.h"

// used: config variables
#include "config.h"

// used: iinputsystem
#include "interfaces.h"
#include "../sdk/interfaces/iengineclient.h"
#include "../sdk/interfaces/inetworkclientservice.h"
#include "../sdk/interfaces/iglobalvars.h"
#include "../sdk/interfaces/ienginecvar.h"

// used: overlay's context
#include "../features/skinchanger/shared/shared.h"

#include "../../dependencies/imgui/imgui_stdlib.h"
// used: skybox list
#include "../features/visuals/world_visuals/world_visuals.h"
// used: list for region changer
#include "data_center_list.h"

static constexpr const ImGuiColorEditFlags NoAlpha = ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_InputRGB | ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueBar;
static constexpr const ImGuiColorEditFlags WithAlpha = ImGuiColorEditFlags_AlphaPreviewHalf | ImGuiColorEditFlags_AlphaPreview | ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_InputRGB | ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueBar;

ImU32 GetRarityColor(const int& rarity) {
	const ImGuiStyle& style = ImGui::GetStyle();
	const int FinalAlpha = ImGui::IsDisabled ? 255 * style.DisabledAlpha : 255;

	switch (rarity) {
	case 1: return IM_COL32(176, 195, 217, FinalAlpha); // Consumer
	case 2: return IM_COL32(94, 152, 217, FinalAlpha);  // Industrial
	case 3: return IM_COL32(75, 105, 255, FinalAlpha);  // Mil-Spec
	case 4: return IM_COL32(136, 71, 255, FinalAlpha);  // Restricted
	case 5: return IM_COL32(211, 44, 230, FinalAlpha);  // Classified
	case 6: return IM_COL32(235, 75, 75, FinalAlpha);   // Covert
	case 7: return IM_COL32(228, 174, 57, FinalAlpha);  // Contraband
	default: return IM_COL32(255, 255, 255, FinalAlpha); // Default
	}
}

void MENU::RenderWatermark()
{
	if (!Config::Misc::bWatermark)
		return;

	const std::string text(CS_XOR("murky"));
	static const int padding{ 2 };

	const ImVec2 text_size = Render.MeasureText(text, FONT::pMenu, FONT::pMenu->FontSize);
	Render.Text(D::Width - padding - text_size.x, padding, FONT::pMenu->FontSize, FONT::pMenu, text, false, Color_t(255, 255, 255), false, true);
}

void MENU::RenderMainWindow()
{
	ImGuiIO& io = ImGui::GetIO();
	ImGuiStyle& style = ImGui::GetStyle();

	static bool once = false;

	if (!bMainWindowOpened) {
		once = true;
		return;
	}
	// https://learn.microsoft.com/ru-ru/windows/win32/api/winuser/nf-winuser-mouse_event
	if (once && MENU::bMainActive) {
		mouse_event(MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE, 65535 / 2, 65535 / 2, 0, 0); // center
	}
	once = false;

	ImGui::SetNextWindowSize(ImVec2(550, 350));

	// render main window
	ImGui::Begin(CS_XOR("murky"), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoNavInputs);
	{
		static const CTab arrTabs[] = {
			{ CS_XOR("legitbot"), &T::LegitBot },
			{ CS_XOR("visuals"), &T::Visuals },
			{ CS_XOR("miscellaneous"), &T::Miscellaneous },
			{ CS_XOR("skins changer"), &T::SkinsChanger }
		};

		T::Render(CS_XOR("##main_tabs"), arrTabs, CS_ARRAYSIZE(arrTabs), &nCurrentMainTab);
	}
	ImGui::End();
}

void T::Render(const char* szTabBar, const CTab* arrTabs, const unsigned long long nTabsCount, int* nCurrentTab, ImGuiTabBarFlags flags)
{
	if (ImGui::BeginTabBar(szTabBar, flags))
	{
		for (std::size_t i = 0U; i < nTabsCount; i++)
		{
			// add tab
			if (ImGui::BeginTabItem(arrTabs[i].szName.c_str()))
			{
				// set current tab index
				*nCurrentTab = (int)i;
				ImGui::EndTabItem();
			}
		}

		// render inner tab
		if (arrTabs[*nCurrentTab].pRenderFunction != nullptr)
			arrTabs[*nCurrentTab].pRenderFunction();

		ImGui::EndTabBar();
	}
}

void T::LegitBot()
{
	const ImGuiContext& g = *GImGui;
	const ImGuiStyle& style = ImGui::GetStyle();

	ImGui::Columns(2, nullptr, false);
	{
		ImGui::BeginChild(CS_XOR("legitbot.main"), ImVec2{ 0, ImGui::GetContentRegionAvail().y / 2.f }, true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("general"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0));

			ImGui::Checkbox(CS_XOR("AimBob"), &Config::Aimbot::bLegitbot);

			ImGui::BeginDisabled(!Config::Aimbot::bLegitbot);
			{
				ImGui::HotKey(CS_XOR("lb"), &Config::Aimbot::kLegitbot);
				ImGui::Indent(style.ItemSpacing.x); {
					ImGui::Checkbox(CS_XOR("Non Sticky"), &Config::Aimbot::bNonSticky);
					ImGui::Checkbox(CS_XOR("Visibility Check"), &Config::Aimbot::bVisibilityCheck);
					ImGui::Checkbox(CS_XOR("Set ViewAngles To Input"), &Config::Aimbot::Input);
				}
				ImGui::Unindent(style.ItemSpacing.x);
			}
			ImGui::EndDisabled();

			ImGui::PopStyleVar();
			ImGui::EndChild();
		}
	}
	ImGui::NextColumn();
	{
		ImGui::BeginChild(CS_XOR("legitbot.settings"), ImVec2{ }, true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("settings"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0));

			ImGui::BeginDisabled(!Config::Aimbot::bLegitbot);
			{
				ImGui::Text(CS_XOR("Weapon"));
				ImGui::Combo(CS_XOR("##wwpn"), &Config::Aimbot::iWeaponSelection, CS_XOR("Pistol\0Rifle\0Sniper\0Shotgun\0Mg\0Smg"));

				auto settings = &Config::Aimbot::Settings[Config::Aimbot::iWeaponSelection];

				ImGui::Text(CS_XOR("HitBoxes"));

				// govnofix
				static const std::string HitBoxes[] = { CS_XOR("Head"), CS_XOR("Neck"), CS_XOR("Chest"), CS_XOR("Pelvis") };
				const char* HitBoxesChar[] = { HitBoxes[0].c_str(), HitBoxes[1].c_str(), HitBoxes[2].c_str(), HitBoxes[3].c_str() };

				ImGui::MultiCombo(CS_XOR("##HitboX"), HitBoxesChar, settings->hitboxes, IM_ARRAYSIZE(HitBoxesChar), true);

				ImGui::Text(CS_XOR("FOV"));
				ImGui::SliderInt(CS_XOR("##AimbotFov"), &settings->fov, 0, 180);

				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 0.f, ImGui::IsDisabled ? 1.f * g.Style.DisabledAlpha : 1.f));
				ImGui::Checkbox(CS_XOR("Silent Aim"), &settings->silent);
				//ImGui::Checkbox(CS_XOR("NoSpread"), &Config::Aimbot::bNoSpread);
				ImGui::PopStyleColor();
				ImGui::BeginDisabled(settings->silent);
				{
					ImGui::Indent(style.ItemSpacing.x);
					const float smooth = settings->smooth;
					ImGui::Text(CS_XOR("Smooth"));
					if (smooth < 3.f)
						ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 0.f, ImGui::IsDisabled ? 1.f * g.Style.DisabledAlpha : 1.f));
					ImGui::SliderFloat(CS_XOR("##AimbotSmooth"), &settings->smooth, 0, 100);
					if (smooth < 3.f)
						ImGui::PopStyleColor();
					ImGui::Unindent(style.ItemSpacing.x);
				}
				ImGui::EndDisabled();
				ImGui::Checkbox(CS_XOR("RCS"), &settings->rcs);
				ImGui::BeginDisabled(!settings->rcs);
				{
					ImGui::Indent(style.ItemSpacing.x);
					ImGui::Text(CS_XOR("RCS Strength"));
					ImGui::SliderFloat(CS_XOR("##RCSStrength"), &settings->rcs_p, 0, 100);
					ImGui::Unindent(style.ItemSpacing.x);
				}
				ImGui::EndDisabled();
				//ImGui::Checkbox("AutoWall", &settings->autowall_b);
				//if (settings->autowall_b) {
				//	ImGui::Indent(style.ItemSpacing.x);
				//	if (!settings->autowall_lethal) {
				//		ImGui::Indent(style.ItemSpacing.x);
				//		ImGui::Text(("Min Damage"));
				//		ImGui::SliderInt(("##MinDamageAwall"), &settings->autowall_dmg, 1, 100);
				//		ImGui::Unindent(style.ItemSpacing.x);
				//	}
				//	ImGui::Checkbox("Check If Lethal", &settings->autowall_lethal);
				//	ImGui::Unindent(style.ItemSpacing.x);
				//}
			}
			ImGui::EndDisabled();

			ImGui::PopStyleVar();
			ImGui::EndChild();
		}
	}
	ImGui::Columns(1);
}

void T::Visuals()
{
	const ImGuiStyle& style = ImGui::GetStyle();
	static int nCurrentSubTab = 0;
	static int nCurrentSubTab2 = 0;

	ImGui::Columns(2, CS_XOR("##visuals_collumns"), false);
	{
		static float flOverlayChildSize = 0.f;
		ImGui::BeginChild(CS_XOR("visuals.overlay"), ImVec2(0.f, ImGui::GetContentRegionAvail().y / 2.f), true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("overlay"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			static const CTab arrESP[] = {
				CTab{ CS_XOR("Players"),[]() {
					const ImGuiContext& g = *GImGui;

					ImGui::Checkbox(CS_XOR("Enable##players"), &Config::Visuals::bVisuals);

					ImGui::BeginDisabled(!Config::Visuals::bVisuals);
					{
						ImGui::Indent(g.Style.ItemSpacing.x); {
							ImGui::SameLine();
							ImGui::ColorEdit4(CS_XOR("##color_players"), Config::Visuals::cEspColor, WithAlpha);

							ImGui::Checkbox(CS_XOR("Box##players"), &Config::Visuals::bBoxEsp);
							ImGui::BeginDisabled(!Config::Visuals::bBoxEsp);
							{
								ImGui::Indent(g.Style.ItemSpacing.x); {
									ImGui::Combo(CS_XOR("##box_type_players"), &Config::Visuals::iBoxEspType, CS_XOR("Default\0Corners\0Filled"));
									ImGui::BeginDisabled(Config::Visuals::iBoxEspType != 2);
									{
										ImGui::SameLine();
										ImGui::ColorEdit4(CS_XOR("##secondary_color_players"), Config::Visuals::cBoxEspColorSecondary, WithAlpha);
									}
									ImGui::EndDisabled();
									ImGui::BeginDisabled(Config::Visuals::iBoxEspType != 1);
									{
										ImGui::Text(CS_XOR("Corner Lenght"));
										ImGui::SliderFloat(CS_XOR("##corner_length_players"), &Config::Visuals::flCornerLengthEsp, 1.f, 20.0f, CS_XOR("%.2f"));
									}
									ImGui::EndDisabled();
								}
								ImGui::Unindent(g.Style.ItemSpacing.x);
							}
							ImGui::EndDisabled();
							ImGui::Checkbox(CS_XOR("Name##players"), &Config::Visuals::bNameEsp);
							ImGui::Checkbox(CS_XOR("Weapon"), &Config::Visuals::bWeaponEsp);
							//ImGui::Checkbox(CS_XOR("Health"), &Config::Visuals::bHealthEsp); // overlay.cpp -> line 428
							ImGui::Checkbox(CS_XOR("Health Bar"), &Config::Visuals::bHealthBar);
							ImGui::BeginDisabled(!Config::Visuals::bHealthBar);
							{
								ImGui::Indent(g.Style.ItemSpacing.x); {
									ImGui::Combo(CS_XOR("##health_color_type"), &Config::Visuals::iHealthBarColorType, CS_XOR("Static\0Health Based"));
									ImGui::BeginDisabled(Config::Visuals::iHealthBarColorType);
									{
										ImGui::SameLine();
										ImGui::ColorEdit4(CS_XOR("##custom_health_color"), Config::Visuals::cHealthBarColor, WithAlpha);
									}
								}
								ImGui::Unindent(g.Style.ItemSpacing.x);
								ImGui::EndDisabled();
							}
							ImGui::EndDisabled();
							ImGui::Checkbox(CS_XOR("Armor Bar"), &Config::Visuals::bArmorBar);
							ImGui::Checkbox(CS_XOR("Skeleton"), &Config::Visuals::bSkeletonEsp);
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();
				}},
				CTab{ CS_XOR("Glow"), []() {
					ImGui::Checkbox(CS_XOR("Enable Glow"), &Config::Visuals::bGlow);
					ImGui::BeginDisabled(!Config::Visuals::bGlow);
					{
						ImGui::SameLine();
						ImGui::ColorEdit4(CS_XOR("Glow Color"), Config::Visuals::cGlowColor, WithAlpha);
					}
					ImGui::EndDisabled();
				}},
				CTab{ CS_XOR("Weapons"), []() {
					const ImGuiContext& g = *GImGui;

					ImGui::Checkbox(CS_XOR("Enable##dropped"), &Config::Visuals::bDroppedEsp);

					ImGui::BeginDisabled(!Config::Visuals::bDroppedEsp);
					{
						ImGui::Indent(g.Style.ItemSpacing.x);
						{
							ImGui::SameLine();
							ImGui::ColorEdit4(CS_XOR("##color_dropped"), Config::Visuals::cDroppedColor, WithAlpha);

							ImGui::Checkbox(CS_XOR("Box##dropped"), &Config::Visuals::bDroppedBox);
							ImGui::BeginDisabled(!Config::Visuals::bDroppedBox);
							{
								ImGui::Indent(g.Style.ItemSpacing.x);
								{
									ImGui::Combo(CS_XOR("##box_type_dropped"), &Config::Visuals::iDroppedBoxType, CS_XOR("Default\0Corners\0Filled"));
									ImGui::BeginDisabled(Config::Visuals::iDroppedBoxType != 2);
									{
										ImGui::SameLine();
										ImGui::ColorEdit4(CS_XOR("##secondary_color_droped"), Config::Visuals::cDroppedColorSecondary, WithAlpha);
									}
									ImGui::EndDisabled();
									ImGui::BeginDisabled(Config::Visuals::iDroppedBoxType != 1);
									{
										ImGui::Text(CS_XOR("Corner Lenght"));
										ImGui::SliderFloat(CS_XOR("##corner_lenght_dropped"), &Config::Visuals::flCornerLengthDropped, 1.f, 20.0f, CS_XOR("%.2f"));
									}
									ImGui::EndDisabled();
								}
								ImGui::Unindent(g.Style.ItemSpacing.x);
							}
							ImGui::EndDisabled();
							ImGui::Checkbox(CS_XOR("Name##dropped"), &Config::Visuals::bDroppedName);
							ImGui::Text(CS_XOR("Distance"));
							ImGui::SliderFloat(CS_XOR("##VisibleDistance"), &Config::Visuals::flDroppedDistance, 0.f, 3000.f, CS_XOR("%.2f"));
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();
				}}
			};

			Render(CS_XOR("##visuals.tabs"), arrESP, CS_ARRAYSIZE(arrESP), &nCurrentSubTab);

			ImGui::PopStyleVar();
		}
		ImGui::EndChild();

		ImGui::BeginChild(CS_XOR("visuals.chams"), ImVec2{}, true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("chams"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			ImGui::Checkbox(CS_XOR("Enable##chams"), &Config::Chams::bChams);
			ImGui::BeginDisabled(!Config::Chams::bChams);
			{
				ImGui::Indent(style.ItemSpacing.x);
				{
					ImGui::SameLine();
					ImGui::ColorEdit4(CS_XOR("Visible Color"), Config::Chams::cChams, WithAlpha);
					ImGui::Checkbox(CS_XOR("Enable Invisible Chams##chams"), &Config::Chams::bInvisChams);
					ImGui::BeginDisabled(!Config::Chams::bInvisChams);
					{
						ImGui::SameLine();
						ImGui::ColorEdit4(CS_XOR("Invisible Color"), Config::Chams::cInvisChams, WithAlpha);
					}
					ImGui::EndDisabled();
					ImGui::Combo(CS_XOR("Materials"), &Config::Chams::iChamsMaterial, CS_XOR("white\0illuminate\0latex\0xray\0metallic\0"));
				}
				ImGui::Unindent(style.ItemSpacing.x);
			}
			ImGui::EndDisabled();
			ImGui::PopStyleVar();
		}
		ImGui::EndChild();
	}
	ImGui::NextColumn();
	{
		ImGui::BeginChild(CS_XOR("visuals.screen"), ImVec2(0.f, ImGui::GetContentRegionAvail().y / 2.f), true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("screen"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			ImGui::Checkbox(CS_XOR("Enable##screen"), &Config::Visuals::bScreen);

			ImGui::BeginDisabled(!Config::Visuals::bScreen);
			{
				ImGui::Indent(style.ItemSpacing.x);
				{
					ImGui::Checkbox(CS_XOR("Spectator List"), &Config::Visuals::bSpectatorList);
					ImGui::BeginDisabled(!Config::Visuals::bSpectatorList);
					{
						ImGui::Text(CS_XOR("Spectator List Pos"));
						ImGui::SliderInt(CS_XOR("##SpectatorListPos"), &Config::Visuals::iSpectatorListPos, 0, D::Height - static_cast<int>(FONT::pSpectatorList->FontSize), CS_XOR("%d"));
						ImGui::Checkbox(CS_XOR("Show Spectating Local Only"), &Config::Visuals::bOnlyLocal);
					}
					ImGui::EndDisabled();
				}
				ImGui::Unindent(style.ItemSpacing.x);
			}
			ImGui::EndDisabled();
			ImGui::PopStyleVar();
		}
		ImGui::EndChild();

		ImGui::BeginChild(CS_XOR("visuals.misc"), ImVec2{}, true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("misc"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			static const CTab arrMISC[] = {
				CTab{ CS_XOR("Main"),[]() {
					const ImGuiContext& g = *GImGui;

					ImGui::Checkbox(CS_XOR("Auto Accept"), &Config::Misc::bAutoAccept);
					ImGui::Checkbox(CS_XOR("Enable Force Crosshair"), &Config::Misc::bEnableForceCrosshair);
					ImGui::Checkbox(CS_XOR("Remove Legs"), &Config::Misc::bRemoveLegs);
					ImGui::Checkbox(CS_XOR("Remove Smoke"), &Config::Misc::bRemoveSmoke);
					ImGui::Checkbox(CS_XOR("Remove Flash"), &Config::Misc::bRemoveFlash);
					ImGui::Checkbox(CS_XOR("Remove Team Intro"), &Config::Misc::bRemoveTeamIntro);
					ImGui::Checkbox(CS_XOR("Mouse Fix"), &Config::Misc::bMouseFix);

					ImGui::Checkbox(CS_XOR("Hit Sound"), &Config::Misc::bHitMarkerSound);
					ImGui::BeginDisabled(!Config::Misc::bHitMarkerSound);
					{
						ImGui::Combo(CS_XOR("##HitSoundType"), &Config::Misc::iHitmarkerSoundType, CS_XOR("Beep07\0Bell1\0Blip1\0Alison"));
					}
					ImGui::EndDisabled();
				}},

				CTab{ CS_XOR("Weather"),[]() {
					const ImGuiContext& g = *GImGui;

					ImGui::Checkbox(CS_XOR("Enable##weather"), &Config::Visuals::bWorldParticle);
					ImGui::BeginDisabled(!Config::Visuals::bWorldParticle);
					{
						ImGui::Indent(g.Style.ItemSpacing.x);
						{
							ImGui::Text(CS_XOR("Weather Effects"));
							ImGui::Combo(CS_XOR("##weather_effects"), &Config::Visuals::iWorldParticle, CS_XOR("Disabled\0Ash\0Snow\0Stars\0"));
							ImGui::Text(CS_XOR("Weather Density"));
							ImGui::SliderFloat(CS_XOR("##densityworldparticle"), &Config::Visuals::fWorldParticleDensity, 0.f, 200.f);
							ImGui::Text(CS_XOR("Weather Scale"));
							ImGui::SliderFloat(CS_XOR("##scaleyworldparticle"), &Config::Visuals::fWorldParticleScale, 0.f, 100.f);
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();
				}},

				CTab{ CS_XOR("World"),[]() {
					const ImGuiContext& g = *GImGui;

					ImGui::Text(("Skybox Changer"));
					ImGui::Indent(g.Style.ItemSpacing.x);
					{
						ImGui::Combo(("##Skybox"), &Config::Visuals::iSkyBoxSelected,
							[](void* Data, int Idx, const char** Out) {
								*Out = F::VISUALS::WORLD_VISUALS::SkyBoxesArray.SkyBoxName[Idx].c_str();
								return true;
							}, nullptr, (int)F::VISUALS::WORLD_VISUALS::SkyBoxesArray.SkyBoxName.size());
					}
					ImGui::Unindent(g.Style.ItemSpacing.x);

					/*ImGui::Checkbox(CS_XOR("Fog Changer##bfogchanger"), &Config::Visuals::bFogChanger);
					ImGui::BeginDisabled(!Config::Visuals::bFogChanger);
					{
						ImGui::SameLine(); 	ImGui::ColorEdit4(CS_XOR("##FogColor"), Config::Visuals::cFogColor, WithAlpha);
						ImGui::Indent(g.Style.ItemSpacing.x);
						{
							ImGui::Text(CS_XOR("Fog Start Distance"));
							ImGui::SliderFloat(CS_XOR("##FogStartDistance"), &Config::Visuals::fStartDistance, 0.f, 1000.f);
							ImGui::Text(CS_XOR("Fog End Distance"));
							ImGui::SliderFloat(CS_XOR("##FogEndDistance"), &Config::Visuals::fEndDistance, 0.f, 7000.f);
							ImGui::Text(CS_XOR("Fog Strength"));
							ImGui::SliderFloat(CS_XOR("##FogStrength"), &Config::Visuals::fFogStrength, 0.f, 1.f);
							ImGui::Text(CS_XOR("Fog Falloff Exponent"));
							ImGui::SliderFloat(CS_XOR("##FogFalloffExponent"), &Config::Visuals::fFogFalloffExponent, 0.f, 1.f);
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();*/

					ImGui::Checkbox(CS_XOR("World Color##bworldcolor"), &Config::Visuals::bWorldColor);
					ImGui::BeginDisabled(!Config::Visuals::bWorldColor);
					{
						ImGui::SameLine(); ImGui::ColorEdit4(CS_XOR("##WorldColor"), Config::Visuals::cWorldColor, WithAlpha);
					}
					ImGui::EndDisabled();

					ImGui::Checkbox(CS_XOR("SkyBox Color##bskyboxcolor"), &Config::Visuals::bSkyBoxColor);
					ImGui::BeginDisabled(!Config::Visuals::bSkyBoxColor);
					{
						ImGui::SameLine(); ImGui::ColorEdit4(CS_XOR("##SkyBoxColor"), Config::Visuals::cSkyBoxColor, NoAlpha);
					}
					ImGui::EndDisabled();

					ImGui::Checkbox(CS_XOR("Change Shadow Dir##shadows"), &Config::Visuals::bChangeShadowDir);
					ImGui::BeginDisabled(!Config::Visuals::bChangeShadowDir);
					{
						ImGui::Indent(g.Style.ItemSpacing.x);
						{
							ImGui::Text(CS_XOR("Shadow Pitch"));
							ImGui::SliderFloat(CS_XOR("##ShadowPitch"), &Config::Visuals::fShadowPitch, -360.f, 360.f);
							ImGui::Text(CS_XOR("Shadow Yaw"));
							ImGui::SliderFloat(CS_XOR("##ShadowYaw"), &Config::Visuals::fShadowYaw, -360.f, 360.f);
							ImGui::Text(CS_XOR("Shadow Roll"));
							ImGui::SliderFloat(CS_XOR("##ShadowRoll"), &Config::Visuals::fShadowRoll, -360.f, 360.f);
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();

					ImGui::Checkbox(CS_XOR("Change Light Color##lightcolor"), &Config::Visuals::bChangeLightColor);
					ImGui::BeginDisabled(!Config::Visuals::bChangeLightColor);
					{
						ImGui::SameLine();
						ImGui::ColorEdit4(CS_XOR("Light Color"), Config::Visuals::cLightColor, WithAlpha);
					}
					ImGui::EndDisabled();
				}}
			};

			Render(CS_XOR("##visuals.tabs"), arrMISC, CS_ARRAYSIZE(arrMISC), &nCurrentSubTab2);

			ImGui::PopStyleVar();
		}
		ImGui::EndChild();

	}
	ImGui::Columns(1);
}

void T::Miscellaneous()
{
	const ImGuiContext& g = *GImGui;
	ImGuiStyle& style = ImGui::GetStyle();

	ImGui::Columns(2, CS_XOR("##misc_collumns"), false);
	{
		ImGui::BeginChild(CS_XOR("misc.general"), ImVec2(0, ImGui::GetContentRegionAvail().y / 2.f), true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("general"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 0.f, ImGui::IsDisabled ? 1.f * g.Style.DisabledAlpha : 1.f));
			if (ImGui::Button(CS_XOR("Unlock Hidden Cvars"), ImVec2(-1, 15)))
			{
				I::Cvar->UnlockHiddenCVars();
			}
			ImGui::PopStyleColor();

			/*if (ImGui::BeginListBox(CS_XOR("##player_model.list"), g_agent_changer->v_player_custom_models.size(), 5))
			{
				for (std::size_t i = 0U; i < g_agent_changer->v_player_custom_models.size(); i++)
				{
					Model_t pModel = g_agent_changer->v_player_custom_models[i];

					if (ImGui::Selectable(pModel.strModelName.c_str(), (Config::Misc::iSelectedModel == i)))
						Config::Misc::iSelectedModel = i;
				}

				ImGui::EndListBox();
			}
			if (ImGui::Button(CS_XOR("Refresh list##player_model")))
				g_agent_changer->UpdatePlayerModels();*/

			ImGui::Checkbox(CS_XOR("Force MatchMaking Region"), &Config::Misc::bChangeRegion);
			if (Config::Misc::bChangeRegion)
			{
				ImGui::Indent(style.ItemSpacing.x);

				// u need to have it here, not as a static variable, cuz thats how xor works (or store it as a string)
				const char* data_center_list_names[] = {
					CS_XOR("Alibfaba Cloud Beijing - Mobile (China)"), // restricted
					CS_XOR("Alibaba Cloud Beijing - Telecom (China)"), // restricted
					CS_XOR("Alibaba Cloud Beijing - Unicom (China)"), // restricted
					CS_XOR("Alibaba Cloud Chengdu - Mobile (China)"), // restricted
					CS_XOR("Alibaba Cloud Chengdu - Telecom (China)"), // restricted
					CS_XOR("Alibaba Cloud Chengdu - Unicom (China)"), // restricted 
					CS_XOR("Alibaba Cloud Shanghai - Mobile (China)"), // restricted
					CS_XOR("Alibaba Cloud Shanghai - Telecom (China)"), // restricted
					CS_XOR("Alibaba Cloud Shanghai - Unicom (China)"), // restricted
					CS_XOR("Amsterdam (Netherlands)"),
					CS_XOR("Atlanta (USA)"),
					CS_XOR("Buenos Aires (Argentina)"),
					CS_XOR("Chengdu (China)"),  // ne work
					CS_XOR("Chennai - Ambattur (India)"),
					CS_XOR("Chicago (USA)"),
					CS_XOR("Dallas (USA)"),
					CS_XOR("Dubai (United Arab Emirates)"),
					CS_XOR("Frankfurt (Germany)"),
					CS_XOR("Guangzhou (China)"), // ne work
					CS_XOR("Helsinki (Finland)"),
					CS_XOR("Hong Kong"),
					CS_XOR("Johannesburg (South Africa)"),
					CS_XOR("Lima (Peru)"),
					CS_XOR("London (England)"),
					CS_XOR("Los Angeles (USA)"),
					CS_XOR("Madrid (Spain)"),
					CS_XOR("Mumbai (India)"),
					CS_XOR("Paris (France)"),
					CS_XOR("Santiago (Chile)"),
					CS_XOR("Sao Paulo (Brazil)"),
					CS_XOR("Seattle (USA)"),
					CS_XOR("Seoul (South Korea)"),
					CS_XOR("Singapore"),
					CS_XOR("Sterling (USA)"),
					CS_XOR("Stockholm - Bromma (Sweden)"),
					CS_XOR("Stockholm - Kista (Sweden)"),
					CS_XOR("Sydney (Australia)"),
					CS_XOR("Tencent Guangzhou - Mobile (China)"), // restricted
					CS_XOR("Tencent Guangzhou - Telecom (China)"), // restricted
					CS_XOR("Tencent Guangzhou - Unicom (China)"), // restricted
					CS_XOR("Tokyo Koto City (Japan)"),
					CS_XOR("Vienna (Austria)"),
					CS_XOR("Warsaw (Poland)"),
					CS_XOR("eat"), // ??? // ne work
					CS_XOR("fsn"), //??? // ne work
					CS_XOR("pek"), // ??? // ne work
					CS_XOR("pvg")  // ??? // ne work
				};

				ImGui::Combo(CS_XOR("##regionselect"), &Config::Misc::iCustomRegion, data_center_list_names, IM_ARRAYSIZE(data_center_list_names));
				ImGui::Unindent(style.ItemSpacing.x);
			}

			static std::string* force_relay_cluster_value = reinterpret_cast<std::string*>(MEM::ResolveRelativeAddress(MEM::FindPattern(STEAMNETWORKINGSOCKETS_DLL, CS_XOR("48 0F 47 15 ? ? ? ? E8 ? ? ? ? 85 C0 79 2F 83 3D ? ? ? ? ? 7C 52 48 83 3D ? ? ? ? ? 48 8D 15 ? ? ? ? 4D 8B C7")), 0x4, 0x8));
			if (Config::Misc::bChangeRegion && !I::Engine->IsConnected())
				*force_relay_cluster_value = data_center_list[Config::Misc::iCustomRegion];
			else if (!Config::Misc::bChangeRegion && !I::Engine->IsConnected())
				*force_relay_cluster_value = CS_XOR("");


			ImGui::PopStyleVar();
		}
		ImGui::EndChild();

		ImGui::BeginChild(CS_XOR("misc.movement"), ImVec2{}, true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("movement"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			ImGui::Checkbox(CS_XOR("Auto Bunny-Hopping"), &Config::Movement::bAutoBhop);
			ImGui::Checkbox(CS_XOR("Edge Jump"), &Config::Movement::bEdgeJump);
			ImGui::BeginDisabled(!Config::Movement::bEdgeJump);
			{
				ImGui::HotKey(CS_XOR("ej"), &Config::Movement::kEdgeJump);
				ImGui::Indent(style.ItemSpacing.x);
				{
					ImGui::Checkbox(CS_XOR("Long Jump"), &Config::Movement::bLongJump);
					ImGui::Checkbox(CS_XOR("Ladder EdgeJump"), &Config::Movement::bEdgeJumpLadder);
				}
				ImGui::Unindent(style.ItemSpacing.x);
			}
			ImGui::EndDisabled();
			ImGui::Checkbox(CS_XOR("Mini jump"), &Config::Movement::bMiniJump);
			ImGui::BeginDisabled(!Config::Movement::bMiniJump);
			{
				ImGui::HotKey(CS_XOR("mj"), &Config::Movement::kMiniJump);
			}
			ImGui::EndDisabled();
			ImGui::Checkbox(CS_XOR("Jump Bug"), &Config::Movement::bJumpBug);
			ImGui::BeginDisabled(!Config::Movement::bJumpBug);
			{
				ImGui::HotKey(CS_XOR("jb"), &Config::Movement::kJumpBug);
			}
			ImGui::EndDisabled();
			ImGui::Checkbox(CS_XOR("Edge Bug"), &Config::Movement::bEdgeBug);
			ImGui::BeginDisabled(!Config::Movement::bEdgeBug);
			{
				ImGui::SameLine();
				ImGui::HotKey(CS_XOR("eb"), &Config::Movement::kEdgeBug);
				ImGui::Indent(style.ItemSpacing.x);
				{
					ImGui::Checkbox(CS_XOR("Detect EdgeBug Only By Velocity"), &Config::Movement::bDetectEdgeBugOnlyVelocity);
					ImGui::Checkbox(CS_XOR("Lock Camera"), &Config::Movement::bLockCameraEdgeBug);

					ImGui::Text(CS_XOR("Edgebug Ticks"));
					ImGui::SliderInt(CS_XOR("##EdgebugTicks"), &Config::Movement::iEdgeBugTicks, 0, 128, CS_XOR("%d"));

					ImGui::Checkbox(CS_XOR("Advanced EdgeBug Detection"), &Config::Movement::ExtendedEdgeBugPaths);
					ImGui::BeginDisabled(!Config::Movement::ExtendedEdgeBugPaths);
					{
						ImGui::Indent(style.ItemSpacing.x);
						{
							//ImGui::Checkbox("Fake Silent", &Config::Movement::bFakeSilent);
							ImGui::Text(CS_XOR("EdgeBug Paths"));
							ImGui::SliderInt(CS_XOR("##EdgeBugPaths"), &Config::Movement::EdgeBugPaths, 0, 30);
							ImGui::Text(CS_XOR("EdgeBug Angle"));
							ImGui::SliderFloat(CS_XOR("##EdgeBugAngle"), &Config::Movement::EdgeBugAngle, 0.f, 180.f);
						}
						ImGui::Unindent(style.ItemSpacing.x);
					}
					ImGui::EndDisabled();

					ImGui::Checkbox(CS_XOR("Draw EdgeBugPaths"), &Config::Movement::bDrawEdgebugPaths);
				}
				ImGui::Unindent(style.ItemSpacing.x);
			}
			ImGui::EndDisabled();

			ImGui::Checkbox(CS_XOR("Fire Man"), &Config::Movement::bFireMan);
			ImGui::BeginDisabled(!Config::Movement::bFireMan);
			{
				ImGui::HotKey(CS_XOR("fm"), &Config::Movement::kFireManKey);
				ImGui::Indent(style.ItemSpacing.x);
				{
					ImGui::Checkbox(CS_XOR("Manual jump"), &Config::Movement::bFireManManualJump);
				}
				ImGui::Unindent(style.ItemSpacing.x);
			}
			ImGui::EndDisabled();

			/*ImGui::Checkbox(CS_XOR("Pixel Surf"), &Config::Movement::bPixelSurf);
			ImGui::BeginDisabled(!Config::Movement::bPixelSurf);
			{
				ImGui::HotKey(CS_XOR("pxs"), &Config::Movement::kPixelSurf);
			}
			ImGui::EndDisabled();*/

			ImGui::PopStyleVar();
		}
		ImGui::EndChild();
	}
	ImGui::NextColumn();
	{
		ImGui::BeginChild(CS_XOR("misc.settings"), ImVec2(0, ImGui::GetContentRegionAvail().y / 2.f), true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("settings"));

				ImGui::EndMenuBar();
			}

			static int config_index = -1;
			static char buffer[260];

			ImGui::Columns(2, CS_XOR("#CONFIG"), false);
			{
				ImGui::PushItemWidth(-1);

				const std::vector<std::string>& configs_vector = Config::configs;
				if (ImGui::BeginListBox(CS_XOR("##configs"), ImVec2(0.0f, 5 * ImGui::GetTextLineHeightWithSpacing())))
				{
					for (std::size_t i = 0u; i < configs_vector.size(); ++i)
					{
						const std::string& config_name = configs_vector[i].data();
						if (ImGui::Selectable(config_name.c_str(), i == config_index))
						{
							config_index = i;
						}
					}
					ImGui::EndListBox();
				}
				ImGui::PopItemWidth();
			}
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0));
			ImGui::Checkbox(CS_XOR("Watermark"), &Config::Misc::bWatermark);
			ImGui::PopStyleVar();
			ImGui::NextColumn();
			{
				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0));
				ImGui::PushItemWidth(-1);
				if (ImGui::InputTextWithHint(CS_XOR("##config.file"), CS_XOR("Create new..."), buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue))
				{
					Config::Create_File(buffer);

					memset(buffer, 0, sizeof(buffer)); // clear the buffer
				}

				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip(CS_XOR("Enter To Create New Cfg"));
				}

				if (ImGui::Button(CS_XOR("Save"), ImVec2(-1, 15)))
				{
					ImGui::OpenPopup(CS_XOR("config save popup"));
				}
				if (ImGui::BeginPopup(CS_XOR("config save popup")))
				{
					ImGui::Text(CS_XOR("Are you sure you want to save selected config? "));

					static std::string choices1[]{ CS_XOR("  Yes"), CS_XOR("  No") };

					for (auto i = 0; i < IM_ARRAYSIZE(choices1); i++)
						if (ImGui::Selectable(choices1[i].c_str()))
							if (i == 0)
							{
								if (config_index == -1)
								{
								}
								else
								{
									Config::Save(config_index);
								}
							}

					ImGui::EndPopup();
				}

				if (ImGui::Button(CS_XOR("Load"), ImVec2(-1, 15)))
				{
					if (config_index == -1)
					{
					}
					else
					{
						Config::Load(config_index);
					}
				}
				if (ImGui::Button(CS_XOR("Refresh"), ImVec2(-1, 15)))
				{
					Config::Update_Configs();
				}

				ImGui::Text(CS_XOR("Menu Key"));
				ImGui::HotKey(CS_XOR("mk"), &Config::Menu::kMenuKey, ImGui::GetCurrentWindow()->Size.x / 2 /*loool how should i work with columns*/);

				ImGui::PopItemWidth();
				ImGui::PopStyleVar();
			}
		}
		ImGui::EndChild();

		ImGui::BeginChild(CS_XOR("misc.indicators"), ImVec2{}, true, ImGuiWindowFlags_MenuBar);
		{
			if (ImGui::BeginMenuBar())
			{
				ImGui::TextUnformatted(CS_XOR("indicators"));
				ImGui::EndMenuBar();
			}

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

			ImGui::Checkbox(CS_XOR("Enable##indicators"), &Config::Visuals::bIndicators);

			ImGui::Indent(style.ItemSpacing.x);
			{

				ImGui::BeginDisabled(!Config::Visuals::bIndicators);
				{
					ImGui::Checkbox(CS_XOR("Velocity"), &Config::Visuals::bVelocity);
					ImGui::BeginDisabled(!Config::Visuals::bVelocity);
					{
						ImGui::Indent(g.Style.ItemSpacing.x);
						{
							ImGui::Checkbox(CS_XOR("Custom Color##velocity"), &Config::Visuals::bVelocityCustomColor);
							ImGui::BeginDisabled(!Config::Visuals::bVelocityCustomColor);
							{
								ImGui::SameLine();
								ImGui::ColorEdit4(CS_XOR("##custom_color_velocity1"), Config::Visuals::cVelocityColor, WithAlpha);
								ImGui::SameLine();
								ImGui::ColorEdit4(CS_XOR("##custom_color_velocity2"), Config::Visuals::cVelocityColorSecondary, WithAlpha);
							}
							ImGui::EndDisabled();
							ImGui::Checkbox(CS_XOR("Show Pre"), &Config::Visuals::bVelocityShowPre);
							ImGui::Text(CS_XOR("Velocity Pos"));
							ImGui::SliderInt(CS_XOR("##VelocityPos"), &Config::Visuals::iVelocityPos, 0, D::Height - static_cast<int>(FONT::pExtra->FontSize), CS_XOR("%d"));
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();

					ImGui::Checkbox(CS_XOR("Binds"), &Config::Visuals::bBinds);
					ImGui::BeginDisabled(!Config::Visuals::bBinds);
					{
						ImGui::SameLine();
						ImGui::ColorEdit4(CS_XOR("##custom_color_binds1"), Config::Visuals::cBindsColor, WithAlpha);
						ImGui::SameLine();
						ImGui::ColorEdit4(CS_XOR("##custom_color_binds2"), Config::Visuals::cBindsColorSecondary, WithAlpha);

						ImGui::Indent(g.Style.ItemSpacing.x);
						{
							const char* Binds[] = { CS_XOR("ej"), CS_XOR("jb"), CS_XOR("mj"), CS_XOR("eb"), CS_XOR("laj"), CS_XOR("fm") };

							ImGui::MultiCombo(CS_XOR("##showbinds"), Binds, Config::Visuals::bBindShow, IM_ARRAYSIZE(Binds));
							ImGui::Text(CS_XOR("Binds Pos"));

							const int BindsCount = std::count(Config::Visuals::bBindShow, Config::Visuals::bBindShow + IM_ARRAYSIZE(Binds), true);
							ImGui::SliderInt(CS_XOR("##BindsPos"), &Config::Visuals::iBindsPos, static_cast<int>(FONT::pExtra->FontSize) * std::clamp(BindsCount - 1, 0, 3), D::Height - static_cast<int>(FONT::pExtra->FontSize), CS_XOR("%d"));
						}
						ImGui::Unindent(g.Style.ItemSpacing.x);
					}
					ImGui::EndDisabled();
				}
				ImGui::EndDisabled();
			}
			ImGui::Unindent(style.ItemSpacing.x);

			ImGui::PopStyleVar();
		}
		ImGui::EndChild();
	}
	ImGui::Columns(1);
}

void DrawSkinsList(const char* list_label, ImGuiTextFilter& filter, const char* filter_label, const uint16_t& selected_def_index, int& paint_kit, bool render_preview = true) {
	auto& kits = g_item_schema->item_paint_kits[selected_def_index];
	if (kits.empty())
		return;

	ImGuiStyle& style = ImGui::GetStyle();

	ImGui::SetNextItemWidth(-1.f);
	filter.Draw(filter_label);

	if (!ImGui::BeginListBox(list_label, ImVec2{ -1, ImGui::GetContentRegionAvail().y / 2.f }))
		return;

	for (int i = 0; i < (int)kits.size(); i++) {
		const bool is_selected = (paint_kit == i);

		if (filter.PassFilter(kits[i].name.c_str())) {
			ImGui::PushID(i);

			ImGui::PushStyleColor(ImGuiCol_Text, GetRarityColor(kits[i].rarity));
			if (ImGui::Selectable(kits[i].name.c_str(), is_selected)) {
				paint_kit = i;
			}
			ImGui::PopStyleColor();

			if (ImGui::IsItemHovered() && kits[i].image != nullptr && render_preview) {
				const static float spacing = style.ItemSpacing.x;
				const static float rounding = 0.f;

				const ImVec2 image_size_raw = kits[i].image->GetImageSize();
				//const ImVec2 image_size_raw {512, 384};
				if (image_size_raw.x != 0 && image_size_raw.y != 0) {

					const ImVec2 window_position = ImGui::GetWindowPos();
					const ImVec2 window_size = ImGui::GetWindowSize();
					const ImVec2 image_size = ImVec2(window_size.y * image_size_raw.x / image_size_raw.y, window_size.y);

					ImRect hint_bb(window_position + ImVec2(spacing + window_size.x, 0), window_position + ImVec2(window_size.x + image_size.x + spacing, image_size.y));

					ImGui::PushClipRect(hint_bb.Min, hint_bb.Max, true);
					ImGui::GetForegroundDrawList()->AddRectFilled(hint_bb.Min, hint_bb.Max, ImGui::GetColorU32(ImGuiCol_PopupBg), rounding);
					ImGui::GetForegroundDrawList()->AddRect(hint_bb.Min, hint_bb.Max, ImGui::GetColorU32(ImGuiCol_Border), rounding);
					ImGui::GetForegroundDrawList()->AddImage((ImTextureID)kits[i].image->GetNativeTexture(), hint_bb.Min, hint_bb.Max);
					ImGui::PopClipRect();
				}
			}

			if (is_selected) ImGui::SetItemDefaultFocus();

			ImGui::PopID();
		}
	}
	ImGui::EndListBox();
}

void GetLoadingProgress() {
	const auto progress = g_item_schema->get_progress();

	if (progress.m_types_count && !progress.m_skins_count) {
		ImGui::TextDisabled(CS_XOR("Loading types: %d from %d"), progress.m_types_left, progress.m_types_count);
	}
	else if (progress.m_types_count && progress.m_skins_count) {
		//ImGui::TextDisabled("Loading skins: %d from %d for %s", progress.m_skins_left, progress.m_skins_count, progress.m_weapon_name); // skins are loading too fast
		ImGui::TextDisabled(CS_XOR("Loading skins for %s"), progress.m_weapon_name);
	}
	else {
		ImGui::TextDisabled(CS_XOR("Loading..."));
	}
}

void T::SkinsChanger()
{
	const ImGuiContext& g = *GImGui;
	ImGuiStyle& style = ImGui::GetStyle();

	static int nCurrentSubTab = 0;
	static int nCurrentSubTab2 = 0;

	const bool is_parsed = g_item_schema->is_initialized() && !g_item_schema->knife_names_cstr.empty() && !g_item_schema->glove_names_cstr.empty() && !g_item_schema->weapon_names_cstr.empty() && !g_item_schema->agent_names_cstr.empty();

	if (!is_parsed)
	{
		GetLoadingProgress();
	}
	else
	{
		ImGui::Columns(2, CS_XOR("##skinchanger_columns"), false);
		{
			ImGui::BeginChild(CS_XOR("skinchanger.main"), ImVec2(0, ImGui::GetContentRegionAvail().y / 2.f), true, ImGuiWindowFlags_MenuBar);
			{
				if (ImGui::BeginMenuBar()) {
					ImGui::TextUnformatted(CS_XOR("weapon"));
					ImGui::EndMenuBar();
				}

				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

				ImGui::Combo(CS_XOR("##skinchanger_weapon"), &nCurrentSubTab, CS_XOR("Knife\0Glove\0Weapon\0"));

				switch (nCurrentSubTab) {
				case 0: // knife
					ImGui::Checkbox(CS_XOR("Enabled##knife"), &Config::SkinChanger::knife_changer.m_enabled);

					ImGui::Indent(style.ItemSpacing.x); {
						ImGui::BeginDisabled(!Config::SkinChanger::knife_changer.m_enabled);
						{
							ImGui::Combo(CS_XOR("Knife Model"), &Config::SkinChanger::knife_changer.m_knife,
								g_item_schema->knife_names_cstr.data(),
								(int)g_item_schema->knife_names_cstr.size());
						}
						ImGui::EndDisabled();
					}
					ImGui::Unindent(style.ItemSpacing.x);
					break;
				case 1: // glove
					ImGui::Checkbox(CS_XOR("Enabled##glove"), &Config::SkinChanger::glove_changer.m_enabled);

					ImGui::Indent(style.ItemSpacing.x); {
						ImGui::BeginDisabled(!Config::SkinChanger::glove_changer.m_enabled);
						{
							ImGui::Combo(CS_XOR("Glove Model"), &Config::SkinChanger::glove_changer.m_glove,
								g_item_schema->glove_names_cstr.data(),
								(int)g_item_schema->glove_names_cstr.size());
						}
						ImGui::EndDisabled();
					}
					ImGui::Unindent(style.ItemSpacing.x);
					break;
				case 2: // weapon
					ImGui::Checkbox(CS_XOR("Enabled##skin"), &Config::SkinChanger::skin_changer.m_enabled);

					ImGui::Indent(style.ItemSpacing.x); {
						ImGui::BeginDisabled(!Config::SkinChanger::skin_changer.m_enabled);
						{
							ImGui::Combo(CS_XOR("Weapon"), &Config::SkinChanger::skin_changer.m_selected_weapon,
								g_item_schema->weapon_names_cstr.data(),
								(int)g_item_schema->weapon_names_cstr.size());
						}
						ImGui::EndDisabled();
					}
					ImGui::Unindent(style.ItemSpacing.x);
					break;
				}

				if (ImGui::Button(CS_XOR("Update##apply_gloves_and_skins"))) {
					g_glove_changer->should_update = true;
					g_skin_changer->should_update = true;
				}

				ImGui::PopStyleVar();
				ImGui::EndChild();
			}

			ImGui::BeginChild(CS_XOR("skinchanger.agent"), ImVec2{ }, true, ImGuiWindowFlags_MenuBar); {
				if (ImGui::BeginMenuBar()) {
					ImGui::TextUnformatted(CS_XOR("models"));
					ImGui::EndMenuBar();
				}

				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0));

				ImGui::Combo(CS_XOR("##skinchanger_model"), &nCurrentSubTab2, CS_XOR("Agent\0Custom model\0"));

				switch (nCurrentSubTab2) {
				case 0: // agents

					ImGui::Checkbox(CS_XOR("Enabled##agent"), &Config::SkinChanger::agent_changer.m_enabled);

					ImGui::Indent(style.ItemSpacing.x);
					{

						ImGui::BeginDisabled(!Config::SkinChanger::agent_changer.m_enabled);
						{
							const char* preview_value = (Config::SkinChanger::agent_changer.m_agent < (int)g_item_schema->agent_names_cstr.size()) ? g_item_schema->agent_names_cstr[Config::SkinChanger::agent_changer.m_agent] : CS_XOR("");

							if (ImGui::BeginCombo(CS_XOR("Agent Model"), preview_value)) {
								for (int i = 0; i < (int)g_item_schema->agent_names_cstr.size(); i++) {
									const bool is_selected = (Config::SkinChanger::agent_changer.m_agent == i);

									ImGui::PushID(i);

									if (ImGui::Selectable(g_item_schema->agent_names_cstr[i], is_selected)) {
										Config::SkinChanger::agent_changer.m_agent = i;
									}

									if (ImGui::IsItemHovered() && g_item_schema->agents[i].image != nullptr) {
										const static float spacing = style.ItemSpacing.x;
										const static float rounding = 0.f;

										const ImVec2 image_size_raw = g_item_schema->agents[i].image->GetImageSize();
										//const ImVec2 image_size_raw {512, 384};
										if (image_size_raw.x != 0 && image_size_raw.y != 0) {

											const ImVec2 window_position = ImGui::GetWindowPos();
											const ImVec2 window_size = ImGui::GetWindowSize();
											const ImVec2 image_size = ImVec2(window_size.y * image_size_raw.x / image_size_raw.y, window_size.y);

											ImRect hint_bb(window_position + ImVec2(spacing + window_size.x, 0), window_position + ImVec2(window_size.x + image_size.x + spacing, image_size.y));

											ImGui::PushClipRect(hint_bb.Min, hint_bb.Max, true);
											ImGui::GetForegroundDrawList()->AddRectFilled(hint_bb.Min, hint_bb.Max, ImGui::GetColorU32(ImGuiCol_PopupBg), rounding);
											ImGui::GetForegroundDrawList()->AddRect(hint_bb.Min, hint_bb.Max, ImGui::GetColorU32(ImGuiCol_Border), rounding);
											ImGui::GetForegroundDrawList()->AddImage((ImTextureID)g_item_schema->agents[i].image->GetNativeTexture(), hint_bb.Min, hint_bb.Max);
											ImGui::PopClipRect();
										}
									}

									if (is_selected)
										ImGui::SetItemDefaultFocus();

									ImGui::PopID();
								}
								ImGui::EndCombo();
							}
						}
						ImGui::EndDisabled();
					}
					ImGui::Unindent(style.ItemSpacing.x);

					break;
				case 1: // custom model

					ImGui::Checkbox(CS_XOR("Enabled##custom_model"), &Config::SkinChanger::custom_model.m_enabled);

					ImGui::Indent(style.ItemSpacing.x);
					{

						ImGui::BeginDisabled(!Config::SkinChanger::custom_model.m_enabled);
						{
							ImGui::Text(CS_XOR("Player Model Path"));
							ImGui::InputText(CS_XOR("##CustomModel"), &Config::SkinChanger::custom_model.m_model_path);
							if (ImGui::Button(CS_XOR("Apply Model")))
							{
								Config::SkinChanger::custom_model.m_should_update = true;
							}

							ImGui::Text(CS_XOR("Mesh groups(ThirdPerson)"));
							ImGui::MultiCombo(CS_XOR("##MeshgroupsTP"), g_agent_changer->custom_model_groups.MeshNames.data(), g_agent_changer->custom_model_groups.MeshBools, g_agent_changer->custom_model_groups.MeshNames.size());
							ImGui::Text(CS_XOR("Mesh groups(FirstPerson)"));
							ImGui::MultiCombo(CS_XOR("##MeshgroupsFP"), g_agent_changer->custom_viewmodel_groups.MeshNames.data(), g_agent_changer->custom_viewmodel_groups.MeshBools, g_agent_changer->custom_viewmodel_groups.MeshNames.size());
						}
						ImGui::EndDisabled();
					}
					ImGui::Unindent(style.ItemSpacing.x);

					break;
				}

				ImGui::PopStyleVar();
				ImGui::EndChild();
			}
		}
		ImGui::NextColumn();
		{
			ImGui::BeginChild(CS_XOR("skinchanger.skin_selection"), ImVec2{}, true, ImGuiWindowFlags_MenuBar);
			{
				if (ImGui::BeginMenuBar()) {
					ImGui::TextUnformatted(CS_XOR("skins"));
					ImGui::EndMenuBar();
				}

				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0));

				switch (nCurrentSubTab) {
				case 0: // knife
					ImGui::BeginDisabled(!Config::SkinChanger::knife_changer.m_enabled);
					{
						static int last_knife = 0;
						static ImGuiTextFilter filter;
						uint16_t selected_knife = 0;

						if (Config::SkinChanger::knife_changer.m_knife < (int)g_item_schema->knives.size()) {
							selected_knife = g_item_schema->knives[Config::SkinChanger::knife_changer.m_knife].definition_index;
						}

						if (last_knife != Config::SkinChanger::knife_changer.m_knife) {
							Config::SkinChanger::knife_changer.m_paint_kit = 0;
							last_knife = Config::SkinChanger::knife_changer.m_knife;
						}

						const bool are_settings_visible = selected_knife > 0 && selected_knife != WEAPON_KNIFE_T && selected_knife != WEAPON_KNIFE && Config::SkinChanger::knife_changer.m_knife;

						ImGui::BeginDisabled(!are_settings_visible);
						{
							DrawSkinsList(CS_XOR("##KnifeSkin"), filter, CS_XOR("##FilterKnife"), selected_knife, Config::SkinChanger::knife_changer.m_paint_kit);

							ImGui::BeginDisabled(!Config::SkinChanger::knife_changer.m_paint_kit);
							{
								const float group_w = ImGui::GetContentRegionAvail().x - style.FramePadding.x + style.ScrollbarSize;

								ImGui::Text(CS_XOR("Wear"));
								ImGui::Indent(style.ItemSpacing.x);
								{
									ImGui::SliderFloat(CS_XOR("##Wear"), &Config::SkinChanger::knife_changer.m_wear, 0.0f, 1.0f, CS_XOR("%.4f"));
								}
								ImGui::Unindent(style.ItemSpacing.x);

								ImGui::Text(CS_XOR("Seed"));
								ImGui::Indent(style.ItemSpacing.x);
								{
									ImGui::InputInt(CS_XOR("##Seed"), &Config::SkinChanger::knife_changer.m_seed, 0, 0);
								}
								ImGui::Unindent(style.ItemSpacing.x);

								ImGui::Text(CS_XOR("Custom Name"));
								ImGui::Indent(style.ItemSpacing.x);
								{
									ImGui::InputText(CS_XOR("##CustomName"), Config::SkinChanger::knife_changer.m_custom_name,
										sizeof(Config::SkinChanger::knife_changer.m_custom_name));
								}
								ImGui::Unindent(style.ItemSpacing.x);

								ImGui::Checkbox(CS_XOR("Enable Custom Color##Knife"), &Config::SkinChanger::knife_changer.m_custom_color);
								if (Config::SkinChanger::knife_changer.m_custom_color)
								{
									ImGui::SameLine(group_w);
									ImGui::ColorEdit4(CS_XOR("##modulate1knife"), Config::SkinChanger::knife_changer.m_color1, NoAlpha);
									ImGui::SameLine(group_w - ImGui::GetFrameHeight() - style.FramePadding.x);
									ImGui::ColorEdit4(CS_XOR("##modulate2knife"), Config::SkinChanger::knife_changer.m_color2, NoAlpha);
									ImGui::SameLine(group_w - (ImGui::GetFrameHeight() + style.FramePadding.x) * 2);
									ImGui::ColorEdit4(CS_XOR("##modulate3knife"), Config::SkinChanger::knife_changer.m_color3, NoAlpha);
									ImGui::SameLine(group_w - (ImGui::GetFrameHeight() + style.FramePadding.x) * 3);
									ImGui::ColorEdit4(CS_XOR("##modulate4knife"), Config::SkinChanger::knife_changer.m_color4, NoAlpha);
								}
							}
							ImGui::EndDisabled();
						}
						ImGui::EndDisabled();
					}
					ImGui::EndDisabled();
					break;
				case 1: // glove
					ImGui::BeginDisabled(!Config::SkinChanger::glove_changer.m_enabled);
					{
						static int last_glove = 0;
						static ImGuiTextFilter filter;
						uint16_t selected_glove = 0;

						if (Config::SkinChanger::glove_changer.m_glove < (int)g_item_schema->gloves.size()) {
							selected_glove = g_item_schema->gloves[Config::SkinChanger::glove_changer.m_glove].definition_index;
						}

						if (last_glove != Config::SkinChanger::glove_changer.m_glove) {
							auto& glove_skins = g_item_schema->get_paint_kit_names_for_item(selected_glove);
							Config::SkinChanger::glove_changer.m_paint_kit = (glove_skins.size() > 1) ? 1 : 0;
							last_glove = Config::SkinChanger::glove_changer.m_glove;
						}

						ImGui::BeginDisabled(!selected_glove);
						{
							DrawSkinsList(CS_XOR("##GloveSkin"), filter, CS_XOR("##FilterGlove"), selected_glove, Config::SkinChanger::glove_changer.m_paint_kit);

							const float group_w = ImGui::GetContentRegionAvail().x - style.FramePadding.x + style.ScrollbarSize;

							ImGui::Text(CS_XOR("Wear"));
							ImGui::SliderFloat(CS_XOR("##WearGlove"), &Config::SkinChanger::glove_changer.m_wear, 0.0f, 1.0f, CS_XOR("%.4f"));

							ImGui::Text(CS_XOR("Seed"));
							ImGui::InputInt(CS_XOR("##SeedGlove"), &Config::SkinChanger::glove_changer.m_seed, 0, 0);

							//ImGui::Checkbox(CS_XOR("Enable Custom Color##Glove"), &Config::SkinChanger::glove_changer.m_custom_color);
							//if (Config::SkinChanger::glove_changer.m_custom_color)
							//{
							//	ImGui::SameLine(group_w - 20);
							//	ImGui::ColorEdit4(CS_XOR("##modulate1glove"), Config::SkinChanger::glove_changer.m_color1, NoAlpha);
							//	ImGui::SameLine(group_w - 40);
							//	ImGui::ColorEdit4(CS_XOR("##modulate2glove"), Config::SkinChanger::glove_changer.m_color2, NoAlpha);
							//	ImGui::SameLine(group_w - 60);
							//	ImGui::ColorEdit4(CS_XOR("##modulate3glove"), Config::SkinChanger::glove_changer.m_color3, NoAlpha);
							//	ImGui::SameLine(group_w - 80);
							//	ImGui::ColorEdit4(CS_XOR("##modulate4glove"), Config::SkinChanger::glove_changer.m_color4, NoAlpha);
							//}
						}
						ImGui::EndDisabled();
					}
					ImGui::EndDisabled();
					break;
				case 2: // weapon
					ImGui::BeginDisabled(!Config::SkinChanger::skin_changer.m_enabled);
					{
						static ImGuiTextFilter filter;
						uint16_t selected_weapon_def = 0;

						if (Config::SkinChanger::skin_changer.m_selected_weapon < (int)g_item_schema->weapons.size()) {
							selected_weapon_def = g_item_schema->weapons[Config::SkinChanger::skin_changer.m_selected_weapon].definition_index;
						}

						ImGui::BeginDisabled(!selected_weapon_def);
						{
							int config_index = Config::SkinChanger::skin_changer_t::get_config_index(selected_weapon_def);
							auto& weapon_skin = Config::SkinChanger::skin_changer.weapon_skins[config_index];

							DrawSkinsList(CS_XOR("##WeaponSkin"), filter, CS_XOR("##FilterSkins"), selected_weapon_def, weapon_skin.paint_kit);

							ImGui::BeginDisabled(!weapon_skin.paint_kit);
							{
								const float group_w = ImGui::GetContentRegionAvail().x - style.FramePadding.x + style.ScrollbarSize;

								ImGui::Text(CS_XOR("Wear"));
								ImGui::SliderFloat(CS_XOR("##WearWeapon"), &weapon_skin.wear, 0.0f, 1.0f, CS_XOR("%.4f"));

								ImGui::Text(CS_XOR("Seed"));
								ImGui::InputInt(CS_XOR("##SeedWeapon"), &weapon_skin.seed, 0, 0);

								ImGui::Text(CS_XOR("Custom Name"));
								ImGui::InputText(CS_XOR("##CustomNameWeapon"), weapon_skin.custom_name,
									sizeof(weapon_skin.custom_name));

								ImGui::Checkbox(CS_XOR("Enable Custom Color##Skin"), &weapon_skin.m_custom_color);
								if (weapon_skin.m_custom_color)
								{
									ImGui::SameLine(group_w);
									ImGui::ColorEdit4(CS_XOR("##modulate1skin"), weapon_skin.m_color1, NoAlpha);
									ImGui::SameLine(group_w - ImGui::GetFrameHeight() - style.FramePadding.x);
									ImGui::ColorEdit4(CS_XOR("##modulate2skin"), weapon_skin.m_color2, NoAlpha);
									ImGui::SameLine(group_w - (ImGui::GetFrameHeight() + style.FramePadding.x) * 2);
									ImGui::ColorEdit4(CS_XOR("##modulate3skin"), weapon_skin.m_color3, NoAlpha);
									ImGui::SameLine(group_w - (ImGui::GetFrameHeight() + style.FramePadding.x) * 3);
									ImGui::ColorEdit4(CS_XOR("##modulate4skin"), weapon_skin.m_color4, NoAlpha);
								}
							}
							ImGui::EndDisabled();
						}
						ImGui::EndDisabled();
					}
					ImGui::EndDisabled();
					break;
				}

				ImGui::PopStyleVar();
				ImGui::EndChild();
			}
		}
		ImGui::Columns(1);
	}
}