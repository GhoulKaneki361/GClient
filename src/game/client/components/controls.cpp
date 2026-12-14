/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "controls.h"

#include <base/dbg.h>
#include <base/mem.h>
#include <base/time.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/shared/config.h>

#include <generated/protocol.h>

#include <game/client/components/camera.h>
#include <game/client/components/chat.h>
#include <game/client/components/menus.h>
#include <game/client/components/scoreboard.h>
#include <game/client/gameclient.h>
#include <game/collision.h>
#include <game/localization.h>

#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/entities/laser.h>

#include <algorithm>

CControls::CControls()
{
	mem_zero(&m_aLastData, sizeof(m_aLastData));
	std::fill(std::begin(m_aMouseOnAction), std::end(m_aMouseOnAction), false);
	std::fill(std::begin(m_aMousePos), std::end(m_aMousePos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aMousePosOnAction), std::end(m_aMousePosOnAction), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aTargetPos), std::end(m_aTargetPos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aMouseInputType), std::end(m_aMouseInputType), EMouseInputType::ABSOLUTE);

	m_Fired = false;
	m_FireTick = 0;

	m_NeedTaserShot = false;

}

void CControls::OnReset()
{
	ResetInput(0);
	ResetInput(1);

	std::fill(std::begin(m_aAmmoCount), std::end(m_aAmmoCount), 0);

	m_LastSendTime = 0;
}

void CControls::ResetInput(int Dummy)
{
	m_aLastData[Dummy].m_Direction = 0;
	// simulate releasing the fire button
	if((m_aLastData[Dummy].m_Fire & 1) != 0)
		m_aLastData[Dummy].m_Fire++;
	m_aLastData[Dummy].m_Fire &= INPUT_STATE_MASK;
	m_aLastData[Dummy].m_Jump = 0;
	m_aInputData[Dummy] = m_aLastData[Dummy];

	m_aInputDirectionLeft[Dummy] = 0;
	m_aInputDirectionRight[Dummy] = 0;
}

void CControls::OnPlayerDeath()
{
	std::fill(std::begin(m_aAmmoCount), std::end(m_aAmmoCount), 0);
}

struct CInputState
{
	CControls *m_pControls;
	int *m_apVariables[NUM_DUMMIES];
	bool m_IsMouseAction;
};

void CControls::ConKeyInputState(IConsole::IResult *pResult, void *pUserData)
{
	CInputState *pState = (CInputState *)pUserData;

	if(pState->m_pControls->GameClient()->m_GameInfo.m_BugDDRaceInput && pState->m_pControls->GameClient()->m_Snap.m_SpecInfo.m_Active)
		return;

	const int Stroke = pResult->GetInteger(0);
	*pState->m_apVariables[g_Config.m_ClDummy] = Stroke;

	if(Stroke != 0 && pState->m_IsMouseAction && g_Config.m_ClSubTickAiming && pState->m_pControls->GameClient()->m_Binds.m_HandlingNewBind)
		pState->m_pControls->m_aMouseOnAction[g_Config.m_ClDummy] = true;
}

void CControls::ConKeyInputCounter(IConsole::IResult *pResult, void *pUserData)
{
	CInputState *pState = (CInputState *)pUserData;

	if((pState->m_pControls->GameClient()->m_GameInfo.m_BugDDRaceInput && pState->m_pControls->GameClient()->m_Snap.m_SpecInfo.m_Active) || pState->m_pControls->GameClient()->m_Spectator.IsActive())
		return;

	int *pVariable = pState->m_apVariables[g_Config.m_ClDummy];
	const int Stroke = pResult->GetInteger(0);
	if(((*pVariable) & 1) != Stroke)
	{
		(*pVariable)++;
		if(Stroke != 0 && pState->m_IsMouseAction && g_Config.m_ClSubTickAiming && pState->m_pControls->GameClient()->m_Binds.m_HandlingNewBind)
			pState->m_pControls->m_aMouseOnAction[g_Config.m_ClDummy] = true;
	}
	*pVariable &= INPUT_STATE_MASK;
}

struct CInputSet
{
	CControls *m_pControls;
	int *m_apVariables[NUM_DUMMIES];
	int m_Value;
};

void CControls::ConKeyInputSet(IConsole::IResult *pResult, void *pUserData)
{
	CInputSet *pSet = (CInputSet *)pUserData;
	if(pResult->GetInteger(0))
	{
		*pSet->m_apVariables[g_Config.m_ClDummy] = pSet->m_Value;
	}
}

void CControls::ConKeyInputNextPrevWeapon(IConsole::IResult *pResult, void *pUserData)
{
	CInputSet *pSet = (CInputSet *)pUserData;
	ConKeyInputCounter(pResult, pSet);
	pSet->m_pControls->m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = 0;
}

