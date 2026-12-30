//made by GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>

#include <concurrent_vector.h>
#include <ppl.h>

#include <engine/shared/config.h>
#include <algorithm>

#include <game/client/prediction/entities/character.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <engine/keys.h>
#include <engine/input.h>


int CControls::GetWeaponAimbot(int Weapon)
{
	const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId];

	const int m_Aimbot[] = { g_Config.m_ClHammerAimbot, g_Config.m_ClGunAimbot, g_Config.m_ClShotgunAimbot, g_Config.m_ClGrenadeAimbot, g_Config.m_ClLaserAimbot };
	const int m_AimbotFov[] = { g_Config.m_ClHammerAimbotFov, g_Config.m_ClGunAimbotFov, g_Config.m_ClShotgunAimbotFov, g_Config.m_ClGrenadeAimbotFov, g_Config.m_ClLaserAimbotFov };
	const int m_AimbotFriend[] = { g_Config.m_ClHammerAimbotIgnoreFriends, g_Config.m_ClGunAimbotIgnoreFriends, g_Config.m_ClShotgunAimbotIgnoreFriends, g_Config.m_ClGrenadeAimbotIgnoreFriends, g_Config.m_ClLaserAimbotIgnoreFriends };
	const int m_AimbotPriority[] = { g_Config.m_ClHammerAimbotPriority, g_Config.m_ClGunAimbotPriority, g_Config.m_ClShotgunAimbotPriority, g_Config.m_ClGrenadeAimbotPriority, g_Config.m_ClLaserAimbotPriority };
	const int m_ShotIgnore[] = { tCharacter->m_HammerHitDisabled, 0, tCharacter->m_ShotgunHitDisabled, tCharacter->m_GrenadeHitDisabled, tCharacter->m_LaserHitDisabled };
	if(m_ShotIgnore[Weapon])
		return -1;

	int ID = -1;
    if(m_Aimbot[Weapon])
    {		
		float Range = 1337.0f * 1337.0f;
		
		CGameWorld::CEntityIterator Iter(&GameClient()->m_PredictedWorld, GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER);
		for(Iter; CCharacter *player = dynamic_cast<CCharacter *>(Iter.Next());)
		{
			const int i = player->GetId();
			if(i == GameClient()->m_Snap.m_LocalClientId)
				continue;
			
			if(!GameClient()->m_aClients[i].m_Active)
				continue;

			const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
			
			const vec2 TargetPos = pCharacter->m_Predicted.m_Pos + normalize(tCharacter->m_Predicted.m_Pos - pCharacter->m_Predicted.m_Pos) * 28.0f * 0.75f;
			const vec2 m_Pos = tCharacter->m_Predicted.m_Pos + normalize(pCharacter->m_Predicted.m_Pos - tCharacter->m_Predicted.m_Pos) * 28.0f * 0.75f;
			
			const vec2 RenderPos = pCharacter->m_RenderPos;
			const vec2 MyRenderPos = tCharacter->m_RenderPos;
			
			const int Fov = m_AimbotFov[Weapon] / 2;
			if(!InFov(Fov, RenderPos - MyRenderPos))
				continue;
			
			const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
			const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
			
			if(IsOneSolo || IsOneSpec)
				continue;
			
			if(!GameClient()->m_Teams.SameTeam(GameClient()->m_Snap.m_LocalClientId, i))
				continue;

			const float Distance = distance(TargetPos, m_Pos);
			if(Distance > (GameClient()->m_aTuning[g_Config.m_ClDummy].GetWeaponDistance(Weapon) + 28.0f) * 0.5f)
				continue;

			if(m_AimbotFriend[Weapon] && GameClient()->Friends()->IsFriend(GameClient()->m_aClients[i].m_aName, GameClient()->m_aClients[i].m_aClan, true))
				continue;
			
			const float dist = distance(TargetPos, m_Pos);
			if(m_AimbotPriority[Weapon] == 1) // Closest to me
			{
				if(dist < Range)
				{
					Range = dist;
					ID = i;
				}
			}	
			else if(m_AimbotPriority[Weapon] == 2) // Closest to my mouse pos
			{
				vec2 EndMousePos = m_Pos + m_aMousePos[g_Config.m_ClDummy];
				Collision()->IntersectLineTeleHook(m_Pos, EndMousePos, nullptr, &EndMousePos);

				if(distance(TargetPos, EndMousePos) < Range)
				{
					Range = dist;
					ID = i;
				}
			}
			else if(m_AimbotPriority[Weapon] == 3) // target id freezed
			{
				if(player->Core()->m_FreezeEnd > 0 || player->Core()->m_IsInFreeze || player->Core()->m_DeepFrozen || (GameClient()->m_GameWorld.m_WorldConfig.m_IsFNG && player->m_LastSnapWeapon == WEAPON_NINJA))
				{
					if(dist < Range)
					{
						Range = dist;
						ID = i;
					}	
				}	
			}
			else if(m_AimbotPriority[Weapon] == 4) // target id not freezed
			{
				if(player->Core()->m_FreezeEnd == 0 && !player->Core()->m_DeepFrozen)
				{
					if(dist < Range)
					{
						Range = dist;
						ID = i;
					}	
				}
			}
			else if(m_AimbotPriority[Weapon] == 5) // random player
			{
				Range = dist;
				ID = i;
			}
		 
		}
    }

    return ID;
}

