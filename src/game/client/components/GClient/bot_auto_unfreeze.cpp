//made by GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>
#include <ppl.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/input.h>

#include "bot_auto_unfreeze.h"

#include <game/client/prediction/entities/laser.h>
#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/gameworld.h>

std::vector<IGraphics::CLineItem> CAutoUnfreeze::GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel)
{
    std::vector<IGraphics::CLineItem> LaserLines;
	
	vec2 Coltile;
	
	vec2 m_Pos = StartPos;
	vec2 m_From = StartPos;
	
	vec2 m_Dir = normalize(HeadVector);
	
	vec2 To;
	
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
	


// void CCon::PredictPosition(int ID, int t, CNetObj_PlayerInput m_CustomInput, CCharacterCore *Core)
// {
// 	CGameWorld tmpWorld;
// 	//if(GameClient()->m_TasRecorder.IsInWorld())
// 	//	tmpWorld.CopyWorld(GameClient()->m_TasRecorder.m_TasWorld.get());
// 	//else
// 		tmpWorld.CopyWorld(&GameClient()->m_PredictedWorld);

//     for(int i = 0; i < MAX_CLIENTS; i++)
//     {
//         CCharacter *pChr = tmpWorld.GetCharacterById(i);
//         if(pChr)
//         {

// 			if(ID == i)
// 			{
// 				pChr->SetInput(&m_CustomInput);
// 				continue;
// 			}

// 			if(pChr->Core()->HookedPlayer() == ID || i == ID)
// 				continue;

// 			//tmpWorld.RemoveCharacter(pChr);
//             tmpWorld.RemoveEntity(pChr);
//         }
//     }
// 	tmpWorld.m_PredictedEvents.clear();

// 	for(int i = 0; i < t; i++)
// 	{
// 		tmpWorld.m_GameTick++;
// 		tmpWorld.Tick();

// 		CCharacter *myChar = tmpWorld.GetCharacterById(ID);
// 		if(myChar)
// 		{
// 			Core[i] = myChar->GetCore();
// 		}

// 	} 
// }

void CAutoUnfreeze::PredictPosition(int ID, int t, CCharacterCore *Core)
{
	CGameWorld tmpWorld;
	if(GameClient()->m_TasRecorder.IsInWorld())
		tmpWorld.CopyWorld(GameClient()->m_TasRecorder.m_TasWorld.get());
	else
		tmpWorld.CopyWorld(&GameClient()->m_PredictedWorld);

    // for(int i = 0; i < MAX_CLIENTS; i++)
    // {
    //     CCharacter *pChr = tmpWorld.GetCharacterById(i);
    //     if(pChr)
    //     {
	// 		if(pChr->Core()->HookedPlayer() == ID || i == ID)
	// 			continue;

	// 		//tmpWorld.RemoveCharacter(pChr);
    //         tmpWorld.RemoveEntity(pChr);
    //     }
    // }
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

vec2 CAutoUnfreeze::GetWallshotPos(int MaxBounces, int CircleRadius, float Accuracy, int TargetID, int Fov)
{
	const int MaxPredictTicks = g_Config.m_ClAutoUnFreezePredictTicks;

	std::vector<CCharacterCore> m_pChr(MaxPredictTicks);
	PredictPosition(TargetID, MaxPredictTicks, m_pChr.data());

    const float startAngle = -pi*8;
    const float endAngle = pi*8;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / Accuracy) + 1;
	
    struct Result
	{
        vec2 direction;
		vec2 targetpos;
		std::vector<IGraphics::CLineItem> debug_lines;
        int bounces;
        bool found;
		float distanceWM;
		float distanceWP;
        
        Result() : direction(vec2(0,0)), targetpos(vec2(0,0)), bounces(1000), found(false), distanceWM(10000.0f), distanceWP(10000.0f) {}
    };	
	
	std::vector<Result> results(totalIterations);

	const std::vector<IGraphics::CLineItem> m_CurrentDir = GetLaserLines(GameClient()->m_PredictedChar.m_Pos + (normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]) * 28.f * 0.75f), GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy], GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28);
	const vec2 m_CurDir = vec2(m_CurrentDir[0].m_X1, m_CurrentDir[0].m_Y1) - vec2(m_CurrentDir[0].m_X0, m_CurrentDir[0].m_Y0);

	concurrency::parallel_for(0, totalIterations, [&](int idx)
	{
		float i = startAngle + idx * Accuracy;
		
		Result localResult;
		
		const vec2 headVector = GameClient()->m_Controls.NormalizeAim(direction(i));

		const vec2 m_ProjStart = GameClient()->m_PredictedChar.m_Pos + (normalize(headVector) * 28.f * 0.75f);
		const std::vector<IGraphics::CLineItem> Lines = GetLaserLines(m_ProjStart, headVector, GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28);
		if(Lines.empty() || Lines.size() <= 1)
			return;

		if(!GameClient()->m_Controls.InFov(Fov, (vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0))))
			return;

		int b, ImpactTick;
		float distWp;

		if(CheckCollisionForLines(Lines, b, ImpactTick, m_pChr, &distWp)) 
		{
			vec2 TargetPosAtTime = m_pChr[ImpactTick].m_Pos;
			
			localResult.distanceWM = distance((vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0)), m_CurDir); 
			localResult.distanceWP = distWp;
			localResult.targetpos = TargetPosAtTime;
			localResult.debug_lines = Lines;
			localResult.direction = headVector;
			localResult.bounces = b;
			localResult.found = true;
		}
		
		results[idx] = localResult;
	});


    Result bestResult;
    for(const auto& res : results)
    {
		if(res.found)
        {
            if(MaxBounces == 1) // Closest
            {
                if(!bestResult.found || (res.bounces < bestResult.bounces))
				{
					bestResult = res;
				}
            }
            else if(MaxBounces == 2) // Long
            {
                if(!bestResult.found || (res.bounces > bestResult.bounces))
				{
					bestResult = res;
				}
            }
            else if(MaxBounces == 3) // Closest To mouse
            {
                if(!bestResult.found || (res.distanceWM < bestResult.distanceWM))
				{
					bestResult = res;
				}
            }
        }
	}
    
	//m_LaserLines = bestResult.debug_lines;
	//m_LaserPosAtTime = bestResult.targetpos;
    return bestResult.found ? bestResult.direction : vec2(0,0);
}

