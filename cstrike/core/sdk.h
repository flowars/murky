#pragma once

// used: viewmatrix_t
#include "../sdk/datatypes/matrix.h"
// used: color_t
#include "../sdk/datatypes/color.h"
// used: cmd
#include "../sdk/datatypes/usercmd.h"

/* This file is part of Asphyxia by maecry, licensed under the MIT license:
*
* MIT License
*
* Copyright(c) 2023 maecry
*
* Permission is hereby granted, free of charge, to any person obtaining a copy
* of this software and associated documentation files(the "Software"), to deal
* in the Software without restriction, including without limitation the rights
* to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
* copies of the Software, and to permit persons to whom the Software is
* furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in all
* copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
* SOFTWARE.
*/

#pragma region sdk_definitions
// @source: master/public/worldsize.h
// world coordinate bounds
#define MAX_COORD_FLOAT 16'384.f
#define MIN_COORD_FLOAT (-MAX_COORD_FLOAT)

// @source: master/public/vphysics_interface.h
// coordinates are in HL units. 1 unit == 1 inch
#define METERS_PER_INCH 0.0254f
#pragma endregion

class CCSPlayerController;
class C_CSPlayerPawn;
class Vector_t;
class CCSGOInput;
class CSceneSkyBoxObject;

namespace SDK
{
	// capture game's exported functions
	bool Setup();

	inline ViewMatrix_t ViewMatrix = ViewMatrix_t();
	inline Vector_t CameraPosition = Vector_t();
	inline CCSPlayerController* LocalController = nullptr;
	inline C_CSPlayerPawn* LocalPawn = nullptr;
	inline CUserCmd* Cmd = nullptr;
	inline CCSGOInput* Input = nullptr;

	inline Vector_t InterpolatedEyePos = Vector_t();
	inline Vector_t RealEyePos = Vector_t();

	inline void(CS_CDECL* fnConColorMsg)(const Color_t&, const char*, ...) = nullptr;

	inline const char* GameDir = nullptr;
	inline CSceneSkyBoxObject* pSceneSkybox = nullptr;
}

namespace WorldVariables
{
	inline Vector_t ShadowDir = Vector_t();
	inline Vector_t LightColor = Vector_t();
	inline Vector_t SkyColor = Vector_t();

	inline void Reset()
	{
		ShadowDir = LightColor = SkyColor = { 0.f, 0.f, 0.f};
	}

	inline bool CheckVectors(Vector_t a, Vector_t b)
	{
		if(a.x != b.x || a.y != b.y || a.z != b.z)
			return true;

		return false;
	}
}
