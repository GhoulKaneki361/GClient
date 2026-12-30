//Made by GhoulKaneki
#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/input.h>
#include <fstream>
#include <filesystem>
#include <game/client/components/items.h>

#include <game/client/projectile_data.h>
#include <game/client/laser_data.h>
#include <game/client/animstate.h>
#include <generated/protocol.h>
#include <generated/client_data.h>
#include <generated/client_data7.h>

#include "bot_tas_render_spawn.h"
#include <engine/shared/linereader.h>
#include <base/log.h>

#include <game/client/prediction/gameworld.h>
#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/entities/laser.h>
#include <game/client/prediction/entities/door.h>
#include <game/client/prediction/entities/plasma.h>
#include <game/client/prediction/entities/dragger.h>
#include <game/client/prediction/entities/projectile.h>
#include <game/client/prediction/entities/pickup.h>
#include <game/gamecore.h>

void CTasRecorderSpawnRender::OnInit()
{
    //m_RenderPos[0] = vec2(0.0f, 0.0f);
    //m_RenderPos[1] = vec2(0.0f, 0.0f);

    //m_DummyRenderPos[0] = vec2(0.0f, 0.0f);
    //m_DummyRenderPos[1] = vec2(0.0f, 0.0f);
}

void CTasRecorderSpawnRender::RefreshCharacters()
{
	if(g_Config.m_ClTasDrawStartPos && str_length(g_Config.m_ClTasCurrentFile) > 0)
	{
		std::vector<CTasInput> m_StandPositions;

        char Filename[128];
		const std::string FilePath = "GClient/TAS Records/" + std::string{g_Config.m_ClTasCurrentFile};
	    Storage()->GetCompletePath(IStorage::TYPE_SAVE, FilePath.c_str(), Filename, sizeof(Filename));

        std::ifstream file(Filename, std::ios::binary);
        if(!file.is_open())
        {
            log_info("TAS Render", "Cant open current tas file");
            return;
        }

        std::vector<CTasInput> m_InputArray;

        CTasInput input;
        while(file.read(reinterpret_cast<char*>(&input), sizeof(CTasInput)))
        {
            m_InputArray.push_back(input);
        }

        if(file.eof())
        {
            if(m_InputArray.size() >= 2)
            {
                m_StandPositions.clear();

                m_RenderPos.clear();
                m_DummyRenderPos.clear();

                m_StandPositions.push_back(m_InputArray[0]);
                m_StandPositions.push_back(m_InputArray.back());

                for(int i = 0; i < NUM_DUMMIES; i++)
                {
                    m_RenderPos.push_back(m_StandPositions[i]);
                    if(m_StandPositions[0].m_DummyFrame.m_Pos != vec2(0, 0))
                        m_DummyRenderPos.push_back(m_StandPositions[i]);
                }

            }

        }
        else if(file.fail())
        {
            m_InputArray.clear();
        }

        file.close();

    }

}

void CTasRecorderSpawnRender::RefreshCharacters(std::vector<CTasInput> *Input)
{
	if(g_Config.m_ClTasDrawStartPos)
	{
		std::vector<CTasInput> m_StandPositions;
        std::vector<CTasInput> m_InputArray = *Input;

        if(m_InputArray.size() >= 2)
        {
            m_StandPositions.clear();

            m_RenderPos.clear();
            m_DummyRenderPos.clear();

            m_StandPositions.push_back(m_InputArray[0]);
            m_StandPositions.push_back(m_InputArray.back());

            for(int i = 0; i < NUM_DUMMIES; i++)
            {
                m_RenderPos.push_back(m_StandPositions[i]);
                if(m_StandPositions[0].m_DummyFrame.m_Pos != vec2(0, 0))
                    m_DummyRenderPos.push_back(m_StandPositions[i]);
            }
        }
    }
}

void CTasRecorderSpawnRender::ClearCharacers()
{
    m_RenderPos.clear();
    m_DummyRenderPos.clear();
}

void CTasRecorderSpawnRender::OnUpdate()
{
    return;
}

void CTasRecorderSpawnRender::RenderPickupRadius()
{
    if(!GameClient()->m_TasRecorder.IsInWorld())
        return;

    //const float m_Width = 300.0f * Graphics()->ScreenAspect();
    //const float m_Height = 300.0f;

    CScreenRect ScreenRect = Graphics()->GetScreen();
    ScreenRect.Expand(100.0f);

	CGameWorld::CEntityIterator Iter(GameClient()->m_TasRecorder.m_TasWorld.get(), GameClient()->m_PredictedWorld.ENTTYPE_PICKUP);
    for(Iter; CPickup *pProj = dynamic_cast<CPickup *>(Iter.Next());)
	{
	    const vec2 Pos = pProj->GetPos();
	    if(!ScreenRect.Inside(Pos))
		    return;

        GameClient()->m_Controls.DrawCircle(Pos, (pProj->m_ProximityRadius + 6.0f) * 2.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));
    }
}

void CTasRecorderSpawnRender::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

    //RenderPickupRadius();

	if(!g_Config.m_ClTasDrawStartPos)
		return;

    for(int i = 0; i < NUM_DUMMIES; i++)
    {
        if(m_RenderPos.size() >= 2 && m_RenderPos[i].m_Frame.m_Pos != vec2(0, 0))
        {
            RenderTools()->RenderTee(CAnimState::GetIdle(), &GameClient()->m_aClients[GameClient()->m_aLocalIds[0]].m_RenderInfo, EMOTE_NORMAL, vec2(1, 0.1f), m_RenderPos[i].m_Frame.m_Pos, 1.0f);
            if(i == 0) { GameClient()->m_Controls.DrawBox(m_RenderPos[i].m_Frame.m_Pos, 14.0f, m_RenderPos[i].m_Frame.m_WeekStrong == 2 ? ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f) : ColorRGBA(0.0f, 1.0f, 0.0f, 1.0f)); }
        }

        if(m_DummyRenderPos.size() >= 2 && Client()->DummyConnected() && m_DummyRenderPos[i].m_DummyFrame.m_Pos != vec2(0, 0))
        {
            RenderTools()->RenderTee(CAnimState::GetIdle(), &GameClient()->m_aClients[GameClient()->m_aLocalIds[1]].m_RenderInfo, EMOTE_NORMAL, vec2(1, 0.1f), m_DummyRenderPos[i].m_DummyFrame.m_Pos, 1.0f);
            if(i == 0) { GameClient()->m_Controls.DrawBox(m_DummyRenderPos[i].m_DummyFrame.m_Pos, 14.0f, m_DummyRenderPos[i].m_DummyFrame.m_WeekStrong == 2 ? ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f) : ColorRGBA(0.0f, 1.0f, 0.0f, 1.0f)); }
        }
    }
}