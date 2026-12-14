//created by GhoulKaneki

#include "../controls.h"

#include <math.h>

#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <engine/keys.h>

#define local_position GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_Pos
#define local_velocity GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_Vel

void CControls::HookSpammer()
{
    if(!g_Config.m_ClHookSpammer)
        return;

    if(Input()->KeyIsPressed(KEY_MOUSE_2))
    {
		if(GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_HookState == HOOK_GRABBED || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_HookState == HOOK_RETRACTED)
			m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
		else
        {

            if(g_Config.m_ClFakeAim)
            {
                m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
                m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;
            }

			m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
        }
    }
}