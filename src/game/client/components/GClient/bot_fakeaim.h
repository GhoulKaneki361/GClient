//Made by GhoulKaneki

#ifndef BOT_FAKEAIM_H
#define BOT_FAKEAIM_H

#include <game/client/prediction/gameworld.h>
#include <game/client/gameclient.h>

class CFakeAim : public CComponent
{
    private:
        CNetObj_PlayerInput *m_Input;

    public:
        int Sizeof() const override { return sizeof(*this); }

        void OnInit() override;
        void DoFakeAim();

};

#endif