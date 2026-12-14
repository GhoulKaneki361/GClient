#ifndef GAME_CLIENT_COMPONENTS_ARRAYLIST_H
#define GAME_CLIENT_COMPONENTS_ARRAYLIST_H

#include <base/color.h>

#include <game/client/component.h>

class CArrayList : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;

	void RenderFunctionBubble(float &x, float &y, const char *Text, ColorRGBA &Color, int &ButtonCount);

	enum COLORMODES
	{
		COLORMODE_RAINBOW = 1,
		COLORMODE_PULSE,
		COLORMODE_DARKNESS,
		COLORMODE_RANDOM
	};

	ColorRGBA m_RainbowColor = ColorRGBA(1, 1, 1, 1);

	float m_Time = 0.0f;
};

#endif
