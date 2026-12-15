//made by GhoulKaneki

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include "game/client/components/controls.h"
#include <game/collision.h>
#include <game/client/render.h>
#include <game/client/components/players.h>
#include <game/client/gameclient.h>
#include "bot_emotespammer.h"

void CEmoteSpammer::OnUpdate()
{
    if(!g_Config.m_ClEmoteSpammer)
        return;

    if(Client()->GameTick(g_Config.m_ClDummy) % g_Config.m_ClEmoteSpammerSpeed == 0)
    {
        const int CurrentEmote = (g_Config.m_ClEmoteSpammerEmote == 0) ? (1 + std::rand() % 15) : g_Config.m_ClEmoteSpammerEmote;
        GameClient()->m_Emoticon.Emote(CurrentEmote, g_Config.m_ClEmoteSpammerDummy);
    }
}