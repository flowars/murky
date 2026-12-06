#include "CL_Bypass.h"

#include "../datatypes/usercmd.h"
#include "../datatypes/qangle.h"
#include "../datatypes/vector.h"
#include "../../utilities/log.h"
#include "Base64.h"

// https://github.com/or75/Andromeda-CS2-Base/blob/master/Andromeda-CS2-Base/Andromeda-CS2-Base/GameClient/CL_Bypass.cpp

typedef BYTE near* PBYTE;

auto NormalizeAngles(QAngle_t& QAngle) -> void
{
	for (auto i = 0; i < 3; i++)
	{
		while (QAngle[i] < -180.0f)
			QAngle[i] += 360.0f;
		while (QAngle[i] > 180.0f)
			QAngle[i] -= 360.0f;
	}
}

auto ClampAngles(QAngle_t& QAngle) -> void
{
	if (QAngle.x > 89.0f)
		QAngle.x = 89.0f;
	else if (QAngle.x < -89.0f)
		QAngle.x = -89.0f;

	if (QAngle.y > 180.0f)
		QAngle.y = 180.0f;
	else if (QAngle.y < -180.0f)
		QAngle.y = -180.0f;

	QAngle.z = 0;
}

static CL_Bypass g_CL_Bypass{};

auto CL_Bypass::PreClientCreateMove(CUserCmd* pUserCmd) -> void
{
	//pUserCmd->cmd.mutable_base()->clear_subtick_moves();
	m_InternalSubTickList.clear();
	m_InternalAnalogSubTickList.clear();
}

auto CL_Bypass::PostClientCreateMove(CCSGOInput* pCCSGOInput, CUserCmd* pUserCmd) -> void
{
	for (auto& SubTick : m_InternalSubTickList)
		AddSubtickMoveStep(pUserCmd, SubTick.m_Button, SubTick.m_Pressed, SubTick.m_flWhen);

	for (auto& AnalogSubTick : m_InternalAnalogSubTickList)
		AddAnalogSubtick(pUserCmd, AnalogSubTick.m_flforwardDelta, AnalogSubTick.m_flleftDelta, AnalogSubTick.m_flYawDelta, AnalogSubTick.m_flPitchDelta, AnalogSubTick.m_flWhen);

	int EncodeLen = 0;

	const auto OriginalCrc = pUserCmd->cmd.base().move_crc();
	const auto OriginalCrcBase64 = base64((unsigned char*)OriginalCrc.c_str(), OriginalCrc.size(), &EncodeLen);

	const auto SpoofedOriginalCrc = SpoofCrc();
	const auto SpoofedOriginalCrcBase64 = base64((unsigned char*)SpoofedOriginalCrc.c_str(), SpoofedOriginalCrc.size(), &EncodeLen);

	if (std::string(OriginalCrcBase64) != std::string(SpoofedOriginalCrcBase64))
	{
		//DEV_LOG( "[error] spoof move_crc\n" );
		L_PRINT(LOG_ERROR) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("[error] spoof move_crc\n");
		ExitProcess(0);
	}

	free(OriginalCrcBase64);
	free(SpoofedOriginalCrcBase64);

	m_Backup.mutable_buttons_pb()->set_buttonstate1(pUserCmd->nButtons.nValue);
	m_Backup.mutable_buttons_pb()->set_buttonstate2(pUserCmd->nButtons.nValueChanged);
	m_Backup.mutable_buttons_pb()->set_buttonstate3(pUserCmd->nButtons.nValueScroll);

	m_Backup.mutable_viewangles()->set_x(pUserCmd->cmd.base().viewangles().x());
	m_Backup.mutable_viewangles()->set_y(pUserCmd->cmd.base().viewangles().y());

	const auto SpoofedCrc = SpoofCrc();

	pUserCmd->cmd.mutable_base()->set_move_crc(SpoofedCrc);

}

auto CL_Bypass::SetButtons(CBaseUserCmdPB* pBaseUserCmdPB) -> void
{
	pBaseUserCmdPB->mutable_buttons_pb()->set_buttonstate1(m_Backup.mutable_buttons_pb()->buttonstate1());
	pBaseUserCmdPB->mutable_buttons_pb()->set_buttonstate2(m_Backup.mutable_buttons_pb()->buttonstate2());
	pBaseUserCmdPB->mutable_buttons_pb()->set_buttonstate3(m_Backup.mutable_buttons_pb()->buttonstate3());

	pBaseUserCmdPB->mutable_viewangles()->set_x(m_Backup.viewangles().x());
	pBaseUserCmdPB->mutable_viewangles()->set_y(m_Backup.viewangles().y());
}