void CControls::OnConsoleInit()
{
	// game commands
	{
		static CInputState s_State = {this, {&m_aInputDirectionLeft[0], &m_aInputDirectionLeft[1]}, false};
		Console()->Register("+left", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Move left");
	}
	{
		static CInputState s_State = {this, {&m_aInputDirectionRight[0], &m_aInputDirectionRight[1]}, false};
		Console()->Register("+right", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Move right");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Jump, &m_aInputData[1].m_Jump}, false};
		Console()->Register("+jump", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Jump");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Hook, &m_aInputData[1].m_Hook}, true};
		Console()->Register("+hook", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Hook");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Fire, &m_aInputData[1].m_Fire}, true};
		Console()->Register("+fire", "", CFGFLAG_CLIENT, ConKeyInputCounter, &s_State, "Fire");
	}
	{
		static CInputState s_State = {this, {&m_aShowHookColl[0], &m_aShowHookColl[1]}, false};
		Console()->Register("+showhookcoll", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Show Hook Collision");
	}

	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 1};
		Console()->Register("+weapon1", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to hammer");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 2};
		Console()->Register("+weapon2", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to gun");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 3};
		Console()->Register("+weapon3", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to shotgun");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 4};
		Console()->Register("+weapon4", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to grenade");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 5};
		Console()->Register("+weapon5", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to laser");
	}

	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_NextWeapon, &m_aInputData[1].m_NextWeapon}, 0};
		Console()->Register("+nextweapon", "", CFGFLAG_CLIENT, ConKeyInputNextPrevWeapon, &s_Set, "Switch to next weapon");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_PrevWeapon, &m_aInputData[1].m_PrevWeapon}, 0};
		Console()->Register("+prevweapon", "", CFGFLAG_CLIENT, ConKeyInputNextPrevWeapon, &s_Set, "Switch to previous weapon");
	}

	Console()->Register("tp_to_cursor", "", CFGFLAG_CLIENT, ConTpToCursor, this, "Practice: teleport yourself to your cursor");
	Console()->Register("tp_dummy_to_cursor", "", CFGFLAG_CLIENT, ConTpDummyToCursor, this, "Practice: teleport the other tee to your cursor");
}

void CControls::ConTpToCursor(IConsole::IResult *pResult, void *pUserData)
{
	CControls *pSelf = (CControls *)pUserData;
	if(pSelf->Client()->State() != IClient::STATE_ONLINE)
		return;

	pSelf->SendPracticeTeleportToCursor(g_Config.m_ClDummy ? IClient::CONN_DUMMY : IClient::CONN_MAIN);
}

void CControls::ConTpDummyToCursor(IConsole::IResult *pResult, void *pUserData)
{
	CControls *pSelf = (CControls *)pUserData;
	if(pSelf->Client()->State() != IClient::STATE_ONLINE)
		return;

	if(!pSelf->Client()->DummyConnected())
	{
		pSelf->GameClient()->Echo(Localize("Dummy is not connected"));
		return;
	}

	// Send on the inactive connection; the server only teleports the sender.
	pSelf->SendPracticeTeleportToCursor(g_Config.m_ClDummy ? IClient::CONN_MAIN : IClient::CONN_DUMMY);
}


void CControls::DrawLine(vec2 pos1, vec2 pos2, ColorRGBA color)
{
	Graphics()->TextureSet(IGraphics::CTextureHandle());
	Graphics()->LinesBegin();
	const IGraphics::CLineItem LineItem(pos1.x, pos1.y, pos2.x, pos2.y);
	Graphics()->SetColor(color);
	Graphics()->LinesDraw(&LineItem, 1);
	Graphics()->LinesEnd();
}

void CControls::DrawCircle(vec2 pos, float size, ColorRGBA color)
{
	const float step = 0.1f;
	const float firstX = cos(-step) * size + pos.x;
	const float firstY = sin(-step) * size + pos.y;

	vec2 prevPos = vec2(firstX, firstY);
	vec2 newPos = prevPos;

	for (float i = 0; i < 2 * pi; i += step)
	{
		const float x = cos(i) * size + pos.x;
		const float y = sin(i) * size + pos.y;

		prevPos = newPos;
		newPos = vec2(x, y);

		DrawLine(prevPos, newPos, color);
	}
}

void CControls::DrawFullCircle(vec2 Pos, float Size, ColorRGBA color)
{
	Graphics()->TextureSet(IGraphics::CTextureHandle());
	Graphics()->QuadsBegin();
		Graphics()->SetColor(color.r, color.g, color.b, color.a);
		Graphics()->DrawCircle(Pos.x, Pos.y, Size, 32);
	Graphics()->QuadsEnd();
}

void CControls::DrawBox(vec2 center, float size, ColorRGBA color)
{
	Graphics()->TextureSet(IGraphics::CTextureHandle());
	Graphics()->LinesBegin();
	const IGraphics::CLineItem array[4] =
	{
		IGraphics::CLineItem(center.x - size, center.y - size, center.x + size, center.y - size),
		IGraphics::CLineItem(center.x + size, center.y - size, center.x + size, center.y + size),
		IGraphics::CLineItem(center.x + size, center.y + size, center.x - size, center.y + size),
		IGraphics::CLineItem(center.x - size, center.y + size, center.x - size, center.y - size)
	};
	Graphics()->SetColor(color);
	Graphics()->LinesDraw(array, 4);
	Graphics()->LinesEnd();
}

void CControls::DrawFov()
{
	if(!g_Config.m_ClRenderAimFov)
		return;
	
	int CurrentFOV;
	switch(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon)
	{
		case WEAPON_LASER:
		{
			CurrentFOV = g_Config.m_ClLaserAimbotFov;
		} break;
		
		case WEAPON_SHOTGUN:
		{
			CurrentFOV = g_Config.m_ClShotgunAimbotFov;
		} break;
		
		case WEAPON_HAMMER:
		{
			CurrentFOV = g_Config.m_ClHammerAimbotFov;
		} break;	
		
		default:
			CurrentFOV = g_Config.m_ClHookAimbotFov;
		
	}
	
	float fovrad = CurrentFOV * pi / 180.0f;
	DrawFovLine(fovrad/2);
	DrawFovLine(-fovrad/2);
}

void CControls::DrawFovLine(float offset)
{
	const float Angle = angle(m_aMousePos[g_Config.m_ClDummy]) + offset;
	const vec2 ExDirection = normalize(direction(Angle));

	const vec2 InitPos = GameClient()->m_LocalCharacterPos;
	
	float GunReach = 0.f;
	switch(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon)
	{
		case WEAPON_LASER:
		{
			if(g_Config.m_ClLaserAimbot)
				GunReach = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach;
		} break;
		
		case WEAPON_SHOTGUN:
		{
			if(g_Config.m_ClShotgunAimbot)
				GunReach = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach;
		} break;
		
		case WEAPON_GRENADE:
		{
			if(g_Config.m_ClGrenadeAimbot)
				GunReach = 400.f;
		} break;
		

		case WEAPON_HAMMER:
		{
			if(g_Config.m_ClHammerAimbot)
				GunReach = 64.f;
		} break;		
		
		default:
			GunReach = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
		
	}	
	vec2 FinishPos = InitPos + ExDirection * (GunReach);

	int teleNr = 0;
	Collision()->IntersectLineTeleHook(InitPos, FinishPos, &FinishPos, nullptr, &teleNr);

	const ColorRGBA HookCollColor(0.0f, 0.0f, 0.0f, 0.5f);
	DrawLine(InitPos, FinishPos, HookCollColor);
}

bool CControls::InFov(float fov, vec2 dir)
{
    float dirAngle = angle(dir) * 180.0f / pi;
    float mouseAngle = angle(m_aMousePos[g_Config.m_ClDummy]) * 180.0f / pi;
    
    float diff = dirAngle - mouseAngle;
    
    if (diff > 180) diff -= 360;
    if (diff < -180) diff += 360;
    
    float absDiff = std::abs(diff);
    
    return absDiff <= fov;
}

std::vector<IGraphics::CLineItem> CControls::GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel, bool OtherMethod)
{
    std::vector<IGraphics::CLineItem> LaserLines;

	if(OtherMethod)
	{
		CLaser *Proj = new CLaser(&GameClient()->m_PredictedWorld, StartPos, normalize(HeadVector), DistanceTravel, GameClient()->m_aLocalIds[g_Config.m_ClDummy], WEAPON_LASER);
		int InitialTick = Proj->GameWorld()->m_GameTick;
		vec2 PrevPos = StartPos;
		std::vector<vec2> Lines;
		Lines.push_back(StartPos);

		for(int i = 1; !Proj->MarkedForDestroy(); i++)
		{
			Proj->GameWorld()->m_GameTick = InitialTick + i;
			Proj->Tick();
			vec2 CurPos = Proj->GetPos();

			if(CurPos != PrevPos)
			{
				PrevPos = CurPos;
				Lines.push_back(CurPos);
			}
		}
		
		for(size_t i = 1; i < Lines.size(); i++)
		{
			IGraphics::CLineItem LineItem(Lines[i - 1].x, Lines[i - 1].y, Lines[i].x, Lines[i].y);
			LaserLines.emplace_back(LineItem);
		}
		
		Proj->GameWorld()->m_GameTick = InitialTick;
		delete Proj;
		
		return LaserLines;
	}
	else
	{
	
		vec2 Coltile;
		
		vec2 m_Pos = StartPos;
		vec2 m_From = StartPos;
		
		vec2 m_Dir = normalize(HeadVector);
		
		vec2 To;
		vec2 m_PrevDir;
		
		bool m_ZeroEnergyBounceInLastTick = false;
		int m_Bounces = 0;
		
		float distanceTravel = DistanceTravel;
		if(distanceTravel < 10.0f && GameClient()->m_GameWorld.m_WorldConfig.m_IsFNG)
			distanceTravel = 800.0f;
		
		while(!(distanceTravel < 0.0f))
		{
			int Res;
			int TeleportDetected;
			To = m_Pos + m_Dir * distanceTravel;

			Res = Collision()->IntersectLineTeleWeapon(m_Pos, To, &Coltile, &To, &TeleportDetected);
			if(TeleportDetected > 0)
				break;
				
			if(Res)
			{
				if(!IntersectCharacter(m_Pos, m_From, distanceTravel, m_Bounces, m_Pos, To))
				{
					// intersected
					m_From = m_Pos;
					m_Pos = To;

					vec2 TempPos = m_Pos;
					vec2 TempDir = m_Dir * 4.0f;
					vec2 IncomingDir = m_Dir;

					int f = 0;
					if(Res == -1)
					{
						f = Collision()->GetTile(round_to_int(Coltile.x), round_to_int(Coltile.y));
						Collision()->SetCollisionAt(round_to_int(Coltile.x), round_to_int(Coltile.y), TILE_SOLID);
					}
					Collision()->MovePoint(&TempPos, &TempDir, 1.0f, nullptr);
					if(Res == -1)
					{
						Collision()->SetCollisionAt(round_to_int(Coltile.x), round_to_int(Coltile.y), f);
					}
					m_Pos = TempPos;
					m_Dir = normalize(TempDir);

					if(dot(IncomingDir, m_Dir) < -0.999f)
					{
					 	distanceTravel = -1; 
					}

					const float Distance = distance(m_From, m_Pos);

					if(Distance == 0.0f && m_ZeroEnergyBounceInLastTick)
					{
						distanceTravel = -1;
					}
					else
					{
						distanceTravel -= Distance + GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceCost;
					}
					m_ZeroEnergyBounceInLastTick = Distance <= 0.0f;

					m_Bounces++;

					int BounceNum = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceNum;
					if(m_Bounces > BounceNum)
						distanceTravel = -1;
				}
				
			}
			else
			{
				if(!IntersectCharacter(m_Pos, m_From, distanceTravel, m_Bounces, m_Pos, To))
				{
					m_From = m_Pos;
					m_Pos = To;
					distanceTravel = -1;
				}
			}	
			
			LaserLines.emplace_back(m_From, m_Pos);
			
		}
		
		return LaserLines;
	}
	
}

std::vector<IGraphics::CLineItem> CControls::GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel, int ID)
{
    std::vector<IGraphics::CLineItem> LaserLines;
	
	vec2 Coltile;
	
	vec2 m_Pos = StartPos;
	vec2 m_From = StartPos;
	
	vec2 m_Dir = normalize(HeadVector);
	
	vec2 To;
	vec2 m_PrevDir;
	int m_Bounces = 0;
	
	bool m_ZeroEnergyBounceInLastTick = false;
	
	float distanceTravel = DistanceTravel;
	if(distanceTravel < 10.0f && GameClient()->m_GameWorld.m_WorldConfig.m_IsFNG)
		distanceTravel = 800.0f;
	
	for(int i = 0; i <= GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceNum; i++)
	{
		if(distanceTravel < 0.0f)
			break;	

		int Res;
		int TeleportDetected;
		To = m_Pos + m_Dir * distanceTravel;

		Res = Collision()->IntersectLineTeleWeapon(m_Pos, To, &Coltile, &To, &TeleportDetected);
		if(TeleportDetected > 0)
			break;
			

		if(Res)
		{
			if(!IntersectCharacter(m_Pos, m_From, distanceTravel, m_Bounces, m_Pos, To, ID))
			{
				// intersected
				m_From = m_Pos;
				m_Pos = To;

				vec2 TempPos = m_Pos;
				vec2 TempDir = m_Dir;
				vec2 IncomingDir = m_Dir;

				int f = 0;
				if(Res == -1)
				{
					f = Collision()->GetTile(round_to_int(Coltile.x), round_to_int(Coltile.y));
					Collision()->SetCollisionAt(round_to_int(Coltile.x), round_to_int(Coltile.y), TILE_SOLID);
				}
				Collision()->MovePoint(&TempPos, &TempDir, 1.0f, nullptr);
				if(Res == -1)
				{
					Collision()->SetCollisionAt(round_to_int(Coltile.x), round_to_int(Coltile.y), f);
				}
				m_Pos = TempPos;
				m_Dir = normalize(TempDir);

				if(dot(IncomingDir, m_Dir) < -0.999f)
				{
					distanceTravel = -1; 
				}

				const float Distance = distance(m_From, m_Pos);

				if(Distance == 0.0f && m_ZeroEnergyBounceInLastTick)
				{
					distanceTravel = -1;
				}
				else
				{
					distanceTravel -= Distance + GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceCost;
				}
				m_ZeroEnergyBounceInLastTick = Distance <= 0.0f;

				m_Bounces++;

				int BounceNum = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceNum;

				if(m_Bounces > BounceNum)
					distanceTravel = -1;
			}
			
		}
		else
		{
			if(!IntersectCharacter(m_Pos, m_From, distanceTravel, m_Bounces, m_Pos, To, ID))
			{
				m_From = m_Pos;
				m_Pos = To;
				distanceTravel = -1;
			}
		}	
		
		LaserLines.emplace_back(m_From, m_Pos);
		
	}
	
	return LaserLines;
	
}

void CControls::PredictPosition(int ID, int t, CCharacterCore &OwnCore, CCharacterCore *Core)
{
	CGameWorld tmpWorld;
	if(GameClient()->m_TasRecorder.IsInWorld())
		tmpWorld.CopyWorld(GameClient()->m_TasRecorder.m_TasWorld.get());
	else
		tmpWorld.CopyWorld(&GameClient()->m_PredictedWorld);

    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        CCharacter *pChr = tmpWorld.GetCharacterById(i);
        if(pChr)
        {
			if(i == ID || pChr->Core()->HookedPlayer() == ID)
				continue;

			//tmpWorld.RemoveCharacter(pChr);
            tmpWorld.RemoveEntity(pChr);
        }
    }
	tmpWorld.m_PredictedEvents.clear();

	CCharacter *myChar = tmpWorld.GetCharacterById(ID);
	if(myChar)
	{
	 	myChar->SetCore(OwnCore);
	}

	for(int i = 0; i < t; i++)
	{
		if(!myChar)
			continue;

		myChar->OnDirectInput(&OwnCore.m_Input);
		tmpWorld.m_GameTick++;
		myChar->OnPredictedInput(&OwnCore.m_Input);
		tmpWorld.Tick();

		Core[i] = myChar->GetCore();

	} 
}

