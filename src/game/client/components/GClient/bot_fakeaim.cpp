#include "../controls.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <base/math.h>

#include <game/collision.h>
#include <game/client/render.h>
#include <game/client/components/players.h>
#include <game/client/gameclient.h>
#include "bot_fakeaim.h"

void CFakeAim::OnInit()
{
    m_Input = nullptr;
    m_Input = &GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];
}

void CFakeAim::DoFakeAim()
{
    if(!g_Config.m_ClFakeAim)
        return;

    for(int Dummy = 0; Dummy < NUM_DUMMIES; Dummy++)
    {
        if(!g_Config.m_ClFakeAimDummy && Dummy != g_Config.m_ClDummy)
            continue;

        m_Input = Dummy == g_Config.m_ClDummy ? &GameClient()->m_Controls.m_aInputData[Dummy] : &GameClient()->m_DummyInput;
        if(!m_Input)
            break;

        static int FakeX = m_Input->m_TargetX;
        static int FakeY = m_Input->m_TargetY;

        if(!GameClient()->m_Snap.m_SpecInfo.m_Active && ( !(m_Input->m_Fire&1) || !GameClient()->m_Controls.CanFire()) && (!(m_Input->m_Hook&1) || GameClient()->m_aClients[GameClient()->m_aLocalIds[Dummy]].m_Predicted.m_HookState == HOOK_RETRACTED || GameClient()->m_aClients[GameClient()->m_aLocalIds[Dummy]].m_Predicted.m_HookState == HOOK_GRABBED))
        {
            if(g_Config.m_ClFakeMode == 1) // Spin Bot
            {
                const float time = Client()->LocalTime() * g_Config.m_ClFakeAimSpeed;
                m_Input->m_TargetX = (int)(std::sin(time) * distance(GameClient()->m_PredictedChar.m_Pos, GameClient()->m_Controls.m_aTargetPos[Dummy]));
                m_Input->m_TargetY = (int)(std::cos(time) * distance(GameClient()->m_PredictedChar.m_Pos, GameClient()->m_Controls.m_aTargetPos[Dummy]));
            }
            else if(g_Config.m_ClFakeMode == 2) // Inverted
            {
                m_Input->m_TargetX = (int)(-m_Input->m_TargetX);
                m_Input->m_TargetY = (int)(-m_Input->m_TargetY);
            }
            else if(g_Config.m_ClFakeMode == 3) // Random
            {
                const float Max = GameClient()->m_Controls.GetMaxMouseDistance();
                const float Min = GameClient()->m_Controls.GetMinMouseDistance();

                const vec2 RandomDirection = random_direction();
                const float RandomFloat = random_float(Min, Max);
                
                const vec2 Random = RandomDirection * RandomFloat;

                m_Input->m_TargetX = (int)(Random.x);
                m_Input->m_TargetY = (int)(Random.y);
            }
            else if(g_Config.m_ClFakeMode == 4) // Robot
            {
                m_Input->m_TargetX = (int)FakeX;
                m_Input->m_TargetY = (int)FakeY;
            }
            else if(g_Config.m_ClFakeMode == 5) // Closest Player
            {
                int ID = -1;
                int LocalID = GameClient()->m_aLocalIds[Dummy];
                float Distance = 1337.0f * 1337.0f; // Thanks, AllTheHaxx
                auto *player = dynamic_cast<CCharacter *>(GameClient()->m_PredictedWorld.FindFirst(GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER));
                for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
                {
                    int i = player->GetId();
                    if(i == LocalID)
                        continue;

                    if(!GameClient()->m_aClients[i].m_Active)
                        continue;
                    
                    const vec2 TargetPos = player->GetPos();
                    
                    const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[LocalID];
                    const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
                    
                    const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
                    const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
                    
                    if(IsOneSolo || IsOneSpec)
                        continue;
                    
                    if(!GameClient()->m_Teams.SameTeam(LocalID, i))
                        continue;

                    //if(distance(TargetPos, GameClient()->m_aClients[LocalID].m_Predicted.m_Pos) > 1000.0f)
                    //    continue;

                    float dist = distance(TargetPos, GameClient()->m_aClients[LocalID].m_Predicted.m_Pos);
                    if(dist < Distance)
                    {
                        ID = i;
                        Distance = dist;
                    }
                }
                if(ID >= 0)
                {
                    vec2 ClosestPos = GameClient()->m_aClients[ID].m_Predicted.m_Pos;
                    m_Input->m_TargetX = (int)(ClosestPos.x - GameClient()->m_aClients[LocalID].m_Predicted.m_Pos.x);
                    m_Input->m_TargetY = (int)(ClosestPos.y - GameClient()->m_aClients[LocalID].m_Predicted.m_Pos.y);
                }
            }
            
            if(Dummy != g_Config.m_ClDummy)
                GameClient()->m_Controls.m_aInputData[!g_Config.m_ClDummy] = *m_Input;
            
        }
        else
        {
            FakeX = m_Input->m_TargetX;
            FakeY = m_Input->m_TargetY;
        }
    }
}