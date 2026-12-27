//Made by GhoulKaneki

#ifndef TAS_RECORDER_H
#define TAS_RECORDER_H

#include <engine/shared/protocol.h>
#include <game/client/prediction/gameworld.h>
#include <vector>
#include <fstream>
#include <string>
#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>

#include <game/client/prediction/entities/character.h>

struct CTasFrame
{
	CNetObj_PlayerInput m_Input;
	vec2 m_Pos;
	vec2 m_PrevPos;
	int m_WeekStrong;

	CTasFrame() : m_Pos({0.0f, 0.0f}), m_PrevPos({0.0f, 0.0f}), m_WeekStrong(0) {} 
};

struct CTasInput
{
	CTasFrame m_Frame;
	CTasFrame m_DummyFrame;
};

class CTasRecorder : public CComponent
{
	private:
		bool m_Playing;
		bool m_Recording;
		bool m_InWorld;
		std::vector<CTasInput> m_InputArray;
		std::string current_tas_file;
		size_t m_PlaybackPosition;
		int m_StartTick;
		float m_StartTime;

		vec2 m_LocalWorldPos;
		vec2 m_PrevLocalWorldPos;
		vec2 m_RenderPos;

		bool m_Paused;
		bool m_InfPause;

		bool m_CanTas;
		bool m_DummyMode;

		double m_RecordAccumulator;
		int64_t m_LastTickTime;

		int m_OldMargin;

		std::vector<std::unique_ptr<CGameWorld>> m_TasArray;

		CCharacter *m_LocalTasCharacter;
		CCharacter *m_LocalDummyTasCharacter;

		CNetObj_PlayerInput m_PauseInput;

		CNetObj_PlayerInput *m_MainInput;
		CNetObj_PlayerInput *m_DummyInput;

		CNetObj_Character m_TasRenderCur;
		CNetObj_Character m_TasRenderPrev;
		CTeeRenderInfo m_TasRenderInfo;

		CNetObj_Character m_TasDummyRenderCur;
		CNetObj_Character m_TasDummyRenderPrev;
		CTeeRenderInfo m_TasDummyRenderInfo;

		void UpdateRenderInfo(bool First);
		void FoundInputs();
		void CheckFolder();

		void PushWorldToArray();
		void CopyFromWorld(CGameWorld *pFrom) const;

	public:
		int Sizeof() const override { return sizeof(*this); }

		std::unique_ptr<CGameWorld> m_TasWorld;
		CNetObj_PlayerInput m_TasInput;

		struct TasPlayersRender
		{
			bool m_Active;
			CNetObj_Character m_TasRenderCur;
			CNetObj_Character m_TasRenderPrev;
			CTeeRenderInfo m_TasRenderInfo;
		};
		TasPlayersRender m_PlayersRenderData[MAX_CLIENTS];

		CNetObj_Character GetTasRenderCur() const { return m_TasRenderCur; }
		CNetObj_Character GetTasRenderPrev() const { return m_TasRenderPrev; }
		CTeeRenderInfo GetTasRenderInfo() const { return m_TasRenderInfo; }

		CNetObj_Character GetTasDummyRenderCur() const { return m_TasDummyRenderCur; }
		CNetObj_Character GetTasDummyRenderPrev() const { return m_TasDummyRenderPrev; }
		CTeeRenderInfo GetTasDummyRenderInfo() const { return m_TasDummyRenderInfo; }

		CCharacter *GetCharacter();
		CCharacter *GetCharacter(int Num);
		CCharacter *GetCharacterForSave(int Num, bool Dummy);
		int64_t GetStartTick() const { return m_StartTick; };
		float GetStartTime() const { return m_StartTime; };

		CCharacterCore *GetCharacterCore();
		CCharacter *GetCharacterById(int ID);

		const vec2 GetRenderPos() const { return m_RenderPos; }
		std::vector<CTasInput> &GetInputArray() { return m_InputArray; }

		void RenderPlayer(
			const CNetObj_Character *pPrevChar,
			const CNetObj_Character *pPlayerChar,
			const CTeeRenderInfo *pRenderInfo,
			int ClientId,
			float Intra = 0.0f);

		void RenderHook(
			const CNetObj_Character *pPrevChar,
			const CNetObj_Character *pPlayerChar,
			const CTeeRenderInfo *pRenderInfo,
			int ClientId,
			float Intra = 0.0f);

		void RenderHookCollLine(
			const CNetObj_Character *pPrevChar,
			const CNetObj_Character *pPlayerChar,
			int ClientId,
			float Intra = 0.0f);

		void OnInit() override;
		void OnConsoleInit() override;
		void OnUpdate() override;
		void OnRender() override;
		void OnNewSnapshot() override;

		static void ConStartRecord(IConsole::IResult *pResult, void *pUserData);
		static void ConStopRecord(IConsole::IResult *pResult, void *pUserData);
		static void ConStartPlayback(IConsole::IResult *pResult, void *pUserData);
		static void ConRestartTas(IConsole::IResult *pResult, void *pUserData);
		static void ConStopPlayback(IConsole::IResult *pResult, void *pUserData);
		static void ConCreateWorld(IConsole::IResult *pResult, void *pUserData);
		static void ConDeleteWorld(IConsole::IResult *pResult, void *pUserData);
		static void ConDeleteLastTick(IConsole::IResult *pResult, void *pUserData);
		static void ConForward(IConsole::IResult *pResult, void *pUserData);
		static void ConTasPause(IConsole::IResult *pResult, void *pUserData);

		void StartRecord(std::string file_name);
		void StopRecord();
		void StartPlayback();
		void StopPlayback();
		void StopRecordWithoutSave();

        void SaveToFile();
        void LoadFromFile(std::string file_name);

		void RestartTAS();
		void ExitTAS();
		void EnterTAS();

		void DoWorldTick(CNetObj_PlayerInput *pInput, bool Paused);
		void HandlePause(CNetObj_PlayerInput *pInput);
		void CreateNewWorld();
		void DeleteTasWorld();
		float PreviewIntra();
		void RemoveTick(int Ticks);
		void ForwardTick(int Ticks);
		void MainResetInput();
		bool CanDoTas() const { return m_CanTas; }
		void UpdateDummy();
		void RefreshRender();
		void ConvertToInputArray();
		void AutoShowall(bool Off);
		
		bool m_RestartInput;

		CCharacter *GetLocalCharacter() { return m_LocalTasCharacter; }
		vec2 m_MousePos;
		vec2 m_PrevMousePos;

		bool m_Showall;
		int m_ShowallTicks;

		int m_LocalIds[NUM_DUMMIES];
		
		void DrawPlaybackLines();
		void DrawPredictedPosition();

        void RecordTick(CNetObj_PlayerInput *pInput);
        bool PlaybackTick(CNetObj_PlayerInput *pInput, CNetObj_PlayerInput *dInput);
		void HandleFakeAim();
		void PrepareTasRun();

        bool IsRecording() const { return m_Recording; }
        bool IsPlaying() const { return m_Playing; }
		bool IsInWorld() const { return m_InWorld; }
		bool DummyMode() const { return m_DummyMode; }

		vec2 GetIntraPos();
		vec2 GetIntraPos(int ID);

		vec2 GetWorldPos() const { return m_LocalWorldPos; }
		vec2 GetDummyWorldPos() const { return m_LocalDummyTasCharacter ? m_LocalDummyTasCharacter->Core()->m_Pos : vec2(0, 0); } 
		vec2 GetPrevWorldPos() const { return m_PrevLocalWorldPos; }

		int CurrentTasPoint() const { return (int)m_PlaybackPosition; }

};

#endif
