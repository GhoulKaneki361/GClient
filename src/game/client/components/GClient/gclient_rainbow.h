//made by GhoulKaneki

#ifndef GAME_CLIENT_RAINBOW
#define GAME_CLIENT_RAINBOW

#include <base/color.h>

#include <game/client/component.h>

class CRainbow : public CComponent
{
    private:
        float m_Time;
        ColorRGBA m_RainbowRGBA;

    public:
        int Sizeof() const override { return sizeof(*this); }

        ColorRGBA RainbowColor() const { return m_RainbowRGBA; }
        void OnRender() override;


};

#endif 