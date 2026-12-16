//created by GhoulKaneki

#include "../controls.h"

#include <base/vmath.h>

#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <game/client/prediction/entities/character.h>

void CControls::AutoAled()
{
	if(!g_Config.m_ClAutoAled || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_FreezeEnd > 0 || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Predicted.m_ActiveWeapon != WEAPON_HAMMER || GameClient()->m_aClients[GameClient()->m_aLocalIds[g_Config.m_ClDummy]].m_Invincible)
		return;
	
	int ID = -1;
	float Range = 100000.f;

	const vec2 m_Pos = GameClient()->m_PredictedChar.m_Pos;
	const int LocalId = GameClient()->m_Snap.m_LocalClientId;
	
	auto *player = dynamic_cast<CCharacter *>(GameClient()->m_PredictedWorld.FindFirst(GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER));
	for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
	{
		const int i = player->GetId();
		if(i == LocalId)
			continue;
		
		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
		const vec2 TPos = player->GetPos();
		const vec2 TargetPos = TPos + normalize(m_Pos - TPos) * 28.0f * 0.75f;
		const vec2 ProjStartPos = m_Pos + normalize(TPos - m_Pos) * 28.0f * 0.75f;
		
		const CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[LocalId];
		const CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		
		const bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		const bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;
		
		if(tCharacter->m_HammerHitDisabled)
			continue;
		
		if(player->Core()->m_FreezeEnd == 0 || player->Core()->m_IsInFreeze)
			continue;
		
		if(!GameClient()->m_Teams.SameTeam(LocalId, i))
			continue;

		constexpr float HammerDistance = ((28.0f * 0.5f) + 28.0f) * 0.5f;
		if(distance(TargetPos, ProjStartPos) > HammerDistance)
			continue;

		if(Collision()->IntersectFreeze(TargetPos, ProjStartPos, nullptr, nullptr) != TILE_FREEZE)
			continue;	
		
		const float dist = distance(TargetPos, ProjStartPos);
		if(dist < Range)
		{
			Range = dist;
			ID = i;
		}
	}

	if(ID >= 0)
	{
		const vec2 TargetPos = GameClient()->m_aClients[ID].m_Predicted.m_Pos;
		
		GetTargetPos(NormalizeAim(TargetPos - m_Pos), true);
		Fire();
		
	}
}