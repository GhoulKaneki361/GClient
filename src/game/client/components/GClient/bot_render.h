//made by GhoulKaneki

#ifndef GAME_GCLIENT_RENDER_H
#define GAME_GCLIENT_RENDER_H

#include <game/client/components/controls.h>

#include <game/client/gameclient.h>

class CGClientRender : public CComponent
{
    public:
        int Sizeof() const override { return sizeof(*this); }

        void OnRender() override;
};



#endif