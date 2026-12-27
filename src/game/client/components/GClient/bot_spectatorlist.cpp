// made by GhoulKaneki

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <game/client/render.h>
#include "bot_spectatorlist.h" 

void CSpectatorList::OnRender()
{
    if(!g_Config.m_ClDrawSpectatorList || GameClient()->m_TasRecorder.IsInWorld())
        return;

	float m_Width = 300.0f * Graphics()->ScreenAspect();
	float m_Height = 300.0f;
	Graphics()->MapScreenToSize(m_Width, m_Height);

    m_SpecCharacters.clear();
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        const CGameClient::CClientData *Data = &GameClient()->m_aClients[i];
	    const CNetObj_PlayerInfo *Info = GameClient()->m_Snap.m_apPlayerInfos[i];
        if((!Data || !Info) || !Data->m_Active)
            continue;

        if(Data->ClientId() == GameClient()->m_aLocalIds[0] || Data->ClientId() == GameClient()->m_aLocalIds[1])
		    continue;

        if((Client()->IsSixup() && Client()->m_TranslationContext.m_aClients[i].m_PlayerFlags7 & protocol7::PLAYERFLAG_WATCHING) || ((Data->m_Paused || Data->m_Spec) || Info->m_Team == TEAM_SPECTATORS))
            m_SpecCharacters.push_back(SpecCharacter(i, Data->m_Active, Data->m_aName));
    }

    if(m_SpecCharacters.empty())
        m_SpecCharacters.push_back(SpecCharacter(-1, false, "Nobody Spectate")); // Add empty player if nobody specatate

    std::sort(m_SpecCharacters.begin(), m_SpecCharacters.end(), 
        [&](const SpecCharacter &a, const SpecCharacter &b){
            return TextRender()->TextWidth(6.0f, a.Name.c_str()) < TextRender()->TextWidth(6.0f, b.Name.c_str());
        }
    );

    float RectStartX = 0.0f;
    float RectStartY = 60.0f;

    float StartX = 0.5f;
    float StartY = RectStartY + 0.5f;

    if(GameClient()->m_Voting.IsVoting())
    {
		RectStartY += 40.0f; // 40, because 38 is height of voting (we need some space with up and down)
        StartY += 40.0f;
    }

    if(GameClient()->m_TasRecorder.IsPlaying() || GameClient()->m_TasRecorder.IsRecording())
    {
        RectStartY += 30.0f; // 30, because 28 is height of tas hud (we need some space with up and down)
        StartY += 30.0f;
    }

    constexpr float Fontsize = 6.0f;
    const float RectHeight = (m_SpecCharacters.size() * Fontsize + 1.0f) + m_SpecCharacters.size();
    const float RectWidth = TextRender()->TextWidth(Fontsize, m_SpecCharacters.back().Name.c_str()) + 1.0f;

    const ColorRGBA RainbowColor = GameClient()->m_Rainbow.RainbowColor();
    const ColorRGBA ConfigColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClSpectatorListColor));
    const ColorRGBA Color = g_Config.m_ClSpectatorListRainbow ? RainbowColor : ConfigColor;
    
    Graphics()->DrawRect(RectStartX, RectStartY, RectWidth, RectHeight, ColorRGBA(0.0f, 0.0f, 0.0f, 0.4f), IGraphics::CORNER_R, 3.0f);

    for(const auto &Char : m_SpecCharacters)
    {
        TextRender()->TextColor(Color);
        TextRender()->Text(StartX, StartY, Fontsize, Char.Name.c_str());
	    TextRender()->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));

        StartY += Fontsize + 1.0f;
    }
}