//made by GhoulKaneki

#include "../controls.h"

#include <base/math.h>
#include <base/vmath.h>
#include <vector>
#include <ppl.h>

#include <engine/shared/config.h>

#include <game/client/gameclient.h>


vec2 CControls::GetShotgunWallshotPos(vec2 posToHit, int CircleRadius, float Accuracy)
{
	const float TeeRadius = 28.0f;
	const int MaxPredictTicks = g_Config.m_ClAutoShotgunMaxPredTicks;

	const float LASER_BOUNCE_DELAY_MS = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceDelay;
	const float TICKS_PER_MS = 50.0f / 1000.0f;
	const float BOUNCE_DELAY_TICKS = LASER_BOUNCE_DELAY_MS * TICKS_PER_MS; //7.5 ticks

	std::vector<CCharacterCore> m_pChr(MaxPredictTicks);
	PredictPosition(GameClient()->m_Snap.m_LocalClientId, MaxPredictTicks, m_pChr.data());
	
    const float startAngle = -pi*10;
    const float endAngle = pi*10;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / Accuracy) + 1;

	int Direction = m_aInputData[g_Config.m_ClDummy].m_Direction;
	
    struct Result
	{
        vec2 direction;
		vec2 targetpos;
		float velocity;
		std::vector<IGraphics::CLineItem> debug_lines;
        int bounces;
        bool found;
		float distanceWM;
		float distanceWP;
        
        Result() : direction(vec2(0,0)), targetpos(vec2(0,0)), velocity(0.0f), bounces(10000), found(false), distanceWM(10000.0f), distanceWP(10000.0f) {}
    };	
	
	std::vector<Result> results(totalIterations);

	concurrency::parallel_for(0, totalIterations, [&](int idx)
	{
		float i = startAngle + idx * Accuracy;
		
		Result localResult;
		
		vec2 headVector = NormalizeAim(direction(i));

		vec2 m_ProjStart = GameClient()->m_PredictedChar.m_Pos + (normalize(headVector) * 28.f * 0.75f);
		std::vector<IGraphics::CLineItem> Lines = GameClient()->m_AutoUnfreeze.GetLaserLines(m_ProjStart, headVector, GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28);
		if(Lines.size() <= 1)
			return;

		if(!InFov(g_Config.m_ClAutoShotgunFov, (vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0))))
			return;

		int b, ImpactTick;
		if(CheckCollisionForLines(Lines, b, ImpactTick, m_pChr, MaxPredictTicks)) 
		{
			vec2 TargetPosAtTime = m_pChr[ImpactTick].m_Pos;
			
			float velocity = length(m_pChr[ImpactTick].m_Vel + normalize(vec2(Lines[b].m_X0, Lines[b].m_Y0) - TargetPosAtTime) * GameClient()->m_aTuning[g_Config.m_ClDummy].m_ShotgunStrength);
			localResult.velocity = velocity;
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
			if(g_Config.m_ClAutoShotgunPriorityBounces == 1)
			{
				if(g_Config.m_ClAutoShotgunPrioritySpeed == 1)
				{
					if(!bestResult.found || (res.bounces < bestResult.bounces || (res.bounces == bestResult.bounces && res.velocity < bestResult.velocity)))
					{
						bestResult = res;
					}
				}
				else
				{
					if(!bestResult.found || (res.bounces < bestResult.bounces || (res.bounces == bestResult.bounces && res.velocity > bestResult.velocity)))
					{
						bestResult = res;
					}
				}
			}
			else if(g_Config.m_ClAutoShotgunPriorityBounces == 2)
			{
				if(g_Config.m_ClAutoShotgunPrioritySpeed == 1)
				{
					if(!bestResult.found || (res.bounces > bestResult.bounces || (res.bounces == bestResult.bounces && res.velocity < bestResult.velocity)))
					{
						bestResult = res;
					}
				}
				else
				{
					if(!bestResult.found || (res.bounces > bestResult.bounces || (res.bounces == bestResult.bounces && res.velocity > bestResult.velocity)))
					{
						bestResult = res;
					}
				}
			}
        }
	}
    
    return bestResult.found ? bestResult.direction : vec2(0,0);
}


void CControls::AutoShotgun()
{
    if(!g_Config.m_ClAutoShotgun || GameClient()->m_Snap.m_aCharacters[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Cur.m_Weapon != WEAPON_SHOTGUN)
        return;

    if(m_aInputData[g_Config.m_ClDummy].m_Fire&1 && CanFire())
    {
		vec2 FirePos = GetShotgunWallshotPos(vec2(0,0), 14.0f, 0.24f);
		if(FirePos != vec2(0,0))
		{
			GetTargetPos(NormalizeAim(FirePos), g_Config.m_ClAutoShotgunSilence);
		}
    }
}