#include "usercmd.h"
#include "../entity.h"
#include "../../core/sdk.h"
// used: CUtlBuffer
#include "../../sdk/datatypes/utlbuffer.h"

CUserCmd* CUserCmd::Get()
{
	auto controller = CCSPlayerController::GetLocalPlayerController();
	if (!controller)
		return nullptr;

	static auto GetCommandIndex = reinterpret_cast<void* (__fastcall*)(void*, int*)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 8B 4C 24 38 8D 51 FF")), 0x1, 0x0));

	if (!GetCommandIndex)
		return nullptr;
	int index = 0;
	GetCommandIndex(controller, &index);
	int commandIndex = index - 1;

	if (commandIndex == -1)
		commandIndex = 0xFFFFFFFF;

	static auto GetUserCmdBase = reinterpret_cast<void* (__fastcall*)(void*, int)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 8B CF 4C 8B F8 44 8B B0")), 0x1, 0x0));
	if (!GetUserCmdBase)
		return nullptr;

	static void* off_18203A7F8 = *reinterpret_cast<void**>(MEM::ResolveRelativeAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("48 8B 0D ? ? ? ? E8 ? ? ? ? 48 8B CF 4C 8B F8 44 8B B0")), 0x3, 0x7));

	if (!off_18203A7F8)
		return nullptr;

	void* pUserCmdBase = GetUserCmdBase(off_18203A7F8, commandIndex);
	if (!pUserCmdBase)
		return nullptr;

	DWORD sequenceNumber = *reinterpret_cast<DWORD*>((uintptr_t)pUserCmdBase + 0x5910);
	static auto GetUserCmd = reinterpret_cast<CUserCmd * (__fastcall*)(void*, DWORD)>(MEM::GetAbsoluteAddress(MEM::FindPattern(CLIENT_DLL, CS_XOR("E8 ? ? ? ? 48 89 44 24 ? 48 8D 4D F0 48 8D 05")), 0x1, 0x0));

	if (!GetUserCmd)
		return nullptr;

	CUserCmd* pUserCmd = GetUserCmd(controller, sequenceNumber);
	if (!pUserCmd)
		return nullptr;

	return pUserCmd;
}

CUserCmd* CUserCmd::Get2()
{
	typedef uintptr_t(__fastcall* GetLocalControllerByInternalIdFn)(int);
	static GetLocalControllerByInternalIdFn GetLocalControllerByInternalId = (GetLocalControllerByInternalIdFn)MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 ec ?? 83 f9 ?? 75 ?? 48 8b 0d ?? ?? ?? ?? 48 8d 54 24 ?? 48 8b 01 ff 90 ?? ?? ?? ?? 8b 08 48 63 c1 48 8d 0d ?? ?? ?? ?? 48 8b 04 c1 48 83 c4 ?? c3 cc cc cc cc cc cc cc cc cc cc cc cc cc 48 83 ec ?? 83 f9"));
	typedef uintptr_t(__fastcall* SetupCmdFn)(uintptr_t);
	static SetupCmdFn SetupCmd = (SetupCmdFn)MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 EC 28 E8 ?? ?? ?? ?? 8B 80"));
	typedef uintptr_t(__fastcall* GetControllerCmdFn)(uintptr_t, uintptr_t);
	static GetControllerCmdFn GetControllerCmd = (GetControllerCmdFn)MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 8B DA E8 ?? ?? ?? ?? 4C"));

	auto Controller = GetLocalControllerByInternalId(0);
	return (CUserCmd*)GetControllerCmd(Controller, SetupCmd(Controller));
}

CUserCmd* CUserCmd::GetServer()
{
	typedef uintptr_t(__fastcall* GetLocalControllerByInternalIdFn)(int);
	static GetLocalControllerByInternalIdFn GetLocalControllerByInternalId = (GetLocalControllerByInternalIdFn)MEM::FindPattern(SERVER_DLL, "48 83 EC 28 48 8B 05 ? ? ? ? 48 85 C0 74 1D 85 C9 78 19 3B 48 10 7D 14 8D 51");
	typedef uintptr_t(__fastcall* SetupCmdFn)(uintptr_t);
	static SetupCmdFn SetupCmd = (SetupCmdFn)MEM::FindPattern(CLIENT_DLL, CS_XOR("48 83 EC 28 E8 ?? ?? ?? ?? 8B 80"));
	typedef uintptr_t(__fastcall* GetControllerCmdFn)(uintptr_t, uintptr_t);
	static GetControllerCmdFn GetControllerCmd = (GetControllerCmdFn)MEM::FindPattern(CLIENT_DLL, CS_XOR("40 53 48 83 EC 20 8B DA E8 ?? ?? ?? ?? 4C"));

	auto Controller = GetLocalControllerByInternalId(0);
	return (CUserCmd*)GetControllerCmd(Controller, SetupCmd(Controller));
}

bool CUserCmd::CRC(CBaseUserCmdPB* m_base)
{
	//static auto m_serialize = reinterpret_cast<bool(__fastcall*)(CBaseUserCmdPB*, CUtlBuffer, int)>(MEM::FindPattern(CLIENT_DLL, "48 89 5C 24 18 55 56 57 48 81 EC 90"));
	////@ida: str : "<a href=\"\\1\\3\">\\1\\3</a>"
	//static auto m_parse = reinterpret_cast<void(__fastcall*)(uintptr_t*, CUtlBuffer, int)>(MEM::FindPattern(CLIENT_DLL, "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 41 56 48 83 EC 20 48 BE"));
	//static auto m_merge = reinterpret_cast<std::string*(__fastcall*)(void*, uintptr_t*, void*)>(MEM::FindPattern(CLIENT_DLL, "48 89 5C 24 20 55 56 57 48 83 EC 30 49"));

	//if (!this || !m_base || m_serialize == nullptr)
	//	return false;

	//if (!SDK::LocalPawn)
	//	return false;

	//auto size = m_base->CalculateCmdCRCSize();
	//std::string* prevChecksum = m_base->strMoveCrc;

	//CUtlBuffer m_buffer = CUtlBuffer(0, 0, 0);
	//m_buffer.EnsureCapacity(size + 1);

	//if (m_serialize(m_base, m_buffer, static_cast<int>(size)))
	//{
	//	std::uintptr_t* m_message = reinterpret_cast<uintptr_t*>(I::MemAlloc->Alloc(0x18));

	//	m_base->nCachedBits |= 1u;
	//	auto nHasBits = static_cast<uint32_t>(m_base->nHasBits & 0xFFFFFFFFFFFFFFFC);
	//	if ((m_base->nHasBits & 1) != 0)
	//		nHasBits = static_cast<uint32_t>(nHasBits);

	//	m_parse(m_message, m_buffer, size);

	//	m_base->strMoveCrc = m_merge(&m_base->strMoveCrc, m_message, &nHasBits);

	//	I::MemAlloc->Free(m_message);

	//	return true;
	//}

	return false;
}
