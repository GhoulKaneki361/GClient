//Made by GhoulKaneki

#include <game/client/components/controls.h>

#include <base/math.h>
#include <algorithm>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/input.h>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <game/client/components/items.h>

#include <game/client/projectile_data.h>
#include <game/client/laser_data.h>
#include <game/client/animstate.h>
#include <generated/protocol.h>
#include <generated/client_data.h>
#include <generated/client_data7.h>

#include "bot_tas.h"
#include "bot_tas_render_spawn.h"
#include <engine/shared/linereader.h>
#include <base/log.h>
#include <base/time.h>

#include <game/client/prediction/gameworld.h>
#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/entities/laser.h>
#include <game/client/prediction/entities/door.h>
#include <game/client/prediction/entities/plasma.h>
#include <game/client/prediction/entities/dragger.h>
#include <game/client/prediction/entities/projectile.h>
#include <game/client/prediction/entities/pickup.h>
#include <game/gamecore.h>

void CTasRecorder::OnInit()
{
	m_Playing = false;
	m_Recording = false;
    m_InWorld = false;
	m_RestartInput = false;
	m_CanTas = false;
	m_PlaybackPosition = 0;
    m_LocalWorldPos = vec2(0, 0);
	m_DummyMode = false;
	m_MainInput = nullptr;
	m_DummyInput = nullptr;
	m_TasWorld = std::make_unique<CGameWorld>();

	m_LocalIds[0] = -1;
	m_LocalIds[1] = -1;

	m_LastTickTime = 0;
	m_RecordAccumulator = 0.0f;
}

void CTasRecorder::OnConsoleInit()
{
 	Console()->Register("tas_record", "s[file_name]", CFGFLAG_CLIENT, ConStartRecord, this, "Start record");
	Console()->Register("tas_stop_record", "", CFGFLAG_CLIENT, ConStopRecord, this, "Stop record");
	Console()->Register("tas_playback", "", CFGFLAG_CLIENT, ConStartPlayback, this, "Start playback");
	Console()->Register("tas_stop_playback", "", CFGFLAG_CLIENT, ConStopPlayback, this, "Stop playback"); 
	Console()->Register("tas_restart", "", CFGFLAG_CLIENT, ConStopPlayback, this, "Restart current tas"); 

    Console()->Register("tas_open_world", "", CFGFLAG_CLIENT, ConCreateWorld, this, "Create tas world"); 
    Console()->Register("tas_exit_world", "", CFGFLAG_CLIENT, ConDeleteWorld, this, "Stop playback"); 
    Console()->Register("tas_back", "", CFGFLAG_CLIENT, ConDeleteLastTick, this, "Tas back"); 
	//Console()->Register("tas_forward", "", CFGFLAG_CLIENT, ConForward, this, "Tas forward"); 
    //Console()->Register("tas_pause", "", CFGFLAG_CLIENT, ConTasPause, this, "Pause tas"); 
}

void CTasRecorder::ConStartRecord(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    std::string file_name{pResult->GetString(0)};
    pClient->StartRecord(file_name);
}

void CTasRecorder::ConStopRecord(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->StopRecord();
}

void CTasRecorder::ConStartPlayback(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->StartPlayback();
}

void CTasRecorder::ConStopPlayback(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->StopPlayback();
}

void CTasRecorder::ConRestartTas(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->RestartTAS();
}

void CTasRecorder::ConCreateWorld(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->CreateNewWorld();
}

void CTasRecorder::ConDeleteWorld(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->DeleteTasWorld();
}

void CTasRecorder::ConDeleteLastTick(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->RemoveTick(g_Config.m_ClTasAmountTicksBack);
}

void CTasRecorder::ConForward(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->ForwardTick(g_Config.m_ClTasAmountTicksBack);
}

void CTasRecorder::ConTasPause(IConsole::IResult *pResult, void *pUserData)
{
    CTasRecorder *pClient = static_cast<CTasRecorder *>(pUserData);
    pClient->m_InfPause = !pClient->m_InfPause;
}

void CTasRecorder::CreateNewWorld()
{
	m_TasWorld = std::make_unique<CGameWorld>();
	CopyFromWorld(&GameClient()->m_PredictedWorld);
	m_TasWorld->Switchers() = GameClient()->PredSwitchers();
	m_TasWorld->m_PredictedEvents.clear();

	m_LocalIds[0] = GameClient()->m_aLocalIds[g_Config.m_ClDummy];
	m_LocalIds[1] = GameClient()->m_aLocalIds[!g_Config.m_ClDummy];

	if(!g_Config.m_ClTasPredictPlayers)
	{
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			if(i == m_LocalIds[0] || (g_Config.m_ClTasDummyEnable && Client()->DummyConnected() && i == m_LocalIds[1]))
				continue;

			CCharacter *pChr = m_TasWorld->GetCharacterById(i);
			if(pChr)
			{
				m_TasWorld->RemoveCharacter(pChr);
				m_TasWorld->RemoveEntity(pChr);
			}
		}
	}

	m_LocalTasCharacter = m_TasWorld->GetCharacterById(m_LocalIds[0]);
	m_LocalTasCharacter->m_PredictTiles = true;

	if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
	{
		m_LocalDummyTasCharacter = m_TasWorld->GetCharacterById(m_LocalIds[1]);
 		m_LocalDummyTasCharacter->m_PredictTiles = true;
	}
	else if(g_Config.m_ClTasDummyEnable)
	{
		g_Config.m_ClTasDummyEnable = 0;
	}

	PushWorldToArray();

    UpdateRenderInfo(true);
    
    GameClient()->m_Controls.m_aSavedData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
    m_InWorld = true;
    
}

void CTasRecorder::PushWorldToArray()
{
	auto World = std::make_unique<CGameWorld>();
	World->CopyWorld(m_TasWorld.get());
	m_TasArray.push_back(std::move(World));
}

void CTasRecorder::CopyFromWorld(CGameWorld* pFrom) const
{
	if(!m_TasWorld)
		return;

	m_TasWorld->CopyWorld(pFrom);
	m_TasWorld->m_pChild = nullptr;
	m_TasWorld->m_pParent = nullptr;
}

void CTasRecorder::DeleteTasWorld()
{
	m_LocalTasCharacter = nullptr;
	m_LocalDummyTasCharacter = nullptr;

	m_LocalIds[0] = -1;
	m_LocalIds[1] = -1;

	m_TasArray.clear();

	if(m_TasWorld)
	{
		m_TasWorld.reset();
	}

	m_RestartInput = false;
    m_InWorld = false;
}

void CTasRecorder::CheckFolder()
{
	char DirectoryPath[128];
	Storage()->GetCompletePath(IStorage::TYPE_SAVE, "", DirectoryPath, sizeof(DirectoryPath));

    std::filesystem::path Path = std::string{DirectoryPath} + "/GClient/TAS Records";
	std::filesystem::create_directories(Path);
}

void CTasRecorder::OnUpdate()
{
	if(m_Recording && m_InWorld)
	{
		const int64_t Now = time_get();
		
		if(m_LastTickTime == 0)
		{
			m_LastTickTime = Now;
			return;
		}

		const double Delta = (double)(Now - m_LastTickTime) / (double)time_freq();
		m_LastTickTime = Now;

		int Data[128];
		
		m_RecordAccumulator += Delta;
		
		const int RecordTps = std::clamp(g_Config.m_ClTasTPS, 1, (int)SERVER_TICK_SPEED);
		const double StepTime = 1.0 / (double)RecordTps;

		while(m_RecordAccumulator >= StepTime)
		{
			m_RecordAccumulator -= StepTime;
			GameClient()->m_Controls.SnapInput(Data, true);

			if(g_Config.m_ClTasRewind)
			{
				RemoveTick(g_Config.m_ClTasAmountTicksBack);
				UpdateRenderInfo(false);
				continue;
			}
			
			if(g_Config.m_ClTasForward)
			{
				ForwardTick(g_Config.m_ClTasAmountTicksBack);
				UpdateRenderInfo(false);
				continue;
			}

			DoWorldTick(&GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy], m_Paused);
		}
	}
}

void CTasRecorder::OnNewSnapshot()
{
	if(m_Showall && m_ShowallTicks + 10 < Client()->GameTick(g_Config.m_ClDummy))
	{
		StartRecord(g_Config.m_ClTasCurrentFile);
		AutoShowall(true);
	}
}

void CTasRecorder::MainResetInput()
{
	//Reset input for 0 fire and other thinks
	CNetObj_PlayerInput *input = &GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
	input->m_Fire = 0;
	input->m_Hook = 0;
	input->m_Jump = 0;
	input->m_Direction = 0;
}

void CTasRecorder::PrepareTasRun()
{
	if(!m_Playing || m_CanTas)
		return;

	//check start weapon
	if(GameClient()->m_PredictedChar.m_ActiveWeapon != WEAPON_GUN && GameClient()->m_PredictedChar.m_ActiveWeapon != WEAPON_HAMMER)
	{
		GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = WEAPON_GUN + 1;
		return;
	}

	GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_Fire = m_InputArray[1].m_Frame.m_Input.m_Fire;

	//Check target pos
	int TargetX = m_InputArray[1].m_Frame.m_Input.m_TargetX;
	if(GameClient()->m_PredictedChar.m_Input.m_TargetX != TargetX)
	{
		GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_TargetX = TargetX;
	}

	int TargetY = m_InputArray[1].m_Frame.m_Input.m_TargetY;
	if(GameClient()->m_PredictedChar.m_Input.m_TargetY != TargetY)
	{
		GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_TargetY = TargetY;
	}

	if(g_Config.m_ClTasCheckStartPos && distance(GameClient()->m_PredictedChar.m_Pos, m_InputArray[0].m_Frame.m_Pos) > 1.0f)
	{
		GameClient()->Echo("TAS: Preparations for tas have been interrupted");
		StopPlayback();
		return;
	}

	GameClient()->m_Controls.m_aLastData[g_Config.m_ClDummy] = m_InputArray[1].m_Frame.m_Input;

	if(m_DummyMode)
	{

		CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
		CCharacterCore m_DummyCore = GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted;

		//Check target pos
		int TargetX = m_InputArray[1].m_DummyFrame.m_Input.m_TargetX;
		if(m_DummyCore.m_Input.m_TargetX != TargetX)
		{
			pDummyInput->m_TargetX = TargetX;
		}

		int TargetY = m_InputArray[1].m_DummyFrame.m_Input.m_TargetY;
		if(m_DummyCore.m_Input.m_TargetY != TargetY)
		{
			pDummyInput->m_TargetY = TargetY;
		}

		//check start weapon
		if(m_DummyCore.m_ActiveWeapon != WEAPON_GUN && m_DummyCore.m_ActiveWeapon != WEAPON_HAMMER)
		{
			pDummyInput->m_WantedWeapon = WEAPON_GUN + 1;
			return;
		}

		pDummyInput->m_Fire = m_InputArray[1].m_DummyFrame.m_Input.m_Fire;

		if(g_Config.m_ClTasCheckStartPos && distance(m_DummyCore.m_Pos, m_InputArray[0].m_DummyFrame.m_Pos) > 1.0f)
		{
			GameClient()->Echo("TAS: Preparations for tas have been interrupted");
			StopPlayback();
			return;
		}

		GameClient()->m_Controls.m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		GameClient()->m_Controls.m_aLastData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aInputData[!g_Config.m_ClDummy];

	}

	bool FireInputRestore = Client()->GameTick(g_Config.m_ClDummy) > (GameClient()->m_TasRecorder.GetStartTick() + (float)(SERVER_TICK_SPEED));
	if(FireInputRestore)
	{
		m_CanTas = true;
	}
}

