#include "bot_arraylist.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>

template<typename T>
static T color_lerp(T a, T b, float c)
{
	T Result;
	for(size_t i = 0; i < 4; ++i)
		Result[i] = a[i] + c * (b[i] - a[i]);
	return Result;
}

void CArrayList::RenderFunctionBubble(float &x, float &y, const char *Text, ColorRGBA &Color, int &ButtonCount)
{

	float TextWidth = TextRender()->TextWidth(g_Config.m_ClRenderFunctionListFontSize, Text);
	float RenderX = x - TextWidth - 1.0f;
	float RenderY = y - 1.0f;

	//ColorRGBA RequiresColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClRenderFunctionListEndColor));

	Graphics()->DrawRect(RenderX, RenderY, TextWidth + 1.0f, (float)(g_Config.m_ClRenderFunctionListFontSize * 2) - (float)(g_Config.m_ClRenderFunctionListFontSize - 2), ColorRGBA(0.0f, 0.0f, 0.0f, 0.4f), IGraphics::CORNER_L, 1.0f);

	TextRender()->TextColor(Color);
	TextRender()->Text(RenderX + 1.0f, y, g_Config.m_ClRenderFunctionListFontSize, Text, -1.0f);
	TextRender()->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));

	y += (float)g_Config.m_ClRenderFunctionListFontSize + 2.0f;
	ButtonCount++;

	//Color.r = mix(Color.r, RequiresColor.r, static_cast<float>(ButtonCount / 10.0f));
	//Color.g = mix(Color.g, RequiresColor.g, static_cast<float>(ButtonCount / 10.0f));
	//Color.b = mix(Color.b, RequiresColor.b, static_cast<float>(ButtonCount / 10.0f));
	//Color.a = mix(Color.a, RequiresColor.a, static_cast<float>(ButtonCount / 10.0f));

}

void CArrayList::OnRender()
{
	if(!g_Config.m_ClRenderFunctionList)
		return;

	m_Time += Client()->RenderFrameTime() * (15.0f / 100.0f);
	float DefTick = std::fmod(m_Time, 1.0f);
	ColorRGBA Col;

	Col = color_cast<ColorRGBA>(ColorHSLA(DefTick, 1.0f, 0.5f));

	CScreenRect ScreenRect = Graphics()->GetScreen();
	float m_Width = ScreenRect.Width();
	float m_Height = ScreenRect.Height();

	float StartX = m_Width;
	float StartY = m_Height;

	float x = StartX;
	float y = StartY / 2.0f / 2.0f + 7.0f;

	int ButtonCount = 0;

	std::vector<std::string> m_Arraylist;

	ColorRGBA RowColor = Col;

	if(g_Config.m_ClHookAimbot || g_Config.m_ClHammerAimbot || g_Config.m_ClGunAimbot || g_Config.m_ClShotgunAimbot || g_Config.m_ClGrenadeAimbot || g_Config.m_ClLaserAimbot)
		m_Arraylist.push_back("Aimbot");

	if(g_Config.m_ClHookBot)
		m_Arraylist.push_back("Hook Closest Tile");

	if(g_Config.m_ClAutoUnFreezeLaser)
		m_Arraylist.push_back("Dummy Auto Laser");

	if(g_Config.m_ClHookSpammer)
		m_Arraylist.push_back("Hook Lagger");

	if(g_Config.m_ClRapidFire)
		m_Arraylist.push_back("Rapid Fire");

	if(g_Config.m_ClAutoUnFreeze)
		m_Arraylist.push_back("Auto Unfreeze");

	if(g_Config.m_ClAutoShotgun)
		m_Arraylist.push_back("Auto Shotgun");

	if(g_Config.m_ClAutoRehook)
		m_Arraylist.push_back("Auto Rehook");

	if(g_Config.m_ClFakeAim)
	{
		const char *m_Modes[] = { "Spin", "Inverted", "Random", "Robot", "Closest Player" };

		char aBuf[32];
		str_format(aBuf, sizeof(aBuf), "Fake Aim: %s", m_Modes[g_Config.m_ClFakeMode - 1]);

		m_Arraylist.push_back(aBuf);
	}

	if(g_Config.m_ClPingFake > 0)
	{
		char aBuf[32];
		str_format(aBuf, sizeof(aBuf), "Fake Ping: %dms", g_Config.m_ClPingFake);

		m_Arraylist.push_back(aBuf);
	}

	if(g_Config.m_ClRenderSmokeTrail)
		m_Arraylist.push_back("Smoke Trail");
	
	if(g_Config.m_ClHideChatBubble)
		m_Arraylist.push_back("Hide Chat Bubble");

	if(g_Config.m_ClAntiAfk)
		m_Arraylist.push_back("Anti Afk");

	if(g_Config.m_ClGrenadeSave)
		m_Arraylist.push_back("Auto Grenade Save");

	if(g_Config.m_ClAutoSpamJump)
		m_Arraylist.push_back("Auto Spam Jump");

	if(g_Config.m_ClFlybot)
		m_Arraylist.push_back("Flybot Gores");

	if(g_Config.m_ClJetRide)
		m_Arraylist.push_back("Jet Ride");

	if(g_Config.m_ClAutoStop)
		m_Arraylist.push_back("Auto Stop");

	if(g_Config.m_ClHookFly)
		m_Arraylist.push_back("Hook Fly");

	if(g_Config.m_ClFngTeammode)
		m_Arraylist.push_back("FNG Teammode");

	if(g_Config.m_ClTriggerBot)
		m_Arraylist.push_back("FNG Trigger Bot");

	if(g_Config.m_ClFngAutoShot)
		m_Arraylist.push_back("FNG Auto Shot");

	if(g_Config.m_ClSkinRandomaizer)
		m_Arraylist.push_back("Skin Randomaizer");

	if(g_Config.m_ClEmoteSpammer)
		m_Arraylist.push_back("Emote Spammer");

	if(g_Config.m_ClAutoAled)
		m_Arraylist.push_back("Auto Aled");

	std::sort(m_Arraylist.begin(), m_Arraylist.end(),
    [this](const std::string &a, const std::string &b) {
        return TextRender()->TextWidth(g_Config.m_ClRenderFunctionListFontSize, a.c_str()) > TextRender()->TextWidth(g_Config.m_ClRenderFunctionListFontSize, b.c_str());
    });

	for(const std::string &String : m_Arraylist)
		RenderFunctionBubble(x, y, String.c_str(), RowColor, ButtonCount);

}