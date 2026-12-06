#pragma once

#include <cstdint>
#include <d3d9.h>
#include <stdexcept>
#include <array>
#include <bit>

using ImU32 = unsigned int;
struct ImVec4;

struct Color_B
{
	Color_B() = default;

	// 8-bit color constructor (in: [0 .. 255])
	constexpr Color_B(const std::uint8_t r, const std::uint8_t g, const std::uint8_t b, const std::uint8_t a = 255) :
		r(r), g(g), b(b), a(a) {
	}

	// 8-bit color constructor (in: [0 .. 255])
	constexpr Color_B(const int r, const int g, const int b, const int a = 255) :
		r(static_cast<std::uint8_t>(r)), g(static_cast<std::uint8_t>(g)), b(static_cast<std::uint8_t>(b)), a(static_cast<std::uint8_t>(a)) {
	}

	// 32-bit color constructor (in: [0.0 .. 1.0])
	constexpr Color_B(const float r, const float g, const float b, const float a = 1.0f) :
		r(static_cast<std::uint8_t>(r * 255.f)), g(static_cast<std::uint8_t>(g * 255.f)), b(static_cast<std::uint8_t>(b * 255.f)), a(static_cast<std::uint8_t>(a * 255.f)) {
	}

	std::uint8_t r = 0U, g = 0U, b = 0U, a = 0U;
};

class Color_t
{
public:
	Color_t() = default;

	constexpr Color_t(float r, float g, float b, float a = 1.0f)
	{
		SetColor(r, g, b, a);
	}

	constexpr Color_t(int r, int g, int b, int a = 255)
	{
		SetColor(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
	}

	constexpr Color_t(const std::array<float, 4>& colArr)
	{
		SetColor(colArr.at(0), colArr.at(1), colArr.at(2), colArr.at(3));
	}

	constexpr Color_t(float colArr[4])
	{
		SetColor(colArr[0], colArr[1], colArr[2], colArr[3]);
	}

	constexpr Color_t(const Color_t& col, float alpha)
	{
		SetColor(col.r(), col.g(), col.b(), alpha);
	}

	constexpr void SetColor(float r, float g, float b, float a = 1.0f)
	{
		m_color.at(0) = r;
		m_color.at(1) = g;
		m_color.at(2) = b;
		m_color.at(3) = a;
	}

	constexpr void SetAlpha(float a)
	{
		m_color.at(3) = a;
	}

	constexpr void SetAlphaInt(int a)
	{
		m_color.at(3) = a / 255.0f;
	}

	constexpr auto Get() const
	{
		return m_color;
	}

	constexpr auto& GetRef()
	{
		return m_color;
	}

	constexpr auto Data()
	{
		return m_color.data();
	}

	// edits alpha
	Color_t GetColorEditAlpha(const float amount) const;
	Color_t GetColorEditAlpha_INT(const int amount) const;

	constexpr float r() const
	{
		return m_color.at(0);
	}

	constexpr float g() const
	{
		return m_color.at(1);
	}

	constexpr float b() const
	{
		return m_color.at(2);
	}

	constexpr float a() const
	{
		return m_color.at(3);
	}

	constexpr float& at(size_t index)
	{
		if (index >= m_color.size())
			throw std::runtime_error("out of range!");
		return m_color.at(index);
	}

	static ImVec4 GetImguiColor(const Color_t& color);

	static ImU32 U32(const Color_t& color);

	static Color_t HealthBased(uint8_t health, uint8_t alpha = 255);

private:
	std::array<float, 4> m_color;
};

namespace Colors
{
	inline Color_t White = Color_t(255, 255, 255, 255);
	inline Color_t Black = Color_t(0, 0, 0, 255);
	inline Color_t Red = Color_t(255, 0, 0, 255);
	inline Color_t Green = Color_t(0, 255, 0, 255);
	inline Color_t DarkBlue = Color_t(0, 0, 255, 255);
	inline Color_t LightBlue = Color_t(0, 140, 250, 255);
	inline Color_t Grey = Color_t(128, 128, 128, 128);
	inline Color_t Yellow = Color_t(255, 255, 0, 255);
	inline Color_t Purple = Color_t(140, 20, 252, 255);
	inline Color_t Turquoise = Color_t(60, 210, 200, 255);
	inline Color_t Palevioletred = Color_t(220, 110, 150, 255);
	inline Color_t Pink = Color_t(255, 100, 180, 255);
	inline Color_t Coral = Color_t(255, 127, 80, 255);
	inline Color_t Cyan = Color_t(0, 255, 255, 255);
	inline Color_t Blank = Color_t(0, 0, 0, 0);
	inline Color_t Orange = Color_t(255, 125, 0, 255);
}