void CTasRecorder::StartRecord(std::string file_name)
{
	if(m_Recording || m_Playing)
        return;

	if(g_Config.m_ClTasAutoShowall && !m_Showall)
	{
		AutoShowall(false);
		return;
	}

    CheckFolder();

	m_Recording = true;
	m_LastTickTime = 0;
	m_RecordAccumulator = 0.0f;
    m_StartTick = Client()->GameTick(g_Config.m_ClDummy);
	CreateNewWorld();

	//log_info("TAS", "Started tas recording to %s", "Records/" + file_name);

	std::string FilePosition = "Records/" + file_name;
	char aBuf[64];
	str_format(aBuf, sizeof(aBuf), "TAS: Started tas recording to '%s'", FilePosition.c_str());

	GameClient()->Echo(aBuf);

}

void CTasRecorder::StopRecord()
{
   if(!m_Recording)
        return;

    m_Recording = false;
    m_StartTick = 0;
	GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aSavedData[g_Config.m_ClDummy];
	SaveToFile();
	//RefreshRender();
	DeleteTasWorld();
    //log_info("TAS", "Stopped TAS record");

	GameClient()->Echo("TAS: Stopped TAS record");

}

void CTasRecorder::StopRecordWithoutSave()
{
   if(!m_Recording)
        return;

    m_Recording = false;
    m_StartTick = 0;
	GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aSavedData[g_Config.m_ClDummy];
	DeleteTasWorld();

	GameClient()->Echo("TAS: Stopped TAS record");
}

void CTasRecorder::StartPlayback()
{
    if(m_Playing)
        return;

    //LoadFromFile(file_name);
    if(!m_InputArray.empty())
    {
        m_Playing = true;
        m_StartTick = Client()->GameTick(g_Config.m_ClDummy);
        m_PlaybackPosition = 1;
		m_CanTas = false;
        m_OldMargin = g_Config.m_ClPredictionMargin;
		switch(g_Config.m_ClTasAutoMarginMode)
		{
			case 1: { g_Config.m_ClPredictionMargin = Client()->GetPredictionTime(); } break;
			case 2: { g_Config.m_ClPredictionMargin = g_Config.m_ClTasAutoMarginCustomValue; } break;
		}
		FoundInputs();

		GameClient()->Echo("TAS: Started TAS playback");
    }
}

void CTasRecorder::RefreshRender()
{
	GameClient()->m_TasRecorderRender.RefreshCharacters();
}

void CTasRecorder::FoundInputs()
{
	if(!m_DummyMode)
	{
		m_MainInput = &GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
		return;
	}

	m_MainInput = &GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
	m_DummyInput = &GameClient()->m_DummyInput;
}

void CTasRecorder::StopPlayback()
{
    if(!m_Playing)
        return;

    m_Playing = false;
    m_StartTick = 0;
	m_CanTas = false;
    g_Config.m_ClPredictionMargin = m_OldMargin;
	GameClient()->m_Effects.Confetti(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_RenderPos, 1.0f);

	if(m_DummyMode)
		GameClient()->m_Effects.Confetti(GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_RenderPos, 1.0f);

	GameClient()->Echo("TAS: TAS finished");
}

void CTasRecorder::RestartTAS()
{
	if(!m_Recording || m_TasArray.size() <= 1)
		return;

	if(m_TasArray.size() > 1)
		RemoveTick(m_TasArray.size() - 1);

	CopyFromWorld(m_TasArray.back().get());
	m_LocalTasCharacter = GetCharacter();
	UpdateDummy();
}

void CTasRecorder::AutoShowall(bool Off)
{
	if(Off)
	{
		GameClient()->m_Chat.SendChat(0, "/showall 0");
		m_Showall = false;
	}
	else
	{
		GameClient()->m_Chat.SendChat(0, "/showall 1");
		m_Showall = true;
		m_ShowallTicks = Client()->GameTick(g_Config.m_ClDummy);
	}
}

void CTasRecorder::ExitTAS()
{
	m_InWorld = false;
}

void CTasRecorder::EnterTAS()
{
	m_InWorld = true;
}

bool CTasRecorder::PlaybackTick(CNetObj_PlayerInput *pInput, CNetObj_PlayerInput *dInput)
{
    if(!m_Playing || m_PlaybackPosition >= m_InputArray.size())
    {
        if(m_Playing && m_PlaybackPosition >= m_InputArray.size())
        {
            StopPlayback();
        }
        return false;
    }

    const CTasInput &Input = m_InputArray[m_PlaybackPosition];

    *m_MainInput = Input.m_Frame.m_Input;
	m_MainInput->m_NextWeapon += m_MainInput->m_NextWeapon - Input.m_Frame.m_Input.m_NextWeapon;
	m_MainInput->m_PrevWeapon += m_MainInput->m_PrevWeapon - Input.m_Frame.m_Input.m_PrevWeapon;

	GameClient()->m_Controls.m_aLastData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];

	if(m_DummyMode)
	{
		*m_DummyInput = Input.m_DummyFrame.m_Input;
		m_DummyInput->m_NextWeapon += m_DummyInput->m_NextWeapon - Input.m_DummyFrame.m_Input.m_NextWeapon;
		m_DummyInput->m_PrevWeapon += m_DummyInput->m_PrevWeapon - Input.m_DummyFrame.m_Input.m_PrevWeapon;

		GameClient()->m_Controls.m_aLastData[!g_Config.m_ClDummy] = GameClient()->m_Controls.m_aInputData[!g_Config.m_ClDummy];
		GameClient()->m_Controls.m_aInputData[!g_Config.m_ClDummy] = *m_DummyInput;
	}

	//GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy] = vec2(Input.m_Input.m_TargetX, Input.m_Input.m_TargetY);

    m_PlaybackPosition++;
    return true;

}

void CTasRecorder::RecordTick(CNetObj_PlayerInput *pInput)
{
    if (!m_Recording || !pInput)
        return;

    CTasInput Input;
    Input.m_Frame.m_Input = *pInput;
	Input.m_Frame.m_Pos = GameClient()->m_PredictedChar.m_Pos;

    m_InputArray.push_back(Input);
}


void CTasRecorder::RemoveTick(int Ticks)
{
	if(!m_InWorld || m_TasArray.size() <= 1 || m_TasArray.empty() || Ticks <= 0)
		return;

    for(int i = 0; i < Ticks; i++)
	{
		if(m_TasArray.empty() || m_TasArray.size() <= 1)
			break;

		m_TasArray.back().reset();
        m_TasArray.pop_back();
	}

	CopyFromWorld(m_TasArray.back().get());
	m_LocalTasCharacter = GetCharacter();
	UpdateDummy();

	if(!(GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_Hook&1) && m_LocalTasCharacter->Core()->m_Input.m_Hook & 1)
		m_LocalTasCharacter->Core()->m_Input.m_Hook = 0;

	GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy] = m_LocalTasCharacter->Core()->m_Input;
	if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
	{
		GameClient()->m_DummyInput = m_LocalDummyTasCharacter->Core()->m_Input;
	}

	if(g_Config.m_ClTasPauseAfterBack)
	{
		m_PauseInput = GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
		m_Paused = true;
	}

}

void CTasRecorder::ForwardTick(int Ticks)
{
	if(!m_InWorld || Ticks <= 0)
		return;

    for(int i = 0; i < Ticks; i++)
	{
		m_LocalTasCharacter = GetCharacter();
		UpdateDummy();

		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected()) { m_LocalDummyTasCharacter->OnDirectInput(&GameClient()->m_DummyInput); }
		m_LocalTasCharacter->OnDirectInput(&GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy]);
		m_TasWorld->m_GameTick++;
		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected()) { m_LocalDummyTasCharacter->OnPredictedInput(&GameClient()->m_DummyInput); }
		m_LocalTasCharacter->OnPredictedInput(&GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy]);
		m_TasWorld->Tick();

		m_LocalTasCharacter = GetCharacter();
		UpdateDummy();

		PushWorldToArray();
	}

	CopyFromWorld(m_TasArray.back().get());
	m_LocalTasCharacter = GetCharacter();
	UpdateDummy();

	GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy] = m_LocalTasCharacter->Core()->m_Input;
	if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
	{
		GameClient()->m_DummyInput = m_LocalDummyTasCharacter->Core()->m_Input;
	}

	if(g_Config.m_ClTasPauseAfterBack)
	{
		m_PauseInput = GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
		m_Paused = true;
	}

}

void CTasRecorder::HandlePause(CNetObj_PlayerInput *pInput)
{

	const bool Direction = (pInput->m_Direction != 0) && (m_PauseInput.m_Direction == 0);
	const bool Jump = (pInput->m_Jump != 0) && (m_PauseInput.m_Jump == 0);
	const bool Hook = (pInput->m_Hook != 0) && (m_PauseInput.m_Hook == 0);
	const bool Fire = ((pInput->m_Fire & 1) == 1) && ((m_PauseInput.m_Fire & 1) == 0);

	if(Direction || Jump || Hook || Fire)
	{
		m_Paused = false;
	}

	m_PauseInput = *pInput;
	
}

