/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_CONTROLS_H
#define GAME_CLIENT_COMPONENTS_CONTROLS_H

#include <base/vmath.h>

#include <engine/client.h>
#include <engine/console.h>
#include <engine/shared/config.h>

#include <game/client/prediction/entities/projectile.h>

#include <generated/protocol.h>

#include <game/client/component.h>
#include <game/gamecore.h>

class CControls : public CComponent
{
public:
	float GetMinMouseDistance() const;
	float GetMaxMouseDistance() const;

	enum class EMouseInputType
	{
		ABSOLUTE,
		RELATIVE,
		AUTOMATED,
	};

	bool m_aMouseOnAction[NUM_DUMMIES];
	vec2 m_aMousePos[NUM_DUMMIES];
	vec2 m_aMousePosOnAction[NUM_DUMMIES];
	vec2 m_aTargetPos[NUM_DUMMIES];

	EMouseInputType m_aMouseInputType[NUM_DUMMIES];

	int m_aAmmoCount[NUM_WEAPONS];

	int64_t m_LastSendTime;
	CNetObj_PlayerInput m_aInputData[NUM_DUMMIES];
	CNetObj_PlayerInput m_aSavedData[NUM_DUMMIES];
	CNetObj_PlayerInput m_aLastData[NUM_DUMMIES];
	int m_aInputDirectionLeft[NUM_DUMMIES];
	int m_aInputDirectionRight[NUM_DUMMIES];
	int m_aShowHookColl[NUM_DUMMIES];

	bool m_NeedTaserShot;
	bool m_NeedFastStop;

	int m_FireTick;
	bool m_Fired;

	vec2 m_FlybotPos = vec2(0, 0);
	vec2 m_JetRidePos = vec2(0, 0);
	vec2 m_EdgeDebug = vec2(0, 0);

	CControls();
	int Sizeof() const override { return sizeof(*this); }

	int GetWeaponAimbot(int Weapon);
	void TaserAimbot();
	int GetHookAimbotID();
	vec2 NormalizeAim(vec2 TargetPos);
	void AutoHammer();
	vec2 GetEdgeAim(int TargetID, int Weapon, bool ItsHook = false, int Dummy = g_Config.m_ClDummy);
	bool CanHookWithAimbot(int ID, vec2 *PredPos, int Dummy, bool DoIntersect = false);
	void Aimbot();

	bool IsSilence(int Weapon, bool ItsHook);
	void GetTargetPos(vec2 TargetPos, bool Silence = true);

	bool IntersectCharacter(vec2 &m_Pos, vec2 &m_From, float &m_Energy, int &m_Bounces, vec2 From, vec2 To, int ID = -1);

	void IDStealer();

	bool InFov(float fov, vec2 dir);
	void DrawFovLine(float offset);
	void DrawFov();

	void DrawBox(vec2 center, float size, ColorRGBA color);
	void DrawFullCircle(vec2 Pos, float Size, ColorRGBA color);
	void DrawCircle(vec2 pos, float size, ColorRGBA color);
	void DrawLine(vec2 pos1, vec2 pos2, ColorRGBA color);

	int GetUnFreezeID();

	bool NextTickInFreeze(int ID, int ticks);

	bool CanFire();
	void Fire();

	std::vector<IGraphics::CLineItem> GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel, int ID = -1);
	std::vector<IGraphics::CLineItem> GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel, bool OtherMethod = false);

	void PredictPosition(int ID, int t, CCharacterCore *Core);
	void PredictPosition(int ID, int t, CCharacterCore &OwnCore, CCharacterCore *Core);

	//bot_grenade_save.cpp
	std::vector<IGraphics::CLineItem> GetProjectileLines(vec2 Pos, vec2 Dir, int Weapon);
	std::vector<IGraphics::CLineItem> GetProjectileLines(CProjectile *pPrg, int Weapon);
	vec2 GetGrenadeSaveVec();
	void PredictExplosion(vec2 Pos, vec2 Direction, int Max, CGameWorld *GameWorld, float GrenadeLifetime, CCharacterCore *Array);
	void GrenadeSave();

	//bot_aimbot_grenade.cpp
	vec2 GrenadeAimbot();
	vec2 GetPlayer(double *RecAngle);
	int GetTimeOfFlight(double angle, vec2 destination);
	bool CanReachDest(double angle, int t, vec2 destination);
	double CalculateAngleLow(vec2 player_position);
	double CalculateAngleHigh(vec2 player_position);

	//bot_avoidfreeze.cpp
	void AvoidFreeze();
	int AvoidFreezeCheckWays(int Ticks, CNetObj_PlayerInput *m_Input = nullptr);
	int AvoidFreezeCheckTicks(int FreezeTick, int Direction, std::vector<CCharacterCore> &m_CoreArray);

	//bot_auto_edge.cpp
	bool EdgeInFreeze(vec2 Position);
	bool EdgeFree(vec2 Position);
	vec2 GetEdge();
	void AutoEdge();

	//balancebot
	void BalanceBot();

	//bot_to_tile.cpp
	void ToTile();

	//bot_hookspammer.cpp
	void HookSpammer();

	//bot_auto_aled.cpp
	void AutoAled();

	//bot_flybot_gores.cpp
	void Flybot_Gores();

	//bot_jetride.cpp
	void JetRide();

	//bot_fng.cpp
	int GetEnemyID();
	void TriggerBot();
	int IntersectCharacter(vec2 StartPos, vec2 NewPos, vec2 &NewPos2, int OwnId);
	bool CheckCollisionForLines(std::vector<IGraphics::CLineItem> Lines, int &bounces, int &ImpactTick, std::vector<CCharacterCore> &Char, int PredTicks, float *dist = nullptr);
	vec2 GetWallshotPos(float Accuracy, int TargetID);
	void FngAutoFire();
	void FngBot();

	//auto_shotgun.cpp
	vec2 GetShotgunWallshotPos(vec2 posToHit, int CircleRadius, float Accuracy);
	void AutoShotgun();

	//hookbot.cpp
	int PredictHook(vec2 startPos, vec2 headVector);
	bool PredictHookLine(vec2 startPos, vec2 TargetPos, vec2 headVector);
	bool PredictWeaponLine(vec2 startPos, vec2 TargetPos, vec2 headVector, int Weapon);
	bool HookPlayer(vec2 StartPos, vec2 TargetPos, vec2 &newPos, float TeeSize);
	vec2 GetHookbleTile();
	void HookbleHookTile();

	void OnReset() override;
	void OnRender() override;
	void OnMessage(int MsgType, void *pRawMsg) override;
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;
	void OnConsoleInit() override;
	virtual void OnPlayerDeath();

	int SnapInput(int *pData, bool ForceTAS = false);
	void ClampMousePos();
	void ResetInput(int Dummy);

private:
	static void ConKeyInputState(IConsole::IResult *pResult, void *pUserData);
	static void ConKeyInputCounter(IConsole::IResult *pResult, void *pUserData);
	static void ConKeyInputSet(IConsole::IResult *pResult, void *pUserData);
	static void ConKeyInputNextPrevWeapon(IConsole::IResult *pResult, void *pUserData);
	static void ConTpToCursor(IConsole::IResult *pResult, void *pUserData);
	static void ConTpDummyToCursor(IConsole::IResult *pResult, void *pUserData);
	vec2 CursorWorldPos() const;
	void SendPracticeTeleportToCursor(int Conn);
};
#endif