void CControls::TaserAimbot()
{
	static bool Switch = false;
	static int StartTick = 0;

	if(!m_NeedTaserShot)
	{
		Switch = false;
		StartTick = Client()->GameTick(g_Config.m_ClDummy);
		return;
	}

	if(Client()->GameTick(g_Config.m_ClDummy) - StartTick >= 50)
	{
		m_NeedTaserShot = false;
		Switch = false;
		return;
	}

	if(GameClient()->m_ChatFunctions.HoldTaser())
	{
		vec2 MousePos = m_aMousePos[g_Config.m_ClDummy];
		
		float Range = 100000.f;
		int ID = -1;
		
		CGameWorld::CEntityIterator Iter(&GameClient()->m_PredictedWorld, GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER);
		for(Iter; CCharacter *player = dynamic_cast<CCharacter *>(Iter.Next());)
		{
			int i = player->GetId();
			if(i == GameClient()->m_Snap.m_LocalClientId)
				continue;
			
			if(!GameClient()->m_aClients[i].m_Active)
				continue;
			
			vec2 TargetPos = player->GetPos();

			const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]];
			const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
			
			const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
			const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
			
			if(IsOneSolo || IsOneSpec)
				continue;
			
			if((!GameClient()->m_Teams.SameTeam(GameClient()->m_aLocalIds[g_Config.m_ClDummy], i)) || tCharacter->m_LaserHitDisabled)
				continue;

			if(distance(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) > GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach)
				continue;
			
			if(Collision()->IntersectLine(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos, nullptr, nullptr) > 0)
				continue;

			if(player->Core()->m_FreezeEnd > 0 || player->Core()->m_IsInFreeze || player->Core()->m_DeepFrozen)
				continue;
			
			float dist = distance(TargetPos, MousePos + GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos);

			if(distance(TargetPos, m_aMousePos[g_Config.m_ClDummy] + GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos) < Range)
			{
				Range = dist;
				ID = i;
			}
		}
		if(ID >= 0)
		{
			CCharacterCore &eChar = GameClient()->m_aClients[ID].m_Predicted;
			
			vec2 PosToHit = eChar.m_Pos - GameClient()->m_PredictedChar.m_Pos;

			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)PosToHit.x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)PosToHit.y;
			Fire();

		}
		m_NeedTaserShot = false;
	}
	else if(!Switch)
	{
		m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = WEAPON_LASER + 1;
		if(GameClient()->m_PredictedChar.m_ActiveWeapon == WEAPON_LASER)
		{
			Console()->ExecuteLine("+nextweapon", -1);
			Switch = true;
		}
	}
}

