#pragma once

// used: std::fmodf
#include <cmath>
// used: TIME_TO_TICKS
#include "../../core/interfaces.h"

struct TimeStamp_t {
	int m_iTick{ };
	float m_flFrac{ };

	TimeStamp_t(int tick, const float frac) : m_iTick(tick), m_flFrac(frac) {
		if (m_flFrac < 1.f) {
			if (m_flFrac <= 0.f)
				m_flFrac = 0.f;
		}
		else {
			m_iTick++;
			m_flFrac = 0.f;
		}
	}

	TimeStamp_t(float time) {
		auto temp = std::fmodf(time, 0.015625f);
		m_flFrac = temp * 64;
		m_iTick = TIME_TO_TICKS(time - temp);
		Normalize();
	}

	void Normalize() {
		if (m_flFrac < 1.f) {
			if (m_flFrac <= 0.f)
				m_flFrac = 0.f;
		}
		else {
			m_iTick++;
			m_flFrac = 0.f;
		}
	}

	TimeStamp_t operator-(const TimeStamp_t& other) const {
		const auto frac_temp = m_flFrac - other.m_flFrac;
		auto frac = frac_temp;
		if (frac_temp < 0.f) {
			frac += 1.f;
		}
		auto tick = m_iTick - other.m_iTick - 1;
		if (frac_temp >= 0.f)
			tick = m_iTick - other.m_iTick;
		return { tick, frac };
	}

	TimeStamp_t operator+(const TimeStamp_t& other) const {
		const auto frac_temp = m_flFrac + other.m_flFrac;
		auto frac = frac_temp;
		if (frac_temp > 1.f) {
			frac -= 1.f;
		}
		auto tick = m_iTick + other.m_iTick + 1;
		if (frac_temp <= 1.f)
			tick = m_iTick + other.m_iTick;
		return { tick, frac };
	}

	bool operator<(const TimeStamp_t& other) const {
		if (m_iTick > other.m_iTick)
			return false;
		if (m_iTick >= other.m_iTick)
			return other.m_flFrac > m_flFrac;
		return false;
	}

	float ToTime() const {
		return static_cast<float>(m_iTick) * 0.015625f + m_flFrac * 0.015625;
	}
};