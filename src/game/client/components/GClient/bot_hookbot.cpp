//created by GhoulKaneki

#include "../controls.h"

#include <engine/shared/config.h>
#include <game/client/gameclient.h>
#include <game/collision.h>


int CControls::PredictHook(vec2 startPos, vec2 headVector)
{
	const float PHYS_SIZE = 30.0f;
	
	const float LineLength = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
	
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
		
		//if(HookPlayer(oldPos, TargetPos, finishPos, PHYS_SIZE))
		//	return true;

		if(Hit > 0)
			return Hit;

		newPos.x = round_to_int(newPos.x);
		newPos.y = round_to_int(newPos.y);

		if(oldPos == newPos)
			break;

		exDirection.x = round_to_int(exDirection.x * 256.0f) / 256.0f;
		exDirection.y = round_to_int(exDirection.y * 256.0f) / 256.0f;
	} while(!DoBreak);
	return false;
}

bool CControls::PredictHookLine(vec2 startPos, vec2 TargetPos, vec2 headVector)
{
	static constexpr float PHYS_SIZE = 28.0f;
	static constexpr float FOR_HOOK_SIZE = PHYS_SIZE * 1.45f / 2.0f;
	
	float LineLength = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
	
	vec2 exDirection = normalize(headVector);
	vec2 finishPos = startPos + exDirection * (LineLength - FOR_HOOK_SIZE * 1.5f);

	vec2 oldPos = startPos + exDirection * (FOR_HOOK_SIZE * 1.5f);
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
		const int Hit = Collision()->IntersectLineTeleHook(oldPos, newPos, nullptr, &newPos, &TeleNr);
		
		if(HookPlayer(oldPos, TargetPos, newPos, FOR_HOOK_SIZE))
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
	static constexpr float PHYS_SIZE = 28.0f;
	
	float LineLength = GameClient()->m_aTuning[g_Config.m_ClDummy].GetWeaponDistance(Weapon);
	
	vec2 exDirection = normalize(headVector);
	//vec2 finishPos = startPos + exDirection * (LineLength - PHYS_SIZE * 0.75f);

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
		const int Hit = Collision()->IntersectLineTeleWeapon(oldPos, newPos, nullptr, &newPos, &TeleNr);
		
		if(HookPlayer(oldPos, TargetPos, newPos, PHYS_SIZE))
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
    vec2 hookpos = vec2(0, 0);

    int MaxRange = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
    const int nx = (int)startpredpos.x + MaxRange;
    const int ny = (int)startpredpos.y + MaxRange;
	
    const int ox = (int)startpredpos.x - MaxRange;
    const int oy = (int)startpredpos.y - MaxRange;
	
    const int index = Collision()->GetPureMapIndex(nx, ny);
	const int unsignedIndex = Collision()->GetPureMapIndex(ox, oy);

	vec2 EndMousePos = GameClient()->m_LocalCharacterPos + m_aMousePos[g_Config.m_ClDummy];
	Collision()->IntersectLineTeleHook(GameClient()->m_LocalCharacterPos, EndMousePos, nullptr, &EndMousePos);
	
    for(int i = unsignedIndex; i <= index; i++)
	{
        if(Collision()->GetTileIndex(i) != TILE_SOLID)
            continue;

        const vec2 tilepos = GameClient()->Collision()->GetPos(i);
        if(!InFov(g_Config.m_ClHookBotFov / 2, tilepos - startpredpos))
            continue;

        if(distance(startpredpos, tilepos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength)
            continue;

        if(Collision()->IntersectLineTeleHook(startpredpos, tilepos, nullptr, nullptr) != TILE_SOLID)
            continue;

        const float range = distance(EndMousePos, tilepos);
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

	const bool CanHook = m_aInputData[g_Config.m_ClDummy].m_Hook && !GameClient()->m_PredictedChar.m_HookState;
	if(CanHook)
	{
		const int PredictedHook = PredictHook(GameClient()->m_PredictedChar.m_Pos, m_aMousePos[g_Config.m_ClDummy]);
		if(PredictedHook != TILE_AIR && PredictedHook != TILE_NOHOOK)
			return;

		const vec2 HookPos = GetHookbleTile();
		if(HookPos != vec2(0, 0))
		{
			GetTargetPos(NormalizeAim(HookPos - GameClient()->m_PredictedChar.m_Pos));
		}
	}
}

