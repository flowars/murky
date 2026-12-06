#pragma once

#include <iostream>
// used: MEM_PAD and virtual funcs
#include "../utilities/memory.h"
// used: CUtlBuffer
#include "../sdk/datatypes/utlbuffer.h"
// used: CBaseUserCmdPB
#include "../sdk/datatypes/usercmd.h";

#include "../core/sdk.h"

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

namespace CRC
{
	struct CInButtonStateNoVTable
	{
	public:
		std::uint64_t nValue;
		std::uint64_t nValueChanged;
		std::uint64_t nValueScroll;
	};

	struct SavedData_t
	{
		CInButtonStateNoVTable nButtons;
		QAngle_t angView;
		float flForwardMove;
		float flSideMove;
		float flUpMove;
		float nMousedX;
		float nMousedY;
		int nClientTick;
	};

	inline SavedData_t savedData;

	inline void Save(CUserCmd* pCmd)
	{
		CBaseUserCmdPB* pBaseCmd = pCmd->cmd.mutable_base();
		if (pBaseCmd == nullptr)
			return;

		if (pBaseCmd->mutable_viewangles())
		{
			savedData.angView.x = pBaseCmd->viewangles().x();
			savedData.angView.y = pBaseCmd->viewangles().y();
			savedData.angView.z = pBaseCmd->viewangles().z();
		}

		if (pBaseCmd->mutable_buttons_pb())
		{
			savedData.nButtons.nValue = pCmd->nButtons.nValue;
			savedData.nButtons.nValueChanged = pCmd->nButtons.nValueChanged;
			savedData.nButtons.nValueScroll = pCmd->nButtons.nValueScroll;
		}
	}

	inline void Apply(CUserCmd* pCmd)
	{
		CBaseUserCmdPB* pBaseCmd = pCmd->cmd.mutable_base();
		if (pBaseCmd == nullptr)
			return;

		if (pBaseCmd->mutable_buttons_pb())
		{
			pCmd->nButtons.nValue = savedData.nButtons.nValue;
			pCmd->nButtons.nValueChanged = savedData.nButtons.nValueChanged;
			pCmd->nButtons.nValueScroll = savedData.nButtons.nValueScroll;
		}

		//if (pBaseCmd->mutable_viewangles() != nullptr)
		//{
		//	pBaseCmd->mutable_viewangles()->set_x(savedData.angView.x);
		//	pBaseCmd->mutable_viewangles()->set_y(savedData.angView.y);
		//	pBaseCmd->mutable_viewangles()->set_z(savedData.angView.z);
		//}
	}

	//inline bool CalculateCRC(CBaseUserCmdPB* pBaseCmd)
	//{
	//	int nCalcualtedCRCSize = pBaseCmd->CalculateCmdCRCSize();
	//	CUtlBuffer protobufBuffer(0, 0, 0);
	//	protobufBuffer.EnsureCapacity(nCalcualtedCRCSize + 1);

	//	using fnSerializePartialToArray = bool(__fastcall*)(CBaseUserCmdPB*, CUtlBuffer, int);
	//	static const fnSerializePartialToArray oSerializePartialToArray = reinterpret_cast<fnSerializePartialToArray>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 18 55 56 57 48 81 EC 90")));

	//	#ifdef CS_PARANOID
	//	CS_ASSERT(oSerializePartialToArray != nullptr);
	//	#endif

	//	if (oSerializePartialToArray(pBaseCmd, protobufBuffer, nCalcualtedCRCSize))
	//	{
	//		std::uintptr_t* pMessage = reinterpret_cast<uintptr_t*>(I::MemAlloc->Alloc(0x18));
	//		pBaseCmd->nCachedBits |= 1;
	//		auto nHasBits = static_cast<uint32_t>(pBaseCmd->nHasBits & 0xFFFFFFFFFFFFFFFC);
	//		if ((pBaseCmd->nHasBits & 1) != 0)
	//			nHasBits = static_cast<uint32_t>(nHasBits);

	//		using fnWriteMessage = __int64(__fastcall*)(std::uintptr_t*, CUtlBuffer, unsigned __int64);
	//		static const fnWriteMessage oWriteMessage = reinterpret_cast<fnWriteMessage>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 41 56 48 83 EC 20 48 BE")));

