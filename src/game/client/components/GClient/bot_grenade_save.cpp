//made by GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <concurrent_vector.h>
#include <ppl.h>

#include <engine/shared/config.h>
#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/entities/projectile.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/input.h>

std::vector<IGraphics::CLineItem> CControls::GetProjectileLines(vec2 Pos, vec2 Dir, int Weapon)
{
	std::vector<IGraphics::CLineItem> FinalLines;
	float projlifetime;
	
	switch(Weapon)
	{
		case WEAPON_GUN: { projlifetime = GameClient()->m_PredictedWorld.GlobalTuning()->m_GunLifetime; } break;
		case WEAPON_GRENADE: { projlifetime = GameClient()->m_PredictedWorld.GlobalTuning()->m_GrenadeLifetime; } break;
		default: { return FinalLines; } break;
	}
	
	projlifetime *= 50.0f;
	vec2 OldGPos = Pos/* + Dir * 28.0f * 0.75f*/;
	CProjectile *proj = new CProjectile(&GameClient()->m_PredictedWorld, Weapon, GameClient()->m_aLocalIds[g_Config.m_ClDummy], OldGPos, Dir, projlifetime, false, false, 0, LAYER_GAME, -1);
	//ColorRGBA color(1.f, 0.f, 0.f, 1.f);
	
	int InitialTick = proj->GameWorld()->m_GameTick;
	vec2 FinalGPos = OldGPos;
	for(int i = 1; !proj->MarkedForDestroy(); i++)
	{
		proj->GameWorld()->m_GameTick = InitialTick + i;
		proj->Tick();
		if(!proj->MarkedForDestroy())
		{
			vec2 NewGPos;
			NewGPos = proj->GetPos((float)i / (float)GameClient()->m_GameWorld.GameTickSpeed());
			//IGraphics::CLineItem LineItem(OldGPos.x, OldGPos.y, NewGPos.x, NewGPos.y);
			FinalLines.emplace_back(OldGPos, NewGPos);
			OldGPos = NewGPos;
			FinalGPos = NewGPos;
		}
		else
		{
			float Pt = (proj->GameWorld()->GameTick() - proj->GetStartTick() - 1) / (float)proj->GameWorld()->GameTickSpeed();
			float Ct = (proj->GameWorld()->GameTick() - proj->GetStartTick()) / (float)proj->GameWorld()->GameTickSpeed();
			vec2 projPrevPos = proj->GetPos(Pt);
			vec2 projCurPos = proj->GetPos(Ct);
			vec2 projColPos;
			vec2 projNewPos;
			int Collide = proj->Collision()->IntersectLine(projPrevPos, projCurPos, &projColPos, &projNewPos);
			if(Collide)
			{
				FinalGPos = projColPos;
			}
			else
			{
				FinalGPos = projNewPos;
			}
			//IGraphics::CLineItem LineItem(OldGPos.x, OldGPos.y, FinalGPos.x, FinalGPos.y);
			FinalLines.emplace_back(OldGPos, FinalGPos);
			break;
		}
	}
	proj->GameWorld()->m_GameTick = InitialTick;
	delete proj;
	
	return FinalLines;
	
}

std::vector<IGraphics::CLineItem> CControls::GetProjectileLines(CProjectile *pPrg, int Weapon)
{

	std::vector<IGraphics::CLineItem> Lines;

	int LifeTime = pPrg->GetLifeTime();
	bool DoBreak = false;

	for(int i = 0; LifeTime > -1 && !DoBreak; i++)
	{

		vec2 Pos = pPrg->GetPos((pPrg->GameWorld()->GameTick() - pPrg->GetStartTick() + i) / (float)pPrg->GameWorld()->GameTickSpeed());
		vec2 PrevPos = pPrg->GetPos((pPrg->GameWorld()->GameTick() - pPrg->GetStartTick() - 1 + i) / (float)pPrg->GameWorld()->GameTickSpeed());

		LifeTime--;
		if(Collision()->IntersectLine(PrevPos, Pos, nullptr, &Pos) || pPrg->GameWorld()->IntersectCharacter(PrevPos, Pos, 6.0f, Pos, pPrg->GameWorld()->GetCharacterById(pPrg->GetOwner()), pPrg->GetOwner()))
			DoBreak = true;


		Lines.emplace_back(PrevPos, Pos);
	}

	return Lines;
}

