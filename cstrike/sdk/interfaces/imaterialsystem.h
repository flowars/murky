#pragma once

// used: call virtual function
#include "../../utilities/memory.h"

// used: color_t
#include "../datatypes/color.h"
// used: stronghandle
#include "../datatypes/stronghandle.h"
// used: keyvalue3
#include "../datatypes/keyvalue3.h"
// used vector4d_t
#include "../datatypes/vector.h"

// used: cbasehandle
#include "../entity_handle.h"



class CMaterial2
{
public:
	virtual const char* GetName() = 0;
	virtual const char* GetShareName() = 0;
};

// idk
struct MaterialKeyVar_t
{
	std::uint64_t uKey;
	const char* szName;

	MaterialKeyVar_t(std::uint64_t uKey, const char* szName) :
		uKey(uKey), szName(szName) { }

	MaterialKeyVar_t(const char* szName, bool bShouldFindKey = false) :
		szName(szName)
	{
		uKey = bShouldFindKey ? FindKey(szName) : 0x0;
	}

	std::uint64_t FindKey(const char* szName)
	{
		using fnFindKeyVar = std::uint64_t(CS_FASTCALL*)(const char*, unsigned int, int);
		static auto oFindKeyVar = reinterpret_cast<fnFindKeyVar>(MEM::FindPattern(PARTICLES_DLL, CS_XOR("48 89 5C 24 ? 57 48 81 EC ? ? ? ? 33 C0 8B DA")));

#ifdef CS_PARANOID
		CS_ASSERT(oFindKeyVar != nullptr);
#endif

		// idk those enum flags, just saw it called like that soooo yea
		return oFindKeyVar(szName, 0x12, 0x31415926);
	}
};

class CObjectInfo
{
	MEM_PAD(0xB0);
	int nId;
};

class CSceneAnimatableObject
{
	MEM_PAD(0xC0);
	CBaseHandle hOwner;
};