void CControls::PredictPosition(int ID, int t, CCharacterCore *Core)
{
	CGameWorld tmpWorld;
	if(GameClient()->m_TasRecorder.IsInWorld())
		tmpWorld.CopyWorld(GameClient()->m_TasRecorder.m_TasWorld.get());
	else
		tmpWorld.CopyWorld(&GameClient()->m_PredictedWorld);

    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        CCharacter *pChr = tmpWorld.GetCharacterById(i);
        if(pChr)
        {
			if(pChr->Core()->HookedPlayer() == ID || i == ID)
				continue;

			//tmpWorld.RemoveCharacter(pChr);
            tmpWorld.RemoveEntity(pChr);
        }
    }
	tmpWorld.m_PredictedEvents.clear();

	for(int i = 0; i < t; i++)
	{
		tmpWorld.m_GameTick++;
		tmpWorld.Tick();

		CCharacter *myChar = tmpWorld.GetCharacterById(ID);
		if(myChar)
		{
			Core[i] = myChar->GetCore();
		}

	} 
}

bool CControls::IntersectCharacter(vec2 &m_Pos, vec2 &m_From, float &m_Energy, int &m_Bounces, vec2 From, vec2 To, int ID)
{
	int TargetID = ID == 1 ? GameClient()->m_Snap.m_LocalClientId : ID;

	vec2 At;
	CCharacter *pOwnerChar = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
	CCharacter *pHit;
	bool DontHitSelf = (g_Config.m_SvOldLaser || !GameClient()->m_PredictedWorld.m_WorldConfig.m_IsDDRace) || (m_Bounces == 0) || (ID == -1);

	if(pOwnerChar ? !pOwnerChar->LaserHitDisabled() : g_Config.m_SvHit)
		pHit = GameClient()->m_PredictedWorld.IntersectCharacter(m_Pos, To, 0.f, At, DontHitSelf ? pOwnerChar : nullptr, GameClient()->m_Snap.m_LocalClientId);
	else
		pHit = GameClient()->m_PredictedWorld.IntersectCharacter(m_Pos, To, 0.f, At, DontHitSelf ? pOwnerChar : nullptr, GameClient()->m_Snap.m_LocalClientId, pOwnerChar);

	if(!pHit || (pHit == pOwnerChar && g_Config.m_SvOldLaser) || (pHit != pOwnerChar && pOwnerChar ? pOwnerChar->LaserHitDisabled() : !g_Config.m_SvHit))
		return false;

	m_From = From;
	m_Pos = At;
	m_Energy = -1;

	return true;
}

bool CControls::CanFire()
{
	CCharacter *MyChar = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
	if(!MyChar)
		return false;
	
	if(MyChar->GetActiveWeapon() == WEAPON_GUN && MyChar->Core()->m_Jetpack)
		return true;

	int CurrentTick = Client()->PredGameTick(g_Config.m_ClDummy);
	int AttackTick = MyChar->GetAttackTick();
	int CurrentWeapon = MyChar->GetActiveWeapon();
	
	int64_t ReloadTick = AttackTick + (int)(GameClient()->m_aTuning[g_Config.m_ClDummy].GetWeaponFireDelay(CurrentWeapon) * 50.0f);
	
	return CurrentTick > ReloadTick;
}

bool CControls::NextTickInFreeze(int ID, int ticks)
{
	std::vector<CCharacterCore> pChr(ticks);
	PredictPosition(ID, ticks, pChr.data());
	
	if(pChr.back().m_FreezeEnd > 0)
		return true;
	else
		return false;
	
}

