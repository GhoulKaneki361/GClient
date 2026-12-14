#ifndef GAME_CLIENT_CHAT_FUNCTIONS
#define GAME_CLIENT_CHAT_FUNCTIONS

#include <engine/client/enums.h>
#include <engine/console.h>

#include <string>

#include <game/client/component.h>
#include <engine/shared/protocol.h>

class CChatFunctions : public CComponent
{

    private:
        std::string DDNetName;
        bool m_CheckTaser;
        bool m_TaserInHand;

        char m_LastBroadcast[128];

    public:

        void OnInit() override;
        void OnMessage(int MsgType, void *pRawMsg) override;
        void OnUpdate() override;
        void OnRender() override;
        void OnConsoleInit() override;

        static void ConTaserAutoShot(IConsole::IResult *pResult, void *pUserData);

        bool HoldTaser() const { return m_TaserInHand; }

        void OnServerMsg(const char *pMsg);

        int Sizeof() const override { return sizeof(*this); }



};

#endif