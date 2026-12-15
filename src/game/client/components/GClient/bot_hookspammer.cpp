//created by GhoulKaneki

#include <engine/shared/config.h>
#include <engine/keys.h>

#include "game/client/components/controls.h"
#include <game/client/gameclient.h>

void CControls::HookSpammer()
{
    if(!g_Config.m_ClHookSpammer)
        return;

    if(Input()->KeyIsPressed(KEY_MOUSE_2))
    {
        const int HookState = GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_HookState;
		if(HookState == HOOK_GRABBED || HookState == HOOK_RETRACTED)
        {
			m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
        }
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