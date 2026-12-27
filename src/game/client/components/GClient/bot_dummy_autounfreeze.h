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

        bool IntersectCharacter(vec2 &m_Pos, vec2 &m_From, float &m_Energy, int &m_Bounces, vec2 From, vec2 To, int ID = -1);
        std::vector<IGraphics::CLineItem> GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel);
        void DummyAutoUnfreeze();

};


#endif