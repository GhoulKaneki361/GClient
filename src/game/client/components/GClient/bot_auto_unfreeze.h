//made by GhoulKaneki

#ifndef BOT_AUTOUNFREEZE_H
#define BOT_AUTOUNFREEZE_H

#include <game/client/gameclient.h>
#include <game/client/components/controls.h>

#include <base/vmath.h>
#include <vector>

#include <game/client/prediction/entities/laser.h>
#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/gameworld.h>

class CAutoUnfreeze : public CComponent
{
    friend class CGClientRender;

    private:
        void PredictPosition(int ID, int t, CCharacterCore *Core);
        bool IntersectCharacter(vec2 &m_Pos, vec2 &m_From, float &m_Energy, int &m_Bounces, vec2 From, vec2 To, int ID = -1);

    public:
        int Sizeof() const override { return sizeof(*this); }

        void AutoUnfreeze();
        void OnRender() override;

        std::vector<IGraphics::CLineItem> GetLaserLines(vec2 StartPos, vec2 HeadVector, float DistanceTravel);
        vec2 GetWallshotPos(int MaxBounces, int CircleRadius, float Accuracy, int TargetID, int Fov);
        bool CheckCollisionForLines(std::vector<IGraphics::CLineItem> Lines, int &bounces, int &ImpactTick, std::vector<CCharacterCore> &Char, float *dist = nullptr);
        bool HitCharacter(vec2 Position1, vec2 Position2, vec2 TargetPos, float TeeRadius, float *dist = nullptr, vec2 *HitPos = nullptr);

};

#endif