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
    Msg.AddString("/showall", -1);
    Client()->SendMsg(g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);

    m_StartSpecPos = GameClient()->m_PredictedChar.m_Pos;
    GameClient()->m_Controls.m_aSavedData[g_Config.m_ClDummy] = GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy];

}

void SilentSpec::OnSilentSpecEnd()
{
    CMsgPacker Msg(NETMSGTYPE_CL_SAY, false);
    Msg.AddInt(0);
    Msg.AddString("/showall", -1);
    Client()->SendMsg(g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);
}