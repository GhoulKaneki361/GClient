//made by GhoulKaneki

#ifndef GAME_GCLIENT_TRAILS
#define GAME_GCLIENT_TRAILS

#include <game/client/component.h>

class CTeeTrails : public CComponent
{

    public:
        int Sizeof() const override { return sizeof(*this); }

        void OnRender() override;

};

#endif