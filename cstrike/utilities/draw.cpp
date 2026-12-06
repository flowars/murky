#include "draw.h"

// used: cheat variables
#include "../core/config.h"
// used: viewmatrix
#include "../core/sdk.h"

// used: m_deg2rad
#include "math.h"
// used: memoryset
#include "crt.h"
// used: ipt
#include "inputsystem.h"

// used: [ext] imgui
#include "../../dependencies/imgui/imgui_freetype.h"
#include "../../dependencies/imgui/imgui_impl_dx11.h"
#include "../../dependencies/imgui/imgui_impl_win32.h"

// used: iinputsystem
#include "../core/interfaces.h"
#include "../sdk/interfaces/iinputsystem.h"
// used: bMainWindowOpened
#include "../core/menu.h"

// used: hkIsRelativeMouseMode.GetOriginal();
#include "../core/hooks.h"

static const std::string arrKeyNames[] = {
	CS_XOR("none"),
	CS_XOR("mouse 1"), CS_XOR("mouse 2"), CS_XOR("cancel"), CS_XOR("mouse 3"), CS_XOR("mouse 4"), CS_XOR("mouse 5"), CS_XOR(""),
	CS_XOR("backspace"), CS_XOR("tab"), CS_XOR(""), CS_XOR(""), CS_XOR("clear"), CS_XOR("enter"), CS_XOR(""), CS_XOR(""),
	CS_XOR("shift"), CS_XOR("control"), CS_XOR("alt"), CS_XOR("pause"), CS_XOR("caps"), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR("escape"), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR("space"), CS_XOR("page up"), CS_XOR("page down"),
	CS_XOR("end"), CS_XOR("home"), CS_XOR("left"), CS_XOR("up"), CS_XOR("right"), CS_XOR("down"), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR("print"), CS_XOR("insert"), CS_XOR("delete"), CS_XOR(""),
	CS_XOR("0"), CS_XOR("1"), CS_XOR("2"), CS_XOR("3"), CS_XOR("4"), CS_XOR("5"), CS_XOR("6"), CS_XOR("7"), CS_XOR("8"), CS_XOR("9"),
	CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR("a"), CS_XOR("b"), CS_XOR("c"), CS_XOR("d"), CS_XOR("e"), CS_XOR("f"), CS_XOR("g"), CS_XOR("h"), CS_XOR("i"), CS_XOR("j"), CS_XOR("k"),
	CS_XOR("l"), CS_XOR("m"), CS_XOR("n"), CS_XOR("o"), CS_XOR("p"), CS_XOR("q"), CS_XOR("r"), CS_XOR("s"), CS_XOR("t"), CS_XOR("u"),
	CS_XOR("v"), CS_XOR("w"), CS_XOR("x"), CS_XOR("y"), CS_XOR("z"), CS_XOR("lwin"), CS_XOR("rwin"), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR("num0"), CS_XOR("num1"), CS_XOR("num2"), CS_XOR("num3"), CS_XOR("num4"), CS_XOR("num5"),
	CS_XOR("num6"), CS_XOR("num7"), CS_XOR("num8"), CS_XOR("num9"),
	CS_XOR("*"), CS_XOR("+"), CS_XOR(""), CS_XOR("-"), CS_XOR("."), CS_XOR("/"),
	CS_XOR("f1"), CS_XOR("f2"), CS_XOR("f3"), CS_XOR("f4"), CS_XOR("f5"), CS_XOR("f6"), CS_XOR("f7"), CS_XOR("f8"),
	CS_XOR("f9"), CS_XOR("f10"), CS_XOR("f11"), CS_XOR("f12"), CS_XOR("f13"), CS_XOR("f14"), CS_XOR("f15"), CS_XOR("f16"),
	CS_XOR("f17"), CS_XOR("f18"), CS_XOR("f19"), CS_XOR("f20"), CS_XOR("f21"), CS_XOR("f22"), CS_XOR("f23"), CS_XOR("f24"),
	CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR("num lock"), CS_XOR("scroll lock"),
	CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""), CS_XOR(""),
	CS_XOR("lshift"), CS_XOR("rshift"), CS_XOR("lctrl"),
	CS_XOR("rctrl"), CS_XOR("lmenu"), CS_XOR("rmenu")
};

