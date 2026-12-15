//Made by GhoulKaneki

#ifndef GAME_CLIENT_SILENTSPEC
#define GAME_CLIENT_SILENTSPEC

#include <engine/client/enums.h>
#include <engine/console.h>

#include <string>

#include <game/client/component.h>
#include <engine/shared/protocol.h>


class SilentSpec : public CComponent
{

    private:    
        bool m_Active;

    public:

        vec2 m_StartSpecPos;

        int Sizeof() const override { return sizeof(*this); }

        void OnInit() override;
        void OnConsoleInit() override;
        bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;

        static void ConSilentSpec(IConsole::IResult *pResult, void *pUserData);

        void SwitchSilentSpec();
        void OnSilentSpecStart();
        void OnSilentSpecEnd();

        bool Active() const { return m_Active; }

};


#endif