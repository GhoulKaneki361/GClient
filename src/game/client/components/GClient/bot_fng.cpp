//Created by GhoulKaneki

#include "../controls.h"

#include <engine/shared/config.h>
#include <game/client/gameclient.h>
#include <game/collision.h>

#include "game/client/prediction/entities/character.h"
#include "game/client/prediction/entities/projectile.h"
#include "game/client/prediction/entities/pickup.h"

#include <ppl.h>

int CControls::IntersectCharacter(vec2 StartPos, vec2 NewPos, vec2 &NewPos2, int OwnId)
{
	float Distance = 0.0f;
	int ClosestId = -1;

	const CGameClient::CClientData &OwnClientData = GameClient()->m_aClients[OwnId];

	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(i == OwnId)
			continue;

		const CGameClient::CClientData *Data = &GameClient()->m_aClients[i];

		if(!Data || !Data->m_Active)
			continue;

		const vec2 Position = Data->m_Predicted.m_Pos;

		const bool IsOneSuper = Data->m_Super || OwnClientData.m_Super;
		const bool IsOneSolo = Data->m_Solo || OwnClientData.m_Solo;

		if(!IsOneSuper && (!GameClient()->m_Teams.SameTeam(i, OwnId) || IsOneSolo))
			continue;

		vec2 ClosestPoint;
		if(closest_point_on_line(StartPos, NewPos, Position, ClosestPoint))
		{
			if(distance(Position, ClosestPoint) < CCharacterCore::PhysicalSize())
			{
				if(ClosestId == -1 || distance(StartPos, Position) < Distance)
				{
					NewPos2 = ClosestPoint;
					ClosestId = i;
					Distance = distance(StartPos, Position);
				}
			}
		}
	}

	return ClosestId;
}

int CControls::GetEnemyID()
{
    CCharacter *Chr = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
    if(!Chr || Chr->Core()->m_FreezeEnd > 0 || Chr->Core()->m_DeepFrozen)
        return -1;

	int LocalID = GameClient()->m_Snap.m_LocalClientId;
    float Distance = 1337.0f * 1337.0f;
	int TargetID = -1;
	auto *player = dynamic_cast<CCharacter *>(GameClient()->m_PredictedWorld.FindFirst(GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER));
	for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
	{
		int i = player->GetId();
		if(i == LocalID)
			continue;

		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
		vec2 TargetPos = player->GetPos();
		
		CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[LocalID];
		CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		
		bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;

        if(!InFov(g_Config.m_ClFngAutoShotFov / 2, TargetPos - GameClient()->m_PredictedChar.m_Pos))
            continue;
		
		if((g_Config.m_ClFngTeammode && player->m_GameTeam == Chr->m_GameTeam))
			continue;

		if(player->Core()->m_FreezeEnd != 0 || player->Core()->m_IsInFreeze || player->Core()->m_DeepFrozen || player->m_LastSnapWeapon == WEAPON_NINJA) // Weapon Ninja for old version fng
			continue;

		float WeaponDistance = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach;
		if(GameClient()->m_GameWorld.m_WorldConfig.m_IsFNG && WeaponDistance < 10.0f)
			WeaponDistance = 800.0f;

		if(distance(TargetPos, GameClient()->m_aClients[LocalID].m_Predicted.m_Pos) > WeaponDistance + 28.0f * 0.5f)
			continue;

        float dist = distance(TargetPos, GameClient()->m_aClients[LocalID].m_Predicted.m_Pos);
        if(dist < Distance)
        {
		    TargetID = i;
            Distance = dist;
        }
	}
    return TargetID;
}