auto CL_Bypass::SetViewAngles(QAngle_t* ViewAngles, CCSGOInput* pInput, CUserCmd* pUserCmd, bool AddSetViewAngles, bool OnlyInputHistory) -> void
{
	NormalizeAngles(*ViewAngles);
	ClampAngles(*ViewAngles);

	const auto ViewAngleX = (*ViewAngles).x;
	const auto ViewAngleY = (*ViewAngles).y;

	static auto CCSGOInput_SetViewAngles = *reinterpret_cast<void(__fastcall*)(CCSGOInput*, int32_t, QAngle_t&)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("85 D2 75 ? 48 63 81")));

	if (AddSetViewAngles && !OnlyInputHistory)
		CCSGOInput_SetViewAngles(pInput, 0, *ViewAngles);

#if DISABLE_PROTOBUF == 0

	if (!OnlyInputHistory)
	{
		pUserCmd->cmd.mutable_base()->mutable_viewangles()->set_x(ViewAngleX);
		pUserCmd->cmd.mutable_base()->mutable_viewangles()->set_y(ViewAngleY);
	}

	for (auto i = 0; i < pUserCmd->cmd.input_history_size(); i++)
	{
		auto pInputHistory = pUserCmd->cmd.mutable_input_history(i);

		if (pInputHistory)
		{
			pInputHistory->mutable_view_angles()->set_x(ViewAngleX);
			pInputHistory->mutable_view_angles()->set_y(ViewAngleY);
		}
	}

#endif
}

auto CL_Bypass::SetAttack(CUserCmd* pUserCmd, bool AddSubTIck) -> void
{
	pUserCmd->nButtons.nValue |= IN_ATTACK;

	pUserCmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate1(pUserCmd->nButtons.nValue);

#if DISABLE_PROTOBUF == 0

	pUserCmd->cmd.set_attack1_start_history_index(0);

	if (AddSubTIck)
		AddProcessSubTick(IN_ATTACK, true);

#endif
}

auto CL_Bypass::SetDontAttack(CUserCmd* pUserCmd, bool AddSubTIck) -> void
{
	pUserCmd->nButtons.nValue &= ~IN_ATTACK;

	pUserCmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate1(pUserCmd->nButtons.nValue);

#if DISABLE_PROTOBUF == 0

	if (AddSubTIck)
		AddProcessSubTick(IN_ATTACK, false);

#endif
}

auto CL_Bypass::SetJump(CUserCmd* pUserCmd, bool AddSubTIck, float when) -> void
{
	pUserCmd->nButtons.nValue |= IN_JUMP;

	pUserCmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate1(pUserCmd->nButtons.nValue);

#if DISABLE_PROTOBUF == 0

	if (AddSubTIck)
		AddProcessSubTick(IN_JUMP, true, when);

#endif
}

auto CL_Bypass::SetDontJump(CUserCmd* pUserCmd, bool AddSubTIck, float when) -> void
{
	pUserCmd->nButtons.nValue &= ~IN_JUMP;

	pUserCmd->cmd.mutable_base()->mutable_buttons_pb()->set_buttonstate1(pUserCmd->nButtons.nValue);

#if DISABLE_PROTOBUF == 0

	if (AddSubTIck)
		AddProcessSubTick(IN_JUMP, false, when);

#endif
}

auto CL_Bypass::AddProcessSubTick(const uint64_t Button, const bool Pressed) -> void
{
	m_InternalSubTickList.emplace_back(Button, Pressed, CalculateWhenValue());
}

auto CL_Bypass::AddProcessSubTick(const uint64_t Button, const bool Pressed, const float When) -> void
{
	m_InternalSubTickList.emplace_back(Button, Pressed, When);
}

auto CL_Bypass::AddProcessAnalogSubTick(const float forwardDelta, const float leftDelta, const float yawDelta, const float pithDelta, const float When) -> void
{
	m_InternalAnalogSubTickList.emplace_back(forwardDelta, leftDelta, yawDelta, pithDelta, When);
}

auto CL_Bypass::OnCBaseUserCmdPB(CBaseUserCmdPB* pBaseUserCmdPB) -> void
{
	m_Backup = *pBaseUserCmdPB;
}

auto CL_Bypass::CalculateWhenValue() -> float
{
	return 0.99f;
}

