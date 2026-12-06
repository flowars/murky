#pragma once
#include "../sdk/datatypes/qangle.h"
#include "../sdk/datatypes/vector.h"

#include <numbers>
#include <cmath>

namespace Math
{
	inline void SinCos(float r, float* s, float* c)
	{
		*s = sin(r);
		*c = cos(r);
	}
	inline auto Deg2Rad(float Degrees) { return Degrees * (std::numbers::pi / 180.0f); }
	inline auto Rad2Deg(float Radians) { return Radians * (180.0f / std::numbers::pi); }

	inline void AngleVectors(const QAngle_t& angles, QAngle_t* forward)
	{
		float sp, sy, cp, cy;
		SinCos(Deg2Rad(angles[0]), &sp, &cp);
		SinCos(Deg2Rad(angles[1]), &sy, &cy);

		forward->x = cp * cy;
		forward->y = cp * sy;
		forward->z = -sp;
	}

	inline void AngleVectors(const QAngle_t& angles, Vector_t* forward, Vector_t* right, Vector_t* up)
	{
		float sr, sp, sy, cr, cp, cy;
		SinCos(Deg2Rad(angles[1]), &sy, &cy);
		SinCos(Deg2Rad(angles[0]), &sp, &cp);
		SinCos(Deg2Rad(angles[2]), &sr, &cr);

		if (forward)
		{
			forward->x = cp * cy;
			forward->y = cp * sy;
			forward->z = -sp;
		}

		if (right)
		{
			right->x = (-1 * sr * sp * cy + -1 * cr * -sy);
			right->y = (-1 * sr * sp * sy + -1 * cr * cy);
			right->z = -1 * sr * cp;
		}

		if (up)
		{
			up->x = (cr * sp * cy + -sr * -sy);
			up->y = (cr * sp * sy + -sr * cy);
			up->z = cr * cp;
		}
	}

	inline void VectorSubtract(const Vector_t& a, const Vector_t& b, Vector_t& c)
	{
		c.x = a.x - b.x;
		c.y = a.y - b.y;
		c.z = a.z - b.z;
	}

	inline void TransformVector(Vector_t& a, Matrix3x4_t& b, Vector_t& out)
	{
		out.x = a.DotProduct(b.arrData[0]) + b.arrData[0][3];
		out.y = a.DotProduct(b.arrData[1]) + b.arrData[1][3];
		out.z = a.DotProduct(b.arrData[2]) + b.arrData[2][3];
	}

	inline QAngle_t CalcAngle(const Vector_t src, const Vector_t dst)
	{
		static Vector_t vec_zero = { 0.0f, 0.0f, 0.0f };
		static QAngle_t ang_zero = { 0.0f, 0.0f, 0.0f };

		auto delta = src - dst;
		if (delta == vec_zero)
			return ang_zero;

		auto res = 57.295779513082f;

		const auto len = delta.Length();

		if (delta.z == 0.0f && len == 0.0f)
			return ang_zero;

		if (delta.y == 0.0f && delta.x == 0.0f)
			return ang_zero;

		QAngle_t angles{};

		angles.x = (asinf(delta.z / delta.Length()) * res);
		angles.y = (atanf(delta.y / delta.x) * res);

		angles.z = 0.0f;
		if (delta.x >= 0.0f) { angles.y += 180.0f; }

		return angles;
	}

	inline float GetFov(Vector_t vLocalOrigin, Vector_t vPosition, QAngle_t vForward)
	{
		Vector_t vLocal;

		VectorSubtract(vPosition, vLocalOrigin, vLocal);

		vLocal.NormalizeInPlace();

		float fValue = vForward.DotProduct(vLocal);

		//np for kolo's math skills
		if (fValue < -1.0f)
			fValue = -1.0f;

		if (fValue > 1.0f)
			fValue = 1.0f;

		return Math::Rad2Deg(acos(fValue));
	}

	inline void VectorAngles(const Vector_t& forward, QAngle_t& angles)
	{
		float tmp, yaw, pitch;

		if (forward[1] == 0 && forward[0] == 0)
		{
			yaw = 0;
			if (forward[2] > 0)
				pitch = 270;
			else
				pitch = 90;
		}
		else
		{
			yaw = (atan2(forward[1], forward[0]) * 180 / std::numbers::pi);
			if (yaw < 0)
				yaw += 360;

			tmp = sqrt(forward[0] * forward[0] + forward[1] * forward[1]);
			pitch = (atan2(-forward[2], tmp) * 180 / std::numbers::pi);
			if (pitch < 0)
				pitch += 360;
		}

		angles[0] = pitch;
		angles[1] = yaw;
		angles[2] = 0;
	}

	inline float NormalizeYaw(float Yaw) {
		if (!std::isfinite(Yaw))
			return 0.0f;

		if (Yaw >= -180.f && Yaw <= 180.f)
			return Yaw;

		const float rot = std::roundf(std::fabs(Yaw / 360.f));

		Yaw = (Yaw < 0.f) ? Yaw + (360.f * rot) : Yaw - (360.f * rot);
		return Yaw;
	}
}
