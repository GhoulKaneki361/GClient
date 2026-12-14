#ifndef BOT_DUMMY_AUTOUNREEZE_H
#define BOT_DUMMY_AUTOUNREEZE_H

#include <engine/shared/protocol.h>
#include <game/client/prediction/gameworld.h>
#include <vector>
#include <fstream>
#include <string>
#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>

class CDummyAutoUnfreeze : public CComponent
{
    private:
        int GetUnfreezeID();
        bool ValidTarget(int ID);

        vec2 GetWallshotPos(float Accuracy, int TargetID);

    public:
        int Sizeof() const override { return sizeof(*this); }

        void OnUpdate() override;

};


#endif