void CControls::BalanceBot()
{
	if(!g_Config.m_ClBalanceBot)
		return;

	const int LocalID = GameClient()->m_Snap.m_LocalClientId;

	int ID = -1;
	float Distance = 1000.0f;

	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(i == LocalID)
			continue;

		const CGameClient::CClientData *pClient = &GameClient()->m_aClients[i];
		const CGameClient::CClientData *mClient = &GameClient()->m_aClients[LocalID];
		if(!pClient || !mClient)
			continue;

		if(!pClient->m_Active)
			continue;

		const bool IsOneSolo = pClient->m_Solo || mClient->m_Solo;
		const bool IsOneSpec = pClient->m_Spec || mClient->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;

		if((!GameClient()->m_Teams.SameTeam(LocalID, i)))
			continue;

		const float Dist = distance(pClient->m_Predicted.m_Pos, mClient->m_Predicted.m_Pos);
		if(Dist > 1000.0f)
			continue;

		if(Collision()->IntersectLine(pClient->m_Predicted.m_Pos, mClient->m_Predicted.m_Pos, nullptr, nullptr) > 0)
			continue;

		if(Dist < Distance)
		{
			ID = i;
			Distance = Dist;
		}
	}

	if(ID >= 0)
	{
		const vec2 m_Pos = GameClient()->m_PredictedChar.m_Pos;
		const vec2 m_Vel = GameClient()->m_PredictedChar.m_Vel;
		const vec2 m_PredPos = m_Pos + m_Vel;

		vec2 m_TargetPos = GameClient()->m_aClients[ID].m_Predicted.m_Pos + GameClient()->m_aClients[ID].m_Predicted.m_Vel;
		

		if(g_Config.m_ClBalanceBotOffset == 1)
		{
			m_aInputData[g_Config.m_ClDummy].m_Direction = m_TargetPos.x < m_PredPos.x ? -1 : 1;

			if((int)(std::abs(m_TargetPos.x - m_PredPos.x)) <= 1)
			{
				m_aInputData[g_Config.m_ClDummy].m_Direction = 0;
			}

		}
		else
		{
			static bool m_LeftRight = 1;
			m_TargetPos.x += m_LeftRight ? g_Config.m_ClBalanceBotOffset : -g_Config.m_ClBalanceBotOffset;

			m_aInputData[g_Config.m_ClDummy].m_Direction = m_TargetPos.x < m_PredPos.x ? -1 : 1;

			if((int)(std::abs(m_TargetPos.x - m_PredPos.x)) <= 1)
			{
				m_aInputData[g_Config.m_ClDummy].m_Direction = 0;
				m_LeftRight = !m_LeftRight;
			}
		}

	}
}

void CControls::IDStealer()
{
	if(!g_Config.m_ClIdStealer)
		return;
	
	int IDForSteal = (g_Config.m_ClIdStealerTargetID >= 0) ? g_Config.m_ClIdStealerTargetID : -1;
	if(IDForSteal <= -1)
	{
		float Range = 100000.f;
		
		auto *player = dynamic_cast<CCharacter *>(GameClient()->m_GameWorld.FindFirst(GameClient()->m_GameWorld.ENTTYPE_CHARACTER));
		for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
		{
			int i = player->GetId();
			if(i == GameClient()->m_aLocalIds[g_Config.m_ClDummy] || i == GameClient()->m_aLocalIds[!g_Config.m_ClDummy])
				continue;
			
			if(!GameClient()->m_aClients[i].m_Active)
				continue;
			
			vec2 TargetPos = GameClient()->m_aClients[i].m_Predicted.m_Pos;
			
			CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]];
			CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
			
			bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
			bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
			
			if(IsOneSolo || IsOneSpec)
				continue;
			
			if((!GameClient()->m_Teams.SameTeam(GameClient()->m_aLocalIds[g_Config.m_ClDummy], i)))
				continue;

			if(distance(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) > 500.f)
				continue;
			
			float dist = distance(TargetPos, m_aMousePos[g_Config.m_ClDummy] + GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos);
			
			if(dist < Range)
			{
				Range = dist;
				IDForSteal = i;
			}
		}
		 
	}
	if(IDForSteal >= 0)
	{
		if(g_Config.m_ClIdStealerName) { strncpy(g_Config.m_PlayerName, GameClient()->m_aClients[IDForSteal].m_aName, sizeof(g_Config.m_PlayerName)); g_Config.m_PlayerName[strlen(g_Config.m_PlayerName)] = '.'; }
		if(g_Config.m_ClIdStealerClan) { strncpy(g_Config.m_PlayerClan, GameClient()->m_aClients[IDForSteal].m_aClan, sizeof(g_Config.m_PlayerClan)); }
		if(g_Config.m_ClIdStealerCountry) { g_Config.m_PlayerCountry = GameClient()->m_aClients[IDForSteal].m_Country; }
		if(g_Config.m_ClIdStealerSkin) { strncpy(g_Config.m_ClPlayerSkin, GameClient()->m_aClients[IDForSteal].m_aSkinName, sizeof(g_Config.m_ClPlayerSkin)); }
		if(g_Config.m_ClIdStealerUseCustomColor) { g_Config.m_ClPlayerUseCustomColor = GameClient()->m_aClients[IDForSteal].m_UseCustomColor; }
		if(g_Config.m_ClIdStealerBodyColor) { g_Config.m_ClPlayerColorBody = GameClient()->m_aClients[IDForSteal].m_ColorBody; }
		if(g_Config.m_ClIdStealerFeeColor) { g_Config.m_ClPlayerColorFeet = GameClient()->m_aClients[IDForSteal].m_ColorFeet; }
		if(g_Config.m_ClIdStealerEmoticons) {
			int sendEmote = GameClient()->m_aClients[IDForSteal].m_Emoticon;
			GameClient()->m_Emoticon.Emote(sendEmote);
		}
		GameClient()->SendInfo(false);
	}
}

int CControls::GetUnFreezeID()
{
	int ID = -1;
	float Range = 1000.f;
	const int DummyID = GameClient()->m_aLocalIds[!g_Config.m_ClDummy];
	const int MainId = GameClient()->m_aLocalIds[g_Config.m_ClDummy];

	for(int i = 0; i < MAX_CLIENTS; i++)
    {

        if(i == DummyID || i == MainId)
            continue;

        CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[i];
        CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[DummyID];

        vec2 TargetPos = GameClient()->m_aClients[i].m_Predicted.m_Pos;
        vec2 Dir = TargetPos - GameClient()->m_aClients[DummyID].m_Predicted.m_Pos;

        vec2 colpos;

        bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
        bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;

        float Dist = distance(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos);

        bool OneTeam = (!GameClient()->m_Teams.SameTeam(GameClient()->m_aLocalIds[i], DummyID) || IsOneSolo || IsOneSpec);

        int intersect_wall = Collision()->IntersectLine(TargetPos, GameClient()->m_aClients[DummyID].m_Predicted.m_Pos, nullptr, nullptr);

        if(OneTeam || intersect_wall > 0) 
            continue;

        if(Dist < Range)
        {
            Range = Dist;
            ID = i;
        }

    }
    return ID;
}

void CControls::Fire()
{
	if(g_Config.m_ClSimulatePressEnable)
	{
		m_aInputData[g_Config.m_ClDummy].m_Fire |= 1; 

		m_FireTick = Client()->GameTick(g_Config.m_ClDummy) + (g_Config.m_ClSimulatePressMinShootDelay + rand() % g_Config.m_ClSimulatePressMaxShootDelay);
		m_Fired = true;
	}
	else
	{
		m_aInputData[g_Config.m_ClDummy].m_Fire += 2;
	}
}

vec2 CControls::CursorWorldPos() const
{
	const vec2 Center = GameClient()->m_Camera.m_Center;
	const vec2 TargetPos = m_aTargetPos[g_Config.m_ClDummy];
	return Center + (TargetPos - Center) * GameClient()->m_Camera.m_Zoom;
}

void CControls::SendPracticeTeleportToCursor(int Conn)
{
	const vec2 CursorPos = CursorWorldPos();
	CNetMsg_Cl_PracticeTeleport Msg;
	Msg.m_X = round_to_int(CursorPos.x);
	Msg.m_Y = round_to_int(CursorPos.y);
	Client()->SendPackMsg(Conn, &Msg, MSGFLAG_VITAL);
}

void CControls::OnMessage(int Msg, void *pRawMsg)
{
	if(Msg == NETMSGTYPE_SV_WEAPONPICKUP)
	{
		CNetMsg_Sv_WeaponPickup *pMsg = (CNetMsg_Sv_WeaponPickup *)pRawMsg;
		if(g_Config.m_ClAutoswitchWeapons)
			m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = pMsg->m_Weapon + 1;
		// We don't really know ammo count, until we'll switch to that weapon, but any non-zero count will suffice here
		m_aAmmoCount[std::max(0, pMsg->m_Weapon % NUM_WEAPONS)] = 10;
	}
}