void CTasRecorder::DoWorldTick(CNetObj_PlayerInput *pInput, bool Paused)
{
    if(!m_InWorld || !m_TasWorld)
        return;

	m_LocalTasCharacter = GetCharacter();
	UpdateDummy();

	if(Paused)
		HandlePause(pInput);

	if(!Paused && !m_InfPause && !(GameClient()->m_Menus.IsActive() || GameClient()->m_Chat.IsActive()))
	{
		m_LocalTasCharacter = GetCharacter();
		UpdateDummy();

		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected()) { m_LocalDummyTasCharacter->OnDirectInput(&GameClient()->m_DummyInput); }
		m_LocalTasCharacter->OnDirectInput(pInput);
		m_TasWorld->m_GameTick++;
		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected()) { m_LocalDummyTasCharacter->OnPredictedInput(&GameClient()->m_DummyInput); }
		m_LocalTasCharacter->OnPredictedInput(pInput);
		m_TasWorld->Tick();

		m_LocalTasCharacter = GetCharacter();
		UpdateDummy();

		if(g_Config.m_ClTasAutoBack && m_LocalTasCharacter->Core()->m_FreezeEnd != 0)
		{
			RemoveTick(g_Config.m_ClTasAmountTicksBack);
		}
		else if(g_Config.m_ClTasAutoForward && m_LocalTasCharacter->Core()->m_FreezeEnd != 0)
		{
			std::vector<CCharacterCore> Core(150);
			GameClient()->m_Controls.PredictPosition(m_LocalIds[g_Config.m_ClDummy], 150, Core.data());

			int UnFreezeId = -1;
			for(int i = 0; i < Core.size(); i++)
			{
				if(Core[i].m_FreezeEnd == 0 && !Core[i].m_IsInFreeze)
				{
					UnFreezeId = i;
					break;
				}
			}

			PushWorldToArray();
			if(UnFreezeId != -1)
				ForwardTick(UnFreezeId - 3);

		}
		else
		{
			PushWorldToArray();
		}
	}

    m_LocalWorldPos = m_LocalTasCharacter->m_Pos;
    m_PrevLocalWorldPos = m_LocalWorldPos;

	m_PrevMousePos = m_MousePos;
	m_MousePos = vec2((float)m_LocalTasCharacter->Core()->m_Input.m_TargetX, (float)m_LocalTasCharacter->Core()->m_Input.m_TargetY);

    UpdateRenderInfo(false);
}

void CTasRecorder::UpdateDummy()
{
	if(!g_Config.m_ClTasDummyEnable || !Client()->DummyConnected())
		return;

	m_LocalDummyTasCharacter = m_TasWorld->GetCharacterById(m_LocalIds[1]);
}

float CTasRecorder::PreviewIntra()
{
	const int RecordTps = std::clamp(g_Config.m_ClTasTPS, 1, (int)SERVER_TICK_SPEED);
	const double StepTime = 1.0 / (double)RecordTps;
	if(StepTime <= 0.0)
	{
		return 1.0f;
	}

	return std::clamp((float)(m_RecordAccumulator / StepTime), 0.0f, 1.0f);
}

void CTasRecorder::DrawPlaybackLines()
{
	if(!g_Config.m_ClTasDrawLines || !m_Playing || m_InputArray.empty() || current_tas_file.empty())
		return;
	
	const ColorRGBA GreenColor(0.0f, 1.0f, 0.0f, 0.5f);
	const int Max = SERVER_TICK_SPEED;

	for(int i = m_PlaybackPosition; i < m_PlaybackPosition + SERVER_TICK_SPEED && i < m_InputArray.size() - 1; i++)
	{
		float WaitTicks = 1.0f - ((float)(i - m_PlaybackPosition) / (float)Max);
		const ColorRGBA CurrentColor = GreenColor.Multiply(WaitTicks);

		vec2 Pos = m_InputArray[i].m_Frame.m_Pos;
		GameClient()->m_Controls.DrawFullCircle(Pos, 3.5f, CurrentColor);

		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
		{
			vec2 DummyPos = m_InputArray[i].m_DummyFrame.m_Pos;
			GameClient()->m_Controls.DrawFullCircle(DummyPos, 3.5f, CurrentColor);
		}
	}
	
}

void CTasRecorder::DrawPredictedPosition()
{
	if(!g_Config.m_ClTasPredictPosition)
		return;

	std::vector<CCharacterCore> m_Core(g_Config.m_ClTasPredictPositionTick);

	GameClient()->m_Controls.PredictPosition(m_LocalIds[g_Config.m_ClDummy], g_Config.m_ClTasPredictPositionTick, m_Core.data());

	const ColorRGBA GreenColor(0.0f, 1.0f, 0.0f, 0.5f);
	for(int i = 0; i < m_Core.size(); i++)
	{
		float Darkest = 1.0f - ((float)i / (float)(m_Core.size() - 1));

		ColorRGBA color = GreenColor.Multiply(Darkest);
		if(m_Core[i].m_FreezeEnd != 0)
			color = ColorRGBA(1.0f, 0.0f, 0.0f, 0.5f);

		GameClient()->m_Controls.DrawFullCircle(m_Core[i].m_Pos, 4.0f, color);
	}

	if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
	{
		std::vector<CCharacterCore> m_DummyCore(g_Config.m_ClTasPredictPositionTick);

		GameClient()->m_Controls.PredictPosition(m_LocalIds[!g_Config.m_ClDummy], g_Config.m_ClTasPredictPositionTick, m_DummyCore.data());

		for(int i = 0; i < m_DummyCore.size(); i++)
		{
			float Darkest = 1.0f - ((float)i / (float)(m_DummyCore.size() - 1));

			ColorRGBA color = GreenColor.Multiply(Darkest);
			if(m_DummyCore[i].m_FreezeEnd != 0)
				color = ColorRGBA(1.0f, 0.0f, 0.0f, 0.5f);

			GameClient()->m_Controls.DrawFullCircle(m_DummyCore[i].m_Pos, 4.0f, color);
		}
	}

}

CCharacter *CTasRecorder::GetCharacter()
{
    if(!m_TasWorld)
        return nullptr;

	CCharacter *pChr = m_TasWorld->GetCharacterById(m_LocalIds[g_Config.m_ClDummy]);
	return !pChr ? nullptr : pChr;
}

vec2 CTasRecorder::GetIntraPos()
{
	if(!m_PlayersRenderData[m_LocalIds[g_Config.m_ClDummy]].m_Active)
		return vec2(0, 0);

	const float Intra = PreviewIntra();
	const vec2 Cur = vec2(m_PlayersRenderData[m_LocalIds[g_Config.m_ClDummy]].m_TasRenderCur.m_X, m_PlayersRenderData[m_LocalIds[g_Config.m_ClDummy]].m_TasRenderCur.m_Y);
	const vec2 Prev = vec2(m_PlayersRenderData[m_LocalIds[g_Config.m_ClDummy]].m_TasRenderPrev.m_X, m_PlayersRenderData[m_LocalIds[g_Config.m_ClDummy]].m_TasRenderPrev.m_Y);
	return mix(Prev, Cur, Intra);
}

vec2 CTasRecorder::GetIntraPos(int ID)
{
	if(!m_PlayersRenderData[ID].m_Active)
		return vec2(0, 0);

	const float Intra = PreviewIntra();
	const vec2 Cur = vec2(m_PlayersRenderData[ID].m_TasRenderCur.m_X, m_PlayersRenderData[ID].m_TasRenderCur.m_Y);
	const vec2 Prev = vec2(m_PlayersRenderData[ID].m_TasRenderPrev.m_X, m_PlayersRenderData[ID].m_TasRenderPrev.m_Y);
	return mix(Prev, Cur, Intra);
}

CCharacter *CTasRecorder::GetCharacterById(int ID)
{
    if(!m_TasWorld)
        return nullptr;

	CCharacter *pChr = m_TasWorld->GetCharacterById(ID);
	return !pChr ? nullptr : pChr;
}

CCharacter *CTasRecorder::GetCharacter(int Num)
{
    if(!m_TasWorld)
        return nullptr;

	CCharacter *pChr = m_TasArray[Num]->GetCharacterById(m_LocalIds[g_Config.m_ClDummy]);
	return !pChr ? nullptr : pChr;
}

CCharacterCore *CTasRecorder::GetCharacterCore()
{
    if(!m_TasWorld)
        return nullptr;

	CCharacterCore *pChr = m_TasWorld->GetCharacterById(m_LocalIds[g_Config.m_ClDummy])->Core();
	return !pChr ? nullptr : pChr;
}

CCharacter *CTasRecorder::GetCharacterForSave(int Num, bool Dummy)
{
    if(!m_TasWorld || (Dummy && !g_Config.m_ClTasDummyEnable))
        return nullptr;

	CCharacter *pChr = m_TasArray[Num]->GetCharacterById((g_Config.m_ClTasDummyEnable ? (Dummy ? m_LocalIds[1] : m_LocalIds[0]) : m_LocalIds[g_Config.m_ClDummy]));
	return !pChr ? nullptr : pChr;
}

