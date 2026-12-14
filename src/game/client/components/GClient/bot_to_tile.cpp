//created by GhoulKaneki

#include "../controls.h"

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

#define local_position GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_Pos
#define local_velocity GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_Vel

void CControls::ToTile()
{
    static float x = 0;
    if(!g_Config.m_ClGoCenterTile)
    {
        x =	std::floorf(local_position.x / 32.0f) + 0.5f;
        return;
    }
	static bool Pressed = false;

	const vec2 Pos = local_position + local_velocity;
	
	if(!Pressed && Input()->KeyIsPressed(KEY_A))
	{
		x -= 1.0f;
		Pressed = true;
	}
	else if(!Pressed && Input()->KeyIsPressed(KEY_D))
	{
		x += 1.0f;
		Pressed = true;
	}
	else if(Pressed && !(Input()->KeyIsPressed(KEY_A) || Input()->KeyIsPressed(KEY_D)))
	{
		Pressed = false;
	}

	const int Absolute = static_cast<int>(std::abs(Pos.x - x * 32.0f));
	if(Absolute <= 1)
		m_aInputData[g_Config.m_ClDummy].m_Direction = 0;

	else if(x * 32.0f > Pos.x)
		m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

	else if(x * 32.0f < Pos.x)
		m_aInputData[g_Config.m_ClDummy].m_Direction = -1;

	
}