void CControls::TriggerBot()
{
	if(!g_Config.m_ClTriggerBot || GameClient()->m_PredictedChar.m_ActiveWeapon != WEAPON_LASER)
		return;

    CCharacter *Chr = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
    if(!Chr || Chr->Core()->m_FreezeEnd > 0 || Chr->Core()->m_DeepFrozen)
        return;

	//CScreenRect ScreenRect = Graphics()->GetScreen();
	//constexpr float PlayerBorderBuffer = 100.0f;
	//ScreenRect.Expand(PlayerBorderBuffer);	

	int CurrentWeapon = GameClient()->m_PredictedChar.m_ActiveWeapon;
	int LocalID = GameClient()->m_Snap.m_LocalClientId;
	int TargetID = -1;
	auto *player = dynamic_cast<CCharacter *>(GameClient()->m_PredictedWorld.FindFirst(GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER));
	for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
	{
		int i = player->GetId();
		if(i == LocalID)
			continue;

		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
		const vec2 m_Pos = Chr->Core()->m_Pos + normalize(player->Core()->m_Pos - Chr->Core()->m_Pos) * 28.0f * 0.75f;
		vec2 TargetPos = player->Core()->m_Pos + normalize(Chr->Core()->m_Pos - player->Core()->m_Pos) * 28.0f * 0.75f;
		
		const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[LocalID];
		const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		
		const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;

		//if(g_Config.m_ClTriggerBotOnlyInScreen && !ScreenRect.Inside(TargetPos))
		//	continue;
		
		if((g_Config.m_ClFngTeammode && player->m_GameTeam == Chr->m_GameTeam))
			continue;

		if(player->Core()->m_FreezeEnd != 0 || player->Core()->m_IsInFreeze || player->Core()->m_DeepFrozen || player->m_LastSnapWeapon == WEAPON_NINJA) // Weapon Ninja for old version fng
			continue;

		float WeaponDistance = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach;
		if(GameClient()->m_GameWorld.m_WorldConfig.m_IsFNG && WeaponDistance < 10.0f)
			WeaponDistance = 800.0f;

		if(distance(TargetPos, m_Pos) > WeaponDistance + 28.0f * 0.5f)
			continue;

		const vec2 Direction = vec2((int)m_aMousePos[g_Config.m_ClDummy].x, (int)m_aMousePos[g_Config.m_ClDummy].y);
		vec2 StartLaser = GameClient()->m_PredictedChar.m_Pos + (normalize(Direction) * 28.0f * 0.75);
		vec2 EndLaser = GameClient()->m_PredictedChar.m_Pos + (normalize(Direction) * WeaponDistance);
		IntersectCharacter(StartLaser, EndLaser, EndLaser, GameClient()->m_Snap.m_LocalClientId);

		if(!GameClient()->m_AutoUnfreeze.HitCharacter(StartLaser, EndLaser, TargetPos, 28.0f, nullptr, &TargetPos))
			continue;

		if(Collision()->IntersectLine(m_Pos, TargetPos, nullptr, nullptr) > 0)
			continue;

		TargetID = i;
		break;
	}

	if(TargetID >= 0)
	{
		if(g_Config.m_ClFakeAim && CanFire())
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;

			Fire();
		}
		else
		{
			Fire();
		}

	}
}

bool CControls::CheckCollisionForLines(std::vector<IGraphics::CLineItem> Lines, int &bounces, int &ImpactTick, std::vector<CCharacterCore> &Char, int PredTicks, float *dist)
{

    const float teeRadius = 28.0f;
    const int localID = GameClient()->m_aLocalIds[g_Config.m_ClDummy];
	const CGameClient::CClientData &OwnClientData = GameClient()->m_aClients[localID];
	
	const float LASER_BOUNCE_DELAY_MS = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceDelay;
	const float TICKS_PER_MS = 50.0f / 1000.0f;
	const float BOUNCE_DELAY_TICKS = LASER_BOUNCE_DELAY_MS * TICKS_PER_MS; //7.5 ticks	
	const int REAL_BOUNCE_DELAY_TICKS = BOUNCE_DELAY_TICKS + 1;
    
	for(int b = 1; b < (int)Lines.size(); b++)
	{
		vec2 LineStart = vec2(Lines[b].m_X0, Lines[b].m_Y0);
		vec2 LineEnd = vec2(Lines[b].m_X1, Lines[b].m_Y1);

		int TickOffset = 1 /*b >= 3 ? 0 : 1 <--- Repair this pls */;
		
		int CurrentTick = std::min(b * REAL_BOUNCE_DELAY_TICKS - 2, PredTicks);

		vec2 CurrentTeePos = Char[CurrentTick].m_Pos;

		for(int bnc = 1; bnc < b; bnc++)
		{
			int CurTick = std::min(bnc * REAL_BOUNCE_DELAY_TICKS - 2, PredTicks);

			if(GameClient()->m_AutoUnfreeze.HitCharacter(vec2(Lines[bnc].m_X0, Lines[bnc].m_Y0), vec2(Lines[bnc].m_X1, Lines[bnc].m_Y1), Char[CurTick].m_Pos, 30.0f))
			{
				return false;
			}
		}
		
		if(GameClient()->m_AutoUnfreeze.HitCharacter(LineStart, LineEnd, CurrentTeePos, teeRadius, dist))
		{
			ImpactTick = CurrentTick;
			bounces = b;
			return true;
		}
		
	}
	

	return false;
}