void CTasRecorder::UpdateRenderInfo(bool First)
{
    if(!m_TasWorld)
        return;

    if(First)
    {
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			CCharacter *pChr = m_TasWorld->GetCharacterById(i);
			if(!pChr)
			{
				m_PlayersRenderData[i].m_Active = false;
				continue;
			}

			m_PlayersRenderData[i].m_TasRenderInfo = GameClient()->m_aClients[i].m_RenderInfo;
			m_PlayersRenderData[i].m_TasRenderCur = GameClient()->m_Snap.m_aCharacters[i].m_Cur;
			m_PlayersRenderData[i].m_TasRenderPrev = GameClient()->m_Snap.m_aCharacters[i].m_Prev;
			m_PlayersRenderData[i].m_Active = true;
		}

    }
    else
    {
        const bool IsTeamPlay = GameClient()->IsTeamPlay();
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			if(!m_PlayersRenderData[i].m_Active)
				continue;

			CCharacter *pChr = m_TasWorld->GetCharacterById(i);
			if(!pChr)
				continue;

			m_PlayersRenderData[i].m_TasRenderPrev = m_PlayersRenderData[i].m_TasRenderCur;
			m_PlayersRenderData[i].m_TasRenderInfo.m_TeeRenderFlags = 0;
			m_PlayersRenderData[i].m_TasRenderInfo = GameClient()->m_aClients[i].m_RenderInfo;

			if(pChr->Core()->m_FreezeEnd != 0)
				m_PlayersRenderData[i].m_TasRenderInfo.m_TeeRenderFlags |= TEE_EFFECT_FROZEN | TEE_NO_WEAPON;
			if(pChr->Core()->m_LiveFrozen)
				m_PlayersRenderData[i].m_TasRenderInfo.m_TeeRenderFlags |= TEE_EFFECT_FROZEN;
			if(pChr->Core()->m_Invincible)
				m_PlayersRenderData[i].m_TasRenderInfo.m_TeeRenderFlags |= TEE_EFFECT_SPARKLE;

			if((pChr->Core()->m_FreezeEnd != 0 || pChr->GetActiveWeapon() == WEAPON_NINJA) && g_Config.m_ClShowNinja)
			{
				// change the skin for the player to the ninja
				m_PlayersRenderData[i].m_TasRenderInfo.m_aSixup[g_Config.m_ClDummy].Reset();
				m_PlayersRenderData[i].m_TasRenderInfo.ApplySkin(GameClient()->m_Players.NinjaTeeRenderInfo()->TeeRenderInfo());
				m_PlayersRenderData[i].m_TasRenderInfo.m_CustomColoredSkin = IsTeamPlay;
				if(!IsTeamPlay)
				{
					m_PlayersRenderData[i].m_TasRenderInfo.m_ColorBody = ColorRGBA(1, 1, 1);
					m_PlayersRenderData[i].m_TasRenderInfo.m_ColorFeet = ColorRGBA(1, 1, 1);
				}
			}

			m_PlayersRenderData[i].m_TasRenderCur.m_X = pChr->Core()->m_Pos.x;
			m_PlayersRenderData[i].m_TasRenderCur.m_Y = pChr->Core()->m_Pos.y;
			m_PlayersRenderData[i].m_TasRenderCur.m_VelX = pChr->Core()->m_Vel.x * 256.0f;
			m_PlayersRenderData[i].m_TasRenderCur.m_VelY = pChr->Core()->m_Vel.y * 256.0f;
			m_PlayersRenderData[i].m_TasRenderCur.m_Direction = pChr->Core()->m_Direction;
			m_PlayersRenderData[i].m_TasRenderCur.m_Angle = pChr->Core()->m_Angle;
			m_PlayersRenderData[i].m_TasRenderCur.m_HookedPlayer = pChr->Core()->HookedPlayer();
			m_PlayersRenderData[i].m_TasRenderCur.m_AttackTick = pChr->GetAttackTick();
			m_PlayersRenderData[i].m_TasRenderCur.m_Tick = m_TasWorld->GameTick();
			m_PlayersRenderData[i].m_TasRenderCur.m_AmmoCount = m_PlayersRenderData[i].m_TasRenderCur.m_Weapon >= WEAPON_HAMMER && m_PlayersRenderData[i].m_TasRenderCur.m_Weapon < NUM_WEAPONS ? pChr->GetWeaponAmmo(m_PlayersRenderData[i].m_TasRenderCur.m_Weapon) : -1;
			
			m_PlayersRenderData[i].m_TasRenderCur.m_Weapon = pChr->GetActiveWeapon();
			m_PlayersRenderData[i].m_TasRenderCur.m_HookState = pChr->Core()->m_HookState;
			m_PlayersRenderData[i].m_TasRenderCur.m_HookDx = pChr->Core()->m_HookDir.x;
			m_PlayersRenderData[i].m_TasRenderCur.m_HookDy = pChr->Core()->m_HookDir.y;
			m_PlayersRenderData[i].m_TasRenderCur.m_HookTick = pChr->Core()->m_HookTick;

			m_PlayersRenderData[i].m_TasRenderCur.m_HookX = pChr->Core()->m_HookPos.x;
			m_PlayersRenderData[i].m_TasRenderCur.m_HookY = pChr->Core()->m_HookPos.y;
			
			m_PlayersRenderData[i].m_TasRenderCur.m_Jumped = pChr->Core()->m_Jumped;

		}

    }
}

void CTasRecorder::OnRender()
{
   if(!IsPlaying() && !IsRecording())
        return;

    CScreenRect Screen = Graphics()->GetScreen();
    
    float m_Width = Screen.Width();
    float m_Height = Screen.Height();

	float m_StartX = 0.0f;
	float m_StartY = 60.0f;

	if(GameClient()->m_Voting.IsVoting())
		m_StartY += 40.0f; // 40, because 38 is height of voting (we need some space with up and down)

    char TasName[128];
	str_format(TasName, sizeof(TasName), "Name: %s", g_Config.m_ClTasCurrentFile);

	if(!str_endswith(TasName, ".tas"))
		str_append(TasName, ".tas");

    float NameLength = TextRender()->TextWidth(6, TasName);

	if(g_Config.m_ClTasHUD)
	{
		if(IsPlaying() && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		{
			char aCTimeBuf[16];
			char aFTimeBuf[16];

			const int Time = m_PlaybackPosition / Client()->GameTickSpeed();
			const int FinishTime = m_InputArray.size() / Client()->GameTickSpeed();
			
			str_time((int64_t)Time * 100, ETimeFormat::MINS, aCTimeBuf, sizeof(aCTimeBuf));
			str_time((int64_t)FinishTime * 100, ETimeFormat::MINS, aFTimeBuf, sizeof(aFTimeBuf));

			char ReadyTime[32];
			str_format(ReadyTime, sizeof(ReadyTime), "%s - %s", aCTimeBuf, aFTimeBuf);

			float RecLength = TextRender()->TextWidth(6, "Recording...");

			float FindMax[] = {NameLength, RecLength, TextRender()->TextWidth(6, ReadyTime)};

			float *Width = std::max_element(FindMax, FindMax + (sizeof(FindMax) / sizeof(FindMax[0])));

			Graphics()->DrawRect(0.0f, m_StartY, *Width + 1.75f, 28.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.4f), IGraphics::CORNER_R, 3.0f);

			TextRender()->TextColor(ColorRGBA(0.0f, 1.0f, 0.0f, 1.0f));
			TextRender()->Text(1.5f, m_StartY + 5.0f, 6, "Playback...", -1.0f);
			TextRender()->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));

			TextRender()->Text(1.5f, m_StartY + 12.0f, 6, TasName, -1.0f);

			TextRender()->Text(1.5f, m_StartY + 19.0f, 6, ReadyTime, -1.0f);
		}
		else if(IsRecording() && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		{
			float RectWidth = std::clamp(TextRender()->TextWidth(6, m_InWorld ? "Recording..." : "Paused...") - NameLength, 0.0f, 999.0f);
			Graphics()->DrawRect(0.0f, m_StartY, NameLength + 1.75f + RectWidth, 28.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.4f), IGraphics::CORNER_R, 3.0f);

			TextRender()->TextColor(ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));
			TextRender()->Text(1.5f, m_StartY + 5.0f, 6, m_InWorld ? "Recording..." : "Paused...", -1.0f);
			TextRender()->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));

			TextRender()->Text(1.5f, m_StartY + 12.0f, 6, TasName, -1.0f);
			int Time = (m_TasArray.size()) / Client()->GameTickSpeed();
			str_time((int64_t)Time * 100, ETimeFormat::MINS, TasName, sizeof(TasName));

			TextRender()->Text(1.5f, m_StartY + 19.0f, 6, TasName, -1.0f);
		}
	}

	if(g_Config.m_ClTasInputHUD && IsRecording() && m_InWorld)
	{
		Graphics()->DrawRect(0.0f, m_StartY + 30.0f, 57.5f, 80.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.4f), IGraphics::CORNER_R, 3.0f);

		float Height = m_StartY + 35.0f;
		char aBuf[128];

		m_LocalTasCharacter = GetCharacter();
		if(!m_LocalTasCharacter)
			return;

		str_format(aBuf, sizeof(aBuf), "Fire: %d/1", m_LocalTasCharacter->Core()->m_Input.m_Fire&1);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;	

		str_format(aBuf, sizeof(aBuf), "Hook: %d/1", m_LocalTasCharacter->Core()->m_Input.m_Hook);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;		

		str_format(aBuf, sizeof(aBuf), "Direction: %d", m_LocalTasCharacter->Core()->m_Input.m_Direction);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;	

		str_format(aBuf, sizeof(aBuf), "Jump: %d/1", m_LocalTasCharacter->Core()->m_Input.m_Jump);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;

		str_format(aBuf, sizeof(aBuf), "TargetX: %d", m_LocalTasCharacter->Core()->m_Input.m_TargetX);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;		

		str_format(aBuf, sizeof(aBuf), "TargetY: %d", m_LocalTasCharacter->Core()->m_Input.m_TargetY);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;	

		str_format(aBuf, sizeof(aBuf), "Weapon: %d/%d", m_LocalTasCharacter->GetActiveWeapon() + 1, NUM_WEAPONS);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;	

		str_format(aBuf, sizeof(aBuf), "Grounded: %d/1", m_LocalTasCharacter->IsGrounded());
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);
		Height += 8.0f;		

		const int ReloadTick = m_TasWorld->GetTuning(m_LocalTasCharacter->GetOverriddenTuneZone())->GetWeaponFireDelay(m_LocalTasCharacter->GetActiveWeapon()) * m_TasWorld->GameTickSpeed();
		const int CurrentReloadTick = std::clamp(m_TasWorld->GameTick() - m_LocalTasCharacter->GetAttackTick(), 0, ReloadTick);
		
		const int Procent = ((float)CurrentReloadTick / (float)ReloadTick) * 100.0f;

		str_format(aBuf, sizeof(aBuf), "Reload: %d/100%%", Procent);
		TextRender()->Text(1.5f, Height, 6, aBuf, -1.0f);

	}

}

