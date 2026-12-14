#include "../controls.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <math.h>

#include <game/collision.h>
#include <game/client/render.h>
#include <game/client/components/players.h>
#include <game/client/gameclient.h>
#include "bot_fent_bot.h"

#include <stdio.h>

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
