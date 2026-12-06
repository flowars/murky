#pragma once

#include "../../sdk/interfaces/ccsgoinput.h"
#include "../../sdk/entity.h"
#include "../../core/sdk.h"
#include "../../sdk/interfaces/cprediction.h"

#pragma once

class CEnginePrediction
{
public:
	int m_nLastSequenceProcessed = 0;
	bool bInPrediction = false;
	CMoveData moveData;
private:
	struct PredictionData_t
	{
		float m_flRealTime; //0x0000
		int32_t m_nFrameCount; //0x0004
		float m_flFrameTime; //0x0008
		float m_flFrameTime2; //0x000C
		int32_t m_nMaxClients; //0x0010
		int32_t m_nTickBase_globals; //0x0014
		float m_flIntervalPerSubTick; //0x001C
		double m_dSomeTime; //0x0020
		float m_flCurrentTime; //0x0030
		float m_flIntervalPerTick; //0x0034
		float m_flSomeTickFrac; //0x0038
		float m_flSomeTickFrac2; //0x003C
		int32_t m_nTickCount; //0x0044
		int32_t m_nTickCount2; //0x0048
		float m_flTickFraction; //0x004C
		int32_t shitpred;
		uint64_t ThreadId;

		bool m_bInPrediction;
		bool m_bFirstPrediction;
		bool m_bHasBeenPredicted;
		bool m_bShouldPredict;
		uint64_t m_slot;

		int m_nPrePredictionFlags;
		int m_nPostPredictionFlags;
		uint8_t m_nPreMoveType;
		uint8_t m_nPostMoveType;

		void* m_pMovementServicesBackup;
		Vector_t m_vPreStartPosMovement;
		Vector_t m_vPreAbsOrigin;
		Vector_t m_vAbsVelocityBackup;
		Vector_t m_vVelocityBackup;
		Vector_t m_vPreVecOrigin;
		Vector_t m_vPostVecOrigin;
		QAngle_t m_vViewAngle;
		Vector_t m_vViewAngles;

		int m_nTickBase;
		int32_t m_iCommands;

		int v25;
		int v26;
		float v27;
		int v28;
		float v29;
		int v30;

		int delta;
		float interpolation;

		int nCommandNumber;

		float m_flAccumulatedJumpError;
		float m_flSurfaceFriction;
		float m_flMaxVelocity;
		float m_flDuckAmount;
		bool m_bJumpApexPending;

		float modern_jump;
	};



	PredictionData_t m_PredictionData;

public:
	void SetupData(CUserCmd* pCmd, bool should_predict = false);
	void NetUpdatePreStart(CUserCmd* pCmd, bool should_predict = false);
	void Run(CUserCmd* pCmd, bool should_predict = false);
	void StartPrediction(CUserCmd* pCmd, bool should_predict = false);
	void FinishPrediction(CUserCmd* pCmd, bool should_predict = false);
	void OnPostCreateMove();
	void RestoreEntity(bool should_fullrepredict = false);
	bool Check(bool should_predict = false);

	void RunSimulation(CUserCmd* pCmd);

	std::uint32_t GetPreFlags() const
	{
		return m_PredictionData.m_nPrePredictionFlags;
	}

	std::uint32_t GetPostFlags() const
	{
		return m_PredictionData.m_nPostPredictionFlags;
	}

	PredictionData_t* GetPredictionData()
	{
		return &m_PredictionData;
	};
};

inline auto g_Prediction = std::make_unique<CEnginePrediction>();
