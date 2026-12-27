#include "../controls.h"

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/input.h>

#define MAX_CHECKWAY_TICKS 50

int CControls::AvoidFreezeCheckWays(int Ticks, CNetObj_PlayerInput *m_Input)
{
	if(Ticks > MAX_CHECKWAY_TICKS)
		return 0;

	CCharacterCore m_Core = GameClient()->m_PredictedChar;
	if(m_Input)
		m_Core.m_Input = *m_Input;

	std::vector<CCharacterCore> m_Left(Ticks);
	std::vector<CCharacterCore> m_Right(Ticks);

	m_Core.m_Input.m_Direction = -1;
	PredictPosition(GameClient()->m_Snap.m_LocalClientId, Ticks, m_Core, m_Left.data());

	m_Core.m_Input.m_Direction = 1;
	PredictPosition(GameClient()->m_Snap.m_LocalClientId, Ticks, m_Core, m_Right.data());

	struct Alive
	{
		int AliveTicks;
		int Direction;

		Alive(int Ticks, int Direction)
		{
			this->AliveTicks = Ticks;
			this->Direction = Direction;
		}
	};

	Alive Left(0, -1);
	Alive Right(0, 1);

	for(int i = 0; i < Ticks; i++)
	{
		if(m_Left[i].m_FreezeEnd == 0)
			Left.AliveTicks++;

		if(m_Right[i].m_FreezeEnd == 0)
			Right.AliveTicks++;
	}

	if((Left.AliveTicks == Right.AliveTicks) && (Left.AliveTicks != 0 && Right.AliveTicks != 0))
		return AvoidFreezeCheckWays(Ticks * 2);

	else
	{
		return Left.AliveTicks > Right.AliveTicks ? Left.Direction : Right.Direction;
	}
}

int CControls::AvoidFreezeCheckTicks(int FreezeTick, int Direction, std::vector<CCharacterCore> &m_CoreArray)
{
	if(FreezeTick <= 0)
		return 999;

	constexpr int Step = 5;
	const int StartTick = FreezeTick - 1;

	for(int i = StartTick; i > 0; i--)
	{
		CCharacterCore m_CurCore = m_CoreArray[i];
		m_CurCore.m_Input.m_Direction = Direction;

		std::vector<CCharacterCore> m_Array(Step);
		PredictPosition(GameClient()->m_Snap.m_LocalClientId, Step, m_CurCore, m_Array.data());

		if(m_Array.back().m_FreezeEnd != 0)
			continue;

		return i;
	}
	return 999;
}

void CControls::AvoidFreeze()
{
	if(!g_Config.m_ClAvoidFreeze || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Invincible)
		return;

	static int TickToMove = 0;
	static int HoldHookTick = 0;
	static int MoveDirection = 0;

	CNetObj_PlayerInput *m_Input = &m_aInputData[g_Config.m_ClDummy];
	const CGameClient::CClientData *m_Data = &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId];

	constexpr int MaxPredTicks = (int)(MAX_CHECKWAY_TICKS);
	constexpr int KickTicks = 10;
	constexpr int MoveTicks = 2;
	const int PredictTicks = std::min(KickTicks, MaxPredTicks);
	
	if(!TickToMove)
	{
		std::vector<CCharacterCore> TeeArray(MaxPredTicks);
		PredictPosition(GameClient()->m_Snap.m_LocalClientId, TeeArray.size(), TeeArray.data());
		int FreezeTick = -1;
		for(int i = 0; i < PredictTicks; i++)
		{
			if(TeeArray[i].m_FreezeEnd != 0)
			{
				FreezeTick = i;
				break;
			}
		}
		if(FreezeTick != -1)
		{
			const int Direction = AvoidFreezeCheckWays(MoveTicks);
			//const int TicksToMove = ;

			if(Direction != 0)
			{
				TickToMove = MoveTicks;
				MoveDirection = Direction;
			}

		}
	}
	
	if(TickToMove > 0)
	{
		m_Input->m_Direction = MoveDirection;
		TickToMove--;
	}
}