void CTasRecorder::HandleFakeAim()
{
	switch(g_Config.m_ClTasFakeAimMode)
	{
		case 0: // Try do spin fake aim
		{
			for(int i = 0; i < m_InputArray.size(); i++)
			{
				if(m_InputArray[i].m_Frame.m_Input.m_Fire&1 || m_InputArray[i].m_Frame.m_Input.m_Hook&1)
					continue;

				const int Max = GameClient()->m_Controls.GetMaxMouseDistance();
				const int Min = GameClient()->m_Controls.GetMinMouseDistance();

				const vec2 RandomDirection = random_direction();
				const vec2 Random = RandomDirection * (Min + rand() % Max);

				m_InputArray[i].m_Frame.m_Input.m_TargetX = (int)(Random.x);
				m_InputArray[i].m_Frame.m_Input.m_TargetY = (int)(Random.y);

			}

		} break;

		case 1:
		{
			int NextTargetIndex = -1;
			int StartIndex;
			for(int i = 0; i < m_InputArray.size(); i++)
			{
				//Founding new target index
				if(NextTargetIndex == -1)
				{
					for(int t = i; t < m_InputArray.size(); t++)
					{
						if(m_InputArray[t].m_Frame.m_Input.m_Fire&1 || m_InputArray[t].m_Frame.m_Input.m_Hook&1)
						{
							NextTargetIndex = t; // We found a new aim index, now we want get slow aim to this
							StartIndex = i;
							break;
						}
					}
					if(NextTargetIndex == -1)
						break; // Dont have any hook and fire target pos
				}
				
				if(NextTargetIndex >= 0)
				{
					if(i > NextTargetIndex)
					{
						NextTargetIndex = -1;
						continue;
					}

					const int MaxTicks = NextTargetIndex - StartIndex;
					if(MaxTicks <= 0) { NextTargetIndex = -1; continue; }

					const int Step = i - StartIndex;
					const float time = static_cast<float>(Step) / MaxTicks;
					const float smoothAmount = (time < 0.5f) ? (2.0f * time * time) : (1.0f - (-2.0f * time + 2.0f) * (-2.0f * time + 2.0f) / 2.0f); // Dont say about this shit

					vec2 StartPos = vec2(m_InputArray[StartIndex].m_Frame.m_Input.m_TargetX, m_InputArray[StartIndex].m_Frame.m_Input.m_TargetY);
					vec2 TargetPos = vec2(m_InputArray[NextTargetIndex].m_Frame.m_Input.m_TargetX, m_InputArray[NextTargetIndex].m_Frame.m_Input.m_TargetY);

					vec2 Pos = mix(StartPos, TargetPos, smoothAmount);

					m_InputArray[i].m_Frame.m_Input.m_TargetX = (int)(Pos.x);
					m_InputArray[i].m_Frame.m_Input.m_TargetY = (int)(Pos.y);

				}
			}
		
			

		} break;

		case 2: //Robot Aim
		{
			int SavedX = m_InputArray[0].m_Frame.m_Input.m_TargetX, SavedY = m_InputArray[0].m_Frame.m_Input.m_TargetY;
			for(int i = 0; i < m_InputArray.size(); i++)
			{
				if(m_InputArray[i].m_Frame.m_Input.m_Fire&1 || m_InputArray[i].m_Frame.m_Input.m_Hook&1)
				{
					SavedX = m_InputArray[i].m_Frame.m_Input.m_TargetX;
					SavedY = m_InputArray[i].m_Frame.m_Input.m_TargetY;
					continue;
				}
				m_InputArray[i].m_Frame.m_Input.m_TargetX = SavedX;
				m_InputArray[i].m_Frame.m_Input.m_TargetX = SavedY;
			} break;
		}

	}
}

void CTasRecorder::SaveToFile()
{
    if(m_TasArray.empty())
    {
        dbg_msg("TAS DEBUG", "CANT DOING SAVE");
        return;
    }

	char Path[128];

	const std::string FilePath = "GClient/TAS Records/" + std::string{g_Config.m_ClTasCurrentFile};
	Storage()->GetCompletePath(IStorage::TYPE_SAVE, FilePath.c_str(), Path, sizeof(Path));

	if(str_endswith(Path, ".tas") == nullptr)
		str_append(Path, ".tas");

    std::ofstream file(Path, std::ios::binary);
    if(!file.is_open())
    {
        log_error("TAS", "Failed to save TAS file '%s'", g_Config.m_ClTasCurrentFile);
        return;
    }

    for(int i = 0; i < m_TasArray.size(); i++)
    {
		m_LocalTasCharacter = GetCharacterForSave(i, false);
		if(!m_LocalTasCharacter)
			continue;

		CTasInput input;
		input.m_Frame.m_Input = m_LocalTasCharacter->Core()->m_Input;
		input.m_Frame.m_Input.m_PlayerFlags = PLAYERFLAG_PLAYING;
		input.m_Frame.m_Pos = m_LocalTasCharacter->m_Pos;
		input.m_Frame.m_PrevPos = m_LocalTasCharacter->m_PrevPos;
		input.m_Frame.m_WeekStrong = m_LocalTasCharacter->GetStrongWeakId() == 2 ? 2 : 0;  // 2 = Strong, 0 = Weak
		
		if(m_LocalTasCharacter->Core()->m_Input.m_Jump && m_LocalTasCharacter->Core()->m_Jumped == m_LocalTasCharacter->Core()->m_Jumps)
			input.m_Frame.m_Input.m_Jump = 0;

		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
		{
			m_LocalDummyTasCharacter = GetCharacterForSave(i, true);
			if(!m_LocalDummyTasCharacter)
				continue;

			if(m_LocalDummyTasCharacter->Core()->m_Input.m_Jump && m_LocalDummyTasCharacter->Core()->m_Jumped == m_LocalDummyTasCharacter->Core()->m_Jumps)
				input.m_DummyFrame.m_Input.m_Jump = 0;

			input.m_DummyFrame.m_PrevPos = m_LocalDummyTasCharacter->m_PrevPos;
			input.m_DummyFrame.m_Pos = m_LocalDummyTasCharacter->m_Pos;
			input.m_DummyFrame.m_Input = m_LocalDummyTasCharacter->Core()->m_Input;
			input.m_DummyFrame.m_WeekStrong = m_LocalDummyTasCharacter->GetStrongWeakId() == 2 ? 2 : 0; // 2 = Strong, 0 = Weak
			input.m_DummyFrame.m_Input.m_PlayerFlags = PLAYERFLAG_PLAYING;
		}

		file.write(reinterpret_cast<const char*>(&input), sizeof(CTasInput));
    }

    file.close();
    log_info("TAS", "Saved TAS data to '%s'", current_tas_file.c_str());
}

void CTasRecorder::LoadFromFile(std::string file_name)
{
    m_InputArray.clear();
    current_tas_file = file_name;

	char Path[128];
    const std::string FilePath = "GClient/TAS Records/" + current_tas_file;
    Storage()->GetCompletePath(IStorage::TYPE_SAVE, FilePath.c_str(), Path, sizeof(Path));

    std::ifstream file(Path, std::ios::binary);
    if(!file.is_open())
    {
		char aBuf[64];
		str_format(aBuf, sizeof(aBuf), "TAS: Failed to load TAS file '%s'", file_name.c_str());
		GameClient()->Echo(aBuf);
        return;
    }

    std::string line;
    int lineNum = 0;

    CTasInput input;
    while(file.read(reinterpret_cast<char*>(&input), sizeof(CTasInput)))
    {
        m_InputArray.push_back(input);
    }

	if(file.eof())
	{
		if(g_Config.m_ClTasFakeAim) { HandleFakeAim(); }

		m_DummyMode = m_InputArray[0].m_DummyFrame.m_Pos != vec2(0, 0);
		dbg_msg("TAS", "Loaded file");

		GameClient()->Echo("TAS: TAS Loaded");
	}
	else if(file.fail())
	{
		dbg_msg("TAS", "Failed to read file");
		m_InputArray.clear();
	}

    file.close();
}

void CTasRecorder::ConvertToInputArray()
{
	m_InputArray.clear();
    for(int i = 0; i < m_TasArray.size(); i++)
    {
		CCharacter *Local = GetCharacterForSave(i, false);
		if(!Local)
			continue;

		CTasInput input;
		input.m_Frame.m_Input = Local->Core()->m_Input;
		input.m_Frame.m_Input.m_PlayerFlags = PLAYERFLAG_PLAYING;
		input.m_Frame.m_Pos = Local->m_Pos;
		input.m_Frame.m_PrevPos = Local->m_PrevPos;
		input.m_Frame.m_WeekStrong = Local->GetStrongWeakId() == 2 ? 2 : 0;  // 2 = Strong, 0 = Weak
		
		if(Local->Core()->m_Input.m_Jump && Local->Core()->m_Jumped == Local->Core()->m_Jumps)
			input.m_Frame.m_Input.m_Jump = 0;

		if(g_Config.m_ClTasDummyEnable && Client()->DummyConnected())
		{
			CCharacter *LocalDummy = GetCharacterForSave(i, true);
			if(!LocalDummy)
				continue;

			m_DummyMode = true;
			if(LocalDummy->Core()->m_Input.m_Jump && LocalDummy->Core()->m_Jumped == LocalDummy->Core()->m_Jumps)
				input.m_DummyFrame.m_Input.m_Jump = 0;

			input.m_DummyFrame.m_PrevPos = LocalDummy->m_PrevPos;
			input.m_DummyFrame.m_Pos = LocalDummy->m_Pos;
			input.m_DummyFrame.m_Input = LocalDummy->Core()->m_Input;
			input.m_DummyFrame.m_WeekStrong = LocalDummy->GetStrongWeakId() == 2 ? 2 : 0; // 2 = Strong, 0 = Weak
			input.m_DummyFrame.m_Input.m_PlayerFlags = PLAYERFLAG_PLAYING;
		}

		m_InputArray.push_back(input);
    }
}

void CTasRecorder::RenderHook(
	const CNetObj_Character *pPrevChar,
	const CNetObj_Character *pPlayerChar,
	const CTeeRenderInfo *pRenderInfo,
	int ClientId,
	float Intra)
{
	if(pPlayerChar->m_HookState <= 0)
		return;

	CNetObj_Character Prev;
	CNetObj_Character Player;
	Prev = *pPrevChar;
	Player = *pPlayerChar;

	CTeeRenderInfo RenderInfo = *pRenderInfo;

	bool OtherTeam = GameClient()->IsOtherTeam(ClientId);
	float Alpha = (OtherTeam || ClientId < 0) ? g_Config.m_ClShowOthersAlpha / 100.0f : 1.0f;

	RenderInfo.m_Size = 64.0f;

	vec2 Position = mix(vec2(Prev.m_X, Prev.m_Y), vec2(Player.m_X, Player.m_Y), Intra);

	// draw hook
	Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
	if(ClientId < 0)
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 0.5f);

	vec2 Pos = Position;
	vec2 HookPos = mix(vec2(Prev.m_HookX, Prev.m_HookY), vec2(Player.m_HookX, Player.m_HookY), Intra);

	float d = distance(Pos, HookPos);
	vec2 Dir = normalize(Pos - HookPos);

	Graphics()->TextureSet(GameClient()->m_GameSkin.m_SpriteHookHead);
	Graphics()->QuadsSetRotation(angle(Dir) + pi);
	// render head
	int QuadOffset = NUM_WEAPONS * 2 + 2;
	Graphics()->SetColor(1.0f, 1.0f, 1.0f, Alpha);
	Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_WeaponEmoteQuadContainerIndex, QuadOffset, HookPos.x, HookPos.y);

	// render chain
	++QuadOffset;
	static IGraphics::SRenderSpriteInfo s_aHookChainRenderInfo[1024];
	int HookChainCount = 0;
	for(float f = 24; f < d && HookChainCount < 1024; f += 24, ++HookChainCount)
	{
		vec2 p = HookPos + Dir * f;
		s_aHookChainRenderInfo[HookChainCount].m_Pos[0] = p.x;
		s_aHookChainRenderInfo[HookChainCount].m_Pos[1] = p.y;
		s_aHookChainRenderInfo[HookChainCount].m_Scale = 1;
		s_aHookChainRenderInfo[HookChainCount].m_Rotation = angle(Dir) + pi;
	}
	Graphics()->TextureSet(GameClient()->m_GameSkin.m_SpriteHookChain);
	Graphics()->RenderQuadContainerAsSpriteMultiple(GameClient()->m_Players.m_WeaponEmoteQuadContainerIndex, QuadOffset, HookChainCount, s_aHookChainRenderInfo);

	Graphics()->QuadsSetRotation(0);
	Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);

	GameClient()->m_Players.RenderHand(&RenderInfo, Position, normalize(HookPos - Pos), -pi / 2, vec2(20, 0), Alpha);
}

