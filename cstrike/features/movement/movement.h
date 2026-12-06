#pragma once

#include "../../sdk/datatypes/qangle.h"
#include "../../sdk/interfaces/cgametracemanager.h"

class CUserCmd;
class CBaseUserCmdPB;
class CCSGOInputHistoryEntryPB;
class CCSGOInput;

class CCSPlayerController;
class C_CSPlayerPawn;

namespace F::MOVEMENT
{
	inline bool Detection[5] = { false, false, false, false, false };
	inline bool WasInAir2 = false;
	inline QAngle_t SavedViewangle{};

	struct EdgeBug_s {
		bool Crouched;
		bool FoundEdgeBug;
		int EdgebugTick;
		bool Strafing;
		float YawDelta;
		float Forwardmove, Sidemove;
		float StartingYaw;
		int EbLength;
		int Ticks_Left;
		int SavedCmdCommandNumber_LOCK;

		QAngle_t SavedViewang;

		Vector_t FirstTickVecOrigin;
		Vector_t EdgeBugPos;

		std::vector<Vector_t> EdgeBugPath;

		void Reset()
		{
			Crouched = false;
			FoundEdgeBug = false;
			Strafing = false;
			YawDelta = Forwardmove = Sidemove = StartingYaw = 0.f;
			EdgebugTick = EbLength = Ticks_Left = SavedCmdCommandNumber_LOCK = 0;
			SavedViewang = { 0.f, 0.f, 0.f };
			FirstTickVecOrigin = EdgeBugPos = { 0.f, 0.f, 0.f };
			EdgeBugPath = {};
		}
	};
	inline EdgeBug_s EdgeBug_data;

	struct FireMan_s
	{
		bool detected = false;
		float ladder_yaw = 0.f;
		int ticks_on_ladder = 0;
		bool in_jumping = false;
		int sequence_number = 0;

		void set_detected(float viewangle_yaw, int ticks_on_ladder, int max_ladder_ticks);
		void set_undetected()
		{
			this->detected = false;
			this->ladder_yaw = 0.f;
			this->ticks_on_ladder = 0;
			this->in_jumping = false;
			this->sequence_number = 0;
		}

		bool in_glide();

		bool should_strip_jump();


	} inline m_fireman_data;

	void OnMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd);
	void OnPreMove(CCSGOInput* Input, CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd);

	void BunnyHop(CUserCmd* pCmd, bool isValidGround);
	void JumpBug(CUserCmd* pCmd, bool isValidGround);
	void EdgeJump(CUserCmd* pCmd);
	void MiniJump(CUserCmd* pCmd);
	void LadderJump(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd);
	void EdgeBug(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd);
	void VisualiseEdgeBug();
	void FireMan(CUserCmd* pCmd, CBaseUserCmdPB* pBaseCmd);
	void MovementCorrection(CBaseUserCmdPB* pUserCmd, const QAngle_t& angDesiredViewPoint, QAngle_t& angSavedViewangle, bool should_correct = false);
	void FixMovement(CUserCmd* cmd, const QAngle_t& angle);

	inline GameTrace_t TraceMovement{};
}