int CControls::GetHookAimbotID()
{
	vec2 MousePos = vec2(0, 0);
	if(g_Config.m_ClHookAimbotPriority == 2)
	{
		if(!Collision()->IntersectLineTeleHook(GameClient()->m_PredictedChar.m_Pos, GameClient()->m_PredictedChar.m_Pos + m_aMousePos[g_Config.m_ClDummy], nullptr, &MousePos))
			MousePos = m_aMousePos[g_Config.m_ClDummy];
		else
			MousePos -= GameClient()->m_PredictedChar.m_Pos;
	}
	
	int ID = -1;
	float Range = 100000.f;
	
	CGameWorld::CEntityIterator Iter(&GameClient()->m_PredictedWorld, GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER);
	for(Iter; CCharacter *player = dynamic_cast<CCharacter *>(Iter.Next());)
	{
		const int i = player->GetId();
		if(i == GameClient()->m_Snap.m_LocalClientId)
			continue;
		
		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
		const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId];
		const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];

		const vec2 TargetPos = pCharacter->m_Predicted.m_Pos + normalize(tCharacter->m_Predicted.m_Pos - pCharacter->m_Predicted.m_Pos) * 28.0f * 0.75f;
		const vec2 m_Pos = tCharacter->m_Predicted.m_Pos + normalize(pCharacter->m_Predicted.m_Pos - tCharacter->m_Predicted.m_Pos) * 28.0f * 0.75f;

		const vec2 RenderPos = pCharacter->m_RenderPos;
		
		if(!InFov(g_Config.m_ClHookAimbotFov / 2, RenderPos - m_Pos))
			continue;
		
		const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;
		
		if((!GameClient()->m_Teams.SameTeam(GameClient()->m_Snap.m_LocalClientId, i)) || tCharacter->m_HookHitDisabled)
			continue;

		const float dstnce = distance(m_Pos, TargetPos);
		if(dstnce > GameClient()->m_aTuning[g_Config.m_ClDummy].m_HookLength + (28.0f * 0.5f) * 1.5f)
			continue;

		//if(Collision()->IntersectLineTeleHook(TargetPos, GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_Pos, nullptr, nullptr, nullptr) > 0)
			//continue;
		
		if(g_Config.m_ClHookAimbotIgnoreFriends && GameClient()->Friends()->IsFriend(GameClient()->m_aClients[i].m_aName, GameClient()->m_aClients[i].m_aClan, true))
			continue;
		
		const float dist = distance(TargetPos, MousePos + m_Pos);
		
		if(g_Config.m_ClHookAimbotPriority == 1) // Closest to me
		{
			if(dist < Range)
			{
				Range = dist;
				ID = i;
			}
		}	
		else if(g_Config.m_ClHookAimbotPriority == 2) // Closest to my mouse pos
		{
			if(distance(TargetPos, MousePos + m_Pos) < Range)
			{
				Range = dist;
				ID = i;
			}
		}
		else if(g_Config.m_ClHookAimbotPriority == 3) // target id freezed
		{
			if(player->Core()->m_FreezeEnd > 0 || player->Core()->m_DeepFrozen)
			{
				if(dist < Range)
				{
					Range = dist;
					ID = i;
				}	
			}	
		}
		else if(g_Config.m_ClHookAimbotPriority == 4) // target id not freezed
		{
			if(player->Core()->m_FreezeEnd <= 0)
			{
				if(dist < Range)
				{
					Range = dist;
					ID = i;
				}	
			}
		}
		else if(g_Config.m_ClHookAimbotPriority == 5) // random player
		{
			Range = dist;
			ID = i;
		}
	 
	}
	return ID;
}

vec2 CControls::NormalizeAim(vec2 TargetPos)
{
	constexpr float CameraMaxDistance = 200.f;
	const float FollowFactor = (g_Config.m_ClDyncam ? g_Config.m_ClDyncamFollowFactor : g_Config.m_ClMouseFollowfactor) / 100.f;
	const float DeadZone = g_Config.m_ClDyncam ? g_Config.m_ClDyncamDeadzone : g_Config.m_ClMouseDeadzone;
	const float MaxDistance = g_Config.m_ClMouseMaxDistance;
	const float MouseMax = std::min((FollowFactor != 0.f ? CameraMaxDistance / FollowFactor + DeadZone : MaxDistance), MaxDistance);
	const float MDistance = length(TargetPos);
	TargetPos = normalize_pre_length(TargetPos, MDistance) * MouseMax;
	TargetPos = vec2(static_cast<int>(TargetPos.x), static_cast<int>(TargetPos.y));	
	
	return TargetPos;
}

