//Made by GhoulKaneki

#include "silent_spec.h"

#include <base/vmath.h>

#include <engine/serverbrowser.h>
#include <engine/shared/config.h>

#include <game/client/components/controls.h>
#include <game/client/gameclient.h>

void SilentSpec::OnInit()
{
    m_Active = false;

    m_StartSpecPos = vec2(0, 0);
}

bool SilentSpec::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
    if(!m_Active)
		return false;

	if(CursorType == IInput::CURSOR_JOYSTICK && g_Config.m_InpControllerAbsolute && GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		vec2 AbsoluteDirection;
		if(Input()->GetActiveJoystick()->Absolute(&AbsoluteDirection.x, &AbsoluteDirection.y))
		{
			GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy] = AbsoluteDirection * GameClient()->m_Controls.GetMaxMouseDistance();
			GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::ABSOLUTE;
		}
		return true;
	}

	float Factor = 1.0f;
	if(g_Config.m_ClDyncam && g_Config.m_ClDyncamMousesens)
	{
		Factor = g_Config.m_ClDyncamMousesens / 100.0f;
	}
	else
	{
		switch(CursorType)
		{
		case IInput::CURSOR_MOUSE:
			Factor = g_Config.m_InpMousesens / 100.0f;
			break;
		case IInput::CURSOR_JOYSTICK:
			Factor = g_Config.m_InpControllerSens / 100.0f;
			break;
		default:
			dbg_assert_failed("CControls::OnCursorMove CursorType %d", (int)CursorType);
		}
	}

	//if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
		//Factor *= GameClient()->m_Camera.m_Zoom;

	GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy] += vec2(x, y) * Factor;
	GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::RELATIVE;
	return true;
}

void SilentSpec::ConSilentSpec(IConsole::IResult *pResult, void *pUserData)
{
	SilentSpec *pClient = static_cast<SilentSpec *>(pUserData);
	pClient->SwitchSilentSpec();
}

void SilentSpec::OnConsoleInit()
{
    Console()->Register("silent_spec", "", CFGFLAG_CLIENT, ConSilentSpec, this, "You can spec without pause");
}

void SilentSpec::SwitchSilentSpec()
{
    m_Active = !m_Active;
    if(m_Active)
        OnSilentSpecStart();
    else
        OnSilentSpecEnd();
}

void SilentSpec::OnSilentSpecStart()
{
    CMsgPacker Msg(NETMSGTYPE_CL_SAY, false);
    Msg.AddInt(0);
    Msg.AddString("/showall 1", -1);
    Client()->SendMsg(g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);

    m_StartSpecPos = GameClient()->m_PredictedChar.m_Pos;
    GameClient()->m_Controls.m_aSavedData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];

}

void SilentSpec::OnSilentSpecEnd()
{
    CMsgPacker Msg(NETMSGTYPE_CL_SAY, false);
    Msg.AddInt(0);
    Msg.AddString("/showall 0", -1);
    Client()->SendMsg(g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);
}