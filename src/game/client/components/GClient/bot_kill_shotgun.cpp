//made by GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>
#include <ppl.h>

#include <engine/shared/config.h>
#include <game/client/prediction/entities/character.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

int CControls::GetKillShotgunID()
{
	int ID = -1;
	vec2 MousePos = m_aMousePos[g_Config.m_ClDummy];
	
	float Range = 100000.f;
	
	auto *player = dynamic_cast<CCharacter *>(GameClient()->m_GameWorld.FindFirst(GameClient()->m_GameWorld.ENTTYPE_CHARACTER));
	for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
	{
		int i = player->GetId();
		if(i == GameClient()->m_aLocalIds[g_Config.m_ClDummy])
			continue;
		
		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
		vec2 TargetPos = GameClient()->m_aClients[i].m_Predicted.m_Pos;
		
		if(!InFov(180, TargetPos - GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos))
			continue;
		
		CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]];
		CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		
		bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;
		
		if((!GameClient()->m_Teams.SameTeam(GameClient()->m_aLocalIds[g_Config.m_ClDummy], i)) || tCharacter->m_LaserHitDisabled)
			continue;

		if(distance(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach)
			continue;
		
		if(Collision()->IntersectLine(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos, nullptr, nullptr) > 0)
			continue;
		
		float dist = distance(TargetPos, MousePos + GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos);
		
		if(distance(TargetPos, m_aMousePos[g_Config.m_ClDummy] + GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) < Range)
		{
			Range = dist;
			ID = i;
		}
	 
	}
	return ID;
	
	
}

vec2 CControls::GetVecKillShotgun(int ID, int Fov)
{
	if(ID == -1) { return vec2(0,0); }
	const float TeeRadius = 24.0f;

	const float LASER_BOUNCE_DELAY_MS = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceDelay;
	const float TICKS_PER_MS = 50.0f / 1000.0f;
	const float BOUNCE_DELAY_TICKS = LASER_BOUNCE_DELAY_MS * TICKS_PER_MS; //7.5 ticks

	vec2 PredPosition[75];
	PredictPosition(ID, 75, PredPosition, nullptr);

	int Bounces = 100;
	int MaxBounces = 1;
	
    const float startAngle = -pi*10;
    const float endAngle = pi*10;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / 0.20f) + 1;
	
    struct Result {
        vec2 direction;
		vec2 targetpos;
		std::vector<IGraphics::CLineItem> debug_lines;
		std::vector<vec2> debug_shotgun;
        int bounces;
		float distanceWFreeze;
        bool found;
		float distanceWP;
        
        Result() : direction(vec2(0,0)), targetpos(vec2(0,0)), bounces(0), distanceWFreeze(10000), found(false), distanceWP(10000) {}
    };	
	
	std::vector<Result> results(totalIterations);

	concurrency::parallel_for(0, totalIterations, [&](int idx) {

		float i = startAngle + idx * 0.20f;
		
		Result localResult;
		localResult.bounces = Bounces;
		
		vec2 headVector = direction(i);

		std::vector<IGraphics::CLineItem> Lines = GetLaserLines(GameClient()->m_PredictedChar.m_Pos + (normalize(headVector) * 28.f), headVector, GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28, 0);
		if(Lines.size() > 0 && !InFov(Fov, (vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0))))
			return;
		
		int b, ImpactTick;
		if(CheckCollisionForLines(Lines, b, PredPosition, ImpactTick, ID, false))
		{
			if((b < localResult.bounces && MaxBounces == 1) || (b > localResult.bounces && MaxBounces == 2))
			{
			
				vec2 TargetPosAtTime = PredPosition[ImpactTick];
				float distanceWithCircle = 0.0f;
				vec2 aIntersection[2];
				
				int intersect_line = intersect_line_circle(vec2(Lines[b].m_X0, Lines[b].m_Y0), vec2(Lines[b].m_X1, Lines[b].m_Y1), TargetPosAtTime, TeeRadius, aIntersection);
				
				if(intersect_line == 2)
					distanceWithCircle = distance(TargetPosAtTime, (aIntersection[0] + aIntersection[1]) / 2.f); 
				else if(intersect_line == 1)
					distanceWithCircle = distance(TargetPosAtTime, vec2(Lines[0].m_X1, Lines[0].m_Y1));

				vec2 ShotgunPredict[25];
				PredictShotgunHit(TargetPosAtTime, GameClient()->m_aClients[ID].m_Predicted.m_Vel, GameClient()->m_aClients[ID].m_Predicted.m_Input, ID, vec2(Lines[b].m_X0, Lines[b].m_Y0), aIntersection[0], 25, ShotgunPredict);

				float distanceWF = 10000;
				for(int i = 0; i < 25; i++)
				{
					float ClosestFreeze = ClosestFreezeDist(ShotgunPredict[i], 500);
					distanceWF = ClosestFreeze < distanceWF ? ClosestFreeze : distanceWF;
					localResult.debug_shotgun.push_back(ShotgunPredict[i]);
				}

				localResult.distanceWFreeze = distanceWF;
				localResult.debug_lines = Lines;
				localResult.targetpos = TargetPosAtTime;
				localResult.distanceWP = distanceWithCircle;
				localResult.direction = (vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0));
				localResult.bounces = b;
				localResult.found = true;
			}
		}
		
		results[idx] = localResult;
	});


    Result bestResult;
    for(const auto& res : results)
    {
        if(res.found)
        {
            if(MaxBounces == 1)
            {
                if(!bestResult.found || (res.bounces < bestResult.bounces && res.distanceWP < bestResult.distanceWP && res.distanceWFreeze < bestResult.distanceWFreeze))
                    bestResult = res;
            }
            else
            {
                if(!bestResult.found || (res.bounces > bestResult.bounces && res.distanceWP < bestResult.distanceWP))
                    bestResult = res;
            }
        }
	}

	//m_LaserPosAtTime = bestResult.targetpos;
	//m_LaserLines = bestResult.debug_lines;
	//m_ShotgunDebugPos = bestResult.debug_shotgun;
    return bestResult.found ? bestResult.direction : vec2(0,0);
}

void CControls::KillShotgun()
{
	if(!g_Config.m_ClKillShotgun || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon != WEAPON_SHOTGUN)
		return;
	
	if(m_aInputData[g_Config.m_ClDummy].m_Fire&1 && CanFire())
	{
		vec2 TargetPos = GetVecKillShotgun(GetKillShotgunID(), 180);
		if(TargetPos != vec2(0,0))
		{
			TargetPos = NormalizeAim(TargetPos);
			
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)TargetPos.x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)TargetPos.y;
			
		}
	}
}