bool CControls::IsSilence(int Weapon, bool ItsHook)
{
	if(ItsHook)
		return g_Config.m_ClHookAimbotSilence;
	
	int WeaponSilence[] = { g_Config.m_ClHammerAimbotSilence, g_Config.m_ClGunAimbotSilence, g_Config.m_ClShotgunAimbotSilence, g_Config.m_ClGrenadeAimbotSilence, g_Config.m_ClLaserAimbotSilence };
	return static_cast<bool>(WeaponSilence[Weapon]);
}

void CControls::GetTargetPos(vec2 TargetPos, bool Silence)
{
	if(Silence)
	{
		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)TargetPos.x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)TargetPos.y;
	}
	else
	{
		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)TargetPos.x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)TargetPos.y;
		m_aMousePos[g_Config.m_ClDummy].x = TargetPos.x;
		m_aMousePos[g_Config.m_ClDummy].y = TargetPos.y;
	}
}

int CControls::SnapInput(int *pData, bool ForceTAS)
{
	// update player state
	if(GameClient()->m_TasRecorder.IsInWorld() && ForceTAS)
	{
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			if(!GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_Active)
				continue;

			GameClient()->m_PredictedChar = GameClient()->m_TasRecorder.m_TasWorld->GetCharacterById(i)->GetCore();
			GameClient()->m_aClients[i].m_Predicted = GameClient()->m_TasRecorder.m_TasWorld->GetCharacterById(i)->GetCore();
			GameClient()->m_Snap.m_aCharacters[i].m_Cur = GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_TasRenderCur;
			GameClient()->m_Snap.m_aCharacters[i].m_Prev = GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_TasRenderPrev;
			GameClient()->m_aClients[i].m_RenderPos = mix(vec2(GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_TasRenderPrev.m_X, GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_TasRenderPrev.m_Y), vec2(GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_TasRenderCur.m_X, GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_TasRenderCur.m_Y), GameClient()->m_TasRecorder.PreviewIntra());
			GameClient()->m_PredictedWorld.CopyWorld(GameClient()->m_TasRecorder.m_TasWorld.get());
		}
	}

	if((GameClient()->m_TasRecorder.IsInWorld() && !ForceTAS) /* || GameClient()->m_SilentSpec.Active() */)
	{
		m_aLastData[g_Config.m_ClDummy] = m_aSavedData[g_Config.m_ClDummy];

		m_LastSendTime = time_get();

		mem_copy(pData, &m_aSavedData[g_Config.m_ClDummy], sizeof(m_aSavedData[0]));
		return sizeof(m_aSavedData[0]);
	}

	if(!GameClient()->m_TasRecorder.IsPlaying())
	{
		if(GameClient()->m_Chat.IsActive() && !g_Config.m_ClHideChatBubble)
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_CHATTING;
		else if(GameClient()->m_Menus.IsActive())
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_IN_MENU;
		else
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_PLAYING;

		if(GameClient()->m_Scoreboard.IsActive())
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_SCOREBOARD;

		if(Client()->ServerCapAnyPlayerFlag() && GameClient()->m_Controls.m_aShowHookColl[g_Config.m_ClDummy])
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_AIM;

		if(Client()->ServerCapAnyPlayerFlag() && GameClient()->m_Camera.CamType() == CCamera::CAMTYPE_SPEC)
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_SPEC_CAM;

		switch(m_aMouseInputType[g_Config.m_ClDummy])
		{
		case CControls::EMouseInputType::AUTOMATED:
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE;
			break;
		case CControls::EMouseInputType::ABSOLUTE:
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE | PLAYERFLAG_INPUT_MANUAL;
			break;
		case CControls::EMouseInputType::RELATIVE:
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_MANUAL;
			break;
		}
	}

	if(g_Config.m_ClSpamChatBubble)
	{
		static bool DontHide = false;
		if(!DontHide)
		{
			m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_CHATTING;
		}
		DontHide = !DontHide;
	}

	bool Send = m_aLastData[g_Config.m_ClDummy].m_PlayerFlags != m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;

	m_aLastData[g_Config.m_ClDummy].m_PlayerFlags = m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;

	if(GameClient()->m_TasRecorder.IsPlaying() && GameClient()->m_TasRecorder.CanDoTas())
	{
		GameClient()->m_TasRecorder.PlaybackTick(&m_aInputData[g_Config.m_ClDummy], &GameClient()->m_DummyInput);

		mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));
		return sizeof(m_aInputData[0]);

	}
	else if(GameClient()->m_TasRecorder.IsPlaying() && !GameClient()->m_TasRecorder.CanDoTas())
	{
		GameClient()->m_TasRecorder.PrepareTasRun();
		GameClient()->m_Controls.m_LastSendTime = time_get();

		mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));
		return sizeof(m_aInputData[0]);
	}

	// we freeze the input if chat or menu is activated
	if(!(m_aInputData[g_Config.m_ClDummy].m_PlayerFlags & PLAYERFLAG_PLAYING) && !GameClient()->m_TasRecorder.IsPlaying())
	{
		if(!GameClient()->m_GameInfo.m_BugDDRaceInput)
			ResetInput(g_Config.m_ClDummy);

		mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));

		// set the target anyway though so that we can keep seeing our surroundings,
		// even if chat or menu are activated
		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;

		// send once a second just to be sure
		Send = Send || time_get() > m_LastSendTime + time_freq();
	}
	else
	{
		// if(g_Config.m_ClAutoFlyDummy && !GameClient()->m_SilentSpec.Active())
		// {
		// 	DummyAutoFly();

		// 	m_aLastData[g_Config.m_ClDummy] = m_aInputData[g_Config.m_ClDummy];

		// 	m_LastSendTime = time_get();

		// 	mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));
		// 	return sizeof(m_aInputData[0]);

		// }

		if(m_Fired && m_FireTick < Client()->GameTick(g_Config.m_ClDummy))
		{
			m_aInputData[g_Config.m_ClDummy].m_Fire &= ~1;
			m_Fired = false;
		}

		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;

		if(g_Config.m_ClSubTickAiming && m_aMousePosOnAction[g_Config.m_ClDummy] != vec2(0.0f, 0.0f))
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePosOnAction[g_Config.m_ClDummy].x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePosOnAction[g_Config.m_ClDummy].y;
			m_aMousePosOnAction[g_Config.m_ClDummy] = vec2(0.0f, 0.0f);
		}

		if(!m_aInputData[g_Config.m_ClDummy].m_TargetX && !m_aInputData[g_Config.m_ClDummy].m_TargetY)
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = 1;
			m_aMousePos[g_Config.m_ClDummy].x = 1;
		}

		// set direction
		m_aInputData[g_Config.m_ClDummy].m_Direction = 0;
		if(m_aInputDirectionLeft[g_Config.m_ClDummy] && !m_aInputDirectionRight[g_Config.m_ClDummy])
			m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
		if(!m_aInputDirectionLeft[g_Config.m_ClDummy] && m_aInputDirectionRight[g_Config.m_ClDummy])
			m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

		// dummy copy moves
		if(g_Config.m_ClDummyCopyMoves)
		{
			CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;

			// Don't copy any input to dummy when spectating others
			if(!GameClient()->m_Snap.m_SpecInfo.m_Active || GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
			{
				pDummyInput->m_Direction = m_aInputData[g_Config.m_ClDummy].m_Direction;
				pDummyInput->m_Hook = m_aInputData[g_Config.m_ClDummy].m_Hook;
				pDummyInput->m_Jump = m_aInputData[g_Config.m_ClDummy].m_Jump;
				pDummyInput->m_PlayerFlags = m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;
				pDummyInput->m_TargetX = m_aInputData[g_Config.m_ClDummy].m_TargetX;
				pDummyInput->m_TargetY = m_aInputData[g_Config.m_ClDummy].m_TargetY;
				pDummyInput->m_WantedWeapon = m_aInputData[g_Config.m_ClDummy].m_WantedWeapon;

				if(!g_Config.m_ClDummyControl)
					pDummyInput->m_Fire += m_aInputData[g_Config.m_ClDummy].m_Fire - m_aLastData[g_Config.m_ClDummy].m_Fire;

				pDummyInput->m_NextWeapon += m_aInputData[g_Config.m_ClDummy].m_NextWeapon - m_aLastData[g_Config.m_ClDummy].m_NextWeapon;
				pDummyInput->m_PrevWeapon += m_aInputData[g_Config.m_ClDummy].m_PrevWeapon - m_aLastData[g_Config.m_ClDummy].m_PrevWeapon;
			}

			m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		}

		if(Client()->DummyConnected())
		{

			if(g_Config.m_ClDummyShotgunSave)
			{
				CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;

				if(GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_aWeapons[WEAPON_SHOTGUN].m_Got)
				{
					const int DummyID = GameClient()->m_aLocalIds[!g_Config.m_ClDummy];

					const vec2 LocalPos = GameClient()->m_PredictedChar.m_Pos;
					const vec2 DummyPos = GameClient()->m_aClients[DummyID].m_Predicted.m_Pos;

					const bool Wall = Collision()->IntersectLine(LocalPos, DummyPos, nullptr, nullptr);
					const bool CanFire = !Wall && distance(LocalPos, DummyPos) < GameClient()->m_aTuning[!g_Config.m_ClDummy].m_LaserReach && GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_FreezeEnd == 0 && GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_FreezeEnd == 0;

					std::vector<CCharacterCore> m_Core(6);
					PredictPosition(GameClient()->m_Snap.m_LocalClientId, m_Core.size(), m_Core.data());

					if(m_Core.back().m_FreezeEnd != 0 && CanFire)
					{
						vec2 Dir = LocalPos - DummyPos;
						pDummyInput->m_WantedWeapon = WEAPON_SHOTGUN + 1;
						if(GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon == WEAPON_SHOTGUN)
						{
							pDummyInput->m_TargetX = (int)Dir.x;
							pDummyInput->m_TargetY = (int)Dir.y;
							pDummyInput->m_Fire += 2;
						}
					}
				}
				
				m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
			}
			
			if(g_Config.m_ClDummyHookSave)
			{
				CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;

				const vec2 LocalPos = GameClient()->m_PredictedChar.m_Pos;
				const vec2 DummyPos = GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos;

				std::vector<CCharacterCore> m_Core(7);
				PredictPosition(GameClient()->m_Snap.m_LocalClientId, m_Core.size(), m_Core.data());

				const bool Wall = Collision()->IntersectLine(LocalPos, DummyPos, nullptr, nullptr);
				const bool CanHook = !Wall && distance(LocalPos, DummyPos) < GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength && GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_FreezeEnd == 0 && GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_FreezeEnd == 0;

				if(m_Core.back().m_FreezeEnd != 0 && CanHook)
				{
					vec2 HookPos = vec2(0,0);
					if(CanHookWithAimbot(GameClient()->m_aLocalIds[g_Config.m_ClDummy], &HookPos, (int)!g_Config.m_ClDummy))
					{
						vec2 Dir = HookPos;
						pDummyInput->m_TargetX = (int)Dir.x;
						pDummyInput->m_TargetY = (int)Dir.y;
						pDummyInput->m_Hook = 1;
					}
				}
				else
					pDummyInput->m_Hook = 0;

				// if(distance(LocalPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos) < 64.0f && CanHook && GameClient()->m_PredictedChar.m_FreezeEnd > 0)
				// {
				// 	vec2 Dir = LocalPos - GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos;
				// 	pDummyInput->m_WantedWeapon = WEAPON_HAMMER + 1;
				// 	if(GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon == WEAPON_HAMMER)
				// 	{
				// 		pDummyInput->m_TargetX = (int)Dir.x;
				// 		pDummyInput->m_TargetY = (int)Dir.y;
				// 		pDummyInput->m_Fire += 2;
				// 	}			
				// }
				
				m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
			}

			if(g_Config.m_ClHookFly)
			{
				CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
				vec2 MainPos = GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos;
				vec2 DummyPos = GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos;

				pDummyInput->m_TargetX = (int)(MainPos.x - GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos.x);
				pDummyInput->m_TargetY = (int)(MainPos.y - GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos.y);

				bool Freezed = GameClient()->m_PredictedChar.m_FreezeEnd != 0 && !GameClient()->m_PredictedChar.m_IsInFreeze && distance(MainPos, DummyPos) <= 64.0f;
				if(Freezed)
				{
					pDummyInput->m_Fire += 2;
				}

				if(DummyPos.y < MainPos.y)
				{
					pDummyInput->m_Hook = 1;
					if(GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_HookState == HOOK_RETRACTED)
						pDummyInput->m_Hook = 0;
				}
				else
					pDummyInput->m_Hook = 0;

				m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
			}

		}

		if(g_Config.m_ClDummyControl)
		{
			CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
			pDummyInput->m_Jump = g_Config.m_ClDummyJump;

			if(g_Config.m_ClDummyFire)
				pDummyInput->m_Fire = g_Config.m_ClDummyFire;
			else if((pDummyInput->m_Fire & 1) != 0)
				pDummyInput->m_Fire++;

			pDummyInput->m_Hook = g_Config.m_ClDummyHook;
			m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		}

		GameClient()->m_FakeAim.DoFakeAim();

		if(g_Config.m_ClAutoSpamJump)
		{
			if(Input()->KeyIsPressed(KEY_SPACE))
			{
				static bool Jumped = false;
				m_aInputData[g_Config.m_ClDummy].m_Jump = (int)Jumped;
				Jumped = !Jumped;
			}
		}

		if(g_Config.m_ClAutoJumpSave)
		{
			static bool Jumped = false;
			if(Jumped)
			{
				m_aInputData[g_Config.m_ClDummy].m_Jump = 0;
				Jumped = false;
			}

			const float JumpImpulse = Collision()->IsOnGround(GameClient()->m_PredictedChar.m_Pos, 28.0f) ? GameClient()->m_aTuning[g_Config.m_ClDummy].m_GroundJumpImpulse : GameClient()->m_aTuning[g_Config.m_ClDummy].m_AirJumpImpulse;
			vec2 m_PredictedJump = GameClient()->m_PredictedChar.m_Pos + vec2(0.0f, -std::powf(JumpImpulse, 2));
			Collision()->IntersectLine(GameClient()->m_PredictedChar.m_Pos, m_PredictedJump, &m_PredictedJump, nullptr);

			const bool CanJump = Collision()->GetAnyTile(round_to_int(m_PredictedJump.x), round_to_int(m_PredictedJump.y)) != TILE_FREEZE;

			if(!Jumped && CanJump && NextTickInFreeze(GameClient()->m_Snap.m_LocalClientId, 2))
			{
				m_aInputData[g_Config.m_ClDummy].m_Jump = 1;
				Jumped = true;
			}
		}
		
		if(g_Config.m_ClRapidFire && !(GameClient()->m_GameConsole.IsActive() && GameClient()->m_Menus.IsActive()))
		{
			if(m_aInputData[g_Config.m_ClDummy].m_Fire & 1)
			{
				m_aInputData[g_Config.m_ClDummy].m_Fire += 2;
			}
		}

		if(g_Config.m_ClSkinRandomaizer)
		{
			if(Client()->State() == IClient::STATE_ONLINE && GameClient()->m_aNextChangeInfo[g_Config.m_ClDummy] <= Client()->GameTick(g_Config.m_ClDummy))
			{
				GameClient()->m_Skins.RandomizeSkin(g_Config.m_ClDummy);
				GameClient()->SendInfo(false);
			}
		}

		if(g_Config.m_ClAutoDropMoney)
		{
			if(Client()->GameTick(g_Config.m_ClDummy) % (g_Config.m_ClAutoDropMoneySpeed * 50) == 0)
			{
				char aBuf[16];
				str_format(aBuf, sizeof(aBuf), "/money drop %d", g_Config.m_ClAutoDropMoneyAmount);

				//GameClient()->m_Chat.SendChatQueued(aBuf);
				if(!g_Config.m_ClAutoDropMoneyOnlyDummy)
				{
					CMsgPacker Msg(NETMSGTYPE_CL_SAY, false);
					Msg.AddInt(0);
					Msg.AddString(aBuf, -1);
					Client()->SendMsg(g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);
				}
				
				if(g_Config.m_ClAutoDropMoneyDummy || g_Config.m_ClAutoDropMoneyOnlyDummy)
				{
					CMsgPacker Msg(NETMSGTYPE_CL_SAY, false);
					Msg.AddInt(0);
					Msg.AddString(aBuf, -1);
					Client()->SendMsg(!g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);
				}
			}
		}
		
		if(g_Config.m_ClAutoStop)
		{	
			static bool NeedStop = false;

			int Velx = GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Vel.x;
			int Direction = m_aInputData[g_Config.m_ClDummy].m_Direction;					

			if((!Direction && std::abs(Velx) > 0.0f))
				NeedStop = true;

			if(g_Config.m_ClAutoStopGround && !Collision()->IsOnGround(GameClient()->m_PredictedChar.m_Pos, 28.0f))
				NeedStop = false;
			
			if(NeedStop)
			{
				if(std::abs(Velx) > 0.0f)
				{
					m_aInputData[g_Config.m_ClDummy].m_Direction = -std::clamp<int>(Velx, -1, 1);
				}
				else
				{
					NeedStop = false;
				}
			}
			
		}
		
		if(g_Config.m_ClPixelWalk)
		{
			static bool Walked = false;
			
			if(Walked)
			{
				m_aInputData[g_Config.m_ClDummy].m_Direction = 0;
			}
			
			if(Input()->KeyIsPressed(KEY_A) || Input()->KeyIsPressed(KEY_D))
				Walked = true;
			else
				Walked = false;					
			
		}
			
		if(g_Config.m_ClAutoRehook)
		{

			/* Own Rehook
			static int HookedID = -1;
			if(Input()->KeyIsPressed(KEY_MOUSE_2))
			{
				if(GameClient()->m_PredictedChar.m_HookState == HOOK_RETRACTED)
				{
					m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
				}
				else
				{
					if(HookedID == -1)
						HookedID = GameClient()->m_PredictedChar.HookedPlayer();

					if(HookedID >= 0 && GameClient()->m_PredictedChar.m_HookState == HOOK_IDLE)
					{
						vec2 TargetPos = vec2(0, 0);
						if(CanHookWithAimbot(HookedID, &TargetPos))
						{
							m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)TargetPos.x;
							m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)TargetPos.y;
							m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
						}
					}
				}
			}
			else
			{
				HookedID = -1;
			}
			*/

			//Default Rehook
			static bool Hook = false;
			static bool NeedHook = false;

			if(Input()->KeyIsPressed(KEY_MOUSE_2))
			{
				if(!Hook)
				{
					if(g_Config.m_ClFakeAim)
					{
						m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
						m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;
					}

					m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
					Hook = true;
				}

				if(Hook && (GameClient()->m_PredictedChar.m_HookState == HOOK_GRABBED && GameClient()->m_PredictedChar.HookedPlayer() == -1))
				{
					NeedHook = false;
				}
				else if(Hook && (GameClient()->m_PredictedChar.m_HookState == HOOK_GRABBED && GameClient()->m_PredictedChar.HookedPlayer() >= 0))
				{
					NeedHook = true;
				}

				if(NeedHook && GameClient()->m_PredictedChar.m_HookState == HOOK_RETRACTED)
				{
					m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
					Hook = false;
					NeedHook = false;
				}
			}
			else
			{
				Hook = false;
				NeedHook = false;
			}

		}
		
		if(g_Config.m_ClSpamFire)
			m_aInputData[g_Config.m_ClDummy].m_Fire += 2;
		
		if(g_Config.m_ClMirrorHook)
		{
			int ID = -2;
			int HookState = GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_HookState;
			
			auto *player = dynamic_cast<CCharacter *>(GameClient()->m_GameWorld.FindFirst(GameClient()->m_GameWorld.ENTTYPE_CHARACTER));
			for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
			{
				int i = player->GetId();
				if(i == GameClient()->m_aLocalIds[g_Config.m_ClDummy])
					continue;
				
				if(!GameClient()->m_aClients[i].m_Active)
					continue;
				
				vec2 TargetPos = GameClient()->m_aClients[i].m_Predicted.m_Pos;
				
				CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]];
				CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
				
				bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
				bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
				
				if(IsOneSolo || IsOneSpec)
					continue;
				
				if((!GameClient()->m_Teams.SameTeam(GameClient()->m_aLocalIds[g_Config.m_ClDummy], i)) || tCharacter->m_HookHitDisabled)
					continue;

				if(distance(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength)
					continue;

				if(Collision()->IntersectLineTeleHook(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos, nullptr, nullptr, nullptr) > 0)
					continue;
				
				if(GameClient()->m_aClients[i].m_Predicted.HookedPlayer() != GameClient()->m_aLocalIds[g_Config.m_ClDummy])
					continue;
				
				
				ID = i;
			}
			if(ID >= 0)
			{
				if(HookState == HOOK_RETRACTED || HookState == HOOK_GRABBED)
					m_aInputData[g_Config.m_ClDummy].m_Hook = 0;

				vec2 TargetPos;
				if(CanHookWithAimbot(ID, &TargetPos, g_Config.m_ClDummy, false))
				{
					GetTargetPos(NormalizeAim(TargetPos), true);
					m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
				}
			}
				
			
		}

		if(g_Config.m_ClAntiAfk)
		{
			const int Seconds = 50 * g_Config.m_ClAntiAfkSec;
			if((Client()->GameTick(g_Config.m_ClDummy) % Seconds) == 0)
			{
				const int Max = 25;
				const int Min = 1;

				const vec2 RandomDirection = random_direction();
				const vec2 Random = RandomDirection * (Min + rand() % Max);

		 		m_aInputData[g_Config.m_ClDummy].m_TargetX += (int)(Random.x);
				m_aInputData[g_Config.m_ClDummy].m_TargetY += (int)(Random.y);

				m_aMousePos[g_Config.m_ClDummy] += Random;

				if(g_Config.m_ClAntiAfkDummy && Client()->DummyConnected())
				{
					GameClient()->m_DummyInput.m_TargetX += (int)(Random.x);
					GameClient()->m_DummyInput.m_TargetY += (int)(Random.y);

					m_aInputData[!g_Config.m_ClDummy].m_TargetX += (int)(Random.x);
					m_aInputData[!g_Config.m_ClDummy].m_TargetY += (int)(Random.y);

					m_aMousePos[!g_Config.m_ClDummy] += Random;
				}
			}
		}

		// if(m_JumpPos.size() > 0 || m_MovePos.size() > 0)
		// {
		// 	static int CurrentMovement = 1;
			
		// 	static vec2 LeftPos = vec2(0, 0);
		// 	static vec2 RightPos = vec2(0, 0);

		// 	if(m_MovePos.size() == 2)
		// 	{
		// 		if(LeftPos == vec2(0,0))
		// 			LeftPos = GameClient()->m_PredictedChar.m_Pos.x > m_MovePos[0].x ? m_MovePos[0] : m_MovePos[1];
				
		// 		if(RightPos == vec2(0,0))
		// 			RightPos = GameClient()->m_PredictedChar.m_Pos.x < m_MovePos[0].x ? m_MovePos[0] : m_MovePos[1];
				
		// 		vec2 myPos = GameClient()->m_PredictedChar.m_Pos;
				
		// 		if(CurrentMovement == 1)
		// 		{
		// 			if(myPos.x > RightPos.x)
		// 				CurrentMovement = -CurrentMovement;
		// 		}
		// 		else if(CurrentMovement == -1)
		// 		{
		// 			if(myPos.x < LeftPos.x)
		// 				CurrentMovement = -CurrentMovement;
		// 		}
				
		// 		for(int i = 0; i < (int)m_JumpPos.size(); i++)
		// 		{
		// 			if(distance(myPos, m_JumpPos[i]) <= 28.f)
		// 			{
		// 				m_aInputData[g_Config.m_ClDummy].m_Jump = 1;
		// 			}
		// 		}
				
		// 		if(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Jumped)
		// 			m_aInputData[g_Config.m_ClDummy].m_Jump = 0;
				
		// 		m_aInputData[g_Config.m_ClDummy].m_Direction = CurrentMovement;
				
		// 	}
		// 	else
		// 	{
		// 		LeftPos = vec2(0, 0);
		// 		RightPos = vec2(0, 0);
		// 	}
		// }
		
		IDStealer();
		BalanceBot();
		// StayOnDummy();
		Flybot_Gores();
		FngBot();
		//MainKog();
		ToTile();
		HookSpammer();
		AutoShotgun();
		//AutoEdge();
		AutoAled();
		GrenadeSave();
		TaserAimbot();
		JetRide();
		HookbleHookTile();
		Aimbot();
		GameClient()->m_AutoUnfreeze.AutoUnfreeze();
		AvoidFreeze();
	}

	// stress testing
	if(g_Config.m_DbgStress)
	{
		float t = Client()->LocalTime();
		mem_zero(&m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));

		m_aInputData[g_Config.m_ClDummy].m_Direction = ((int)t / 2) & 1;
		m_aInputData[g_Config.m_ClDummy].m_Jump = ((int)t);
		m_aInputData[g_Config.m_ClDummy].m_Fire = ((int)(t * 10));
		m_aInputData[g_Config.m_ClDummy].m_Hook = ((int)(t * 2)) & 1;
		m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = ((int)t) % NUM_WEAPONS;
		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)(std::sin(t * 3) * 100.0f);
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)(std::cos(t * 3) * 100.0f);
	}
	// check if we need to send input
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_Direction != m_aLastData[g_Config.m_ClDummy].m_Direction;
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_Jump != m_aLastData[g_Config.m_ClDummy].m_Jump;
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_Fire != m_aLastData[g_Config.m_ClDummy].m_Fire;
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_Hook != m_aLastData[g_Config.m_ClDummy].m_Hook;
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_WantedWeapon != m_aLastData[g_Config.m_ClDummy].m_WantedWeapon;
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_NextWeapon != m_aLastData[g_Config.m_ClDummy].m_NextWeapon;
	Send = Send || m_aInputData[g_Config.m_ClDummy].m_PrevWeapon != m_aLastData[g_Config.m_ClDummy].m_PrevWeapon;
	Send = Send || time_get() > m_LastSendTime + time_freq() / 25; // send at least 25 Hz
	Send = Send || (GameClient()->m_Snap.m_pLocalCharacter && GameClient()->m_Snap.m_pLocalCharacter->m_Weapon == WEAPON_NINJA && (m_aInputData[g_Config.m_ClDummy].m_Direction || m_aInputData[g_Config.m_ClDummy].m_Jump || m_aInputData[g_Config.m_ClDummy].m_Hook));


	// copy and return size
	m_aLastData[g_Config.m_ClDummy] = m_aInputData[g_Config.m_ClDummy];

	if(!Send && !g_Config.m_ClSendInputAlways)
		return 0;

	m_LastSendTime = time_get();
	mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));
	return sizeof(m_aInputData[0]);
}