void CTasRecorder::RenderHookCollLine(
	const CNetObj_Character *pPrevChar,
	const CNetObj_Character *pPlayerChar,
	int ClientId,
	float Intra)
{
	CNetObj_Character Prev;
	CNetObj_Character Player;
	Prev = *pPrevChar;
	Player = *pPlayerChar;

	if(!GameClient()->m_GameInfo.m_AllowHookColl)
		return;

	bool Local = GameClient()->m_Snap.m_LocalClientId == ClientId;

	bool Aim = (Player.m_PlayerFlags & PLAYERFLAG_AIM);
	if(!Client()->ServerCapAnyPlayerFlag())
	{
		for(int i = 0; i < NUM_DUMMIES; i++)
		{
			if(ClientId == GameClient()->m_aLocalIds[i])
			{
				Aim = GameClient()->m_Controls.m_aShowHookColl[i];
				break;
			}
		}
	}

	//if(GameClient()->PredictDummy() && g_Config.m_ClDummyCopyMoves && GameClient()->m_aLocalIds[!g_Config.m_ClDummy] == ClientId)
	//	Aim = false; // don't use unpredicted with copy moves

	bool AlwaysRenderHookColl = (Local ? g_Config.m_ClShowHookCollOwn : g_Config.m_ClShowHookCollOther) == 2;
	bool RenderHookCollPlayer = Aim && (Local ? g_Config.m_ClShowHookCollOwn : g_Config.m_ClShowHookCollOther) > 0;
	if(Local && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		RenderHookCollPlayer = GameClient()->m_Controls.m_aShowHookColl[g_Config.m_ClDummy] && g_Config.m_ClShowHookCollOwn > 0;

	if(GameClient()->PredictDummy() && g_Config.m_ClDummyCopyMoves &&
		GameClient()->m_aLocalIds[!g_Config.m_ClDummy] == ClientId && GameClient()->m_Controls.m_aShowHookColl[g_Config.m_ClDummy] &&
		Client()->State() != IClient::STATE_DEMOPLAYBACK)
	{
		RenderHookCollPlayer = g_Config.m_ClShowHookCollOther > 0;
	}

	if(!AlwaysRenderHookColl && !RenderHookCollPlayer)
		return;

	//float Intra = GameClient()->m_aClients[ClientId].m_IsPredicted ? Client()->PredIntraGameTick(g_Config.m_ClDummy) : Client()->IntraGameTick(g_Config.m_ClDummy);
	float Angle = GameClient()->m_Players.GetPlayerTargetAngle(&Prev, &Player, ClientId, Intra);

	vec2 Position = mix(vec2(Prev.m_X, Prev.m_Y), vec2(Player.m_X, Player.m_Y), Intra);;
	vec2 Direction = direction(Angle);

	// When the other player isn't predicted, we don't know their tunes.
	// Use our own tunes instead. This is wrong, but a good heuristic.
	const CCharacterCore &PlayerCore = *GetCharacterCore();
	float HookLength = PlayerCore.m_Tuning.m_HookLength;
	float HookFireSpeed = PlayerCore.m_Tuning.m_HookFireSpeed;

	static constexpr float HOOK_START_DISTANCE = CCharacterCore::PhysicalSize() * 1.5f;

	// janky physics
	if(HookLength < HOOK_START_DISTANCE || HookFireSpeed <= 0.0f)
		return;

	vec2 QuantizedDirection = Direction;
	vec2 StartOffset = Direction * HOOK_START_DISTANCE;
	vec2 BasePos = Position;
	vec2 LineStartPos = BasePos + StartOffset;
	vec2 SegmentStartPos = LineStartPos;

	ColorRGBA HookCollColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollColorNoColl));
	std::vector<IGraphics::CLineItem> vLineSegments;

	const int MaxHookTicks = 5 * Client()->GameTickSpeed(); // calculating above 5 seconds is very expensive and unlikely to happen

	auto AddHookPlayerSegment = [&](const vec2 &StartPos, const vec2 &EndPos, const vec2 &HookablePlayerPosition, const vec2 &HitPos) {
		HookCollColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollColorTeeColl));

		// stop hookline at player circle so it looks better
		vec2 aIntersections[2];
		int NumIntersections = intersect_line_circle(StartPos, EndPos, HookablePlayerPosition, CCharacterCore::PhysicalSize() * 1.45f / 2.0f, aIntersections);
		if(NumIntersections == 2)
		{
			if(distance(Position, aIntersections[0]) < distance(Position, aIntersections[1]))
				vLineSegments.emplace_back(StartPos, aIntersections[0]);
			else
				vLineSegments.emplace_back(StartPos, aIntersections[1]);
		}
		else if(NumIntersections == 1)
		{
			vLineSegments.emplace_back(StartPos, aIntersections[0]);
		}
		else
		{
			vLineSegments.emplace_back(StartPos, HitPos);
		}
	};

	// simulate the hook into the future
	int HookTick;
	bool HookEnteredTelehook = false;
	std::optional<IGraphics::CLineItem> HookTipLineSegment;
	for(HookTick = 0; HookTick < MaxHookTicks; ++HookTick)
	{
		int Tele;
		vec2 HitPos, IntersectedPlayerPosition;
		vec2 SegmentEndPos = SegmentStartPos + QuantizedDirection * HookFireSpeed;

		// check if a hook would enter retracting state in this tick
		if(distance(BasePos, SegmentEndPos) > HookLength)
		{
			// check if the retracting hook hits a player
			if(!HookEnteredTelehook)
			{
				vec2 RetractingHookEndPos = BasePos + normalize(SegmentEndPos - BasePos) * HookLength;
				// you can't hook a player, if the hook is behind solids, however you miss the solids as well
				int Hit = Collision()->IntersectLineTeleHook(SegmentStartPos, RetractingHookEndPos, &HitPos, nullptr, &Tele);
				CCharacter *pHit = m_TasWorld->IntersectCharacter(SegmentStartPos, SegmentEndPos, 1.0f, IntersectedPlayerPosition, GetCharacter(), ClientId);

				if(pHit)
				{
					AddHookPlayerSegment(LineStartPos, SegmentEndPos, IntersectedPlayerPosition, RetractingHookEndPos);
					break;
				}

				// Retracting hooks don't go through hook teleporters
				if(Hit && Hit != TILE_TELEINHOOK)
				{
					// The hook misses the player, but also misses the solid
					vLineSegments.emplace_back(LineStartPos, SegmentStartPos);

					// The player hook misses due to a solid
					HookTipLineSegment = IGraphics::CLineItem(SegmentStartPos, HitPos);
					break;
				}

				// we are missing the player, the solid hookline stopped already, but we want this extra line segment
				// the player-hooking-hook is only longer, if we didn't go through a tele hook
				HookTipLineSegment = IGraphics::CLineItem(SegmentStartPos, RetractingHookEndPos);
			}

			// the line is too long here, and the hook retracts, use old position
			vLineSegments.emplace_back(LineStartPos, SegmentStartPos);
			break;
		}

		// check for map collisions
		int Hit = Collision()->IntersectLineTeleHook(SegmentStartPos, SegmentEndPos, &HitPos, nullptr, &Tele);

		// check if we intersect a player
		CCharacter *pHit = m_TasWorld->IntersectCharacter(SegmentStartPos, SegmentEndPos, 1.0f, IntersectedPlayerPosition, GetCharacter(), ClientId);

		if(pHit)
		{
			AddHookPlayerSegment(LineStartPos, HitPos, IntersectedPlayerPosition, SegmentEndPos);
			break;
		}

		// we hit nothing, continue calculating segments
		if(!Hit)
		{
			SegmentStartPos = SegmentEndPos;
			SegmentStartPos.x = round_to_int(SegmentStartPos.x);
			SegmentStartPos.y = round_to_int(SegmentStartPos.y);

			// direction is always the same after the first tick quantization
			if(HookTick == 0)
			{
				QuantizedDirection.x = round_to_int(QuantizedDirection.x * 256.0f) / 256.0f;
				QuantizedDirection.y = round_to_int(QuantizedDirection.y * 256.0f) / 256.0f;
			}
			continue;
		}

		// we hit a solid / hook stopper
		if(Hit != TILE_TELEINHOOK)
		{
			if(Hit != TILE_NOHOOK)
				HookCollColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollColorHookableColl));
			vLineSegments.emplace_back(LineStartPos, HitPos);
			break;
		}

		// we are hitting TILE_TELEINHOOK
		vLineSegments.emplace_back(LineStartPos, HitPos);
		HookEnteredTelehook = true;

		// check tele outs
		const std::vector<vec2> &vTeleOuts = Collision()->TeleOuts(Tele - 1);
		if(vTeleOuts.empty())
		{
			// the hook gets stuck, this is a feature or a bug
			HookCollColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollColorHookableColl));
			break;
		}
		else if(vTeleOuts.size() > 1)
		{
			// we don't know which teleout the hook takes, just invert the color
			HookCollColor = color_invert(color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollColorTeeColl)));
			break;
		}

		// go through one teleout, update positions and continue
		BasePos = vTeleOuts[0];
		LineStartPos = BasePos; // make the line start in the teleporter to prevent a gap
		SegmentStartPos = BasePos + Direction * HOOK_START_DISTANCE;
		SegmentStartPos.x = round_to_int(SegmentStartPos.x);
		SegmentStartPos.y = round_to_int(SegmentStartPos.y);

		// direction is always the same after the first tick quantization
		if(HookTick == 0)
		{
			QuantizedDirection.x = round_to_int(QuantizedDirection.x * 256.0f) / 256.0f;
			QuantizedDirection.y = round_to_int(QuantizedDirection.y * 256.0f) / 256.0f;
		}
	}

	// The hook line is too expensive to calculate and didn't hit anything before, just set a straight line
	if(HookTick >= MaxHookTicks && vLineSegments.empty())
	{
		// we simply don't know if we hit anything or not
		HookCollColor = color_invert(color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollColorTeeColl)));
		vLineSegments.emplace_back(LineStartPos, BasePos + QuantizedDirection * HookLength);
	}

	// add a line from the player to the start position to prevent a visual gap
	vLineSegments.emplace_back(Position, Position + StartOffset);

	if(AlwaysRenderHookColl && RenderHookCollPlayer)
	{
		// invert the hook coll colors when using cl_show_hook_coll_always and +showhookcoll is pressed
		HookCollColor = color_invert(HookCollColor);
	}

	// Render hook coll line
	const int HookCollSize = Local ? g_Config.m_ClHookCollSize : g_Config.m_ClHookCollSizeOther;

	float Alpha = GameClient()->IsOtherTeam(ClientId) ? g_Config.m_ClShowOthersAlpha / 100.0f : 1.0f;
	Alpha *= (float)g_Config.m_ClHookCollAlpha / 100;
	if(Alpha <= 0.0f)
		return;
	ColorRGBA HookCollTipColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClHookCollTipColor, true));

	Graphics()->TextureClear();
	if(HookCollSize > 0)
	{
		std::vector<IGraphics::CFreeformItem> vLineQuadSegments;
		vLineQuadSegments.reserve(vLineSegments.size());

		float LineWidth = 0.5f + (float)(HookCollSize - 1) * 0.25f;
		const vec2 PerpToAngle = normalize(vec2(Direction.y, -Direction.x)) * GameClient()->m_Camera.m_Zoom;

		auto ConvertLineSegments = [&](const IGraphics::CLineItem &LineSegment) {
			vec2 DrawInitPos(LineSegment.m_X0, LineSegment.m_Y0);
			vec2 DrawFinishPos(LineSegment.m_X1, LineSegment.m_Y1);
			vec2 Pos0 = DrawFinishPos + PerpToAngle * -LineWidth;
			vec2 Pos1 = DrawFinishPos + PerpToAngle * LineWidth;
			vec2 Pos2 = DrawInitPos + PerpToAngle * -LineWidth;
			vec2 Pos3 = DrawInitPos + PerpToAngle * LineWidth;
			vLineQuadSegments.emplace_back(Pos0.x, Pos0.y, Pos1.x, Pos1.y, Pos2.x, Pos2.y, Pos3.x, Pos3.y);
		};

		for(const auto &LineSegment : vLineSegments)
		{
			ConvertLineSegments(LineSegment);
		}

		vLineSegments.clear();

		Graphics()->QuadsBegin();
		Graphics()->SetColor(HookCollColor.WithAlpha(Alpha));
		Graphics()->QuadsDrawFreeform(vLineQuadSegments.data(), vLineQuadSegments.size());
		if(HookTipLineSegment.has_value() && HookCollTipColor.a > 0.0f)
		{
			vLineQuadSegments.clear();
			ConvertLineSegments(HookTipLineSegment.value());
			Graphics()->SetColor(HookCollTipColor.WithMultipliedAlpha(Alpha));
			Graphics()->QuadsDrawFreeform(vLineQuadSegments.data(), vLineQuadSegments.size());
		}
		Graphics()->QuadsEnd();
	}
	else
	{
		Graphics()->LinesBegin();
		Graphics()->SetColor(HookCollColor.WithAlpha(Alpha));
		Graphics()->LinesDraw(vLineSegments.data(), vLineSegments.size());
		if(HookTipLineSegment.has_value() && HookCollTipColor.a > 0.0f)
		{
			Graphics()->SetColor(HookCollTipColor.WithMultipliedAlpha(Alpha));
			Graphics()->LinesDraw(&HookTipLineSegment.value(), 1);
		}
		Graphics()->LinesEnd();
	}
}

