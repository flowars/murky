#pragma once

// used: QAngle_t
#include "qangle.h"
// used: MEM_PAD
#include "../../utilities/memory.h"
// used: memalloc
#include "../../core/interfaces.h"
#include "../interfaces/imemalloc.h"

#include "../bypass/Protobuf/cs_usercmd.pb.h"

// @source: server.dll
enum : uint64_t
{
	IN_ATTACK = 1 << 0,
	IN_JUMP = 1 << 1,
	IN_DUCK = 1 << 2,
	IN_FORWARD = 1 << 3,
	IN_BACK = 1 << 4,
	IN_USE = 1 << 5,
	IN_TURNLEFT = 1 << 7,
	IN_TURNRIGHT = 1 << 8,
	IN_MOVELEFT = 1 << 9,
	IN_MOVERIGHT = 1 << 10,
	IN_ATTACK2 = 1 << 11,
	IN_RELOAD = 1 << 13,
	IN_SPEED = 1 << 16,
	IN_JOYAUTOSPRINT = 1 << 17,
};

struct CInButtonState
{
public:
	MEM_PAD(0x8) // 0x0 VTABLE
	std::uint64_t nValue; // 0x8
	std::uint64_t nValueChanged; // 0x10
	std::uint64_t nValueScroll; // 0x18

	enum EButtonState : int8_t
	{
		IN_BUTTON_UP = 0,
		IN_BUTTON_DOWN = 1,
		IN_BUTTON_DOWN_UP = 2,
		IN_BUTTON_UP_DOWN = 3,
		IN_BUTTON_UP_DOWN_UP = 4,
		IN_BUTTON_DOWN_UP_DOWN = 5,
		IN_BUTTON_DOWN_UP_DOWN_UP = 6,
		IN_BUTTON_UP_DOWN_UP_DOWN = 7
	};

	void SetButtonState(const uint64_t& uValue, EButtonState eButtonState)
	{
		switch (eButtonState)
		{
			case EButtonState::IN_BUTTON_UP:
			{
				nValue &= ~uValue;
				nValueChanged &= ~uValue;
				nValueScroll &= ~uValue;
				break;
			}
			case EButtonState::IN_BUTTON_DOWN:
			{
				nValue |= uValue;
				nValueChanged &= ~uValue;
				nValueScroll &= ~uValue;
				break;
			}
			case EButtonState::IN_BUTTON_DOWN_UP:
			{
				nValue &= ~uValue;
				nValueChanged |= uValue;
				nValueScroll &= ~uValue;
				break;
			}
			case EButtonState::IN_BUTTON_UP_DOWN:
			{
				nValue |= uValue;
				nValueChanged |= uValue;
				nValueScroll &= ~uValue;
				break;
			}
			case EButtonState::IN_BUTTON_UP_DOWN_UP:
			{
				nValue &= ~uValue;
				nValueChanged &= ~uValue;
				nValueScroll |= uValue;
				break;
			}
			case EButtonState::IN_BUTTON_DOWN_UP_DOWN:
			{
				nValue |= uValue;
				nValueChanged &= ~uValue;
				nValueScroll |= uValue;
				break;
			}
			case EButtonState::IN_BUTTON_DOWN_UP_DOWN_UP:
			{
				nValue &= ~uValue;
				nValueChanged |= uValue;
				nValueScroll |= uValue;
				break;
			}
			case EButtonState::IN_BUTTON_UP_DOWN_UP_DOWN:
			{
				nValue |= uValue;
				nValueChanged |= uValue;
				nValueScroll |= uValue;
				break;
			}
		}
	}

};
//static_assert(sizeof(CInButtonState) == 0x20);

class CUserCmd
{
public:
	void* __vfptr; //0x0
	uint64_t m_nCommandNumber; //0x8
	CSGOUserCmdPB cmd; // 0x18
	CInButtonState nButtons; // 0x58
	MEM_PAD(0x8);
	double m_dbLastServerTime;
	bool m_bHasBeenPredicted; // 0x88
	std::int32_t m_iPredictionType; // 0x8C
	std::int32_t m_iFlags; // 0x90
	std::int32_t m_iCommandType; // 0x94

	//CCSGOInputHistoryEntryPB* GetInputHistoryEntry(int nIndex)
	//{
	//	if (nIndex >= csgoUserCmd.inputHistoryField.pRep->nAllocatedSize || nIndex >= csgoUserCmd.inputHistoryField.nCurrentSize)
	//		return nullptr;

	//	return csgoUserCmd.inputHistoryField.pRep->tElements[nIndex];
	//}

	//void SetSubTickAngle(const QAngle_t& angView)
	//{
	//	for (int i = 0; i < this->csgoUserCmd.inputHistoryField.pRep->nAllocatedSize; i++)
	//	{
	//		CCSGOInputHistoryEntryPB* pInputEntry = this->GetInputHistoryEntry(i);
	//		if (!pInputEntry || !pInputEntry->pViewAngles)
	//			continue;

	//		pInputEntry->pViewAngles->angValue = angView;
	//		pInputEntry->SetBits(EInputHistoryBits::INPUT_HISTORY_BITS_VIEWANGLES);
	//	}
	//}

	static CBaseUserCmdPB* GetBase();
	static CUserCmd* Get();
	static CUserCmd* Get2();
	static CUserCmd* GetServer();
	bool CRC(CBaseUserCmdPB* m_base);

};
//static_assert(sizeof(CUserCmd) == 152);


namespace google
{
	namespace protobuf
	{
#undef max

		template <typename T>
		struct RepeatedPtrField_t
		{
			struct Rep_t
			{
				int m_nAllocatedSize;
				T* m_tElements[(std::numeric_limits<int>::max() - 2 * sizeof(int)) / sizeof(void*)];
			};

			void* m_pArena;
			int m_nCurrentSize;
			int m_nTotalSize;
			Rep_t* m_pRep;
		};
	}
}