bool CControls::CanHookWithAimbot(int ID, vec2 *PredPos, int Dummy, bool DoIntersect)
{
	const int mId = GameClient()->m_aLocalIds[Dummy];

	const vec2 mPos = GameClient()->m_aClients[mId].m_Predicted.m_Pos;
	const vec2 myVel = GameClient()->m_aClients[mId].m_Predicted.m_Vel;
	
	vec2 TargetPos = GameClient()->m_aClients[ID].m_Predicted.m_Pos;
	const vec2 TargetVel = GameClient()->m_aClients[ID].m_Predicted.m_Vel;
	
	const vec2 delta = TargetPos - mPos;
	const vec2 deltaVel = TargetVel - myVel;
	
	//const auto realPing = static_cast<float>(Client()->GetPredictionTime());
	//const float ping = realPing * (50.f / 1000.f);

	const float hookSpeed = length(TargetVel) + GameClient()->m_aTuning[Dummy].m_HookFireSpeed;
	const float a = dot(deltaVel, deltaVel) - powf(hookSpeed, 2);
	const float b = 2.f * dot(deltaVel, delta);
	const float c = dot(delta, delta);

	const float sol = powf(b, 2) - 4.f * a * c;
	if(sol > 0.f)
	{
		// qTime is the same as time
		// const float qTime = (-sqrt(sol) - b) / (2 * a);
		const float time = abs(2.f * c / (sqrtf(sol) - b));
		
		const vec2 FirstPos = TargetPos;
		TargetPos += TargetVel * time;

		if(DoIntersect)
			Collision()->IntersectLine(FirstPos, TargetPos, nullptr, &TargetPos);

		//TargetPos -= mPos;
		
		*PredPos = TargetPos;
		return true;
	}


	return false;
	
}

void CControls::AutoHammer()
{
	int TargetID = -1;

	float Range = 100.0f;

	CGameWorld::CEntityIterator Iter(&GameClient()->m_PredictedWorld, GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER);
	for(Iter; CCharacter *player = dynamic_cast<CCharacter *>(Iter.Next());)
	{
		int i = player->GetId();
		if(i == GameClient()->m_Snap.m_LocalClientId)
			continue;
		
		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
		const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId];

		const vec2 TargetPos = pCharacter->m_Predicted.m_Pos + normalize(tCharacter->m_Predicted.m_Pos - pCharacter->m_Predicted.m_Pos) * 28.0f * 0.75f;
		const vec2 m_Pos = tCharacter->m_Predicted.m_Pos + normalize(pCharacter->m_Predicted.m_Pos - tCharacter->m_Predicted.m_Pos) * 28.0f * 0.75f;
		
		const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;

		//if(tCharacter->m_Predicted.m_Pos.y < pCharacter->m_Predicted.m_Pos.y)
		//	continue;

		if(player->Core()->m_FreezeEnd > 0 || player->Core()->m_DeepFrozen)
			continue;
		
		if((!GameClient()->m_Teams.SameTeam(GameClient()->m_Snap.m_LocalClientId, i)))
			continue;

		const float Distance = distance(TargetPos, m_Pos);
		const float HammerDistance = ((28.0f * 0.5f) + 28.0f) * 0.5f;
		if(Distance > HammerDistance)
			continue;

		vec2 Dir;
		if(length(pCharacter->m_Predicted.m_Pos - tCharacter->m_Predicted.m_Pos) > 0.0f)
			Dir = normalize(pCharacter->m_Predicted.m_Pos - tCharacter->m_Predicted.m_Pos);
		else
			Dir = vec2(0.f, -1.f);

		float Strength = GameClient()->m_aTuning[g_Config.m_ClDummy].m_HammerStrength;

		vec2 Temp = pCharacter->m_Predicted.m_Vel + normalize(Dir + vec2(0.f, -1.1f)) * 10.0f;
		Temp -= pCharacter->m_Predicted.m_Vel;

		vec2 Force = vec2(0.f, -1.0f) + Temp;
		Force *= Strength;

		const vec2 HammerVel = pCharacter->m_Predicted.m_Vel + Force;
		CCharacterCore Core = pCharacter->m_Predicted;
		Core.m_Vel = HammerVel;

		std::vector<CCharacterCore> TargetArray(30);
		PredictPosition(i, 30, Core, TargetArray.data());
		if(!(TargetArray.back().m_FreezeEnd > 0 || TargetArray.back().m_DeepFrozen))
			continue;
		
		if(Distance < Range)
		{
			TargetID = i;
			Range = Distance;
		}
	}

	if(TargetID >= 0)
	{
		const vec2 TargetPos = GameClient()->m_aClients[TargetID].m_Predicted.m_Pos;
		const vec2 m_Pos = GameClient()->m_PredictedChar.m_Pos;

		GetTargetPos(TargetPos - m_Pos, true);
		m_aInputData[g_Config.m_ClDummy].m_Fire += 2;
	}
}