void CTasRecorder::RenderPlayer(
	const CNetObj_Character *pPrevChar,
	const CNetObj_Character *pPlayerChar,
	const CTeeRenderInfo *pRenderInfo,
	int ClientId,
	float Intra)
{
	CNetObj_Character Prev;
	CNetObj_Character Player;
	Prev = *pPrevChar;
	Player = *pPlayerChar;

	CTeeRenderInfo RenderInfo = *pRenderInfo;

	const bool Paused = GameClient()->IsWorldPaused() || GameClient()->IsDemoPlaybackPaused();
	bool Local = GameClient()->m_Snap.m_LocalClientId == ClientId;
	bool OtherTeam = GameClient()->IsOtherTeam(ClientId);
	float Alpha = (OtherTeam || ClientId < 0) ? g_Config.m_ClShowOthersAlpha / 100.0f : 1.0f;
	if(ClientId == -2) // ghost
		Alpha = g_Config.m_ClRaceGhostAlpha / 100.0f;
	// TODO: snd_game_volume_others
	const float Volume = 1.0f;

	// set size
	RenderInfo.m_Size = 64.0f;

	static float s_LastGameTickTime = Client()->GameTickTime(g_Config.m_ClDummy);
	static float s_LastPredIntraTick = Client()->PredIntraGameTick(g_Config.m_ClDummy);
	if(!Paused)
	{
		s_LastGameTickTime = Client()->GameTickTime(g_Config.m_ClDummy);
		s_LastPredIntraTick = Client()->PredIntraGameTick(g_Config.m_ClDummy);
	}

	bool PredictLocalWeapons = false;
	float AttackTime = (m_TasWorld->GameTick() - Player.m_AttackTick + PreviewIntra()) / (float)Client()->GameTickSpeed();
	float LastAttackTime = (m_TasWorld->GameTick() - Player.m_AttackTick + PreviewIntra()) / (float)Client()->GameTickSpeed();
	// if(ClientId >= 0 && GameClient()->AntiPingGunfire())
	// {
	// 	PredictLocalWeapons = true;
	// 	AttackTime = (Client()->PredIntraGameTick(g_Config.m_ClDummy) + (Client()->PredGameTick(g_Config.m_ClDummy) - 1 - Player.m_AttackTick)) / (float)Client()->GameTickSpeed();
	// 	LastAttackTime = (s_LastPredIntraTick + (Client()->PredGameTick(g_Config.m_ClDummy) - 1 - Player.m_AttackTick)) / (float)Client()->GameTickSpeed();
	// }
	float AttackTicksPassed = AttackTime * (float)Client()->GameTickSpeed();

	float Angle = GameClient()->m_Players.GetPlayerTargetAngle(&Prev, &Player, ClientId, Intra);

	vec2 Direction = direction(Angle);
	vec2 Position = mix(vec2(Prev.m_X, Prev.m_Y), vec2(Player.m_X, Player.m_Y), Intra);
	vec2 Vel = mix(vec2(Prev.m_VelX / 256.0f, Prev.m_VelY / 256.0f), vec2(Player.m_VelX / 256.0f, Player.m_VelY / 256.0f), Intra);

	GameClient()->m_Flow.Add(Position, Vel * 100.0f, 10.0f);

	RenderInfo.m_GotAirJump = Player.m_Jumped & 2 ? false : true;

	RenderInfo.m_FeetFlipped = false;

	bool Stationary = Player.m_VelX <= 1 && Player.m_VelX >= -1;
	bool InAir = !Collision()->CheckPoint(Player.m_X, Player.m_Y + 16);
	bool Running = Player.m_VelX >= 5000 || Player.m_VelX <= -5000;
	bool WantOtherDir = (Player.m_Direction == -1 && Vel.x > 0) || (Player.m_Direction == 1 && Vel.x < 0);
	bool Inactive = false;

	// evaluate animation
	float WalkTime = std::fmod(Position.x, 100.0f) / 100.0f;
	float RunTime = std::fmod(Position.x, 200.0f) / 200.0f;

	// Don't do a moon walk outside the left border
	if(WalkTime < 0.0f)
		WalkTime += 1.0f;
	if(RunTime < 0.0f)
		RunTime += 1.0f;

	CAnimState State;
	State.Set(&g_pData->m_aAnimations[ANIM_BASE], 0.0f);

	if(InAir)
	{
		State.Add(&g_pData->m_aAnimations[ANIM_INAIR], 0.0f, 1.0f); // TODO: some sort of time here
	}
	else if(Stationary)
	{
		if(Inactive)
		{
			State.Add(Direction.x < 0.0f ? &g_pData->m_aAnimations[ANIM_SIT_LEFT] : &g_pData->m_aAnimations[ANIM_SIT_RIGHT], 0.0f, 1.0f); // TODO: some sort of time here
			RenderInfo.m_FeetFlipped = true;
		}
		else
		{
			State.Add(&g_pData->m_aAnimations[ANIM_IDLE], 0.0f, 1.0f); // TODO: some sort of time here
		}
	}
	else if(!WantOtherDir)
	{
		if(Running)
			State.Add(Player.m_VelX < 0 ? &g_pData->m_aAnimations[ANIM_RUN_LEFT] : &g_pData->m_aAnimations[ANIM_RUN_RIGHT], RunTime, 1.0f);
		else
			State.Add(&g_pData->m_aAnimations[ANIM_WALK], WalkTime, 1.0f);
	}

	const float HammerAnimationTimeScale = 5.0f;
	if(Player.m_Weapon == WEAPON_HAMMER)
		State.Add(&g_pData->m_aAnimations[ANIM_HAMMER_SWING], std::clamp(LastAttackTime * HammerAnimationTimeScale, 0.0f, 1.0f), 1.0f);
	if(Player.m_Weapon == WEAPON_NINJA)
		State.Add(&g_pData->m_aAnimations[ANIM_NINJA_SWING], std::clamp(LastAttackTime * 2.0f, 0.0f, 1.0f), 1.0f);

	// do skidding
	if(!InAir && WantOtherDir && length(Vel * 50) > 500.0f)
		GameClient()->m_Effects.SkidTrail(Position, Vel, Player.m_Direction, Alpha, Volume);

	// draw gun
	if(Player.m_Weapon >= 0)
	{
		if(!(RenderInfo.m_TeeRenderFlags & TEE_NO_WEAPON))
		{
			Graphics()->SetColor(1.0f, 1.0f, 1.0f, Alpha);

			// normal weapons
			int CurrentWeapon = std::clamp(Player.m_Weapon, 0, NUM_WEAPONS - 1);
			Graphics()->TextureSet(GameClient()->m_GameSkin.m_aSpriteWeapons[CurrentWeapon]);
			int QuadOffset = CurrentWeapon * 2 + (Direction.x < 0.0f ? 1 : 0);

			float Recoil = 0.0f;
			vec2 WeaponPosition;
			bool IsSit = Inactive && !InAir && Stationary;

			if(Player.m_Weapon == WEAPON_HAMMER)
			{
				// static position for hammer
				WeaponPosition = Position + vec2(State.GetAttach()->m_X, State.GetAttach()->m_Y);
				WeaponPosition.y += g_pData->m_Weapons.m_aId[CurrentWeapon].m_Offsety;
				if(Direction.x < 0.0f)
					WeaponPosition.x -= g_pData->m_Weapons.m_aId[CurrentWeapon].m_Offsetx;
				if(IsSit)
					WeaponPosition.y += 3.0f;

				// if active and attack is under way, bash stuffs
				if(!Inactive || LastAttackTime * HammerAnimationTimeScale < 1.0f)
				{
					if(Direction.x < 0)
						Graphics()->QuadsSetRotation(-pi / 2.0f - State.GetAttach()->m_Angle * pi * 2.0f);
					else
						Graphics()->QuadsSetRotation(-pi / 2.0f + State.GetAttach()->m_Angle * pi * 2.0f);
				}
				else
				{
					Graphics()->QuadsSetRotation(Direction.x < 0.0f ? 100.0f : 500.0f);
				}

				Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_WeaponEmoteQuadContainerIndex, QuadOffset, WeaponPosition.x, WeaponPosition.y);
			}
			else if(Player.m_Weapon == WEAPON_NINJA)
			{
				WeaponPosition = Position;
				WeaponPosition.y += g_pData->m_Weapons.m_aId[CurrentWeapon].m_Offsety;
				if(IsSit)
					WeaponPosition.y += 3.0f;

				if(Direction.x < 0.0f)
				{
					Graphics()->QuadsSetRotation(-pi / 2 - State.GetAttach()->m_Angle * pi * 2.0f);
					WeaponPosition.x -= g_pData->m_Weapons.m_aId[CurrentWeapon].m_Offsetx;
					GameClient()->m_Effects.PowerupShine(WeaponPosition + vec2(32.0f, 0.0f), vec2(32.0f, 12.0f), Alpha);
				}
				else
				{
					Graphics()->QuadsSetRotation(-pi / 2 + State.GetAttach()->m_Angle * pi * 2.0f);
					GameClient()->m_Effects.PowerupShine(WeaponPosition - vec2(32.0f, 0.0f), vec2(32.0f, 12.0f), Alpha);
				}
				Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_WeaponEmoteQuadContainerIndex, QuadOffset, WeaponPosition.x, WeaponPosition.y);

				// HADOKEN
				if(AttackTime <= 1.0f / 6.0f && g_pData->m_Weapons.m_aId[CurrentWeapon].m_NumSpriteMuzzles)
				{
					int IteX = rand() % g_pData->m_Weapons.m_aId[CurrentWeapon].m_NumSpriteMuzzles;
					static int s_LastIteX = IteX;
					if(Paused)
					{
						IteX = s_LastIteX;
					}
					else
					{
						s_LastIteX = IteX;
					}
					if(g_pData->m_Weapons.m_aId[CurrentWeapon].m_aSpriteMuzzles[IteX])
					{
						vec2 HadokenDirection;
						HadokenDirection = vec2(pPlayerChar->m_X, pPlayerChar->m_Y) - vec2(pPrevChar->m_X, pPrevChar->m_Y);
						float HadokenAngle = 0.0f;
						if(absolute(HadokenDirection.x) > 0.0001f || absolute(HadokenDirection.y) > 0.0001f)
						{
							HadokenDirection = normalize(HadokenDirection);
							HadokenAngle = angle(HadokenDirection);
						}
						else
						{
							HadokenDirection = vec2(1.0f, 0.0f);
						}
						Graphics()->QuadsSetRotation(HadokenAngle);
						QuadOffset = IteX * 2;
						WeaponPosition = Position;
						float OffsetX = g_pData->m_Weapons.m_aId[CurrentWeapon].m_Muzzleoffsetx;
						WeaponPosition -= HadokenDirection * OffsetX;
						Graphics()->TextureSet(GameClient()->m_GameSkin.m_aaSpriteWeaponsMuzzles[CurrentWeapon][IteX]);
						Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_aWeaponSpriteMuzzleQuadContainerIndex[CurrentWeapon], QuadOffset, WeaponPosition.x, WeaponPosition.y);
					}
				}
			}
			else
			{
				// TODO: should be an animation
				Recoil = 0.0f;
				float a = AttackTicksPassed / 5.0f;
				if(a < 1.0f)
					Recoil = std::sin(a * pi);
				WeaponPosition = Position + Direction * g_pData->m_Weapons.m_aId[CurrentWeapon].m_Offsetx - Direction * Recoil * 10.0f;
				WeaponPosition.y += g_pData->m_Weapons.m_aId[CurrentWeapon].m_Offsety;
				if(IsSit)
					WeaponPosition.y += 3.0f;
				if(Player.m_Weapon == WEAPON_GUN && g_Config.m_ClOldGunPosition)
					WeaponPosition.y -= 8.0f;
				Graphics()->QuadsSetRotation(State.GetAttach()->m_Angle * pi * 2.0f + Angle);
				Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_WeaponEmoteQuadContainerIndex, QuadOffset, WeaponPosition.x, WeaponPosition.y);
			}

			if(Player.m_Weapon == WEAPON_GUN || Player.m_Weapon == WEAPON_SHOTGUN)
			{
				// check if we're firing stuff
				if(g_pData->m_Weapons.m_aId[CurrentWeapon].m_NumSpriteMuzzles) // prev.attackticks)
				{
					float AlphaMuzzle = 0.0f;
					if(AttackTicksPassed < g_pData->m_Weapons.m_aId[CurrentWeapon].m_Muzzleduration + 3.0f)
					{
						float t = AttackTicksPassed / g_pData->m_Weapons.m_aId[CurrentWeapon].m_Muzzleduration;
						AlphaMuzzle = mix(2.0f, 0.0f, std::clamp(t, 0.0f, 1.0f));
					}

					int IteX = rand() % g_pData->m_Weapons.m_aId[CurrentWeapon].m_NumSpriteMuzzles;
					static int s_LastIteX = IteX;
					if(Paused)
					{
						IteX = s_LastIteX;
					}
					else
					{
						s_LastIteX = IteX;
					}
					if(AlphaMuzzle > 0.0f && g_pData->m_Weapons.m_aId[CurrentWeapon].m_aSpriteMuzzles[IteX])
					{
						float OffsetY = -g_pData->m_Weapons.m_aId[CurrentWeapon].m_Muzzleoffsety;
						QuadOffset = IteX * 2 + (Direction.x < 0.0f ? 1 : 0);
						if(Direction.x < 0.0f)
							OffsetY = -OffsetY;

						vec2 DirectionY(-Direction.y, Direction.x);
						vec2 MuzzlePos = WeaponPosition + Direction * g_pData->m_Weapons.m_aId[CurrentWeapon].m_Muzzleoffsetx + DirectionY * OffsetY;
						Graphics()->TextureSet(GameClient()->m_GameSkin.m_aaSpriteWeaponsMuzzles[CurrentWeapon][IteX]);
						Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_aWeaponSpriteMuzzleQuadContainerIndex[CurrentWeapon], QuadOffset, MuzzlePos.x, MuzzlePos.y);
					}
				}
			}
			Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
			Graphics()->QuadsSetRotation(0.0f);

			switch(Player.m_Weapon)
			{
			case WEAPON_GUN: GameClient()->m_Players.RenderHand(&RenderInfo, WeaponPosition, Direction, -3.0f * pi / 4.0f, vec2(-15.0f, 4.0f), Alpha); break;
			case WEAPON_SHOTGUN: GameClient()->m_Players.RenderHand(&RenderInfo, WeaponPosition, Direction, -pi / 2.0f, vec2(-5.0f, 4.0f), Alpha); break;
			case WEAPON_GRENADE: GameClient()->m_Players.RenderHand(&RenderInfo, WeaponPosition, Direction, -pi / 2.0f, vec2(-4.0f, 7.0f), Alpha); break;
			}
		}
	}

	RenderTools()->RenderTee(&State, &RenderInfo, Player.m_Emote, Direction, Position, Alpha);

	float TeeAnimScale, TeeBaseSize;
	CRenderTools::GetRenderTeeAnimScaleAndBaseSize(&RenderInfo, TeeAnimScale, TeeBaseSize);
	vec2 BodyPos = Position + vec2(State.GetBody()->m_X, State.GetBody()->m_Y) * TeeAnimScale;
	if(RenderInfo.m_TeeRenderFlags & TEE_EFFECT_FROZEN)
	{
		GameClient()->m_Effects.FreezingFlakes(BodyPos, vec2(32, 32), Alpha);
	}
	if(RenderInfo.m_TeeRenderFlags & TEE_EFFECT_SPARKLE)
	{
		GameClient()->m_Effects.SparkleTrail(BodyPos, Alpha);
	}

	if(ClientId < 0)
		return;

	int QuadOffsetToEmoticon = NUM_WEAPONS * 2 + 2 + 2;
	if((Player.m_PlayerFlags & PLAYERFLAG_CHATTING) && !GameClient()->m_aClients[ClientId].m_Afk)
	{
		int CurEmoticon = (SPRITE_DOTDOT - SPRITE_OOP);
		Graphics()->TextureSet(GameClient()->m_EmoticonsSkin.m_aSpriteEmoticons[CurEmoticon]);
		int QuadOffset = QuadOffsetToEmoticon + CurEmoticon;
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, Alpha);
		Graphics()->RenderQuadContainerAsSprite(GameClient()->m_Players.m_WeaponEmoteQuadContainerIndex, QuadOffset, Position.x + 24.f, Position.y - 40.f);

		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		Graphics()->QuadsSetRotation(0);
	}

}