vec2 CControls::GetWallshotPos(float Accuracy, int TargetID)
{
	const float TeeRadius = 28.0f;
	const int MaxPredictTicks = 50;

	const float LASER_BOUNCE_DELAY_MS = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserBounceDelay;
	const float TICKS_PER_MS = 50.0f / 1000.0f;
	const float BOUNCE_DELAY_TICKS = LASER_BOUNCE_DELAY_MS * TICKS_PER_MS; //7.5 ticks

	std::vector<CCharacterCore> m_pChr(MaxPredictTicks);
	PredictPosition(TargetID, MaxPredictTicks, m_pChr.data());
	
    const float startAngle = -pi*4;
    const float endAngle = pi*4;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / Accuracy) + 1;
	
    struct Result
	{
        vec2 direction;
		vec2 targetpos;
		std::vector<IGraphics::CLineItem> debug_lines;
        int bounces;
        bool found;
		float distanceWM;
		float distanceWP;
        
        Result() : direction(vec2(0,0)), targetpos(vec2(0,0)), bounces(10000), found(false), distanceWM(10000.0f), distanceWP(10000.0f) {}
    };	
	
	std::vector<Result> results(totalIterations);

	concurrency::parallel_for(0, totalIterations, [&](int idx)
	{

		float i = startAngle + idx * Accuracy;
		
		Result localResult;
		
		vec2 headVector = NormalizeAim(direction(i));

		vec2 m_ProjStart = GameClient()->m_PredictedChar.m_Pos + (normalize(headVector) * 28.f * 0.75f);
		std::vector<IGraphics::CLineItem> Lines = GetLaserLines(m_ProjStart, headVector, GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28, TargetID);
		if(Lines.size() <= 1)
			return;

		int b, ImpactTick;
		float distWp;

		if(CheckCollisionForLines(Lines, b, ImpactTick, m_pChr, MaxPredictTicks, &distWp)) 
		{
			vec2 TargetPosAtTime = m_pChr[ImpactTick].m_Pos;
			
			//localResult.distanceWM = distance((vec2(Lines[0].m_X1, Lines[0].m_Y1) - vec2(Lines[0].m_X0, Lines[0].m_Y0)), m_CurDir); 
			localResult.distanceWP = distWp;
			localResult.targetpos = TargetPosAtTime;
			localResult.debug_lines = Lines;
			localResult.direction = headVector;
			localResult.bounces = b;
			localResult.found = true;
		}
		
		results[idx] = localResult;
	});


    Result bestResult;
    for(const auto& res : results)
    {
        if(res.found)
        {
            if(!bestResult.found || res.bounces < bestResult.bounces)
            {
                bestResult = res;
            }
        }
	}
    
    return bestResult.found ? bestResult.direction : vec2(0,0);
}

