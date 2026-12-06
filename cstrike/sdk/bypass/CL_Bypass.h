#pragma once

#include <string>
#include <vector>

#include "Protobuf/cs_usercmd.pb.h"

// https://github.com/or75/Andromeda-CS2-Base/blob/master/Andromeda-CS2-Base/Andromeda-CS2-Base/GameClient/CL_Bypass.hpp

class QAngle_t;
class CCSGOInput;
class CUserCmd;
class CBaseUserCmdPB;

class CL_Bypass final
{
public:
	auto PreClientCreateMove( CUserCmd* pUserCmd ) -> void;
	auto PostClientCreateMove( CCSGOInput* pCCSGOInput , CUserCmd* pUserCmd ) -> void;
	auto SetButtons(CBaseUserCmdPB* pBaseUserCmdPB) -> void;
public:
	auto SetViewAngles(QAngle_t* ViewAngles, CCSGOInput* pInput, CUserCmd* pUserCmd, bool AddSetViewAngles = true, bool OnlyInputHistory = false) -> void;
	auto SetAttack( CUserCmd* pUserCmd , bool AddSubTIck = false ) -> void;
	auto SetDontAttack( CUserCmd* pUserCmd , bool AddSubTIck = false ) -> void;
	auto SetJump(CUserCmd* pUserCmd, bool AddSubTIck = false, float when = 0.01f) -> void;
	auto SetDontJump( CUserCmd* pUserCmd , bool AddSubTIck = false, float when = 0.01f ) -> void;

public:
	auto AddProcessSubTick( const uint64_t Button , const bool Pressed ) -> void;
	auto AddProcessSubTick( const uint64_t Button , const bool Pressed , const float When ) -> void;
	auto AddProcessAnalogSubTick(const float forwardDelta, const float leftDelta, const float yawDelta, const float pithDelta, const float When) -> void;

public:
	auto OnCBaseUserCmdPB(CBaseUserCmdPB* pBaseUserCmdPB) -> void;

private:
	auto CalculateWhenValue() -> float;
	auto AddSubtickMoveStep( CUserCmd* pUserCmd , const uint64_t button , const bool pressed , const float when ) -> void;
	auto SpoofCrc() -> std::string;
	auto AddAnalogSubtick(CUserCmd* pUserCmd, float forwardDelta, float leftDelta, float yaw_delta, float pith_delta, float when) -> void;

private:
	CBaseUserCmdPB m_Backup;

private:
	struct InternalSubTick_t
	{
		uint64_t m_Button = 0;
		bool m_Pressed = false;
		float m_flWhen = 0.f;
	};

	struct InternalAnalogSubTick_t
	{
		float m_flforwardDelta = 0.f;
		float m_flleftDelta = 0.f;

		float m_flPitchDelta = 0.f;
		float m_flYawDelta = 0.f;

		float m_flWhen = 0.f;
	};
private:
	std::vector<InternalSubTick_t> m_InternalSubTickList;
	std::vector<InternalAnalogSubTick_t> m_InternalAnalogSubTickList;
};

auto GetCL_Bypass() -> CL_Bypass*;
