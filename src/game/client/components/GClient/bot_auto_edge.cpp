//Created By GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/input.h>

bool CControls::EdgeInFreeze(vec2 Position)
{
	return Collision()->GetAnyTile(Position.x * 32.0f, Position.y * 32.0f) == TILE_FREEZE || Collision()->GetAnyTile(Position.x * 32.0f, Position.y * 32.0f) == TILE_DFREEZE;
}

bool CControls::EdgeFree(vec2 Position)
{
	return !(Collision()->IsSolid(Position.x * 32.0f, Position.y * 32.0f) || EdgeInFreeze(Position));
}

vec2 CControls::GetEdge()
{	
	const vec2 MyPos = GameClient()->m_PredictedChar.m_Pos;
	
	int Range = 1000;
	const int mx = (int)MyPos.x + Range;
	const int my = (int)MyPos.y + Range;
	
	const int ox = (int)MyPos.x - Range;
	const int oy = (int)MyPos.y - Range;
	
	const int unsignedIndex = Collision()->GetPureMapIndex(ox, oy);
	const int Index = Collision()->GetPureMapIndex(mx, my);

	struct Edge
	{
		float Distance;
		int TileIndex;

		vec2 Position;
		
		bool Left;
		bool Right;

		int Direction; // -1 - Left, 1 - Right

		Edge()
		{
			this->TileIndex = -1;
			this->Distance = 0.0f;

			this->Position = vec2(0, 0);

			this->Left = false;
			this->Right = false;

			this->Direction = 0;
		}

	};
	std::vector<Edge> Edges;
	
	for(int i = unsignedIndex; i <= Index; i++)
	{
		const vec2 TilePos = Collision()->GetPos(i) / 32.0f;
		Edge TileEdge;
		
		if(!Collision()->IsSolid(TilePos.x * 32.0f, TilePos.y * 32.0f))
			continue;

		if(TilePos.y < MyPos.y / 32.0f)
			continue;

		//check tile up this tile
		if(Collision()->IsSolid(TilePos.x * 32.0f, (TilePos.y - 1.0f) * 32.0f))
			continue;

		bool LeftEdge = false;
		bool RightEdge = false;

		const vec2 LeftEdgePosition = TilePos + vec2(-0.75f, -1.0f);
		const vec2 RightEdgePosition = TilePos + vec2(0.75f, -1.0f);

		if(EdgeFree(LeftEdgePosition) && !Collision()->IsSolid((TilePos.x - 1.0f) * 32.0f, TilePos.y * 32.0f) && !Collision()->IntersectLine(MyPos, LeftEdgePosition * 32.0f, nullptr, nullptr))
			LeftEdge = true;

		if(EdgeFree(RightEdgePosition) && !Collision()->IsSolid((TilePos.x + 1.0f) * 32.0f, TilePos.y * 32.0f) && !Collision()->IntersectLine(MyPos, RightEdgePosition * 32.0f, nullptr, nullptr))
			RightEdge = true;

		if(!LeftEdge && !RightEdge)
			continue;
		
		TileEdge.Left = LeftEdge;
		TileEdge.Right = RightEdge;
		TileEdge.TileIndex = i;
		
		const float LeftDistance = distance(MyPos, LeftEdgePosition * 32.0f);
		const float RightDistance = distance(MyPos, RightEdgePosition * 32.0f);

		if(RightEdge && !LeftEdge)
		{
			TileEdge.Direction = 1;
			TileEdge.Position = RightEdgePosition * 32.0f;
			TileEdge.Distance = RightDistance;
		}
		else if(LeftEdge && !RightEdge)
		{
			TileEdge.Direction = -1;
			TileEdge.Position = LeftEdgePosition * 32.0f;
			TileEdge.Distance = LeftDistance;
		}
		else if(LeftEdge && RightEdge)
		{
			if(LeftDistance < RightDistance)
			{
				TileEdge.Direction = 1;
				TileEdge.Position = RightEdgePosition * 32.0f;
				TileEdge.Distance = RightDistance;
			}
			else
			{
				TileEdge.Direction = -1;
				TileEdge.Position = LeftEdgePosition * 32.0f;
				TileEdge.Distance = LeftDistance;
			}
		}
		Edges.push_back(TileEdge);
		
	}
	std::sort(Edges.begin(), Edges.end(), [this](const Edge &a, const Edge &b){
		return a.Distance < b.Distance;
	});

	return Edges[0].TileIndex == -1 ? vec2(0, 0) : Edges[0].Position; 
}

void CControls::AutoEdge()
{
	if(!g_Config.m_ClAutoEdge)
		return;
	
	const vec2 MovePos = GetEdge();
	m_EdgeDebug = MovePos;
	if(MovePos != vec2(0,0))
	{
		const vec2 Pos = GameClient()->m_PredictedChar.m_Pos;
		const vec2 Vel = GameClient()->m_PredictedChar.m_Vel;
		const vec2 PredictedPos = Pos + Vel;
		
		if((int)std::abs(MovePos.x - PredictedPos.x) <= 3)
		{
			m_aInputData[g_Config.m_ClDummy].m_Direction = -std::clamp<int>(static_cast<int>(Vel.x), -1, 1);
		}

		else if(MovePos.x > PredictedPos.x)
			m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

		else if(MovePos.x < PredictedPos.x)
			m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
	}
}