bool ImGui::HotKey(const char* szLabel, unsigned int* pValue, const int& padding)
{
	ImGuiContext& g = *GImGui;
	ImGuiWindow* pWindow = g.CurrentWindow;

	if (pWindow->SkipItems)
		return false;

	ImGuiIO& io = g.IO;
	const ImGuiStyle& style = g.Style;
	const ImGuiID nIndex = pWindow->GetID(szLabel);

	const ImVec2 LabelSize = CalcTextSize(arrKeyNames[*pValue].c_str());
	const ImVec2 Probel = CalcTextSize(CS_XOR(" "));

	const ImVec2 FullItemSize = LabelSize + ImVec2(Probel.x * 4, 0.f);

	const float Padding = ImGui::GetWindowContentRegionMax().x - FullItemSize.x;
	SameLine(Padding - padding);

	const ImRect rectFrame(pWindow->DC.CursorPos, pWindow->DC.CursorPos + FullItemSize);
	const ImRect rectTotal(rectFrame.Min, rectFrame.Max);

	ItemSize(rectTotal, style.FramePadding.y);
	if (!ItemAdd(rectTotal, nIndex, &rectFrame))
		return false;

	const bool bHovered = ItemHoverable(rectFrame, nIndex);
	if (bHovered)
	{
		SetHoveredID(nIndex);
		g.MouseCursor = ImGuiMouseCursor_TextInput;
	}

	const bool bClicked = bHovered && io.MouseClicked[0];
	const bool bDoubleClicked = bHovered && io.MouseDoubleClicked[0];
	if (bClicked || bDoubleClicked)
	{
		if (g.ActiveId != nIndex)
		{
			CRT::MemorySet(io.MouseDown, 0, sizeof(io.MouseDown));
			CRT::MemorySet(io.KeysDown, 0, sizeof(io.KeysDown));
			*pValue = 0U;
		}

		SetActiveID(nIndex, pWindow);
		FocusWindow(pWindow);
	}

	bool bValueChanged = false;
	if (unsigned int nKey = *pValue; g.ActiveId == nIndex)
	{
		for (int n = 0; n < IM_ARRAYSIZE(io.MouseDown); n++)
		{
			if (IsMouseDown(n))
			{
				switch (n)
				{
				case 0:
					nKey = VK_LBUTTON;
					break;
				case 1:
					nKey = VK_RBUTTON;
					break;
				case 2:
					nKey = VK_MBUTTON;
					break;
				case 3:
					nKey = VK_XBUTTON1;
					break;
				case 4:
					nKey = VK_XBUTTON2;
					break;
				}

				bValueChanged = true;
				ClearActiveID();
			}
		}

		if (!bValueChanged)
		{
			for (int n = VK_BACK; n <= VK_RMENU; n++)
			{
				if (IsKeyDown((ImGuiKey)n))
				{
					nKey = n;
					bValueChanged = true;
					ClearActiveID();
				}
			}
		}

		if (IsKeyPressed(ImGuiKey_Escape))
		{
			*pValue = 0U;
			ClearActiveID();
		}
		else
			*pValue = nKey;
	}

	char szBuffer[64] = {};
	char* szBufferEnd = CRT::StringCopy(szBuffer, CS_XOR(""));

	if (*pValue != 0 && g.ActiveId != nIndex)
		szBufferEnd = CRT::StringCat(szBufferEnd, arrKeyNames[*pValue].c_str());
	else if (g.ActiveId == nIndex)
		szBufferEnd = CRT::StringCat(szBufferEnd, CS_XOR("press"));
	else
		szBufferEnd = CRT::StringCat(szBufferEnd, CS_XOR("none"));

	// modified by murky
	PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, -1));

	const ImVec2 vecBufferSize = CalcTextSize(szBuffer);
	RenderFrame(ImVec2(rectFrame.Min.x, rectTotal.Min.y), ImVec2(rectFrame.Max.x, rectTotal.Min.y + style.FramePadding.y + vecBufferSize.y), GetColorU32((bHovered || bClicked || bDoubleClicked) ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), true, style.FrameRounding);
	pWindow->DrawList->AddText(ImVec2(rectFrame.Min.x + Probel.x * 2, rectTotal.Min.y + style.FramePadding.y), GetColorU32(g.ActiveId == nIndex ? ImGuiCol_Text : ImGuiCol_TextDisabled), szBuffer);

	PopStyleVar();
	return bValueChanged;
}

static void* __cdecl ImGuiAllocWrapper(const std::size_t nSize, [[maybe_unused]] void* pUserData = nullptr)
{
	return MEM::HeapAlloc(nSize);
}

static void __cdecl ImGuiFreeWrapper(void* pMemory, [[maybe_unused]] void* pUserData = nullptr) noexcept
{
	MEM::HeapFree(pMemory);
}

void D::Setup()
{
	ImGui::SetAllocatorFunctions(ImGuiAllocWrapper, ImGuiFreeWrapper); // ???

	ImGui::CreateContext();
	ImGui_ImplWin32_Init(IPT::hWindow);
	ImGui_ImplDX11_Init(I::Device, I::DeviceContext);

	ImGui::StyleColorsDark();
}

