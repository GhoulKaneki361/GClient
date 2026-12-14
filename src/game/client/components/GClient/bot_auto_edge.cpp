//Created By GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>

vec2 CControls::GetEdge()
{	
	vec2 MyPos = GameClient()->m_LocalCharacterPos;
	std::vector<vec2> FinalEdgePos;
	
	int Range = g_Config.m_ClAutoEdgeDistance;
	int mx = (int)MyPos.x + Range;
	int my = (int)MyPos.y + Range;
	
	int ox = (int)MyPos.x - Range;
	int oy = (int)MyPos.y - Range;
	
	int unsignedIndex = Collision()->GetPureMapIndex(ox, oy);
	int Index = Collision()->GetPureMapIndex(mx, my);
	
	for(int i = unsignedIndex; i <= Index; i++)
	{
		vec2 TilePos = Collision()->GetPos(i);
		
		if(TilePos.y < MyPos.y)
			continue;
		
		if(!Collision()->IsSolid(TilePos.x, TilePos.y))
			continue;
		
		vec2 LeftPos = vec2(0, 0);
		vec2 RightPos = vec2(0, 0);
		
		//bool CanMoveLeft = Collision()->IntersectLine(GameClient()->m_PredictedChar.m_Pos, vec2(TilePos.x - 28.0f, TilePos.y - 32.0f), nullptr, nullptr) == 0;
		//bool CanMoveRight = Collision()->IntersectLine(GameClient()->m_PredictedChar.m_Pos, vec2(TilePos.x + 28.0f, TilePos.y - 32.0f), nullptr, nullptr) == 0;

		bool CantUp = Collision()->IsSolid(round_to_int(TilePos.x), round_to_int(TilePos.y - 32.0f));
		if(CantUp)
			continue;

		bool LeftFreezed = IsFreeze(TilePos.x - 28.f, TilePos.y - 32.f) || Collision()->IsSolid(round_to_int(TilePos.x - 28.f), round_to_int(TilePos.y - 32.f)) || Collision()->IsSolid(round_to_int(TilePos.x - 32.f), round_to_int(TilePos.y));
		bool RightFreezed = IsFreeze(TilePos.x + 28.f, TilePos.y - 32.f) || Collision()->IsSolid(round_to_int(TilePos.x + 28.f), round_to_int(TilePos.y - 32.f)) || Collision()->IsSolid(round_to_int(TilePos.x + 32.f), round_to_int(TilePos.y));

		if(LeftFreezed && RightFreezed)
			continue;

		bool IntersectLeft = Collision()->IntersectLine(vec2(TilePos.x - 21.f, TilePos.y - 32.f), MyPos, nullptr, nullptr) > 0 || Collision()->IntersectFreeze(vec2(TilePos.x - 21.f, TilePos.y - 32.f), MyPos, nullptr, nullptr) > 0;
		bool IntersectRight = Collision()->IntersectLine(vec2(TilePos.x + 21.f, TilePos.y - 32.f), MyPos, nullptr, nullptr) > 0 || Collision()->IntersectFreeze(vec2(TilePos.x + 21.f, TilePos.y - 32.f), MyPos, nullptr, nullptr) > 0;
		
		if(!LeftFreezed && !IntersectLeft)
			LeftPos = vec2(TilePos.x - 21.f, TilePos.y - 32.f);
		
		if(!RightFreezed && !IntersectRight)
			RightPos = vec2(TilePos.x + 21.f, TilePos.y - 32.f);
		
		float LeftDistance = distance(MyPos, LeftPos);	
		float RightDistance = distance(MyPos, RightPos);

		if(LeftDistance < RightDistance)
		{
			FinalEdgePos.push_back(LeftPos);
		}
		else if(LeftDistance > RightDistance)
		{
			FinalEdgePos.push_back(RightPos);
		}
		
	}
	vec2 BestEdge = vec2(0,0);
	for(int i = 0; i < FinalEdgePos.size(); i++)
	{
		if(distance(MyPos, FinalEdgePos[i]) < Range)
		{
			Range = distance(MyPos, FinalEdgePos[i]);
			BestEdge = FinalEdgePos[i];
		}
	}


	return BestEdge; 
}

void CControls::AutoEdge()
{
	if(!g_Config.m_ClAutoEdge)
		return;
	
	vec2 MovePos = GetEdge();
	EdgeDebug = MovePos;
	if(MovePos != vec2(0,0))
	{
		static bool NeedStop = false;

		int Velx = GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Vel.x;
		int Direction = m_aInputData[g_Config.m_ClDummy].m_Direction;					
		
		if(std::abs(GameClient()->m_PredictedChar.m_Pos.x - MovePos.x) <= 8)
			NeedStop = true;
		
		if(NeedStop)
		{
			if(std::abs(Velx) > 0)
			{
				m_aInputData[g_Config.m_ClDummy].m_Direction = -std::clamp((int)Velx, -1, 1);
			}
			else
			{
				NeedStop = false;
			}
		}
		else
		{
			if(MovePos.x > GameClient()->m_PredictedChar.m_Pos.x)
				m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

			if(MovePos.x < GameClient()->m_PredictedChar.m_Pos.x)
				m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
		}
	}
	
	
	
}