bool CAutoUnfreeze::CheckCollisionForLines(std::vector<IGraphics::CLineItem> Lines, int &bounces, int &ImpactTick, std::vector<CCharacterCore> &Char, float *dist)
{
    const float teeRadius = 28.0f;
    const int localID = GameClient()->m_aLocalIds[g_Config.m_ClDummy];
		
	const float LASER_BOUNCE_DELAY_MS = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceDelay;
	const float TICKS_PER_MS = 50.0f / 1000.0f;
	const float BOUNCE_DELAY_TICKS = LASER_BOUNCE_DELAY_MS * TICKS_PER_MS; //7.5 ticks	
	const int REAL_BOUNCE_DELAY_TICKS = BOUNCE_DELAY_TICKS + 1;
    
	for(int b = 1; b < Lines.size(); b++)
	{
		vec2 LineStart = vec2(Lines[b].m_X0, Lines[b].m_Y0);
		vec2 LineEnd = vec2(Lines[b].m_X1, Lines[b].m_Y1);
		
		int CurrentTick = std::min(b * REAL_BOUNCE_DELAY_TICKS - 2, g_Config.m_ClAutoUnFreezePredictTicks - 1);

		vec2 CurrentTeePos = Char[CurrentTick].m_Pos;
		bool InFreezeTile = Char[CurrentTick].m_IsInFreeze;
		bool InFreeze = Char[CurrentTick].m_FreezeEnd != 0;	

		for(int bnc = 1; bnc < b; bnc++)
		{
			int CurTick = std::min(bnc * REAL_BOUNCE_DELAY_TICKS - 2, g_Config.m_ClAutoUnFreezePredictTicks - 1);

			if(HitCharacter(vec2(Lines[bnc].m_X0, Lines[bnc].m_Y0), vec2(Lines[bnc].m_X1, Lines[bnc].m_Y1), Char[CurTick].m_Pos, 30.0f))
			{
				return false;
			}
		}
		
		if(HitCharacter(LineStart, LineEnd, CurrentTeePos, teeRadius, dist))
		{
			if((!InFreeze || InFreezeTile || Char[CurrentTick].m_DeepFrozen))
			{
				return false;
			}
			else
			{
				ImpactTick = CurrentTick;
				bounces = b;
				return true;
			}
		}
		
	}
	

	return false;
}

