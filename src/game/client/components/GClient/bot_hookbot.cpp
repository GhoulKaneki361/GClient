//created by GhoulKaneki

#include "../controls.h"

#include <engine/shared/config.h>
#include <game/client/gameclient.h>
#include <game/collision.h>


int CControls::PredictHook(vec2 startPos, vec2 headVector)
{
	const float PHYS_SIZE = 28.f;
	
	vec2 exDirection = normalize(headVector);
	vec2 finishPos = startPos + exDirection * (GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength - PHYS_SIZE * 1.5f);

	vec2 oldPos = startPos + exDirection * PHYS_SIZE * 1.5f;
	vec2 newPos = oldPos;

	bool DoBreak = false;

	do
	{
		oldPos = newPos;
		newPos = oldPos + exDirection * GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookFireSpeed;

		if(distance(startPos, newPos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength)
		{
			newPos = startPos + normalize(newPos - startPos) * GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
			DoBreak = true;
		}

		int TeleNr = 0;
		const int Hit = Collision()->IntersectLineTeleHook(oldPos, newPos, &finishPos, nullptr, &TeleNr);

		int intersect = GameClient()->IntersectCharacter(oldPos, newPos, finishPos, GameClient()->m_aLocalIds[g_Config.m_ClDummy]); 

		if(intersect >= 0)
			return 5;

		if(Hit > 0)
			return Hit;

		newPos.x = round_to_int(newPos.x);
		newPos.y = round_to_int(newPos.y);

		if(oldPos == newPos)
			break;

		exDirection.x = round_to_int(exDirection.x * 256.0f) / 256.0f;
		exDirection.y = round_to_int(exDirection.y * 256.0f) / 256.0f;
	} while(!DoBreak);
	return 0;
}

bool CControls::PredictHookLine(vec2 startPos, vec2 TargetPos, vec2 headVector)
{
	const float PHYS_SIZE = 30.0f;
	
	float LineLength = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
	
	vec2 exDirection = normalize(headVector);
	vec2 finishPos = startPos + exDirection * (LineLength - PHYS_SIZE * 1.5f);

	vec2 oldPos = startPos + exDirection * PHYS_SIZE * 1.5f;
	vec2 newPos = oldPos;

	bool DoBreak = false;

	do
	{
		oldPos = newPos;
		newPos = oldPos + exDirection * GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookFireSpeed;

		if(distance(startPos, newPos) > LineLength)
		{
			newPos = startPos + normalize(newPos - startPos) * LineLength;
			DoBreak = true;
		}

		int TeleNr = 0;
		const int Hit = Collision()->IntersectLineTeleHook(oldPos, newPos, &finishPos, nullptr, &TeleNr);
		
		if(HookPlayer(oldPos, TargetPos, finishPos, PHYS_SIZE))
			return true;

		if(Hit > 0 || TeleNr > 0)
			break;

		newPos.x = round_to_int(newPos.x);
		newPos.y = round_to_int(newPos.y);

		if(oldPos == newPos)
			break;

		exDirection.x = round_to_int(exDirection.x * 256.0f) / 256.0f;
		exDirection.y = round_to_int(exDirection.y * 256.0f) / 256.0f;
	} while(!DoBreak);
	return false;
}

bool CControls::PredictWeaponLine(vec2 startPos, vec2 TargetPos, vec2 headVector, int Weapon)
{
	const float PHYS_SIZE = 28.0f;
	
	float LineLength = GameClient()->m_aTuning[g_Config.m_ClDummy].GetWeaponDistance(Weapon);
	
	vec2 exDirection = normalize(headVector);
	vec2 finishPos = startPos + exDirection * (LineLength - PHYS_SIZE * 0.75f);

	vec2 oldPos = startPos + exDirection * PHYS_SIZE * 0.75f;
	vec2 newPos = oldPos;

	bool DoBreak = false;
	do
	{
		oldPos = newPos;
		newPos = oldPos + exDirection * LineLength;

		if(distance(startPos, newPos) > LineLength)
		{
			newPos = startPos + normalize(newPos - startPos) * LineLength;
			DoBreak = true;
		}

		int TeleNr = 0;
		const int Hit = Collision()->IntersectLineTeleWeapon(oldPos, newPos, &finishPos, nullptr, &TeleNr);
		
		if(HookPlayer(oldPos, TargetPos, finishPos, PHYS_SIZE))
			return true;

		if(Hit > 0 || TeleNr > 0)
			break;

		newPos.x = round_to_int(newPos.x);
		newPos.y = round_to_int(newPos.y);

		if(oldPos == newPos)
			break;

		exDirection.x = round_to_int(exDirection.x * 256.0f) / 256.0f;
		exDirection.y = round_to_int(exDirection.y * 256.0f) / 256.0f;
	} while(!DoBreak);
	return false;
}

bool CControls::HookPlayer(vec2 StartPos, vec2 TargetPos, vec2 &newPos, float TeeSize)
{
	vec2 closestPoint;
	if(closest_point_on_line(StartPos, newPos, TargetPos, closestPoint))
	{
		if(distance(TargetPos, closestPoint) < TeeSize)
		{
			newPos = closestPoint;
			return true;
		}
	}
	return false;	
}

vec2 CControls::GetHookbleTile()
{
	const vec2 startpredpos = GameClient()->m_PredictedChar.m_Pos;
    vec2 nonpredpos = GameClient()->m_PredictedChar.m_Pos;
    vec2 hookpos = vec2(0, 0);

    int MaxRange = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
    int nx = (int)nonpredpos.x + MaxRange;
    int ny = (int)nonpredpos.y + MaxRange;
	
    int ox = (int)nonpredpos.x - MaxRange;
    int oy = (int)nonpredpos.y - MaxRange;
	
    int index = Collision()->GetPureMapIndex(nx, ny);
	int unsignedIndex = Collision()->GetPureMapIndex(ox, oy);
	
    for(int i = unsignedIndex; i <= index; i++)
	{
        if(Collision()->GetTileIndex(i) != TILE_SOLID)
            continue;

        vec2 tilepos = GameClient()->Collision()->GetPos(i);
		nonpredpos = startpredpos + normalize(tilepos - nonpredpos);

        if(!InFov(g_Config.m_ClHookBotFov / 2, tilepos - nonpredpos))
            continue;

        if(distance(nonpredpos, tilepos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength)
            continue;

        if(Collision()->IntersectLineTeleHook(nonpredpos, tilepos, nullptr, nullptr) != TILE_SOLID)
            continue;

        float range = distance(nonpredpos + m_aMousePos[g_Config.m_ClDummy], tilepos);
		
		if(range < MaxRange)
		{
			MaxRange = range;
			hookpos = tilepos;
		}
    }
    return hookpos;
}

void CControls::HookbleHookTile()
{
    if(!g_Config.m_ClHookBot)
        return;

    if(m_aInputData[g_Config.m_ClDummy].m_Hook&1 && GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_HookState != 5 && GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_HookState != -1)
    {
        vec2 HookPos = GetHookbleTile();
		int predHook = PredictHook(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos, m_aMousePos[g_Config.m_ClDummy]);
		
        if(HookPos != vec2(0,0) && (predHook == 0 || predHook == TILE_NOHOOK))
        {
            GetTargetPos(NormalizeAim(HookPos-GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos), true);
        }
    }
}