	//		#ifdef CS_PARANOID
	//		CS_ASSERT(oWriteMessage != nullptr);
	//		#endif

	//		using fnSetMessageData = std::string*(__fastcall*)(void*, std::uintptr_t*, __int64);
	//		static const fnSetMessageData oSetMessageData = reinterpret_cast<fnSetMessageData>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 55 56 57 48 83 EC 30 49 8B C0")));

	//		#ifdef CS_PARANOID
	//		CS_ASSERT(oSetMessageData != nullptr);
	//		#endif

	//		oWriteMessage(pMessage, protobufBuffer, nCalcualtedCRCSize);
	//		pBaseCmd->strMoveCrc = oSetMessageData(&pBaseCmd->strMoveCrc, pMessage, nHasBits);
	//		I::MemAlloc->Free(pMessage);

	//		return true;
	//	}

	//	return false;
	//}


	inline bool CRC_recode()
	{
		int nCalcualtedCRCSize = (int)(MEM::CallVFunc<int, 7U>(SDK::Cmd->cmd.mutable_base()));

		CUtlBuffer protobufBuffer(0, 0, 0);
		protobufBuffer.EnsureCapacity(nCalcualtedCRCSize + 1);

		// #STR: "exceeded maximum protobuf size of 2GB:", "U:\\thirdpartycode\\nonredist\\protobuf\\protobuf-3.21.8\\

		using fnSerializePartialToArray = bool(__fastcall*)(CBaseUserCmdPB*, CUtlBuffer, int);
		static const fnSerializePartialToArray oSerializePartialToArray = reinterpret_cast<fnSerializePartialToArray>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B B4 24 ? ? ? ? 84 C0 74 24 F7 43")), 0x1));

#ifdef CS_PARANOID
		CS_ASSERT(oSerializePartialToArray != nullptr);
#endif

		if (oSerializePartialToArray(SDK::Cmd->cmd.mutable_base(), protobufBuffer, nCalcualtedCRCSize))
		{
			std::uintptr_t* pMessage = reinterpret_cast<uintptr_t*>(I::MemAlloc->Alloc(0x18));
			std::uint64_t hasbits = (std::uint64_t)(SDK::Cmd->cmd.mutable_base() + 0x18);
			std::uint64_t nCachedBits = (std::uint64_t)(SDK::Cmd->cmd.mutable_base() + 0x20);
			nCachedBits |= 1;
			auto nHasBits = static_cast<uint32_t>(hasbits & 0xFFFFFFFFFFFFFFFC);
			if ((hasbits & 1) != 0)
				nHasBits = static_cast<uint32_t>(nHasBits);

			using fnWriteMessage = __int64(__fastcall*)(std::uintptr_t*, CUtlBuffer, unsigned __int64);
			static const fnWriteMessage oWriteMessage = reinterpret_cast<fnWriteMessage>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 41 56 48 83 EC 20 48 BE")));

#ifdef CS_PARANOID
			CS_ASSERT(oWriteMessage != nullptr);
#endif

			using fnSetMessageData = std::string*(__fastcall*)(const std::string*, std::uintptr_t*, __int64);
			static const fnSetMessageData oSetMessageData = reinterpret_cast<fnSetMessageData>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 55 56 57 48 83 EC 30 49 8B C0")));

#ifdef CS_PARANOID
			CS_ASSERT(oSetMessageData != nullptr);
#endif

			oWriteMessage(pMessage, protobufBuffer, nCalcualtedCRCSize);
			const std::string* mutable_move_crc = SDK::Cmd->cmd.mutable_base()->mutable_move_crc();
			std::string* spoofed_crc = oSetMessageData(mutable_move_crc, pMessage, nHasBits);
			std::string crc_bytes(reinterpret_cast<const char*>(&spoofed_crc), sizeof(spoofed_crc));
			SDK::Cmd->cmd.mutable_base()->set_move_crc(std::move(crc_bytes));

			I::MemAlloc->Free(pMessage);

			return true;
		}

		return false;
	}

}
