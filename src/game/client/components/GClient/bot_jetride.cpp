#include "../controls.h"

#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

//variables
#define local_id GameClient()->m_Snap.m_LocalClientId
#define local_position GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_Pos
#define local_velocity GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_Vel

void CControls::JetRide(){

    static float y = 0;
    static float x = 0;
    static bool has_fired = false;

    if(!g_Config.m_ClJetRide || !GameClient()->m_PredictedChar.m_Jetpack || GameClient()->m_PredictedChar.m_ActiveWeapon != WEAPON_GUN) {
        y = local_position.y;
        x = local_position.x;
        if(has_fired){
            m_aInputData[g_Config.m_ClDummy].m_Fire = 0;
            has_fired = false;
        }
        return;
    }

    has_fired = true;

    if(Input()->KeyIsPressed(KEY_D))
        x += 5;
    if(Input()->KeyIsPressed(KEY_A))
        x -= 5;
    if(Input()->KeyIsPressed(KEY_W))
        y -= 5;
    if(Input()->KeyIsPressed(KEY_S))
        y += 5;

    vec2 TargetPos = vec2(x, y);
    Collision()->IntersectFreeze(local_position, vec2(x, y), nullptr, &TargetPos);

    m_JetRidePos = vec2(x, y);

    x = TargetPos.x;
    y = TargetPos.y;

    vec2 nonpredpos = local_position + local_velocity;

    if((int)(std::abs(nonpredpos.x - x)) <= 3)
        m_aInputData[g_Config.m_ClDummy].m_Direction = 0;

    else if(nonpredpos.x - x > 1)
        m_aInputData[g_Config.m_ClDummy].m_Direction = -1;

    else if(x - nonpredpos.x > 1)
        m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

    float Priority = abs(nonpredpos.y - y)/(0.5f*13.37f);
    if(Priority < 1.0f)
        Priority = 1.0f;

    float vmod = 0.0f;

    if(y < nonpredpos.y)
        vmod = -0.55f*Priority;
    else if(y > nonpredpos.y)
        vmod = 0.55f*Priority;
    else
        vmod = 0.0f;

    if(local_velocity.y > vmod)
    {
        m_aInputData[g_Config.m_ClDummy].m_TargetX = 0;
        m_aInputData[g_Config.m_ClDummy].m_TargetY = 1;
        m_aInputData[g_Config.m_ClDummy].m_Fire = 1;
    }
    else
        m_aInputData[g_Config.m_ClDummy].m_Fire = 0;





}