vec2 CControls::GetGrenadeSaveVec()
{
	struct Result
	{
		vec2 direction;
		int Alive;
		
		Result() : direction(vec2(0, 0)), Alive(0) {}
	};
	
	constexpr float Step = 1.0f / 15.0f;
	constexpr int MaxPredTicks = 10;

	CGameWorld GameWorld = CGameWorld();
	GameWorld.CopyWorld(&GameClient()->m_PredictedWorld);

	const float GrenadeLifetime = GameClient()->m_aTuning[g_Config.m_ClDummy].m_GrenadeLifetime;
	const vec2 StartPos = GameClient()->m_PredictedChar.m_Pos;

	const float startAngle = 0;
    const float endAngle = pi*2;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / Step);

	concurrency::concurrent_vector<Result> results;
    concurrency::parallel_for(0, totalIterations, [&](int idx)
    {
		const float i = startAngle + idx * Step;

		Result localResult;
		const vec2 HeadVector = NormalizeAim(direction(i));
		const vec2 m_ProjStartPos = StartPos + normalize(HeadVector) * 28.0f * 0.75f;

		CCharacterCore m_Array[MaxPredTicks];
		PredictExplosion(m_ProjStartPos, normalize(HeadVector), MaxPredTicks, &GameWorld, GrenadeLifetime, m_Array);
		
		for(int i = 0; i < MaxPredTicks; i++)
		{
			if(m_Array[i].m_FreezeEnd != 0)
				break;
			localResult.Alive++;
		}
		
		localResult.direction = HeadVector;
		results.push_back(localResult);
	});
	
	Result bestResult;
	for(const auto& res : results)
	{
		if(res.Alive > 0)
		{
			if(!bestResult.Alive || res.Alive > bestResult.Alive)
				bestResult = res;
		}
		
	}
	return bestResult.Alive > 0 ? bestResult.direction : vec2(0, 0);
}

void CControls::PredictExplosion(vec2 Pos, vec2 Direction, int Max, CGameWorld *GameWorld, float GrenadeLifetime, CCharacterCore *Array)
{
	CGameWorld World;
	World.CopyWorld(GameWorld);
	World.m_PredictedEvents.clear();
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(i == GameClient()->m_Snap.m_LocalClientId)
			continue;

		CCharacter *pChr = World.GetCharacterById(i);
		if(pChr)
		{
			World.RemoveCharacter(pChr);
			World.RemoveEntity(pChr);
		}
	}

	CProjectile *pProj = new CProjectile(&World, WEAPON_GRENADE, GameClient()->m_Snap.m_LocalClientId, Pos, Direction, GrenadeLifetime, false, true, WEAPON_GRENADE);
	for(int i = 0; i < Max; i++)
	{
		World.m_GameTick++;
		World.Tick();

		CCharacter *pChr = World.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
		if(pChr)
		{
			Array[i] = pChr->GetCore();
		}
	}
}

void CControls::GrenadeSave()
{
	if(!g_Config.m_ClGrenadeSave || GameClient()->m_PredictedChar.m_ActiveWeapon != WEAPON_GRENADE || GameClient()->m_PredictedChar.m_FreezeEnd > 0 || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Invincible)
		return;

	if(CanFire() && NextTickInFreeze(GameClient()->m_Snap.m_LocalClientId, 10))
	{
		const vec2 TargetPos = GetGrenadeSaveVec();
		if(TargetPos != vec2(0, 0))
		{
			GetTargetPos(TargetPos);
			Fire();
		}
	}
	
}