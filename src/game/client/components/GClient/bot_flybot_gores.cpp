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

void CControls::Flybot_Gores()
{
    static float y = 0;
    static float x = 0;
    static bool has_hooked = false;

    if(!g_Config.m_ClFlybot) {
        y = local_position.y;
        x = local_position.x;
        if(has_hooked){
            m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
            has_hooked = false;
        }
        return;
    }

    has_hooked = true; // reset hookinput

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

    m_FlybotPos = vec2(x, y);

    x = TargetPos.x;
    y = TargetPos.y;


    vec2 nonpredpos = GameClient()->m_PredictedChar.m_Pos;
    vec2 hookpos = vec2(0, 0);

    int range = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength;
    const int nx = (int)nonpredpos.x + range;
    const int ny = (int)nonpredpos.y + range;
	
	const int ox = (int)nonpredpos.x - range;
    const int oy = (int)nonpredpos.y - range;
	
    vec2 Hookcol;
	
    const int index = GameClient()->Collision()->GetPureMapIndex(nx, ny);
	const int unsignedIndex = GameClient()->Collision()->GetPureMapIndex(ox, oy);
	
    for(int i = unsignedIndex; i <= index; i++)
    {
        if(Collision()->GetTileIndex(i) != TILE_SOLID)
            continue;
        const vec2 tilepos = GameClient()->Collision()->GetPos(i);
        if(tilepos.y > local_position.y)
            continue;
        if(distance(local_position, tilepos) > range)
            continue;
        float a = angle(tilepos - local_position);
        float degrees = 90 + a*180/pi;
        if(degrees > 45 && degrees < 315)
            continue;
        if(GameClient()->Collision()->IntersectLineTeleHook(local_position, tilepos, nullptr, nullptr) != TILE_SOLID)
            continue;
        if(GameClient()->IntersectCharacter(local_position, tilepos, Hookcol, local_id) != -1)
            continue;
        range = distance(local_position, tilepos);

        hookpos = tilepos;
    }

    if(hookpos == vec2(0, 0)) {
        m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
        return;
    }

    if(local_position.x + local_velocity.x - x > 1)
        m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
    else if(x - local_position.x + local_velocity.x > 1)
        m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

    float Priority = abs(local_position.y - y)/(0.5f*13.37f);
    if(Priority < 1.0f)
        Priority = 1.0f;

    float vmod = 0.0f;

    if(y < local_position.y)
        vmod = -0.55f*Priority;
    else if(y > local_position.y)
        vmod = 0.55f*Priority;
    else
        vmod = 0.0f;

    if(local_velocity.y > vmod && GameClient()->m_aClients[local_id].m_Predicted.HookedPlayer() == -1)
    {
        m_aInputData[g_Config.m_ClDummy].m_TargetX = hookpos.x - local_position.x;
        m_aInputData[g_Config.m_ClDummy].m_TargetY = hookpos.y - local_position.y;
        m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
    }
    else
        m_aInputData[g_Config.m_ClDummy].m_Hook = 0;





}