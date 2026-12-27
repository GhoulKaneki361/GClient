#include "../controls.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <base/math.h>

#include <game/collision.h>
#include <game/client/render.h>
#include <game/client/components/players.h>
#include <game/client/gameclient.h>
#include "bot_fent_bot.h"

#include <queue>
#include <vector>
#include <stack>

void CFentBot::OnInit()
{
    m_Searhing = false;
    m_GameWorld = CGameWorld();
}

void CFentBot::StartSearchWay()
{
    GameClient()->m_Pathfinder.astar_pathfinder();
    m_Ways = GameClient()->m_Pathfinder.GetTunnel();
;
    m_GameWorld.CopyWorld(&GameClient()->m_PredictedWorld);
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        if(i == GameClient()->m_Snap.m_LocalClientId)
            continue;

        CCharacter *pChr = m_GameWorld.GetCharacterById(i);
        if(pChr)
        {
            m_GameWorld.RemoveCharacter(pChr);
            m_GameWorld.RemoveEntity(pChr);
        }
    }

    m_FentCharacter = GetFentCharacter();
}

CCharacter *CFentBot::GetFentCharacter()
{
    return m_GameWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
}

CNetObj_PlayerInput CFentBot::GetRandomInput()
{
    CNetObj_PlayerInput m_Input;
    m_Input.m_Direction = GameClient()->RandomNumber(-1, 1);
    m_Input.m_Hook = GameClient()->RandomNumber(0, 1);
    m_Input.m_Jump = GameClient()->RandomNumber(0, 1);
    m_Input.m_WantedWeapon = WEAPON_GUN + 1;

    const float Max = GameClient()->m_Controls.GetMaxMouseDistance();
    const float Min = GameClient()->m_Controls.GetMinMouseDistance();
    const int Mid = Min + Max;

    const vec2 RandomDirection = random_direction();
    const vec2 Random = RandomDirection * (rand() % Mid);

    m_Input.m_TargetX = (int)(Random.x);
    m_Input.m_TargetY = (int)(Random.y);
    return m_Input;

}

void CFentBot::DoWay()
{
    for(int j = 0; j < 5; j++)
    {
        std::vector<CCharacterCore> m_Core(50);
        for(int i = 0; i < m_Core.size(); i++)
        {
            CNetObj_PlayerInput m_RandomInput = GetRandomInput();
            m_FentCharacter = GetFentCharacter();
            
            m_FentCharacter->OnDirectInput(&m_RandomInput);
            m_GameWorld.m_GameTick++;
            m_FentCharacter->OnPredictedInput(&m_RandomInput);
            m_GameWorld.Tick();

            m_FentCharacter = GetFentCharacter();

            m_Core[i] = m_FentCharacter->GetCore();
        }

        for(CCharacterCore &Core : m_Core)
        {
            if(distance)
        }

    }
    
}

void CFentBot::OnUpdate()
{
	if(GameClient()->m_Pathfinder.PathEmpty())
		return;

	float x = 

	if(Input()->KeyIsPressed(KEY_D))
		x += 5;
	if(Input()->KeyIsPressed(KEY_A))
		x -= 5;
	if(Input()->KeyIsPressed(KEY_W))
		y -= 5;
	if(Input()->KeyIsPressed(KEY_S))
		y += 5;

	vec2 TargetPos = vec2(x, y);
	Collision()->IntersectFreeze(local_position, vec2(x, y), nullptr, &TargetPos);

	m_FlybotPos = vec2(x, y);

	x = TargetPos.x;
	y = TargetPos.y;

	vec2 nonpredpos = GameClient()->m_PredictedChar.m_Pos;
	vec2 hookpos = vec2(0, 0);

	int range = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
	const int nx = (int)nonpredpos.x + range;
	const int ny = (int)nonpredpos.y + range;

	const int ox = (int)nonpredpos.x - range;
	const int oy = (int)nonpredpos.y - range;

	vec2 Hookcol;

	const int index = GameClient()->Collision()->GetPureMapIndex(nx, ny);
	const int unsignedIndex = GameClient()->Collision()->GetPureMapIndex(ox, oy);

	for(int i = unsignedIndex; i <= index; i++)
	{
		if(Collision()->GetTileIndex(i) != TILE_SOLID)
			continue;
		const vec2 tilepos = GameClient()->Collision()->GetPos(i);
		if(tilepos.y > local_position.y)
			continue;
		if(distance(local_position, tilepos) > range)
			continue;
		float a = angle(tilepos - local_position);
		float degrees = 90 + a * 180 / pi;
		if(degrees > 45 && degrees < 315)
			continue;
		if(GameClient()->Collision()->IntersectLineTeleHook(local_position, tilepos, nullptr, nullptr) != TILE_SOLID)
			continue;
		if(GameClient()->IntersectCharacter(local_position, tilepos, Hookcol, local_id) != -1)
			continue;
		range = distance(local_position, tilepos);

		hookpos = tilepos;
	}

	if(hookpos == vec2(0, 0))
	{
		m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
		return;
	}

	if(local_position.x + local_velocity.x - x > 1)
		m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
	else if(x - local_position.x + local_velocity.x > 1)
		m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

	float Priority = abs(local_position.y - y) / (0.5f * 13.37f);
	if(Priority < 1.0f)
		Priority = 1.0f;

	float vmod = 0.0f;

	if(y < local_position.y)
		vmod = -0.55f * Priority;
	else if(y > local_position.y)
		vmod = 0.55f * Priority;
	else
		vmod = 0.0f;

	if(local_velocity.y > vmod && GameClient()->m_aClients[local_id].m_Predicted.HookedPlayer() == -1)
	{
		m_aInputData[g_Config.m_ClDummy].m_TargetX = hookpos.x - local_position.x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = hookpos.y - local_position.y;
		m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
	}
	else
		m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
}
