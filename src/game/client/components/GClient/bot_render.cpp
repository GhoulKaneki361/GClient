//made by GhoulKaneki

#include <game/client/gameclient.h>

#include "bot_render.h"
#include <game/client/animstate.h>
#include <game/client/components/controls.h>

#include <base/math.h>
#include <base/vmath.h>
#include <vector>

#include <engine/shared/config.h>

#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/entities/projectile.h>
#include <game/client/prediction/entities/laser.h>

#include <game/client/projectile_data.h>
#include <game/client/laser_data.h>

void CGClientRender::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	if(g_Config.m_ClFlybot) 
	{
		constexpr ColorRGBA SUPERMEGACOLOR(1.0f, 0.0f, 0.0f, 0.5f);
		const vec2 &TargetPos = GameClient()->m_Controls.m_FlybotPos;
		GameClient()->m_Controls.DrawCircle(TargetPos, 14.0f, SUPERMEGACOLOR);
	}

	if(g_Config.m_ClJetRide) 
	{
		constexpr ColorRGBA SUPERMEGACOLOR(1.0f, 0.0f, 0.0f, 0.5f);
		const vec2 &TargetPos = GameClient()->m_Controls.m_JetRidePos;
		GameClient()->m_Controls.DrawCircle(TargetPos, 14.0f, SUPERMEGACOLOR);
	}

	if(GameClient()->m_Controls.m_EdgeDebug != vec2(0, 0))
	{
		constexpr ColorRGBA SUPERMEGACOLOR(1.0f, 0.0f, 0.0f, 0.5f);
		const vec2 &TargetPos = GameClient()->m_Controls.m_EdgeDebug;
		GameClient()->m_Controls.DrawCircle(TargetPos, 14.0f, SUPERMEGACOLOR);
	}

	GameClient()->m_Controls.DrawFov();

	GameClient()->m_TasRecorder.DrawPlaybackLines();

	GameClient()->m_Controls.DrawFov();

	if(g_Config.m_ClRenderESP)
	{
		const int HookID = GameClient()->m_Controls.GetHookAimbotID();
		const int WeaponID = GameClient()->m_Controls.GetWeaponAimbot(GameClient()->m_PredictedChar.m_ActiveWeapon);

		const ColorRGBA HookColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClRenderESPHook));
		const ColorRGBA WeaponColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClRenderESPWeapon));

		float BoxSize = 28.0f; // + 2.0f to size if have hook and weapon id

		if(HookID >= 0)
		{
			GameClient()->m_Controls.DrawBox(GameClient()->m_aClients[HookID].m_RenderPos, BoxSize, HookColor);
		}

		if(WeaponID >= 0)
		{
			BoxSize += 2.0f;
			GameClient()->m_Controls.DrawBox(GameClient()->m_aClients[HookID].m_RenderPos, BoxSize, WeaponColor);
		}

	}

	// if(g_Config.m_ClRenderSmokeTrail)
	// {
	// 	if(GameClient()->m_Teams.Team(GameClient()->m_Snap.m_LocalClientId) != TEAM_SPECTATORS)
	// 	{
	// 		const vec2 Pos = GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_RenderPos;
	// 		const vec2 Vel = GameClient()->m_PredictedChar.m_Vel;

	// 		GameClient()->m_Effects.SmokeTrail(Pos, Vel, 1.0f, 0.0f);
	// 	}
	// }

	/*
	if(EdgeDebug != vec2(0,0))
	{
		DrawCircle(EdgeDebug, 28.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));
	}

	if(m_LaserPosAtTime != vec2(0,0))
	{
		DrawCircle(m_LaserPosAtTime, 24.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));
	}	

	if(m_LaserLines.size() > 0)
	{
		//for(int i = 0; i < m_LaserLines.size(); i++)
		//{
		//	DrawLine(vec2(m_LaserLines[i].m_X0, m_LaserLines[i].m_Y0), vec2(m_LaserLines[i].m_X1, m_LaserLines[i].m_Y1), ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));
		//}

		DrawLine(GameClient()->m_PredictedChar.m_Pos + normalize(vec2(m_LaserLines[0].m_X1, m_LaserLines[0].m_Y1) - vec2(m_LaserLines[0].m_X0, m_LaserLines[0].m_Y0)) * 100.0f, GameClient()->m_PredictedChar.m_Pos, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));

	}

	if(m_ShotgunDebugPos.size() > 0)
	{
		for(int i = 0; i < m_ShotgunDebugPos.size(); i++)
		{
			DrawCircle(m_ShotgunDebugPos[i], 28.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));
		}
	}
	*/

	/*
	vec2 musor;
	vec2 PredictedPos[15];
	std::vector<IGraphics::CLineItem> m_LaserLines = GetLaserLines(GameClient()->m_PredictedChar.m_Pos, m_aMousePos[g_Config.m_ClDummy], GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach, -1);
	int BounceHit = 0;
	for(int i = 0; i < m_LaserLines.size(); i++)
	{
		if(GameClient()->IntersectCharacter(vec2(m_LaserLines[i].m_X0, m_LaserLines[i].m_Y0), vec2(m_LaserLines[i].m_X1, m_LaserLines[i].m_Y1), musor, -1));
		{
			BounceHit = i;
			break;
		}

	}


	PredictShotgunHit(GameClient()->m_PredictedChar.m_Pos, GameClient()->m_PredictedChar.m_Vel, m_aInputData[g_Config.m_ClDummy], GameClient()->m_aLocalIds[g_Config.m_ClDummy], vec2(m_LaserLines[BounceHit].m_X1, m_LaserLines[BounceHit].m_Y1) - vec2(m_LaserLines[BounceHit].m_X0, m_LaserLines[BounceHit].m_Y0), musor, 15, PredictedPos);
	DrawCircle(PredictedPos[14], 28.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));

	*/
	if(g_Config.m_ClFngTracers)
	{
		//Found tees
		int LocalID = GameClient()->m_Snap.m_LocalClientId;
		float Distance = 1337.0f * 1337.0f;
		std::vector<int> m_Ids;

		CCharacter *Chr = GameClient()->m_PredictedWorld.GetCharacterById(GameClient()->m_Snap.m_LocalClientId);
		if(!Chr)
			return;

		auto *player = dynamic_cast<CCharacter *>(GameClient()->m_PredictedWorld.FindFirst(GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER));
		for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
		{
			int i = player->GetId();
			if(i == LocalID)
				continue;

			if(!GameClient()->m_aClients[i].m_Active)
				continue;

			CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[LocalID];
			CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
			
			bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
			bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
			
			if(IsOneSolo || IsOneSpec)
				continue;
			
			if((g_Config.m_ClFngTeammode && player->m_GameTeam == Chr->m_GameTeam))
				continue;

			if(player->Core()->m_FreezeEnd != 0 || player->Core()->m_IsInFreeze || player->Core()->m_DeepFrozen || player->m_LastSnapWeapon == WEAPON_NINJA) // Weapon Ninja for old version fng
				continue;

			m_Ids.push_back(i);
		}

		for(int i = 0; i < m_Ids.size(); i++)
		{
			GameClient()->m_Controls.DrawLine(GameClient()->m_aClients[LocalID].m_RenderPos + normalize(GameClient()->m_aClients[m_Ids[i]].m_RenderPos - GameClient()->m_aClients[LocalID].m_RenderPos) * 28.0f, GameClient()->m_aClients[m_Ids[i]].m_RenderPos, ColorRGBA(1.0f, 0.0f, 0.0f, 0.5f));
		}
		
	}

	if(g_Config.m_ClTrajectoryGun || g_Config.m_ClTrajectoryShotgun || g_Config.m_ClTrajectoryGrenade || g_Config.m_ClTrajectoryLaser)
	{

		float Alpha = g_Config.m_ClRenderTrajectoryAlpha / 100.0f;

		CGameWorld m_LaserWorld;
		if(GameClient()->m_TasRecorder.IsInWorld())
			m_LaserWorld.CopyWorld(GameClient()->m_TasRecorder.m_TasWorld.get());
		else
			m_LaserWorld.CopyWorld(&GameClient()->m_PredictedWorld);

		for(auto *pProj = (CProjectile *)m_LaserWorld.FindFirst(CGameWorld::ENTTYPE_PROJECTILE); pProj; pProj = (CProjectile *)pProj->NextEntity())
		{
			if(pProj->m_Number > 0 || pProj->GetOwner() != GameClient()->m_Snap.m_LocalClientId || (!g_Config.m_ClTrajectoryGrenade && pProj->GetType() == WEAPON_GRENADE) || (!g_Config.m_ClTrajectoryGun && pProj->GetType() == WEAPON_GUN))
				continue;

			CProjectileData Data = pProj->GetData();
			std::vector<IGraphics::CLineItem> m_Lines = GameClient()->m_Controls.GetProjectileLines(pProj, WEAPON_GRENADE);

			for(int i = 0; i < m_Lines.size(); i++)
			{
				GameClient()->m_Controls.DrawLine(vec2(m_Lines[i].m_X0, m_Lines[i].m_Y0), vec2(m_Lines[i].m_X1, m_Lines[i].m_Y1), ColorRGBA(1.0f, 0.0f, 0.0f, Alpha));
			}

		}
		for(CEntity *pEnt = m_LaserWorld.FindFirst(CGameWorld::ENTTYPE_LASER); pEnt; pEnt = pEnt->NextEntity())
		{
			auto *const pLaser = dynamic_cast<CLaser *>(pEnt);
			if(!pLaser || pLaser->GetOwner() != GameClient()->m_Snap.m_LocalClientId || (!g_Config.m_ClTrajectoryLaser && pLaser->GetType() == WEAPON_LASER) || (!g_Config.m_ClTrajectoryShotgun && pLaser->GetType() == WEAPON_SHOTGUN))
				continue;

			CLaserData Data = pLaser->GetData();
			std::vector<IGraphics::CLineItem> m_Lines = GameClient()->m_AutoUnfreeze.GetLaserLines(Data.m_To, Data.m_To - Data.m_From, pLaser->GetEnergy());

			for(int i = 0; i < m_Lines.size(); i++)
			{
				GameClient()->m_Controls.DrawLine(vec2(m_Lines[i].m_X0, m_Lines[i].m_Y0), vec2(m_Lines[i].m_X1, m_Lines[i].m_Y1), ColorRGBA(1.0f, 0.0f, 0.0f, Alpha));
			}
		}
	}

	if(g_Config.m_ClRenderLaserLines || g_Config.m_ClRenderShotgunLines || g_Config.m_ClRenderGrenadeLines || g_Config.m_ClRenderGunLines)
	{
		const float Alpha = g_Config.m_ClRenderWeaponLinesAlpha / 100.0f;
		const ColorRGBA Laser(1.0f, 0.0f, 0.0f, Alpha);

		if(g_Config.m_ClRenderLaserLines && GameClient()->m_Snap.m_aCharacters[GameClient()->m_Snap.m_LocalClientId].m_Cur.m_Weapon == WEAPON_LASER)
		{
			const std::vector<IGraphics::CLineItem> LaserLines = GameClient()->m_AutoUnfreeze.GetLaserLines(GameClient()->m_LocalCharacterPos + normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]) * 28, GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy], GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28);
			for(int i = 0; i < LaserLines.size(); i++)
			{
				GameClient()->m_Controls.DrawLine(vec2(LaserLines[i].m_X0, LaserLines[i].m_Y0), vec2(LaserLines[i].m_X1, LaserLines[i].m_Y1), Laser);
			}

		}
		
		if(g_Config.m_ClRenderShotgunLines && GameClient()->m_Snap.m_aCharacters[GameClient()->m_Snap.m_LocalClientId].m_Cur.m_Weapon == WEAPON_SHOTGUN)
		{
			const std::vector<IGraphics::CLineItem> LaserLines = GameClient()->m_AutoUnfreeze.GetLaserLines(GameClient()->m_LocalCharacterPos + normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]) * 28.f * 0.75f, GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy], GameClient()->m_aTuning[g_Config.m_ClDummy].m_LaserReach - 28);
			for(int i = 0; i < (int)LaserLines.size(); i++)
			{
				GameClient()->m_Controls.DrawLine(vec2(LaserLines[i].m_X0, LaserLines[i].m_Y0), vec2(LaserLines[i].m_X1, LaserLines[i].m_Y1), Laser);
			}

		}
		
		int CurrentWeapon = GameClient()->m_Snap.m_aCharacters[GameClient()->m_Snap.m_LocalClientId].m_Cur.m_Weapon;
		if(g_Config.m_ClRenderGrenadeLines && CurrentWeapon == WEAPON_GRENADE)
		{		
			const std::vector<IGraphics::CLineItem> Lines = GameClient()->m_Controls.GetProjectileLines(GameClient()->m_LocalCharacterPos + normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]) * 28.0f * 0.75f, normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]), WEAPON_GRENADE);
			for(int i = 0; i < (int)Lines.size(); i++)
			{
				GameClient()->m_Controls.DrawLine(vec2(Lines[i].m_X0, Lines[i].m_Y0), vec2(Lines[i].m_X1, Lines[i].m_Y1), Laser);
			}
			
		}
		
		if(g_Config.m_ClRenderGunLines && CurrentWeapon == WEAPON_GUN)
		{
			const std::vector<IGraphics::CLineItem> Lines = GameClient()->m_Controls.GetProjectileLines(GameClient()->m_LocalCharacterPos + normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]) * 28.0f * 0.75f, normalize(GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy]), WEAPON_GUN);
			for(int i = 0; i < (int)Lines.size(); i++)
			{
				GameClient()->m_Controls.DrawLine(vec2(Lines[i].m_X0, Lines[i].m_Y0), vec2(Lines[i].m_X1, Lines[i].m_Y1), Laser);
			}			
		}
	}

	if(g_Config.m_ClPredictionPositions)
	{
		const int Ticks = g_Config.m_ClPredictionPositionsTicks;
		const ColorRGBA GreenColor(0.0f, 1.0f, 0.0f, 0.5f);

		std::vector<CCharacterCore> Array(Ticks);
		GameClient()->m_Controls.PredictPosition(GameClient()->m_Snap.m_LocalClientId, Ticks, Array.data());

		for(int i = 0; i < Array.size(); i++)
		{
			const float Darkest = 1.0f - ((float)i / (float)(Array.size() - 1));

			ColorRGBA color = GreenColor.Multiply(Darkest);
			if(Array[i].m_FreezeEnd != 0)
				color = ColorRGBA(1.0f, 0.0f, 0.0f, 0.5f);

			GameClient()->m_Controls.DrawFullCircle(Array[i].m_Pos, 4.0f, color);
		}
		//RenderTools()->RenderTee(CAnimState::GetIdle(), &GameClient()->m_aClients[GameClient()->m_Snap.m_LocalClientId].m_RenderInfo, EMOTE_NORMAL, vec2(0.0f, 0.1f), Array.back->m_Pos, 40.0f / 100.0f);
	}
}