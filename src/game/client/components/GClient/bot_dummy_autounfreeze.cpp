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

vec2 CDummyAutoUnfreeze::GetWallshotPos(float Accuracy, int TargetID)
{
	const float TeeRadius = 28.0f;
	const int MaxPredictTicks = 50;

	const float LASER_BOUNCE_DELAY_MS = GameClient()->m_aTuning[!g_Config.m_ClDummy].m_LaserBounceDelay;
	const float TICKS_PER_MS = 50.0f / 1000.0f;
	const float BOUNCE_DELAY_TICKS = LASER_BOUNCE_DELAY_MS * TICKS_PER_MS; //7.5 ticks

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
		float i = startAngle + idx * Accuracy;
		
		Result localResult;
		vec2 headVector = direction(i);

		vec2 m_ProjStart = GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted.m_Pos + (normalize(headVector) * 28.f * 0.75f);
		std::vector<IGraphics::CLineItem> Lines = GameClient()->m_AutoUnfreeze.GetLaserLines(m_ProjStart, headVector, GameClient()->m_aTuning[!g_Config.m_ClDummy].m_LaserReach - 28);
		if(Lines.size() <= 1)
			return;

		int b, ImpactTick;
		if(GameClient()->m_AutoUnfreeze.CheckCollisionForLines(Lines, b, ImpactTick, m_pChr)) 
		{
			vec2 TargetPosAtTime = m_pChr[ImpactTick].m_Pos;
			
			localResult.targetpos = TargetPosAtTime;
			localResult.direction = (vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0));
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

void CDummyAutoUnfreeze::OnUpdate()
{
    if(!g_Config.m_ClAutoUnFreezeLaser)
        return;

    CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
    CCharacterCore *mpCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted;

    if(!mpCharacter->m_aWeapons[WEAPON_LASER].m_Got || mpCharacter->m_FreezeEnd != 0 || mpCharacter->m_DeepFrozen)
        return;

    if(!GameClient()->m_Snap.m_SpecInfo.m_Active || GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
    {
        int TargetID = GetUnfreezeID();
        if(TargetID >= 0)
        {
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