// the naming is incorrect but i dont care atm
class CMeshData
{
public:
	void SetShaderType(const char* szShaderName)
	{
		// @ida: #STR: shader, spritecard.vfx
		using fnSetMaterialShaderType = void(CS_FASTCALL*)(void*, MaterialKeyVar_t, const char*, int);
		static auto oSetMaterialShaderType = reinterpret_cast<fnSetMaterialShaderType>(MEM::FindPattern(PARTICLES_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 56 57 41 54 41 56 41 57 48 83 EC ? 0F B6 01 45 0F B6 F9 8B 2A 4D 8B E0 4C 8B 72 ? 48 8B F9 C0 E8 ? 24 ? 3C ? 74 ? 41 B0 ? B2 ? E8 ? ? ? ? 0F B6 07 33 DB C0 E8 ? 24 ? 3C ? 75 ? 48 8B 77 ? EB ? 48 8B F3 4C 8D 44 24 ? C7 44 24 ? ? ? ? ? 48 8D 54 24 ? 89 6C 24 ? 48 8B CE 4C 89 74 24 ? E8 ? ? ? ? 8B D0 83 F8 ? 75 ? 45 33 C9 89 6C 24 ? 4C 8D 44 24 ? 4C 89 74 24 ? 48 8B D7 48 8B CE E8 ? ? ? ? 8B D0 0F B6 0F C0 E9 ? 80 E1 ? 80 F9 ? 75 ? 48 8B 4F ? EB ? 48 8B CB 8B 41 ? 85 C0 74 ? 48 8D 59 ? 83 F8 ? 76 ? 48 8B 1B 48 63 C2 4D 85 E4")));

		#ifdef CS_PARANOID
		CS_ASSERT(oSetMaterialShaderType != nullptr);
		#endif

		MaterialKeyVar_t shaderVar(0x162C1777, CS_XOR("shader"));
		oSetMaterialShaderType(this, shaderVar, szShaderName, 0x18);
	}

	void SetMaterialFunction(const char* szFunctionName, int nValue)
	{
		using fnSetMaterialFunction = void(__fastcall*)(void*, MaterialKeyVar_t, int, int);
		static auto oSetMaterialFunction = reinterpret_cast<fnSetMaterialFunction>(MEM::FindPattern(PARTICLES_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 56 57 41 54 41 56 41 57 48 83 EC ? 0F B6 01 45 0F B6 F9 8B 2A 48 8B F9")));

		#ifdef CS_PARANOID
		CS_ASSERT(oSetMaterialFunction != nullptr);
		#endif

		MaterialKeyVar_t functionVar(szFunctionName, true);
		oSetMaterialFunction(this, functionVar, nValue, 0x18);
	}

	// Credit: https://www.unknowncheats.me/forum/4270816-post6392.html

	MEM_PAD(0x18); // 0x0
	CSceneAnimatableObject* pSceneAnimatableObject; // 0x18
	CMaterial2* pMaterial; // 0x20
	CMaterial2* pMaterialCpy; // 0x28
	MEM_PAD(0x10);
	CObjectInfo* pObjectInfo;
	MEM_PAD(0x8);
	Color_B colValue;
};

class IMaterialSystem2
{
public:
	CMaterial2** FindOrCreateFromResource(CMaterial2** pOutMaterial, const char* szMaterialName)
	{
		return MEM::CallVFunc<CMaterial2**, 14U>(this, pOutMaterial, szMaterialName);
	}

	CMaterial2** CreateMaterial(CMaterial2*** pOutMaterial, const char* szMaterialName, CMeshData* pData)
	{
		return MEM::CallVFunc<CMaterial2**, 29U>(this, pOutMaterial, szMaterialName, pData, 0, 0, 0, 0, 0, 1);
	}

	void SetCreateDataByMaterial(const void* pData, CMaterial2*** const pInMaterial)
	{
		return MEM::CallVFunc<void, 37U>(this, pInMaterial, pData);
	}

	CMaterial2** FindMaterial(const char* szMaterialName) {
		CMaterial2* pTemporary = nullptr;
		CMaterial2** ppResult = this->FindOrCreateFromResource(&pTemporary, szMaterialName);
		/*if (ppResult != nullptr && *ppResult != nullptr && **ppResult != nullptr)
		{
			CMaterial2* pMaterial = **ppResult;
			const char* pMaterialName = pMaterial->GetName();

			if (stricmp(pMaterialName, "materials/error.vmat"))
				return pMaterial;
		}*/

		return *(CMaterial2***)ppResult;
	}

};

class CAggregateSceneObject
{
public:
	unsigned char pad_0[0xE4]; // 0x0 - 0xE3
	Vector_t m_cLightColor;
};

class CSceneLightObject
{
public:
	char pad_0000[388]; //0x0000		
	Vector_t m_vDirectionNormalized; //0x0184
};

class CSceneData
{
public:
	char pad_0000[40]; //0x0000
	CSceneLightObject* m_pSceneLightObject; //0x0028
};

class CSceneObjectInfo
{
public:
	CSceneData* m_pScene;
};

class ObjectData
{
public:
	void* MeshInstance; //0x0000
	char pad_0008[16]; //0x0008
	void* sceneagregate; //0x0018
	void* material; //0x0020
	char pad_0028[24]; //0x0028
	uint8_t r; // 0x0040
	uint8_t g; // 0x0041
	uint8_t b; // 0x0042
	uint8_t a; // 0x0043
	char pad_0044[44]; //0x0044
}; //Size: 0x0440

class CDrawMesh
{
public:

	char pad_0000[24]; //0x0000
	CSceneAnimatableObject* m_pSceneAnimatableObject; //0x0018
	CMaterial2* m_pMaterial;  //0x0020
	CMaterial2* m_pMaterial2; //0x0028
	char pad_0030[32]; //0x0030
	Color_B m_color; //0x0050
	char pad_0054[28]; //0x0054
};

class CAggregateObjectData
{
public:
	char pad_0000[4]; //0x0000
	int count; //0x0004
	char pad_0008[48]; //0x0008
	int index; //0x0044
}; //Size: 0x0034

class CAggregateObjectArray
{
public:
	void* object; //0x0000
	CAggregateObjectData* data; //0x0008
};
class CSceneSkyBoxData
{
public:
	CMaterial2* pSkyMaterial;
	void* pUnk;
};
class CSceneSkyBoxObject
{
public:
	char pad_0000[208]; //0x0000
	CSceneSkyBoxData* pSkyBoxDataMaterial; //0x00D0
	char pad_00D8[16]; //0x00D8
	Vector_t SkyBoxColor;
};