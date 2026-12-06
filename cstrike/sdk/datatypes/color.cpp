#include "color.h"
#include "../../../dependencies/imgui/imgui.h"

Color_t Color_t::GetColorEditAlpha(const float amount) const
{
	Color_t clr = *this;
	clr.at(3) = amount;
	return clr;
}

Color_t Color_t::GetColorEditAlpha_INT(const int amount) const
{
	Color_t clr = *this;
	clr.at(3) = amount / 255.0f;
	return clr;
}

ImVec4 Color_t::GetImguiColor(const Color_t& color)
{
	return ImVec4{ color.r(), color.g(), color.b(), color.a() };
}

ImU32 Color_t::U32(const Color_t& color)
{
	return ImGui::GetColorU32(Color_t::GetImguiColor(color));
}

Color_t Color_t::HealthBased(uint8_t health, uint8_t alpha)
{
	int g = static_cast<int>(health * 2.55f);
	int r = 255 - g;
	return Color_t(r, g, 0, alpha);
}