bool CAutoUnfreeze::IntersectCharacter(vec2 &m_Pos, vec2 &m_From, float &m_Energy, int &m_Bounces, vec2 From, vec2 To, int ID)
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

bool CAutoUnfreeze::HitCharacter(vec2 Position1, vec2 Position2, vec2 TargetPos, float TeeRadius, float *dist, vec2 *HitPos)
{
	vec2 IntersectPos;
	if(closest_point_on_line(Position1, Position2, TargetPos, IntersectPos))
	{
		float Len = distance(TargetPos, IntersectPos);
		if(Len < TeeRadius)
		{
			if(dist)
				*dist = Len;

			if(HitPos)
				*HitPos = IntersectPos;
			
			return true;
		}
	}

	return false;
	
}

void CAutoUnfreeze::OnRender()
{
	return;
}

void CAutoUnfreeze::AutoUnfreeze()
{
    if(!g_Config.m_ClAutoUnFreeze || GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Invincible || GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_IsInFreeze)
        return;
	
	static float LastFireTime = Client()->GlobalTime();

	CCharacterCore *pCharacter = &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted;

	if(g_Config.m_ClAutoUnFreezeChangeLaser && pCharacter->m_FreezeEnd == 0 && pCharacter->m_aWeapons[WEAPON_LASER].m_Got && GameClient()->m_Controls.CanFire())
	{
		std::vector<CCharacterCore> pChr(4);
		PredictPosition(GameClient()->m_Snap.m_LocalClientId, 4, pChr.data());

		if(pChr.back().m_FreezeEnd != 0) { GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = WEAPON_LASER + 1; }
	}

	if(pCharacter->m_FreezeEnd != 0 || pCharacter->m_IsInFreeze || pCharacter->m_ActiveWeapon != WEAPON_LASER)
		return;

	const int ActivationTick = g_Config.m_ClAutoUnFreezeActivationTick;
    if(LastFireTime < Client()->GlobalTime() && GameClient()->m_Controls.NextTickInFreeze(GameClient()->m_Snap.m_LocalClientId, ActivationTick))
	{
		vec2 HitPos = GetWallshotPos(g_Config.m_ClAutoUnFreezePriority, 24.0f, static_cast<float>(1.0f / (float)g_Config.m_ClAutoUnFreezeAccuracy), GameClient()->m_Snap.m_LocalClientId, g_Config.m_ClAutoUnFreezeFov/2);
		if(HitPos != vec2(0,0) && length(HitPos) > 0.1f)
		{
			//HitPos = GameClient()->m_Controls.NormalizeAim(HitPos);
			//HitPos = normalize(HitPos) * length(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]);
			
			GameClient()->m_Controls.GetTargetPos(HitPos, g_Config.m_ClAutoUnFreezeSilence);
			GameClient()->m_Controls.Fire();

			LastFireTime = Client()->GlobalTime() + ActivationTick / 10.0f;

		}
	}
}
