//Created By GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <engine/shared/config.h>
#include "bot_dummy_autounfreeze.h"

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

#include <ppl.h>

bool CDummyAutoUnfreeze::ValidTarget(int ID)
{
    const CGameClient::CClientData *TargetData = &GameClient()->m_aClients[ID];
    const CGameClient::CClientData *OwnData = &GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]];

    if(!TargetData || !OwnData)
        return false;

    if(g_Config.m_ClAutoUnFreezeLaserFriends && !GameClient()->Friends()->IsFriend(TargetData->m_aName, TargetData->m_aClan, false))
        return false;

    const vec2 TargetPos = TargetData->m_Predicted.m_Pos + normalize(TargetData->m_Predicted.m_Pos - OwnData->m_Predicted.m_Pos) * 28.0f * 0.75f;
    const vec2 m_Pos = TargetData->m_Predicted.m_Pos + normalize(OwnData->m_Predicted.m_Pos - TargetData->m_Predicted.m_Pos) * 28.0f * 0.75f;

    const bool IsOneSolo = TargetData->m_Solo || OwnData->m_Solo;
    const bool IsOneSpec = TargetData->m_Spec || OwnData->m_Spec;

    if(IsOneSolo || IsOneSpec)
        return false;

    float Dist = distance(TargetPos, m_Pos);
    if(Dist > GameClient()->m_aTuning[!g_Config.m_ClDummy].m_LaserReach + 28.0f * 0.5f)
        return false;

    const bool TargetFreezed = TargetData->m_Predicted.m_FreezeEnd == 0 || TargetData->m_Predicted.m_IsInFreeze || TargetData->m_Predicted.m_DeepFrozen;
    if(TargetFreezed)
        return false;

    const bool OneTeam = GameClient()->m_Teams.SameTeam(ID, GameClient()->m_aLocalIds[!g_Config.m_ClDummy]);
    if(!OneTeam)
        return false;

    //int intersect_wall = Collision()->IntersectLine(TargetPos, m_Pos, nullptr, nullptr);
    //if(intersect_wall != 0)
    //    return false;

    return true;
}

bool CDummyAutoUnfreeze::IntersectCharacter(vec2 &m_Pos, vec2 &m_From, float &m_Energy, int &m_Bounces, vec2 From, vec2 To, int ID)
{
	int TargetID = ID == 1 ? GameClient()->m_aLocalIds[!g_Config.m_ClDummy] : ID;

	vec2 At;
	CCharacter *pOwnerChar = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_aLocalIds[!g_Config.m_ClDummy]);
	CCharacter *pHit;
	bool DontHitSelf = (g_Config.m_SvOldLaser || !GameClient()->m_PredictedWorld.m_WorldConfig.m_IsDDRace) || (m_Bounces == 0) || (ID == -1);

	if(pOwnerChar ? !pOwnerChar->LaserHitDisabled() : g_Config.m_SvHit)
		pHit = GameClient()->m_PredictedWorld.IntersectCharacter(m_Pos, To, 0.f, At, DontHitSelf ? pOwnerChar : nullptr, GameClient()->m_aLocalIds[!g_Config.m_ClDummy]);
	else
		pHit = GameClient()->m_PredictedWorld.IntersectCharacter(m_Pos, To, 0.f, At, DontHitSelf ? pOwnerChar : nullptr, GameClient()->m_aLocalIds[!g_Config.m_ClDummy], pOwnerChar);

	if(!pHit || (pHit == pOwnerChar && g_Config.m_SvOldLaser) || (pHit != pOwnerChar && pOwnerChar ? pOwnerChar->LaserHitDisabled() : !g_Config.m_SvHit))
		return false;

	m_From = From;
	m_Pos = At;
	m_Energy = -1;

	return true;
}

std::vector<IGraphics::CLineItem> CDummyAutoUnfreeze::GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel)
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