auto CL_Bypass::AddAnalogSubtick(CUserCmd* pUserCmd, float forwardDelta, float leftDelta, float yaw_delta, float pith_delta, float when ) -> void
{
	if (!pUserCmd)
		return;

	static auto CreateSubtickMoveStep = *reinterpret_cast<CSubtickMoveStep * (__fastcall*)(void*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B D0 49 8D 4E 18 E8 ? ? ? ? 4C 8B C8")), 0x1));
	static auto ProtobufAddToRepeatedPtrElement = *reinterpret_cast<void* (__fastcall*)(void*, void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 57 48 83 EC ? 48 8B D9 48 8B FA 48 8B 49 ? 48 85 C9 74 ? 8B 01")));

	auto pRepeatedMoveSteps = reinterpret_cast<google::protobuf::RepeatedPtrField_t<CSubtickMoveStep>*>((PBYTE)pUserCmd->cmd.mutable_base() + 0x18);

	CSubtickMoveStep* pSubtickMoveStep = nullptr;

	if (pRepeatedMoveSteps->m_pRep && pRepeatedMoveSteps->m_nCurrentSize < pRepeatedMoveSteps->m_pRep->m_nAllocatedSize)
	{
		pSubtickMoveStep = pRepeatedMoveSteps->m_pRep->m_tElements[pRepeatedMoveSteps->m_nCurrentSize++];

		if (pSubtickMoveStep)
		{
			pSubtickMoveStep->set_yaw_delta(yaw_delta);
			pSubtickMoveStep->set_pitch_delta(pith_delta);
			if(forwardDelta != 0.f)
				pSubtickMoveStep->set_analog_forward_delta(forwardDelta);
			if (leftDelta != 0.f)
				pSubtickMoveStep->set_analog_left_delta(leftDelta);
			pSubtickMoveStep->set_when(when);
		}
	}
	else
	{
		pSubtickMoveStep = CreateSubtickMoveStep(pRepeatedMoveSteps->m_pArena);

		pSubtickMoveStep->set_yaw_delta(yaw_delta);
		pSubtickMoveStep->set_pitch_delta(pith_delta);
		if (forwardDelta != 0.f)
			pSubtickMoveStep->set_analog_forward_delta(forwardDelta);
		if (leftDelta != 0.f)
			pSubtickMoveStep->set_analog_left_delta(leftDelta);
		pSubtickMoveStep->set_when(when);

		ProtobufAddToRepeatedPtrElement(pRepeatedMoveSteps, pSubtickMoveStep);
	}

}

auto CL_Bypass::AddSubtickMoveStep(CUserCmd* pUserCmd, const uint64_t button, const bool pressed, const float when) -> void
{
	//E8 ? ? ? ? 48 8B D0 49 8D 4E 18 E8 ? ? ? ? 4C 8B C8 4C 8D 43 02 49 8B D1 48 8B CE E8 ? ? ? ? 48 8B D8 48 85 C0 0F 84 ? ? ? ? 48 3B 06 0F 83 ? ? ? ? 0F B7 00 66 C7 45 67 ? ? 66 3B 45 67 74 ? E9 ? ? ? ? 40 80 FF ? 0F 85 ? ? ? ? 41 83 4E 10 ?
	static auto CreateSubtickMoveStep = *reinterpret_cast<CSubtickMoveStep * (__fastcall*)(void*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B D0 49 8D 4E 18 E8 ? ? ? ? 4C 8B C8")), 0x1));
	static auto ProtobufAddToRepeatedPtrElement = *reinterpret_cast<void* (__fastcall*)(void*, void*)>(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 89 5C 24 ? 57 48 83 EC ? 48 8B D9 48 8B FA 48 8B 49 ? 48 85 C9 74 ? 8B 01")));

	auto pRepeatedMoveSteps = reinterpret_cast<google::protobuf::RepeatedPtrField_t<CSubtickMoveStep>*>((PBYTE)pUserCmd->cmd.mutable_base() + 0x18);

	CSubtickMoveStep* pSubtickMoveStep = nullptr;

	if (pRepeatedMoveSteps->m_pRep && pRepeatedMoveSteps->m_nCurrentSize < pRepeatedMoveSteps->m_pRep->m_nAllocatedSize)
	{
		pSubtickMoveStep = pRepeatedMoveSteps->m_pRep->m_tElements[pRepeatedMoveSteps->m_nCurrentSize++];

		if (pSubtickMoveStep)
		{
			pSubtickMoveStep->set_button(button);
			pSubtickMoveStep->set_pressed(pressed);
			pSubtickMoveStep->set_when(when);
		}
	}
	else
	{
		pSubtickMoveStep = CreateSubtickMoveStep(pRepeatedMoveSteps->m_pArena);

		pSubtickMoveStep->set_button(button);
		pSubtickMoveStep->set_pressed(pressed);
		pSubtickMoveStep->set_when(when);

		ProtobufAddToRepeatedPtrElement(pRepeatedMoveSteps, pSubtickMoveStep);
	}
}

auto CL_Bypass::SpoofCrc() -> std::string
{
	const auto size = static_cast<int>(m_Backup.ByteSizeLong());

	std::vector<uint8_t> bytes;
	bytes.resize(size);

	//DEV_LOG( "SpoofCrc: #1\n" );
	if (!m_Backup.SerializePartialToArray(bytes.data(), size))
		L_PRINT(LOG_NONE) << L::SetColor(LOG_COLOR_FORE_GREEN | LOG_COLOR_FORE_INTENSITY) << CS_XOR("SpoofCrc: #1\n");

	return std::string(bytes.begin(), bytes.end());
}

auto GetCL_Bypass() -> CL_Bypass*
{
	return &g_CL_Bypass;
}
