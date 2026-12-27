//made by GhoulKaneki

#include <game/client/gameclient.h>
#include <game/client/prediction/entities/character.h>
#include <generated/client_data.h>

#include "bot_trail.h"

void CTeeTrails::OnRender()
{
    if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

    if(!g_Config.m_ClRenderEffectTrail)
        return;

    const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClRenderColorTrain));
    const float Alpha = 100.0f / 100.0f;

    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        if(!GameClient()->m_aClients[i].m_Active || !GameClient()->m_Snap.m_aCharacters[i].m_Active)
            continue;

        if(!g_Config.m_ClRenderCurrentTrailOnOthers && i != GameClient()->m_Snap.m_LocalClientId)
            continue;

        const vec2 Pos = GameClient()->m_aClients[i].m_RenderPos;
        const vec2 Vel = GameClient()->m_aClients[i].m_Predicted.m_Vel;

        switch(g_Config.m_ClRenderCurrentTrail)
        {
            case 0: // Smoke Trail
            {
                if(!GameClient()->m_Effects.Add50hz())
                    break;

                CParticle p;
                p.SetDefault();
                p.m_Spr = SPRITE_PART_SMOKE;
                p.m_Pos = Pos;
                p.m_Vel = Vel + random_direction() * 50.0f;
                p.m_LifeSpan = random_float(0.5f, 1.0f);
                p.m_StartSize = random_float(12.0f, 20.0f);
                p.m_EndSize = 0.0f;
                p.m_Friction = 0.7f;
                p.m_Gravity = random_float(-500.0f);
                p.m_Color = Color;
                p.m_Color.a = Alpha;
                p.m_StartAlpha = Alpha;
                GameClient()->m_Particles.Add(CParticles::GROUP_PROJECTILE_TRAIL, &p, 0.0f);
                break;
            }
            case 1: // Dot Trail
            {
                if(!GameClient()->m_Effects.Add100hz())
                    break;

                CParticle p;
                p.SetDefault();
                p.m_Spr = SPRITE_PART_BALL;
                p.m_Pos = Pos;
                p.m_LifeSpan = random_float(0.25f, 0.5f);
                p.m_StartSize = 8.0f;
                p.m_EndSize = 0.0f;
                p.m_Friction = 0.7f;
                p.m_Color = Color;
                p.m_Color.a *= Alpha;
                p.m_StartAlpha = Alpha;
                GameClient()->m_Particles.Add(CParticles::GROUP_PROJECTILE_TRAIL, &p, 0.0f);
                break;
            }
            case 2: // Ninja Trail
            {
                if(!GameClient()->m_Effects.Add50hz())
                    break;

                CParticle p;
                p.SetDefault();
                p.m_Spr = SPRITE_PART_SLICE;
                p.m_Pos = Pos + vec2(random_float(-0.5f, 0.5f), random_float(-0.5f, 0.5f)) * vec2(32.0f, 12.0f);
                p.m_Vel = vec2(0.0f, 0.0f);
                p.m_LifeSpan = 0.5f;
                p.m_StartSize = 16.0f;
                p.m_EndSize = 0.0f;
                p.m_Rot = random_angle();
                p.m_Rotspeed = pi * 2.0f;
                p.m_Gravity = 500.0f;
                p.m_Friction = 0.9f;
                p.m_FlowAffected = 0.0f;
                p.m_Color = Color;
                p.m_Color.a = Alpha;
                p.m_StartAlpha = Alpha;
                GameClient()->m_Particles.Add(CParticles::GROUP_PROJECTILE_TRAIL, &p);
                break;
            }
        }

    }

}