#pragma once

// used: [stl] vector
#include <vector>

#include "../common.h"

// used: [ext] imgui, draw, animation
#include "../utilities/draw.h"

class CTab
{
public:
	std::string szName;
	void (*pRenderFunction)();
};

namespace MENU
{
	void RenderMainWindow();
	void RenderWatermark();

	inline bool bMainWindowOpened = false;
	inline bool bMainActive = false;
	inline int nCurrentMainTab = 0;
}

namespace T
{
	void Render(const char* szTabBar, const CTab* arrTabs, const unsigned long long nTabsCount, int* nCurrentTab, ImGuiTabBarFlags flags = ImGuiTabBarFlags_NoCloseWithMiddleMouseButton | ImGuiTabBarFlags_NoTooltip);

	void LegitBot();
	void Visuals();
	void Miscellaneous();
	void SkinsChanger();
}
