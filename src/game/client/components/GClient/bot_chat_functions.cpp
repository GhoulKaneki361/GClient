//create by GhoulKaneki

#include "bot_chat_functions.h"

#include <base/vmath.h>

#include <engine/config.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>

#include <string>

#include <game/client/components/controls.h>
#include <game/client/gameclient.h>


void CChatFunctions::OnInit()
{
    DDNetName = std::string{g_Config.m_PlayerName};
    m_CheckTaser = false;
    m_TaserInHand = false;

    m_LastBroadcast[128] = {'\0'};
}

void CChatFunctions::OnConsoleInit()
{
    Console()->Register("taser_auto_shot", "", CFGFLAG_CLIENT, ConTaserAutoShot, this, "Auto taser shot");
}

void CChatFunctions::ConTaserAutoShot(IConsole::IResult *pResult, void *pUserData)
{
    CChatFunctions *pClient = static_cast<CChatFunctions *>(pUserData);
    pClient->GameClient()->m_Controls.m_NeedTaserShot = true;
}

void CChatFunctions::OnUpdate()
{

}

void CChatFunctions::OnRender()
{

    if(m_CheckTaser)
    {
        CCharacterCore &mChar = GameClient()->m_PredictedChar;
        if(mChar.m_ActiveWeapon == WEAPON_LASER)
        {
            m_TaserInHand = true;
            m_CheckTaser = false;
        }
    }
    if(m_TaserInHand)
    {
        CCharacterCore &mChar = GameClient()->m_PredictedChar;
        if(mChar.m_ActiveWeapon != WEAPON_LASER)
        {
            m_TaserInHand = false;
        }
    }

}

void CChatFunctions::OnMessage(int MsgType, void *pRawMsg)
{
    if(MsgType == NETMSGTYPE_SV_BROADCAST)
    {
		CNetMsg_Sv_Broadcast *pMsg = (CNetMsg_Sv_Broadcast *)pRawMsg;
        const char *pMoney = str_find(pMsg->m_pMessage, "> Taser [");
        if(pMoney != nullptr)
        {
            m_CheckTaser = true;
        }
    }
	else if(MsgType == NETMSGTYPE_SV_CHAT)
	{
		CNetMsg_Sv_Chat *pMsg = (CNetMsg_Sv_Chat *)pRawMsg;
		if(pMsg->m_ClientId == -1 && pMsg->m_Team < 2)
			OnServerMsg(pMsg->m_pMessage);
	}
}

void CChatFunctions::OnServerMsg(const char *pMsg)
{
    if(g_Config.m_ClAutoTimeout)
    {
        char ProtectName[MAX_NAME_LENGTH];
        if(sscanf(pMsg, "'%s' would have timed out, but can use timeout protection now", &ProtectName) || sscanf(pMsg, "'%s' мог бы выйти по таймауту, но теперь может использовать защиту от таймаута", &ProtectName))
        {
            std::string name{ProtectName};
            if(name == DDNetName)
            {
                CMsgPacker Msg(NETMSGTYPE_CL_SAY, false);
                Msg.AddInt(0);
                Msg.AddString("/timeout", -1);
                Client()->SendMsg(g_Config.m_ClDummy, &Msg, MSGFLAG_VITAL);      
            }
        }
    }

}