vec2 CDummyAutoUnfreeze::GetWallshotPos(float Accuracy, int TargetID)
{
	const float TeeRadius = 28.0f;
	const int MaxPredictTicks = 50;

	std::vector<CCharacterCore> m_pChr(MaxPredictTicks);
	GameClient()->m_Controls.PredictPosition(TargetID, MaxPredictTicks, m_pChr.data());
	
    const float startAngle = -pi*4;
    const float endAngle = pi*4;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / Accuracy) + 1;
	
    struct Result
	{
        vec2 direction;
		vec2 targetpos;
        int bounces;
        bool found;
        
        Result() : direction(vec2(0,0)), targetpos(vec2(0,0)), bounces(10000), found(false) {}
    };	
	
	std::vector<Result> results(totalIterations);
	concurrency::parallel_for(0, totalIterations, [&](int idx)
	{
		const float i = startAngle + idx * Accuracy;
		
		Result localResult;
		const vec2 headVector = GameClient()->m_Controls.NormalizeAim(direction(i));

		const vec2 m_ProjStart = GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos + (normalize(headVector) * 28.f * 0.75f);
		const std::vector<IGraphics::CLineItem> Lines = GetLaserLines(m_ProjStart, headVector, GameClient()->m_aTuning[!g_Config.m_ClDummy].m_LaserReach - 28);
		if(Lines.size() <= 1)
			return;

		int b, ImpactTick;
		if(GameClient()->m_AutoUnfreeze.CheckCollisionForLines(Lines, b, ImpactTick, m_pChr)) 
		{
			const vec2 TargetPosAtTime = m_pChr[ImpactTick].m_Pos;
			localResult.targetpos = TargetPosAtTime;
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
            if(!bestResult.found || res.bounces < bestResult.bounces)
            {
                bestResult = res;
            }
        }
	}
    
    return bestResult.found ? bestResult.direction : vec2(0,0);
}

int CDummyAutoUnfreeze::GetUnfreezeID()
{
    if(!g_Config.m_ClAutoUnFreezeLaserFriends)
        return ValidTarget(GameClient()->m_Snap.m_LocalClientId) ? GameClient()->m_Snap.m_LocalClientId : -1;

    int ID = -1;
    float MaxDistance = GameClient()->m_aTuning[!g_Config.m_ClDummy].m_LaserReach;
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        if(!ValidTarget(i))
            continue;

        const CGameClient::CClientData *TargetData = &GameClient()->m_aClients[i];
        const CGameClient::CClientData *OwnData = &GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]];

        const float TargetDistance = distance(OwnData->m_Predicted.m_Pos, TargetData->m_Predicted.m_Pos);
        if(TargetDistance < MaxDistance)
        {
            ID = i;
            MaxDistance = TargetDistance;
        }
    }
    return ID;
}

void CDummyAutoUnfreeze::DummyAutoUnfreeze()
{
    if(!g_Config.m_ClAutoUnFreezeLaser)
        return;

    CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
    const CCharacterCore *mpCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted;

    if(!mpCharacter || !mpCharacter->m_aWeapons[WEAPON_LASER].m_Got || mpCharacter->m_FreezeEnd != 0 || mpCharacter->m_DeepFrozen)
        return;

    if(!GameClient()->m_Snap.m_SpecInfo.m_Active || GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
    {
        const int TargetID = GetUnfreezeID();
        if(TargetID >= 0)
        {
            if(mpCharacter->m_ActiveWeapon != WEAPON_LASER)
                pDummyInput->m_WantedWeapon = WEAPON_LASER + 1;

            if(mpCharacter->m_ActiveWeapon == WEAPON_LASER)
            {
                vec2 PosToHit = GameClient()->m_Controls.GetEdgeAim(TargetID, WEAPON_LASER, false, !g_Config.m_ClDummy);
                if(PosToHit != vec2(0, 0))
                {
                    pDummyInput->m_TargetX = (int)(PosToHit.x);
                    pDummyInput->m_TargetY = (int)(PosToHit.y);
                    pDummyInput->m_Fire += 2;
                }
                else if(g_Config.m_ClAutoUnFreezeLaserWallshots)
                {
                    PosToHit = GetWallshotPos(1.0f / 35.0f, TargetID);
                    if(PosToHit != vec2(0, 0))
                    {
                        pDummyInput->m_TargetX = (int)(PosToHit.x);
                        pDummyInput->m_TargetY = (int)(PosToHit.y);
                        pDummyInput->m_Fire += 2;
                    }
                }
            }
        }
    }
    
    GameClient()->m_Controls.m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
}