vec2 CControls::GetEdgeAim(int TargetID, int Weapon, bool ItsHook, int Dummy)
{
	vec2 PredPos = vec2(0, 0);

	const vec2 myPos = GameClient()->m_aClients[GameClient()->m_aLocalIds[Dummy]].m_Predicted.m_Pos;

	const vec2 startTargetPos = GameClient()->m_aClients[TargetID].m_Predicted.m_Pos;
	vec2 targetPos = (ItsHook && CanHookWithAimbot(TargetID, &PredPos, g_Config.m_ClDummy, true)) ? PredPos : startTargetPos;

	// Predict hook and return, if it's impossible
	if(ItsHook && (PredictHookLine(myPos, targetPos, NormalizeAim(targetPos - myPos)) && CanHookWithAimbot(TargetID, &PredPos, g_Config.m_ClDummy, true)))
		return PredPos - myPos;
	
	if(!ItsHook && PredictWeaponLine(myPos, targetPos, NormalizeAim(targetPos - myPos), Weapon))
		return targetPos - myPos;

	const float visibleAngle = atan2(targetPos.y - myPos.y, targetPos.x - myPos.x) + pi * 0.5f;
	
    const float startAngle = visibleAngle;
    const float endAngle = pi + visibleAngle;
	const float accuracy = 1.f / (float)g_Config.m_ClAimbotAccuracy;
    const int totalIterations = static_cast<int>((endAngle - startAngle) / accuracy + 1);		

	constexpr int hitPointsMax = 32;
	concurrency::concurrent_vector<vec2> hitPoints;
	
	concurrency::parallel_for(0, totalIterations, [&](int idx)
	{
		const float i = startAngle + idx * accuracy;
		
		// Return if we have enough hitpoints
		if(hitPoints.size() >= hitPointsMax)
			return;

		// Convert desired angle(hitpoint) to Cartesian coordinates
		auto pos = vec2(static_cast<int>(targetPos.x + cosf(i) * 28.0f),
			static_cast<int>(targetPos.y + sinf(i) * 28.0f));
		const vec2 dir = NormalizeAim(pos - myPos);

		if(ItsHook && PredictHookLine(myPos, targetPos, dir))
			hitPoints.push_back(dir);

		else if(PredictWeaponLine(myPos, targetPos, dir, Weapon))
			hitPoints.push_back(dir);
	});

	// If hitpoints were found
	// return the best(i.e. middle) hitpoint position
	if(hitPoints.size() > 0)
	{
		// Calculate the middle index of `hitPoints` array
		const int middleIndex = (hitPoints.size() - 1) / 2;	
		return hitPoints[middleIndex];
	}
	return vec2(0, 0);	
}