void CControls::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	if(g_Config.m_ClAutoswitchWeaponsOutOfAmmo && !GameClient()->m_GameInfo.m_UnlimitedAmmo && GameClient()->m_Snap.m_pLocalCharacter)
	{
		// Keep track of ammo count, we know weapon ammo only when we switch to that weapon, this is tracked on server and protocol does not track that
		m_aAmmoCount[std::max(0, GameClient()->m_Snap.m_pLocalCharacter->m_Weapon % NUM_WEAPONS)] = GameClient()->m_Snap.m_pLocalCharacter->m_AmmoCount;
		// Autoswitch weapon if we're out of ammo
		if(m_aInputData[g_Config.m_ClDummy].m_Fire % 2 != 0 &&
			GameClient()->m_Snap.m_pLocalCharacter->m_AmmoCount == 0 &&
			GameClient()->m_Snap.m_pLocalCharacter->m_Weapon != WEAPON_HAMMER &&
			GameClient()->m_Snap.m_pLocalCharacter->m_Weapon != WEAPON_NINJA)
		{
			int Weapon;
			for(Weapon = WEAPON_LASER; Weapon > WEAPON_GUN; Weapon--)
			{
				if(Weapon == GameClient()->m_Snap.m_pLocalCharacter->m_Weapon)
					continue;
				if(m_aAmmoCount[Weapon] > 0)
					break;
			}
			if(Weapon != GameClient()->m_Snap.m_pLocalCharacter->m_Weapon)
				m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = Weapon + 1;
		}
	}

	// update target pos
	if(GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		// make sure to compensate for smooth dyncam to ensure the cursor stays still in world space if zoomed
		vec2 DyncamOffsetDelta = GameClient()->m_Camera.m_DyncamTargetCameraOffset - GameClient()->m_Camera.m_aDyncamCurrentCameraOffset[g_Config.m_ClDummy];
		float Zoom = GameClient()->m_Camera.m_Zoom;
		m_aTargetPos[g_Config.m_ClDummy] = GameClient()->m_LocalCharacterPos + m_aMousePos[g_Config.m_ClDummy] - DyncamOffsetDelta + DyncamOffsetDelta / Zoom;
	}
	else if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_UsePosition)
	{
		m_aTargetPos[g_Config.m_ClDummy] = GameClient()->m_Snap.m_SpecInfo.m_Position + m_aMousePos[g_Config.m_ClDummy];
	}
	else
	{
		m_aTargetPos[g_Config.m_ClDummy] = m_aMousePos[g_Config.m_ClDummy];
	}
}

