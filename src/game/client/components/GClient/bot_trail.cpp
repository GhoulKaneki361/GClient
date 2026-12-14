//made by GhoulKaneki

#include <game/client/gameclient.h>
#include <game/client/prediction/entities/character.h>

#include "bot_trail.h"

void CTeeTrails::OnRender()
{
    if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

    if(!g_Config.m_ClRenderEffectTrail)
        return;

    const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClRenderColorTrain));
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        vec2 Pos = vec2(0, 0);
        if(GameClient()->m_TasRecorder.IsInWorld())
        {
            if(!GameClient()->m_TasRecorder.m_PlayersRenderData[i].m_Active)
                continue;
            Pos = GameClient()->m_TasRecorder.GetIntraPos(i);
        }
        else
        {
            Pos = GameClient()->m_aClients[i].m_RenderPos;
        }

        switch(g_Config.m_ClRenderCurrentTrail)
        {
            case 1:
            {
                GameClient()->m_Effects.SmokeTrail(Pos, vec2(0.0f, 0.0f), 1.0f);
                break;
            }
        }

    }

}