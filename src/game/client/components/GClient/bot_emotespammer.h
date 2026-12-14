//Made by GhoulKaneki

#ifndef BOT_EMOTE_SPAMMER_H
#define BOT_EMOTE_SPAMMER_H

#include <engine/shared/protocol.h>
#include <game/client/prediction/gameworld.h>
#include <string>
#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>

class CEmoteSpammer : public CComponent
{
    public:
        int Sizeof() const override { return sizeof(*this); }

        void OnUpdate() override;

};

#endif