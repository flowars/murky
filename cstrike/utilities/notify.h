#pragma once

// used: [stl] vector
#include <vector>
// used: draw wrapper
#include "draw.h"

namespace NOTIFY
{
	inline static const float GetTime() noexcept
	{
		return static_cast<float>(clock() / 1000.f);
	}

	struct Notification {
		Notification(std::string _text, Color_t __color = Color_t(255, 255, 255)) {
			Text = _text;
			Color = __color;
			Time = GetTime();
		}

		std::string Text;
		Color_t Color;
		float Time;
	};

	inline std::vector<Notification> NotificationList;

	inline void Add(const std::string& Text, const Color_t& Color = Color_t(255, 255, 255))
	{
		NotificationList.push_back(Notification(Text, Color));
	}

	void Notifications(); // render
}