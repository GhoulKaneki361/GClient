//Created By GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

void CControls::DummyAutoFly()
{
    if(!g_Config.m_ClAutoFlyDummy || !Client()->DummyConnected())
    {
        m_StartSpecPos = GameClient()->m_PredictedChar.m_Pos;
        return;
    }

    float TargetX = m_aTargetPos[g_Config.m_ClDummy].x;
    float TargetY = m_aTargetPos[g_Config.m_ClDummy].y;

    CNetObj_PlayerInput *m_MainInput = &m_aInputData[g_Config.m_ClDummy];
    CNetObj_PlayerInput *m_DummyInput = &GameClient()->m_DummyInput;

    CCharacterCore m_MainCore = GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted;
    CCharacterCore m_DummyCore = GameClient()->m_aClients[GameClient()->m_aLocalIds[!g_Config.m_ClDummy]].m_Predicted;

    if(std::abs(m_MainCore.m_Pos.x - m_DummyCore.m_Pos.x) > 3)
    {
        if(m_MainCore.m_Pos.x < m_DummyCore.m_Pos.x)
            m_MainInput->m_Direction = 1;
        else if(m_MainCore.m_Pos.x > m_DummyCore.m_Pos.x)
            m_MainInput->m_Direction = -1;

        if(m_MainCore.m_Pos.x < m_DummyCore.m_Pos.x)
            m_DummyInput->m_Direction = -1;
        else if(m_MainCore.m_Pos.x > m_DummyCore.m_Pos.x)
            m_DummyInput->m_Direction = 1;
    }
    else
    {
        if(m_MainCore.m_Pos.x < TargetX)
            m_MainInput->m_Direction = 1;
        else if(m_MainCore.m_Pos.x > TargetX)
            m_MainInput->m_Direction = -1;

        if(TargetX < m_DummyCore.m_Pos.x)
            m_DummyInput->m_Direction = -1;
        else if(TargetX > m_DummyCore.m_Pos.x)
            m_DummyInput->m_Direction = 1;
    }

    if(distance(m_MainCore.m_Pos, m_DummyCore.m_Pos) <= 64.0f && m_MainCore.m_Pos.y > TargetY)
    {
        const vec2 m_AimForMain = m_DummyCore.m_Pos - m_MainCore.m_Pos;
        const vec2 m_AimForDummy = m_MainCore.m_Pos - m_DummyCore.m_Pos;

        m_MainInput->m_TargetX = (int)m_AimForMain.x;
        m_MainInput->m_TargetY = (int)m_AimForMain.y;
        m_MainInput->m_Fire += 2;

        m_DummyInput->m_TargetX = (int)m_AimForDummy.x;
        m_DummyInput->m_TargetY = (int)m_AimForDummy.y;
        m_DummyInput->m_Fire += 2;

    }

    //int m_WhoUp = m_MainCore.m_Pos.y < m_DummyCore.m_Pos.y ? g_Config.m_ClDummy : !g_Config.m_ClDummy;

    if(m_MainCore.m_HookState == HOOK_IDLE)    
    {
        const vec2 m_AimForMain = m_DummyCore.m_Pos - m_MainCore.m_Pos;
        m_MainInput->m_TargetX = (int)m_AimForMain.x;
        m_MainInput->m_TargetY = (int)m_AimForMain.y;
        m_MainInput->m_Hook = 1;
    }
    else if(m_MainCore.m_HookState == HOOK_RETRACTED)
    {
        m_MainInput->m_Hook = 0;
    }


    m_aInputData[g_Config.m_ClDummy] = *m_MainInput;
    m_aInputData[!g_Config.m_ClDummy] = *m_DummyInput;

}