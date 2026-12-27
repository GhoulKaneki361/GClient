//made by GhoulKaneki
//Rainbow by TClient

#include "gclient_rainbow.h"
#include <engine/shared/config.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>

void CRainbow::OnRender()
{
    if(!(g_Config.m_ClSpectatorListRainbow || g_Config.m_ClRenderFunctionListRainbow))
        return;

    m_Time += Client()->RenderFrameTime() * (15.0f / 100.0f);
	m_RainbowRGBA = color_cast<ColorRGBA>(ColorHSLA(std::fmod(m_Time, 1.0f), 1.0f, 0.5f));
}