void D::Destroy()
{
	if (!bInitialized)
		return;

	::Render.Destroy();

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	bInitialized = false;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

bool D::OnWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	// check is drawing initialized
	if (!bInitialized)
		return false;

	IPT::OnWndProc(hWnd, uMsg, wParam, lParam);

	// switch menu state
	if (IPT::IsKeyReleased(Config::Menu::kMenuKey))
	{
		MENU::bMainWindowOpened = !MENU::bMainWindowOpened;
	}

	// handle IsRelativeMouseMode original
	const auto oIsRelativeMouseMode = H::hkIsRelativeMouseMode.GetOriginal();
	oIsRelativeMouseMode(I::InputSystem, MENU::bMainWindowOpened ? false : MENU::bMainActive);

	// handle ImGui's window messages and block game's input if menu is opened
	return ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam) || MENU::bMainWindowOpened;
}

void D::NewFrame()
{
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}

void D::Render()
{
	ImGui::EndFrame();
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void CImGuiRender::Setup()
{
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	io.MouseDrawCursor = false;

	ImGuiStyle& Style = ImGui::GetStyle();

	//WARNING: this rounding applies both to sliders and scrollbar
	Style.GrabRounding = 0.f;

	//scrollbar
	Style.ScrollbarSize = 1.f;
	Style.ScrollbarRounding = 0.f;

	ImFontConfig NoAntiAliasing;
	NoAntiAliasing.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_MonoHinting | ImGuiFreeTypeBuilderFlags_Monochrome;

	// all font ranges possible (i got pissed by corny ahh japanese names not working)
	ImFontGlyphRangesBuilder Builder;
	Builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
	Builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
	Builder.AddRanges(io.Fonts->GetGlyphRangesThai());
	Builder.AddRanges(io.Fonts->GetGlyphRangesVietnamese());
	Builder.AddRanges(io.Fonts->GetGlyphRangesKorean());
	Builder.AddRanges(io.Fonts->GetGlyphRangesChineseFull());
	Builder.AddRanges(io.Fonts->GetGlyphRangesJapanese());

	ImVector<ImWchar> AllRanges;
	Builder.BuildRanges(&AllRanges);

	FONT::pMenu = io.Fonts->AddFontFromFileTTF(FONT::TahomaDir.c_str(), 12, &NoAntiAliasing, AllRanges.Data);
	FONT::pVisual = io.Fonts->AddFontFromFileTTF(FONT::TahomaBoldDir.c_str(), 12, &NoAntiAliasing, AllRanges.Data);
	FONT::pSpectatorList = io.Fonts->AddFontFromFileTTF(FONT::TahomaDir.c_str(), 13, &NoAntiAliasing, AllRanges.Data);
	FONT::pExtra = io.Fonts->AddFontFromFileTTF(FONT::VerdanaBoldDir.c_str(), 28, nullptr, AllRanges.Data);

	ImGuiFreeType::BuildFontAtlas(io.Fonts);
}

void CImGuiRender::ClearData()
{
	if (!m_draw_data.empty())
		m_draw_data.clear();
}

void CImGuiRender::SwapData()
{
	std::unique_lock<std::shared_mutex> lock{ m_mutex };
	m_draw_data.swap(m_draw_data_safe);
}

bool CImGuiRender::WorldToScreen(const Vector_t& vecOrigin, ImVec2* pvecScreen)
{
	const float flWidth = SDK::ViewMatrix[3][0] * vecOrigin.x + SDK::ViewMatrix[3][1] * vecOrigin.y + SDK::ViewMatrix[3][2] * vecOrigin.z + SDK::ViewMatrix[3][3];

	// check is point can't fit on screen, because it's behind us
	if (flWidth < 0.001f)
		return false;

	// compute the scene coordinates of a point in 3D
	const float flInverse = 1.0f / flWidth;
	pvecScreen->x = (SDK::ViewMatrix[0][0] * vecOrigin.x + SDK::ViewMatrix[0][1] * vecOrigin.y + SDK::ViewMatrix[0][2] * vecOrigin.z + SDK::ViewMatrix[0][3]) * flInverse;
	pvecScreen->y = (SDK::ViewMatrix[1][0] * vecOrigin.x + SDK::ViewMatrix[1][1] * vecOrigin.y + SDK::ViewMatrix[1][2] * vecOrigin.z + SDK::ViewMatrix[1][3]) * flInverse;

	// screen transform
	// get the screen position in pixels of given point
	const ImVec2 vecDisplaySize = ImGui::GetIO().DisplaySize;
	pvecScreen->x = (vecDisplaySize.x * 0.5f) + (pvecScreen->x * vecDisplaySize.x) * 0.5f;
	pvecScreen->y = (vecDisplaySize.y * 0.5f) - (pvecScreen->y * vecDisplaySize.y) * 0.5f;
	return true;
}

void CImGuiRender::DrawRect(const float x, const float y, const float w, const float h, const Color_t& color, const ImDrawFlags flags, const float thickness)
{
	m_draw_data.emplace_back(std::make_unique<drawing::Rectangle>(ImVec2{ x, y }, ImVec2{ x + w, y + h }, Color_t::U32(color), 0.0f, flags, thickness));
}

void CImGuiRender::DrawCornerBox(const float x, const float y, const float w, const float h, const Color_t& color)
{
	Render.DrawLine(x, y, x, y + (h / Config::Visuals::flCornerLengthDropped), color);
	Render.DrawLine(x, y, x + (w / Config::Visuals::flCornerLengthDropped), y, color);
	Render.DrawLine(x + w, y, x + w - (w / Config::Visuals::flCornerLengthDropped), y, color);
	Render.DrawLine(x + w, y, x + w, y + (h / Config::Visuals::flCornerLengthDropped), color);
	Render.DrawLine(x, y + h, x + (w / Config::Visuals::flCornerLengthDropped), y + h, color);
	Render.DrawLine(x, y + h, x, y + h - (h / Config::Visuals::flCornerLengthDropped), color);
	Render.DrawLine(x + w, y + h, x + w - (w / Config::Visuals::flCornerLengthDropped), y + h, color);
	Render.DrawLine(x + w, y + h, x + w, y + h - (h / Config::Visuals::flCornerLengthDropped), color);
}

void CImGuiRender::DrawRectFilled(const float x, const float y, const float w, const float h, const Color_t& color, const ImDrawFlags flags)
{
	m_draw_data.emplace_back(std::make_unique<drawing::RectangleFilled>(ImVec2{ x, y }, ImVec2{ x + w, y + h }, Color_t::U32(color), 0.0f, flags));
}

void CImGuiRender::DrawRectFilledGradient(const float x, const float y, const float w, const float h, const Color_t& colUprLeft, const Color_t& colUprRight, const Color_t& colBotRight, const Color_t& colBotLeft)
{
	m_draw_data.emplace_back(std::make_unique<drawing::RectangleMultiColor>(ImVec2{ x, y }, ImVec2{ x + w, y + h },
		Color_t::U32(colUprLeft), Color_t::U32(colUprRight), Color_t::U32(colBotRight), Color_t::U32(colBotLeft)));
}

void CImGuiRender::DrawLine(const float x, const float y, const float x2, const float y2, const Color_t& color, const float thickness)
{
	m_draw_data.emplace_back(std::make_unique<drawing::Line>(ImVec2{ x, y }, ImVec2{ x2, y2 }, Color_t::U32(color), thickness));
}

void CImGuiRender::DrawCircle(const float x, const float y, const float radius, const int points, const Color_t& color, const float thickness)
{
	m_draw_data.emplace_back(std::make_unique<drawing::Circle>(ImVec2{ x, y }, radius, points, Color_t::U32(color), thickness));
}

void CImGuiRender::DrawCircleFilled(const float x, const float y, const float radius, const int points, const Color_t& color)
{
	m_draw_data.emplace_back(std::make_unique<drawing::CircleFilled>(ImVec2{ x, y }, radius, points, Color_t::U32(color)));
}

int CImGuiRender::GetTextSize(std::string_view text, ImFont* font, float wrap_width, float font_size)
{
	const auto font_ptr = font;

	if (font_size < 0.0f)
		font_size = font_ptr->FontSize;

	const auto text_size = font_ptr->CalcTextSizeA(font_size, 10.0e+10f, wrap_width, text.data());

	return { static_cast<int>(text_size.x) };
}

ImVec2 CImGuiRender::MeasureText(std::string_view text, ImFont* font, float font_size)
{
	const auto font_ptr = font;

	if (font_size < 0.0f)
		font_size = font_ptr->FontSize;

	const auto text_size = font_ptr->CalcTextSizeA(font_size, 10.0e+10f, 0.0f, text.data());

	return { (float)text_size.x, (float)text_size.y };
	return { (float)text_size.x, (float)text_size.y };
}

void CImGuiRender::Text(const float x, const float y, const float fontSize, ImFont* font, const std::string& text, const bool centered, const Color_t& color, const bool dropShadow, const bool outline)
{
	m_draw_data.emplace_back(std::make_unique<drawing::TextSize>(fontSize, font, ImVec2{ x, y }, Color_t::U32(color), text, dropShadow, centered, outline));
}

void CImGuiRender::RenderPresent(ImDrawList* draw)
{
	std::unique_lock<std::shared_mutex> lock{ m_mutex };

	if (m_draw_data_safe.empty())
		return;

	for (const auto& data : m_draw_data_safe)
		data->draw(draw);
}

void CImGuiRender::AddToRender(const std::function<void()>& fun)
{
	ClearData();
	fun();
	SwapData();
}