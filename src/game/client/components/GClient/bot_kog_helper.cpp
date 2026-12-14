//created by GhoulKaneki

#include "../controls.h"

#include <engine/shared/config.h>
#include <game/client/gameclient.h>
#include <game/collision.h>

int CControls::GetFreezeID()
{
    int ID = -1;
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        if(i == GameClient()->m_aLocalIds[g_Config.m_ClDummy])
            continue;
        if(!GameClient()->m_aClients[i].m_Active)
            continue;
        if(distance(GameClient()->m_aClients[i].m_Predicted.m_Pos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) > 48)
            continue;

        CCharacterCore *pCharacter = &GameClient()->m_aClients[i].m_Predicted;

        if(pCharacter->m_FreezeEnd <= 0 || pCharacter->m_IsInFreeze)
            continue;

        ID = i;

    }
    return ID;
}

int CControls::GetHelpID()
{
    int ID = -1;
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        if(i == GameClient()->m_aLocalIds[g_Config.m_ClDummy])
            continue;
        if(!GameClient()->m_aClients[i].m_Active)
            continue;
        if(distance(GameClient()->m_aClients[i].m_Predicted.m_Pos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) > g_Config.m_ClKogUseMessageDistance)
            continue;

        CCharacterCore *pCharacter = &GameClient()->m_aClients[i].m_Predicted;

        if(pCharacter->m_FreezeEnd > 0)
            continue;

        ID = i;

    }
    return ID;
}

void CControls::MainKog()
{

    static bool WasFrozen = false;

    if(g_Config.m_ClKogAutoSave)
    {
        int TargetID = GetFreezeID();
        if(TargetID != -1)
        {
            if(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon == WEAPON_HAMMER && !m_aInputData[g_Config.m_ClDummy].m_Hook)
            {
                vec2 TargetPos = GameClient()->m_aClients[TargetID].m_Predicted.m_Pos - GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos;
                m_aInputData[g_Config.m_ClDummy].m_TargetX = TargetPos.x;
                m_aInputData[g_Config.m_ClDummy].m_TargetY = TargetPos.x;
                m_aInputData[g_Config.m_ClDummy].m_Fire += 2;
            }
        }


    }
    if(g_Config.m_ClKogUseMessage)
    { 
        CCharacterCore *pCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted;
        
        bool CurretlyInFreeze = pCharacter->m_IsInFreeze && pCharacter->m_FreezeEnd > 0;

        if(CurretlyInFreeze && !WasFrozen)
        {
            int TargetID = GetHelpID();
            if(TargetID != -1)
            {
                char aBuf[128];
                str_format(aBuf, sizeof(aBuf), "%s: %s", GameClient()->m_aClients[TargetID].m_aName, g_Config.m_ClMessageForHelp);
                GameClient()->m_Chat.SendChat(0, aBuf);

            }
            WasFrozen = true;
        }
        else if(!CurretlyInFreeze)
        {
            WasFrozen = false;
        }
    }
    
}