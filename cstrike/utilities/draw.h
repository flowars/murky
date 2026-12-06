#pragma once

#include <d3d11.h>
#include <deque>
#include <shared_mutex>
#include <functional>

#include "../common.h"

#include "../sdk/datatypes/color.h"
#include "../sdk/datatypes/vector.h"
#include "structures.h"

#include "../../dependencies/imgui/imgui.h"
#include "../../dependencies/imgui/imgui_internal.h"

/*
 * FONTS
 */
namespace FONT
{
	inline ImFont* pMenu;
	inline ImFont* pExtra;
	inline ImFont* pVisual;
	inline ImFont* pSpectatorList;

	inline const std::string TahomaDir = CS_XOR("C:\\Windows\\Fonts\\Tahoma.ttf");
	inline const std::string TahomaBoldDir = CS_XOR("C:\\Windows\\Fonts\\Tahomabd.ttf");
	inline const std::string VerdanaDir = CS_XOR("C:\\Windows\\Fonts\\Verdanab.ttf");
	inline const std::string VerdanaBoldDir = CS_XOR("C:\\Windows\\Fonts\\Verdanab.ttf");
}

// extended imgui functionality
namespace ImGui
{
	bool HotKey(const char* szLabel, unsigned int* pValue, const int& padding = 0);
}

namespace D
{
	void Setup();
	void Destroy();

	bool OnWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	void NewFrame();
	void Render();

	inline bool bInitialized = false;
	inline float Width;
	inline float Height;
}

class CImGuiRender
{
public:
	void Setup();
	void Destroy() { ClearData(); };

	void RenderPresent(ImDrawList* draw);
	void AddToRender(const std::function<void()>& fun);

	bool WorldToScreen(const Vector_t& vecOrigin, ImVec2* pvecScreen);

	void DrawRect(const float x, const float y, const float w, const float h, const Color_t& color, const ImDrawFlags flags = 0, const float thickness = 1.0f);
	void DrawCornerBox(const float x, const float y, const float w, const float h, const Color_t& color);
	void DrawRectFilled(const float x, const float y, const float w, const float h, const Color_t& color, const ImDrawFlags flags = 0);
	void DrawRectFilledGradient(const float x, const float y, const float w, const float h, const Color_t& colUprLeft, const Color_t& colUprRight, const Color_t& colBotRight, const Color_t& colBotLeft);
	void DrawLine(const float x, const float y, const float x2, const float y2, const Color_t& color, const float thickness = 1.0f);
	void DrawCircle(const float x, const float y, const float radius, const int points, const Color_t& color, const float thickness = 1.0f);
	void DrawCircleFilled(const float x, const float y, const float radius, const int points, const Color_t& color);
	int GetTextSize(std::string_view text, ImFont* font, float wrap_width = 0.0f, float font_size = -1.0f);
	ImVec2 MeasureText(std::string_view text, ImFont* font, float font_size);
	void Text(const float x, const float y, const float fontSize, ImFont* font, const std::string& text, const bool centered, const Color_t& color, const bool dropShadow, const bool outline);

private:
	void ClearData();
	void SwapData();

	std::deque<std::unique_ptr<drawing::Draw>> m_draw_data;
	std::deque<std::unique_ptr<drawing::Draw>> m_draw_data_safe;
	std::shared_mutex m_mutex;
};
inline CImGuiRender Render;