void CControls::Aimbot()
{
    const int CurrentWeapon = GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_Predicted.m_ActiveWeapon;
	if(CanFire())
	{
		if(g_Config.m_ClAutoHammer && CurrentWeapon == WEAPON_HAMMER)
			AutoHammer();

		if(m_aInputData[g_Config.m_ClDummy].m_Fire&1)
		{
			if(g_Config.m_ClGrenadeAimbot && CurrentWeapon == WEAPON_GRENADE)
			{
				double angle = 0;
				vec2 PlayerPos = GrenadeAimbot();
				if(PlayerPos != vec2(0,0))
				{
					GetTargetPos(PlayerPos, IsSilence(WEAPON_GRENADE, false));
			 	}
			}
			if(g_Config.m_ClGunAimbot && CurrentWeapon == WEAPON_GUN)
			{
				
				int TargetID = GetWeaponAimbot(WEAPON_GUN);
				if(TargetID >= 0)
				{
				
					vec2 mPos = GameClient()->m_PredictedChar.m_Pos;
					vec2 myVel = GameClient()->m_PredictedChar.m_Vel;
					
					vec2 TargetPos = GameClient()->m_aClients[TargetID].m_Predicted.m_Pos;
					vec2 TargetVel = GameClient()->m_aClients[TargetID].m_Predicted.m_Vel;
					
					const vec2 delta = TargetPos - mPos;
					const vec2 deltaVel = TargetVel - myVel;
					
					//const auto realPing = static_cast<float>(Client()->GetPredictionTime());
					//const float ping = realPing * (50.f / 1000.f);

					const float gunSpeed = sqrtf(GameClient()->m_aTuning[g_Config.m_ClDummy].m_GunSpeed);
					const float a = dot(deltaVel, deltaVel) - powf(gunSpeed, 2);
					const float b = 2.f * dot(delta, deltaVel);
					const float c = dot(delta, delta);

					const float sol = powf(b, 2) - 4.f * a * c;
					if(sol > 0.f)
					{
						// qTime is the same as time
						// const float qTime = (-sqrt(sol) - b) / (2 * a);
						const float time = abs(2.f * c / (sqrtf(sol) - b));
						
						//const float time1 = (-b - sqrtf(sol)) / (2.f * a);
						//const float time2 = (-b + sqrtf(sol)) / (2.f * a);
						//const float finalTime = time1 < time2 ? time1 : time2;
						
						TargetPos += TargetVel * time;
						TargetPos -= mPos;
						
						GetTargetPos(NormalizeAim(TargetPos), IsSilence(WEAPON_GUN, false));
					}
				}

			}
			else
			{
				int CurrentID = GetWeaponAimbot(CurrentWeapon);
				vec2 TargetPos = vec2(0, 0);
				if(CurrentID >= 0)
					TargetPos = GetEdgeAim(CurrentID, CurrentWeapon, false);
				
				if(TargetPos != vec2(0,0) && CurrentID >= 0)
				{						
					GetTargetPos(NormalizeAim(TargetPos), IsSilence(CurrentWeapon, false));
				}
			}
		}
	}
		
    if(g_Config.m_ClHookAimbot && m_aInputData[g_Config.m_ClDummy].m_Hook&1 && GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_HookState != 5)
    {
		int ID = GetHookAimbotID();
		if(ID >= 0)
		{
			const vec2 TargetPos = GetEdgeAim(ID, CurrentWeapon, true);
			if(TargetPos != vec2(0, 0))
			{
				GetTargetPos(NormalizeAim(TargetPos), IsSilence(WEAPON_SELF, true));
				//MouseMovePos = NormalizeAim(TargetPos);
				//ItsHook = true;
			}
		}
	   
    }
	
	/*
	if(MouseMovePos != vec2(0, 0) && ItsHook)
	{	
		vec2 CursorPos = GameClient()->m_PredictedChar.m_Pos + vec2(m_aInputData[g_Config.m_ClDummy].m_TargetX, m_aInputData[g_Config.m_ClDummy].m_TargetY);
		vec2 TargetDir = normalize(MouseMovePos - CursorPos);

		static float dist = distance(CursorPos, MouseMovePos);
		static vec2 m_aPrevMousePos = CursorPos;

		//m_aPrevMousePos = m_aMousePos[g_Config.m_ClDummy];
		//m_aMousePos[g_Config.m_ClDummy] += TargetDir * (dist / 5.0f) ;

		vec2 MovePos = (CursorPos + TargetDir * (dist / 5.0f)) - CursorPos;

		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)MovePos.x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)MovePos.y;

		m_aInputData[g_Config.m_ClDummy].m_Hook = 0;
		CursorPos = GameClient()->m_PredictedChar.m_Pos + vec2(m_aInputData[g_Config.m_ClDummy].m_TargetX, m_aInputData[g_Config.m_ClDummy].m_TargetY);
		
		vec2 PlayerPos;
		if(HitCharacter(GameClient()->m_PredictedChar.m_Pos, CursorPos, MouseMovePos, 30.0f))
		{
			m_aInputData[g_Config.m_ClDummy].m_Hook = 1;
			ItsHook = false;
			MouseMovePos = vec2(0,0);
		}
		
	}
	*/
}