bool CControls::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(GameClient()->IsWorldPaused())
		return false;

	if(CursorType == IInput::CURSOR_JOYSTICK && g_Config.m_InpControllerAbsolute && GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		vec2 AbsoluteDirection;
		if(Input()->GetActiveJoystick()->Absolute(&AbsoluteDirection.x, &AbsoluteDirection.y))
		{
			m_aMousePos[g_Config.m_ClDummy] = AbsoluteDirection * GetMaxMouseDistance();
			GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::ABSOLUTE;
		}
		return true;
	}

	float Factor = 1.0f;
	if(g_Config.m_ClDyncam && g_Config.m_ClDyncamMousesens)
	{
		Factor = g_Config.m_ClDyncamMousesens / 100.0f;
	}
	else
	{
		switch(CursorType)
		{
		case IInput::CURSOR_MOUSE:
			Factor = g_Config.m_InpMousesens / 100.0f;
			break;
		case IInput::CURSOR_JOYSTICK:
			Factor = g_Config.m_InpControllerSens / 100.0f;
			break;
		default:
			dbg_assert_failed("CControls::OnCursorMove CursorType %d", (int)CursorType);
		}
	}

	if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
		Factor *= GameClient()->m_Camera.m_Zoom;

	m_aMousePos[g_Config.m_ClDummy] += vec2(x, y) * Factor;
	GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::RELATIVE;
	ClampMousePos();
	return true;
}