void CControls::FngAutoFire()
{
    if(!g_Config.m_ClFngAutoShot || GameClient()->m_PredictedChar.m_FreezeEnd > 0)
        return;

	if(!CanFire())
		return;

    int TargetID = GetEnemyID();
    if(TargetID == -1)
        return;

	if(g_Config.m_ClFngAutoSwitchLaser && GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_aWeapons[WEAPON_LASER].m_Got)
		m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = WEAPON_LASER + 1;

	if(GameClient()->m_PredictedChar.m_ActiveWeapon != WEAPON_LASER)
		return;

    if(!g_Config.m_ClFngAutoShotOnlyWallshots)
    {
        vec2 PosToAim = GetEdgeAim(TargetID, WEAPON_LASER, false);
        if(PosToAim != vec2(0, 0) && length(PosToAim) > 0.1f)
        {
            vec2 MousePos = PosToAim;
            GetTargetPos(MousePos, true);
            Fire(); 
        }
        else
        {
            if(g_Config.m_ClFngAutoShotUseWallshots)
            {
                vec2 WallShotPos = GetWallshotPos(1.0f / 45.0f, TargetID);
                if(WallShotPos != vec2(0, 0))
                {
                    vec2 MousePos = WallShotPos;
                    GetTargetPos(MousePos, true);
                   	Fire();
                }
            }
        }
        
    }
    else
    {
        vec2 WallShotPos = GetWallshotPos(1.0f / 45.0f, TargetID);
        if(WallShotPos != vec2(0, 0))
        {
            vec2 MousePos = WallShotPos;
            GetTargetPos(MousePos, true);
            Fire();
        }
    }

}

void CControls::FngBot()
{
    FngAutoFire();
    TriggerBot();

    // CCharacter *Chr = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
    // if(!Chr || Chr->Core()->m_FreezeEnd > 0 || Chr->Core()->m_DeepFrozen)
    //     return;

	// auto *player = dynamic_cast<CCharacter *>(GameClient()->m_PredictedWorld.FindFirst(GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER));
	// for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
	// {
	// 	const int i = player->GetId();
	// 	if(i == GameClient()->m_Snap.m_LocalClientId)
	// 		continue;

	// 	if(!GameClient()->m_aClients[i].m_Active)
	// 		continue;
		
	// 	const vec2 m_Pos = Chr->Core()->m_Pos + normalize(player->Core()->m_Pos - Chr->Core()->m_Pos) * 28.0f * 0.75f;
	// 	vec2 TargetPos = player->Core()->m_Pos + normalize(Chr->Core()->m_Pos - player->Core()->m_Pos) * 28.0f * 0.75f;
		
	// 	const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId];
	// 	const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		
	// 	const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
	// 	const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
	// 	if(IsOneSolo || IsOneSpec)
	// 		continue;

	// 	if(player->GetActiveWeapon() != WEAPON_LASER)
	// 		continue;

	// 	if((g_Config.m_ClFngTeammode && player->m_GameTeam == Chr->m_GameTeam))
	// 		continue;

	// 	if(player->Core()->m_FreezeEnd != 0 || player->Core()->m_IsInFreeze || player->Core()->m_DeepFrozen || player->m_LastSnapWeapon == WEAPON_NINJA) // Weapon Ninja for old version fng
	// 		continue;

	// 	float WeaponDistance = GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach;
	// 	if(GameClient()->m_GameWorld.m_WorldConfig.m_IsFNG && WeaponDistance < 10.0f)
	// 		WeaponDistance = 800.0f;

	// 	if(distance(TargetPos, m_Pos) > WeaponDistance + 28.0f * 0.5f)
	// 		continue;

	// 	const vec2 LaserDir = direction(player->Core()->m_Angle);
	// 	const vec2 StartLaser = TargetPos + (normalize(LaserDir) * 28.0f * 0.75);
	// 	const vec2 EndLaser = TargetPos + (normalize(LaserDir) * WeaponDistance);
	
	// 	if(!GameClient()->m_AutoUnfreeze.HitCharacter(StartLaser, EndLaser, TargetPos, 24.0f, nullptr, &TargetPos))
	// 		continue;

	// 	if(Collision()->IntersectLine(m_Pos, TargetPos, nullptr, nullptr) > 0)
	// 		continue;

	// 	GameClient()->SendKill();
	// 	break;
	// }

}