//made by GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

int CControls::FindFreezeFriend()
{
    int ID = -1;
    int mID = GameClient()->m_aLocalIds[g_Config.m_ClDummy];
    int ClosestDist = 1337*1337;
    for(int i = 0; i < MAX_CLIENTS; i++)
    {
        if(i == mID)
            continue;
        if(!GameClient()->m_aClients[i].m_Active)
            continue;
        if(distance(GameClient()->m_aClients[mID].m_Predicted.m_Pos, GameClient()->m_aClients[i].m_Predicted.m_Pos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach)
            continue;
		CCharacterCore *pCharacter = &GameClient()->m_aClients[i].m_Predicted;
		if(pCharacter->m_FreezeEnd <= 0 || pCharacter->m_IsInFreeze)
			continue;
        if(!GameClient()->Friends()->IsFriend(GameClient()->m_aClients[i].m_aName, GameClient()->m_aClients[i].m_aClan, true))
            continue;
        
        int dist = distance(GameClient()->m_aClients[mID].m_Predicted.m_Pos, GameClient()->m_aClients[i].m_Predicted.m_Pos);   
        if(dist <= ClosestDist)
        {
            ID = i;
            ClosestDist = dist;
        }
        
    }
    return ID;
}

void CControls::ForceFriendUnFreeze()
{
	return;
	/*
    if(!g_Config.m_ClForceUnFreezeFriends || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon != WEAPON_LASER)
        return;

    if(m_aInputData[g_Config.m_ClDummy].m_Fire&1)
    {
        int FriendId = FindFreezeFriend();
        if(FriendId != -1)
        {
            vec2 Position = GameClient()->m_aClients[FriendId].m_Predicted.m_Pos;
            vec2 ColPos;
            vec2 MyPosition = GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos;
            
            if(GameClient()->Collision()->IntersectLine(MyPosition, Position, nullptr, nullptr) > 0 || GameClient()->IntersectCharacter(MyPosition, Position, ColPos, GameClient()->m_aLocalIds[g_Config.m_ClDummy]) != FriendId || g_Config.m_ClForceUnFreezeFriendsWallshots)
            {
                vec2 FirePosition = GetWallshotPos(1, 28, 0.16f, FriendId);
                GetTargetPos(FirePosition);
            }
            else
            {
                GetTargetPos(Position-MyPosition);
            }
        }
    }
	*/
}