void CControls::ClampMousePos()
{
	if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
	{
		m_aMousePos[g_Config.m_ClDummy].x = std::clamp(m_aMousePos[g_Config.m_ClDummy].x, -201.0f * 32, (Collision()->GetWidth() + 201.0f) * 32.0f);
		m_aMousePos[g_Config.m_ClDummy].y = std::clamp(m_aMousePos[g_Config.m_ClDummy].y, -201.0f * 32, (Collision()->GetHeight() + 201.0f) * 32.0f);
	}
	else
	{
		const float MouseMin = GetMinMouseDistance();
		const float MouseMax = GetMaxMouseDistance();

		float MouseDistance = length(m_aMousePos[g_Config.m_ClDummy]);
		if(MouseDistance < 0.001f)
		{
			m_aMousePos[g_Config.m_ClDummy].x = 0.001f;
			m_aMousePos[g_Config.m_ClDummy].y = 0;
			MouseDistance = 0.001f;
		}
		if(MouseDistance < MouseMin)
			m_aMousePos[g_Config.m_ClDummy] = normalize_pre_length(m_aMousePos[g_Config.m_ClDummy], MouseDistance) * MouseMin;
		MouseDistance = length(m_aMousePos[g_Config.m_ClDummy]);
		if(MouseDistance > MouseMax)
			m_aMousePos[g_Config.m_ClDummy] = normalize_pre_length(m_aMousePos[g_Config.m_ClDummy], MouseDistance) * MouseMax;
	}
}

float CControls::GetMinMouseDistance() const
{
	return g_Config.m_ClDyncam ? g_Config.m_ClDyncamMinDistance : g_Config.m_ClMouseMinDistance;
}

float CControls::GetMaxMouseDistance() const
{
	float CameraMaxDistance = 200.0f;
	float FollowFactor = (g_Config.m_ClDyncam ? g_Config.m_ClDyncamFollowFactor : g_Config.m_ClMouseFollowfactor) / 100.0f;
	float DeadZone = g_Config.m_ClDyncam ? g_Config.m_ClDyncamDeadzone : g_Config.m_ClMouseDeadzone;
	float MaxDistance = g_Config.m_ClDyncam ? g_Config.m_ClDyncamMaxDistance : g_Config.m_ClMouseMaxDistance;
	return std::min(FollowFactor != 0.0f ? CameraMaxDistance / FollowFactor + DeadZone : MaxDistance, MaxDistance);
}
