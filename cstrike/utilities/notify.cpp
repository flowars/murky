#include "notify.h"

// used: std::clamp
#include <algorithm>

void NOTIFY::Notifications() {
	const static float IdleTime = 4.f;
	const static float FadeTime = 0.6f;

	static const int padding{ 2 };

	if (NotificationList.empty())
		return;

	for (auto i = 0; i < NotificationList.size(); i++) {
		const Notification* Notification = &NotificationList[i];

		const float TimeLeft = GetTime() - (Notification->Time + IdleTime);
		const float Alpha = std::clamp(1.f - (TimeLeft / FadeTime), 0.f, 1.f); // for text

		if (!Alpha) {
			NotificationList.erase(NotificationList.begin() + i);
			i--;
			continue;
		}

		const ImVec2 TextSize = Render.MeasureText(Notification->Text, FONT::pMenu, FONT::pMenu->FontSize);
		const ImVec2 TextPosition = ImVec2(padding + 1 /*for some reason some letters make the padding 1 instead of hardcoded 2*/, padding + (i * (TextSize.y + padding)));

		Render.Text(TextPosition.x, TextPosition.y,
			FONT::pMenu->FontSize, FONT::pMenu,
			Notification->Text,
			false,
			Color_t(Notification->Color.r(), Notification->Color.g(), Notification->Color.b(), Alpha),
			false, true);
	}
}