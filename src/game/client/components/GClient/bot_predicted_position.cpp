//Created By GhoulKaneki

#include "../controls.h"

#include <math.h>
#include <base/vmath.h>
#include <vector>
#include <omp.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <game/gamecore.h>
#include <engine/keys.h>
#include <engine/input.h>

#include <game/mapitems.h>
#include <game/teamscore.h>

#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/gameworld.h>

#include <limits>

void CControls::EmulateTick(vec2 StartPos, vec2 StartVel, int ID, CNetObj_PlayerInput CurrentInput, int t, vec2 *m_pArray, bool UseInput, bool *m_FreezeArray)
{
	
	vec2 m_Pos = StartPos;
	vec2 m_Vel = StartVel;
	bool m_NewHook = false;
	vec2 m_HookPos = GameClient()->m_aClients[ID].m_Predicted.m_HookPos;
	vec2 m_HookDir = vec2(0, 0);
	vec2 m_HookTeleBase = vec2(0, 0);
	int m_HookTick = GameClient()->m_aClients[ID].m_Predicted.m_HookTick;
	int m_HookState = GameClient()->m_aClients[ID].m_Predicted.m_HookState;
	int m_Direction = CurrentInput.m_Direction;
	int m_Hook = CurrentInput.m_Hook;
	int m_Jump = CurrentInput.m_Jump;
	int m_HookedPlayer = GameClient()->m_aClients[ID].m_Predicted.HookedPlayer();
	int m_Angle = GameClient()->m_aClients[ID].m_Predicted.m_Angle;
	//SetHookedPlayer(-1);
	//m_AttachedPlayers.clear();
	int m_Jumped = GameClient()->m_aClients[ID].m_Predicted.m_Jumped;
	int m_JumpedTotal = GameClient()->m_aClients[ID].m_Predicted.m_JumpedTotal;
	int m_Jumps = GameClient()->m_aClients[ID].m_Predicted.m_Jumps;
	int m_TriggeredEvents = 0;
	int m_MoveRestrictions = 0;
	
	bool m_Reset;
	bool m_Super = GameClient()->m_aClients[ID].m_Super;
	bool m_Invincible = GameClient()->m_aClients[ID].m_Invincible;

	// int m_FreezeEnd = GameClient()->m_aClients[ID].m_Predicted.m_FreezeEnd;
	// int m_FreezeStart = GameClient()->m_aClients[ID].m_Predicted.m_FreezeStart;
	bool m_IsInFreeze = GameClient()->m_aClients[ID].m_Predicted.m_IsInFreeze;

	// never initialize both to 0
	int m_TargetX = CurrentInput.m_TargetX;
	int m_TargetY = CurrentInput.m_TargetY;	
	
	int StartTick = Client()->GameTick(g_Config.m_ClDummy) <= 0 ? 1 : Client()->GameTick(g_Config.m_ClDummy);
	int EndTick = StartTick + t;

	for(int Ticks = StartTick; Ticks < EndTick; Ticks++)
	{
		
		int TuneZone = Collision()->IsTune(Collision()->GetMapIndex(m_Pos));
		
		m_MoveRestrictions = 0/*Collision()->GetMoveRestrictions(IsSwitchActiveCb, CCharacterCore(), m_Pos)*/;
		m_TriggeredEvents = 0;

		// get ground state
		bool Grounded = Collision()->CheckPoint(m_Pos.x + 28.f / 2, m_Pos.y + 28.f / 2 + 5) || Collision()->CheckPoint(m_Pos.x - 28.f / 2, m_Pos.y + 28.f / 2 + 5) || ((Collision()->GetMoveRestrictions(m_Pos + vec2(0, 28.0f / 2 + 4), 0.0f) & CANTMOVE_DOWN) != 0);
		vec2 TargetDirection = normalize(vec2(m_TargetX, m_TargetY));

		m_Vel.y += GameClient()->GetTuning(TuneZone)->m_Gravity;

		float MaxSpeed = Grounded ? GameClient()->GetTuning(TuneZone)->m_GroundControlSpeed : GameClient()->GetTuning(TuneZone)->m_AirControlSpeed;
		float Accel = Grounded ? GameClient()->GetTuning(TuneZone)->m_GroundControlAccel : GameClient()->GetTuning(TuneZone)->m_AirControlAccel;
		float Friction = Grounded ? GameClient()->GetTuning(TuneZone)->m_GroundFriction : GameClient()->GetTuning(TuneZone)->m_AirFriction;

		// setup angle
		float TmpAngle = std::atan2(m_TargetY, m_TargetX);
		if(TmpAngle < -(pi / 2.0f))
		{
			m_Angle = (int)((TmpAngle + (2.0f * pi)) * 256.0f);
		}
		else
		{
			m_Angle = (int)(TmpAngle * 256.0f);
		}

		// Special jump cases:
		// m_Jumps == -1: A tee may only make one ground jump. Second jumped bit is always set
		// m_Jumps == 0: A tee may not make a jump. Second jumped bit is always set
		// m_Jumps == 1: A tee may do either a ground jump or an air jump. Second jumped bit is set after the first jump
		// The second jumped bit can be overridden by special tiles so that the tee can nevertheless jump.

		// handle jump
		if(m_Jump)
		{
			if(!(m_Jumped & 1))
			{
				if(Grounded && (!(m_Jumped & 2) || m_Jumps != 0))
				{
					m_Vel.y = -GameClient()->GetTuning(TuneZone)->m_GroundJumpImpulse;
					if(m_Jumps > 1)
					{
						m_Jumped |= 1;
					}
					else
					{
						m_Jumped |= 3;
					}
					m_JumpedTotal = 0;
				}
				else if(!(m_Jumped & 2))
				{
					m_Vel.y = -GameClient()->GetTuning(TuneZone)->m_AirJumpImpulse;
					m_Jumped |= 3;
					m_JumpedTotal++;
				}
			}
		}
		else
		{
			m_Jumped &= ~1;
		}

		// handle hook
		if(m_Hook)
		{
			if(m_HookState == HOOK_IDLE)
			{
				m_HookState = HOOK_FLYING;
				m_HookPos = m_Pos + TargetDirection * 28.f * 1.5f;
				m_HookDir = TargetDirection;
				//SetHookedPlayer(-1);
				m_HookTick = (float)SERVER_TICK_SPEED * (1.25f - GameClient()->GetTuning(TuneZone)->m_HookDuration);
			}
		}
		else
		{
			//SetHookedPlayer(-1);
			m_HookState = HOOK_IDLE;
			m_HookPos = m_Pos;
		}
		
		int Index = Collision()->GetPureMapIndex(m_Pos.x, m_Pos.y);
		if(Collision()->IsSpeedup(Index))
		{
			vec2 Direction, TempVel = m_Vel;
			int Force, Type, MSpeed = 0;
			Collision()->GetSpeedup(Index, &Direction, &Force, &MSpeed, &Type);

			if(Type == TILE_SPEED_BOOST_OLD)
			{
				float TeeAngle, SpeederAngle, DiffAngle, SpeedLeft, TeeSpeed;
				if(Force == 255 && MSpeed)
				{
					m_Vel = Direction * (MSpeed / 5);
				}
				else
				{
					if(MSpeed > 0 && MSpeed < 5)
						MSpeed = 5;
					if(MSpeed > 0)
					{
						if(Direction.x > 0.0000001f)
							SpeederAngle = -std::atan(Direction.y / Direction.x);
						else if(Direction.x < 0.0000001f)
							SpeederAngle = std::atan(Direction.y / Direction.x) + 2.0f * std::asin(1.0f);
						else if(Direction.y > 0.0000001f)
							SpeederAngle = std::asin(1.0f);
						else
							SpeederAngle = std::asin(-1.0f);

						if(SpeederAngle < 0)
							SpeederAngle = 4.0f * std::asin(1.0f) + SpeederAngle;

						if(TempVel.x > 0.0000001f)
							TeeAngle = -std::atan(TempVel.y / TempVel.x);
						else if(TempVel.x < 0.0000001f)
							TeeAngle = std::atan(TempVel.y / TempVel.x) + 2.0f * std::asin(1.0f);
						else if(TempVel.y > 0.0000001f)
							TeeAngle = std::asin(1.0f);
						else
							TeeAngle = std::asin(-1.0f);

						if(TeeAngle < 0)
							TeeAngle = 4.0f * std::asin(1.0f) + TeeAngle;

						TeeSpeed = std::sqrt(std::pow(TempVel.x, 2) + std::pow(TempVel.y, 2));

						DiffAngle = SpeederAngle - TeeAngle;
						SpeedLeft = MSpeed / 5.0f - std::cos(DiffAngle) * TeeSpeed;
						if(absolute((int)SpeedLeft) > Force && SpeedLeft > 0.0000001f)
							TempVel += Direction * Force;
						else if(absolute((int)SpeedLeft) > Force)
							TempVel += Direction * -Force;
						else
							TempVel += Direction * SpeedLeft;
					}
					else
						TempVel += Direction * Force;

					m_Vel = ClampVel(m_MoveRestrictions, TempVel);
				}
			}
			else if(Type == TILE_SPEED_BOOST)
			{
				constexpr float MaxSpeedScale = 5.0f;
				if(MSpeed == 0)
				{
					float MaxRampSpeed = GameClient()->GetTuning(TuneZone)->m_VelrampRange / (50 * log(std::max((float)GameClient()->GetTuning(TuneZone)->m_VelrampCurvature, 1.01f)));
					MSpeed = std::max(MaxRampSpeed, GameClient()->GetTuning(TuneZone)->m_VelrampStart / 50) * MaxSpeedScale;
				}

				// (signed) length of projection
				float CurrentDirectionalSpeed = dot(Direction, m_Vel);
				float TempMaxSpeed = MSpeed / MaxSpeedScale;
				if(CurrentDirectionalSpeed + Force > TempMaxSpeed)
					TempVel += Direction * (TempMaxSpeed - CurrentDirectionalSpeed);
				else
					TempVel += Direction * Force;

				m_Vel = ClampVel(m_MoveRestrictions, TempVel);
			}
		}

		// handle jumping
		// 1 bit = to keep track if a jump has been made on this input (player is holding space bar)
		// 2 bit = to track if all air-jumps have been used up (tee gets dark feet)
		if(Grounded)
		{
			m_Jumped &= ~2;
			m_JumpedTotal = 0;
		}
		
		if(IsFreeze(round_to_int(m_Pos.x), round_to_int(m_Pos.y)) && !(m_Super || m_Invincible))
		{
			m_Direction = 0;
			//SetHookedPlayer(-1);
			m_HookedPlayer = -1;
			m_Jump = 0;
			m_Hook = 0;
			m_HookState = HOOK_IDLE;
			m_HookPos = m_Pos;
			m_IsInFreeze = true;
			// m_IsInFreeze = true;
			// if(Ticks % 50 == 0 && m_FreezeEnd > 0)
			// {
			// 	m_FreezeEnd += 50;
			// }
			// if(m_FreezeEnd == 0)
			// {
			// 	m_FreezeEnd = Ticks + 150;
			// 	m_FreezeStart = Ticks;
			// }
		}
		// else
		// {
		// 	m_IsInFreeze = false;
		// 	if(Ticks > m_FreezeEnd)
		// 	{
		// 		m_FreezeStart = 0;
		// 		m_FreezeEnd = 0;
		// 	}
		// }
		
		if(Collision()->GetAnyTile(round_to_int(m_Pos.x), round_to_int(m_Pos.y)) == TILE_UNFREEZE && m_IsInFreeze)
		{
			m_IsInFreeze = false;
			m_Direction = CurrentInput.m_Direction;
			m_Jump = CurrentInput.m_Jump;
			//m_HookedPlayer = GameClient()->m_aClients[ID].m_Predicted.HookedPlayer();

		}


		// add the speed modification according to players wanted direction
		if(m_Direction < 0)
			m_Vel.x = SaturatedAdd(-MaxSpeed, MaxSpeed, m_Vel.x, -Accel);
		if(m_Direction > 0)
			m_Vel.x = SaturatedAdd(-MaxSpeed, MaxSpeed, m_Vel.x, Accel);
		if(m_Direction == 0)
			m_Vel.x *= Friction;

		// do hook
		if(m_HookState == HOOK_IDLE)
		{
			//SetHookedPlayer(-1);
			m_HookPos = m_Pos;
		}
		else if(m_HookState >= HOOK_RETRACT_START && m_HookState < HOOK_RETRACT_END)
		{
			m_HookState++;
		}
		else if(m_HookState == HOOK_RETRACT_END)
		{
			m_HookState = HOOK_RETRACTED;
		}
		else if(m_HookState == HOOK_FLYING)
		{
			vec2 HookBase = m_Pos;
			if(m_NewHook)
			{
				HookBase = m_HookTeleBase;
			}
			vec2 NewPos = m_HookPos + m_HookDir * GameClient()->GetTuning(TuneZone)->m_HookFireSpeed;
			if(distance(HookBase, NewPos) > GameClient()->GetTuning(TuneZone)->m_HookLength)
			{
				m_HookState = HOOK_RETRACT_START;
				NewPos = HookBase + normalize(NewPos - HookBase) * GameClient()->GetTuning(TuneZone)->m_HookLength;
				m_Reset = true;
			}

			// make sure that the hook doesn't go though the ground
			bool GoingToHitGround = false;
			bool GoingToRetract = false;
			bool GoingThroughTele = false;
			int TeleNr = 0;
			int Hit = Collision()->IntersectLineTeleHook(m_HookPos, NewPos, &NewPos, nullptr, &TeleNr);

			if(Hit)
			{
				if(Hit == TILE_NOHOOK)
					GoingToRetract = true;
				else if(Hit == TILE_TELEINHOOK)
					GoingThroughTele = true;
				else
					GoingToHitGround = true;
				m_Reset = true;
			}

			/*
			// Check against other players first
			if(!m_HookHitDisabled && m_pWorld && m_Tuning.m_PlayerHooking && (m_HookState == HOOK_FLYING || !m_NewHook))
			{
				float Distance = 0.0f;
				for(int i = 0; i < MAX_CLIENTS; i++)
				{
					CCharacterCore *pCharCore = m_pWorld->m_apCharacters[i];
					if(!pCharCore || pCharCore == this || (!(m_Super || pCharCore->m_Super) && ((m_Id != -1 && !m_pTeams->CanCollide(i, m_Id)) || pCharCore->m_Solo || m_Solo)))
						continue;

					vec2 ClosestPoint;
					if(closest_point_on_line(m_HookPos, NewPos, pCharCore->m_Pos, ClosestPoint))
					{
						if(distance(pCharCore->m_Pos, ClosestPoint) < PhysicalSize() + 2.0f)
						{
							if(m_HookedPlayer == -1 || distance(m_HookPos, pCharCore->m_Pos) < Distance)
							{
								m_TriggeredEvents |= COREEVENT_HOOK_ATTACH_PLAYER;
								m_HookState = HOOK_GRABBED;
								SetHookedPlayer(i);
								Distance = distance(m_HookPos, pCharCore->m_Pos);
							}
						}
					}
				}
			}
			
			*/

			if(m_HookState == HOOK_FLYING)
			{
				// check against ground
				if(GoingToHitGround)
				{
					m_HookState = HOOK_GRABBED;
				}
				else if(GoingToRetract)
				{
					m_HookState = HOOK_RETRACT_START;
				}

				/*
				if(GoingThroughTele && m_pWorld && !m_pCollision->TeleOuts(TeleNr - 1).empty())
				{
					m_TriggeredEvents = 0;
					SetHookedPlayer(-1);

					m_NewHook = true;
					int RandomOut = m_pWorld->RandomOr0(m_pCollision->TeleOuts(TeleNr - 1).size());
					m_HookPos = m_pCollision->TeleOuts(TeleNr - 1)[RandomOut] + TargetDirection * PhysicalSize() * 1.5f;
					m_HookDir = TargetDirection;
					m_HookTeleBase = m_HookPos;
				}
				else
				{
				}
				*/
				
				m_HookPos = NewPos;
				
			}
		}

		if(m_HookState == HOOK_GRABBED)
		{
			
			/*
			if(m_HookedPlayer != -1 && m_pWorld)
			{
				CCharacterCore *pCharCore = m_pWorld->m_apCharacters[m_HookedPlayer];
				if(pCharCore && m_Id != -1 && m_pTeams->CanKeepHook(m_Id, pCharCore->m_Id))
					m_HookPos = pCharCore->m_Pos;
				else
				{
					// release hook
					SetHookedPlayer(-1);
					m_HookState = HOOK_RETRACTED;
					m_HookPos = m_Pos;
				}
			}
			*/

			// don't do this hook routine when we are already hooked to a player
			if(m_HookedPlayer == -1 && distance(m_HookPos, m_Pos) > 46.0f)
			{
				vec2 HookVel = normalize(m_HookPos - m_Pos) * GameClient()->GetTuning(TuneZone)->m_HookDragAccel;
				// the hook as more power to drag you up then down.
				// this makes it easier to get on top of an platform
				if(HookVel.y > 0)
					HookVel.y *= 0.3f;

				// the hook will boost it's power if the player wants to move
				// in that direction. otherwise it will dampen everything abit
				if((HookVel.x < 0 && m_Direction < 0) || (HookVel.x > 0 && m_Direction > 0))
					HookVel.x *= 0.95f;
				else
					HookVel.x *= 0.75f;

				vec2 NewVel = m_Vel + HookVel;

				// check if we are under the legal limit for the hook
				const float NewVelLength = length(NewVel);
				if(NewVelLength < GameClient()->GetTuning(TuneZone)->m_HookDragSpeed || NewVelLength < length(m_Vel))
					m_Vel = NewVel; // no problem. apply
			}

			// release hook (max default hook time is 1.25 s)
			m_HookTick++;
			if(m_HookedPlayer != -1 && (m_HookTick > SERVER_TICK_SPEED + SERVER_TICK_SPEED / 5))
			{
				m_HookedPlayer = -1;
				m_HookState = HOOK_RETRACTED;
				m_HookPos = m_Pos;
			}
		}
		
		if(!UseInput)
		{
			auto *player = dynamic_cast<CCharacter *>(GameClient()->m_GameWorld.FindFirst(GameClient()->m_GameWorld.ENTTYPE_CHARACTER));
			for(; player; player = dynamic_cast<CCharacter *>(player->TypeNext()))
			{
				int i = player->GetId();
				
				if(i == ID)
					continue;
				
				if(!GameClient()->m_aClients[i].m_Active)
					continue;
				
				vec2 Dir = normalize(GameClient()->m_aClients[i].m_Predicted.m_Pos - m_Pos);
				float Distance = distance(m_Pos, GameClient()->m_aClients[i].m_Predicted.m_Pos);
				if(Distance > 0)
				{
					bool CanCollide = GameClient()->GetTuning(TuneZone)->m_PlayerCollision;
					vec2 myDir = normalize(m_Pos - GameClient()->m_aClients[i].m_Predicted.m_Pos);

					if(CanCollide && Distance < 28.0f * 1.25f)
					{
						float a = (28.0f * 1.45f - Distance);
						float Velocity = 0.5f;

						// make sure that we don't add excess force by checking the
						// direction against the current velocity. if not zero.
						if(length(m_Vel) > 0.0001f)
							Velocity = 1 - (dot(normalize(m_Vel), myDir) + 1) / 2; // Wdouble-promotion don't fix this as this might change game physics

						m_Vel += myDir * a * (Velocity * 0.75f);
						m_Vel *= 0.85f;
					}		
				}				
				
				
				if(GameClient()->m_aClients[i].m_Predicted.HookedPlayer() == ID && GameClient()->GetTuning(TuneZone)->m_PlayerHooking)
				{
					if(Distance > 28.0f * 1.50f)
					{
						
						float HookAccel = GameClient()->GetTuning(TuneZone)->m_HookDragAccel * (Distance / GameClient()->GetTuning(TuneZone)->m_HookLength);
						float DragSpeed = GameClient()->GetTuning(TuneZone)->m_HookDragSpeed;

						vec2 Temp;
						// add force to the hooked player
						Temp.x = SaturatedAdd(-DragSpeed, DragSpeed, m_Vel.x, HookAccel * Dir.x * 1.5f);
						Temp.y = SaturatedAdd(-DragSpeed, DragSpeed, m_Vel.y, HookAccel * Dir.y * 1.5f);
						m_Vel = ClampVel(m_MoveRestrictions, Temp);
						// add a little bit force to the guy who has the grip
						//Temp.x = SaturatedAdd(-DragSpeed, DragSpeed, m_Vel.x, -HookAccel * Dir.x * 0.25f);
						//Temp.y = SaturatedAdd(-DragSpeed, DragSpeed, m_Vel.y, -HookAccel * Dir.y * 0.25f);
						//m_Vel = ClampVel(m_MoveRestrictions, Temp);
					}
				}
				
				/*
				if(m_HookedPlayer == i)
				{
					if(Distance > 28.0f * 1.50f)
					{
						vec2 myDir = normalize(m_Pos - GameClient()->m_aClients[i].m_Predicted.m_Pos);
						
						float HookAccel = GameClient()->GetTuning(TuneZone)->m_HookDragAccel * (Distance / GameClient()->GetTuning(TuneZone)->m_HookLength);
						float DragSpeed = GameClient()->GetTuning(TuneZone)->m_HookDragSpeed;		

						vec2 Temp;
						Temp.x = SaturatedAdd(-DragSpeed, DragSpeed, m_Vel.x, -HookAccel * myDir.x * 0.25f);
						Temp.x = SaturatedAdd(-DragSpeed, DragSpeed, m_Vel.y, -HookAccel * myDir.y * 0.25f);
						m_Vel = ClampVel(m_MoveRestrictions, Temp);
						
					}
				
				*/
				
			}
		}
		
		
		float RampValue = VelocityRamp(length(m_Vel) * 50, GameClient()->GetTuning(TuneZone)->m_VelrampStart, GameClient()->GetTuning(TuneZone)->m_VelrampRange, GameClient()->GetTuning(TuneZone)->m_VelrampCurvature);

		m_Vel.x = m_Vel.x * RampValue;

		vec2 NewPos = m_Pos;

		vec2 OldVel = m_Vel;
		bool Ground = false;
		Collision()->MoveBox(&NewPos, &m_Vel, vec2(28.f, 28.f),
			vec2(GameClient()->GetTuning(TuneZone)->m_GroundElasticityX,
				GameClient()->GetTuning(TuneZone)->m_GroundElasticityY),
			&Ground);

		if(Ground)
		{
			m_Jumped &= ~2;
			m_JumpedTotal = 0;
		}

		int m_Colliding = 0;
		if(m_Vel.x < 0.001f && m_Vel.x > -0.001f)
		{
			if(OldVel.x > 0)
				m_Colliding = 1;
			else if(OldVel.x < 0)
				m_Colliding = 2;
		}
		//else
			//m_LeftWall = true;

		m_Vel.x = m_Vel.x * (1.0f / RampValue);
		m_Pos = NewPos;
		m_pArray[(int)(Ticks - StartTick)] = m_Pos;
		if(m_FreezeArray)
			m_FreezeArray[(int)(Ticks - StartTick)] = m_IsInFreeze;
		
	}
}
