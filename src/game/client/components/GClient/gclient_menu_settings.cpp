
/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "../menus.h"

#include <base/log.h>
#include <base/math.h>

#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/shared/localization.h>
#include <engine/shared/protocol7.h>
#include <engine/storage.h>
#include <engine/textrender.h>
#include <engine/updater.h>

#include <generated/protocol.h>

#include <game/version.h>
#include <game/client/animstate.h>
#include <game/client/components/chat.h>
#include <game/client/components/menu_background.h>
#include <game/client/components/sounds.h>
#include <game/client/gameclient.h>
#include <game/client/skin.h>
#include <game/client/ui.h>
#include <game/client/ui_listbox.h>
#include <game/client/ui_scrollregion.h>
#include <game/localization.h>

#include <filesystem>

enum
{
	GCLIENT_TAB_AIMBOT = 0,
	GCLIENT_TAB_MAIN,
	GCLIENT_TAB_TAS,
	GCLIENT_TAB_AVOID,
	GClIENT_TAB_BINDS,
	GCLIENT_TAB_VISUALS,
	GCLIENT_TAB_OTHER,

	NUMBER_OF_GCLIENT_TABS,
};

bool CMenus::DoLine_KeyReader(CUIRect &View, CButtonContainer &ReaderButton, CButtonContainer &ClearButton, const char *pName, const char *pCommand)
{
	CBindSlot Bind(0, 0);
	for(int Mod = 0; Mod < KeyModifier::COMBINATION_COUNT; Mod++)
	{
		for(int KeyId = 0; KeyId < KEY_LAST; KeyId++)
		{
			const char *pBind = GameClient()->m_Binds.Get(KeyId, Mod);
			if(!pBind[0])
				continue;

			if(str_comp(pBind, pCommand) == 0)
			{
				Bind.m_Key = KeyId;
				Bind.m_ModifierMask = Mod;
				break;
			}
		}
	}

	CUIRect KeyButton, KeyLabel;
	View.HSplitTop(17.5f, &KeyButton, &View);
	KeyButton.VSplitMid(&KeyLabel, &KeyButton);

	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "%s:", pName);
	Ui()->DoLabel(&KeyLabel, aBuf, 14.0f, TEXTALIGN_ML);

	View.HSplitTop(5.0f, nullptr, &View);

	const auto Result = GameClient()->m_KeyBinder.DoKeyReader(&ReaderButton, &ClearButton, &KeyButton, Bind, false);
	if(Result.m_Bind != Bind)
	{
		if(Bind.m_Key != KEY_UNKNOWN)
			GameClient()->m_Binds.Bind(Bind.m_Key, "", false, Bind.m_ModifierMask);
		if(Result.m_Bind.m_Key != KEY_UNKNOWN)
			GameClient()->m_Binds.Bind(Result.m_Bind.m_Key, pCommand, false, Result.m_Bind.m_ModifierMask);
		return true;
	}
	return false;
}

void CMenus::RenderSettingsGClient(CUIRect MainView)
{
	CUIRect TabBar, Button, Left, Right, Label;

	static int s_CurTab = 0;
	
	const float HeadlineFontSize = 20.0f;
	const float HeadlineHeight = 30.0f;
	const float MarginBetweenViews = 30.0f;

	MainView.HSplitTop(20.0f, &TabBar, &MainView);
	const float TabWidth = TabBar.w / (float)NUMBER_OF_GCLIENT_TABS;
	static CButtonContainer s_aPageTabs[NUMBER_OF_GCLIENT_TABS] = {};
	const char *apTabNames[NUMBER_OF_GCLIENT_TABS] = {
		Localize("Aimbot"),
		Localize("Main"),
		Localize("TAS"),
		Localize("Avoid"),
		Localize("Binds"),
		Localize("Visuals"),
		Localize("Others")};

	for(int Tab = GCLIENT_TAB_AIMBOT; Tab < NUMBER_OF_GCLIENT_TABS; ++Tab)
	{
		TabBar.VSplitLeft(TabWidth, &Button, &TabBar);
		const int Corners = Tab == GCLIENT_TAB_AIMBOT ? IGraphics::CORNER_L : (Tab == NUMBER_OF_GCLIENT_TABS - 1 ? IGraphics::CORNER_R : IGraphics::CORNER_NONE);
		if(DoButton_MenuTab(&s_aPageTabs[Tab], apTabNames[Tab], s_CurTab == Tab, &Button, Corners, nullptr, nullptr, nullptr, nullptr, 4.0f))
		{
			s_CurTab = Tab;
		}
	}

	static std::vector<CUIRect> s_SectionBoxes;
	for(CUIRect &Section : s_SectionBoxes)
	{
		float Padding = MarginBetweenViews * 0.6666f;
		Section.w += Padding;
		Section.h += Padding;
		Section.x -= Padding * 0.50f;
		Section.y -= Padding * 0.50f;
		//Section.y -= PrevScrollOffset.y - ScrollOffset.y;
		Section.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), IGraphics::CORNER_ALL, 10.0f);
	}
	s_SectionBoxes.clear();

	MainView.HSplitTop(10.0f, nullptr, &MainView);

	if(s_CurTab == GCLIENT_TAB_AIMBOT)
	{

		const float ColorPickerLineSize = 25.0f;
		const float ColorPickerLabelSize = 13.0f;
		const float ColorPickerLineSpacing = 5.0f;		

		CUIRect AimbotSettings;
		//MainView.HSplitTop(110.0f, &AimbotSettings, &MainView);

		vec2 ScrollOffset = vec2(0.0f, 0.0f);
		static vec2 PrevScrollOffset = vec2(0.0f, 0.0f);

		static CScrollRegion s_ScrollRegion;
		CScrollRegionParams ScrollParams;
		ScrollParams.m_ScrollUnit = 60.0f;
		ScrollParams.m_ScrollbarMargin = 5.0f;
		s_ScrollRegion.Begin(&MainView, &ScrollParams);

		//MainView.y += ScrollOffset.y;

		MainView.VSplitRight(5.0f, &MainView, nullptr); // Padding for scrollbar
		MainView.VSplitLeft(5.0f, nullptr, &MainView); // Padding for scrollbar

		MainView.VSplitMid(&Left, &Right, MarginBetweenViews);
		Left.VSplitLeft(5.0f, nullptr, &Left);
		Right.VSplitRight(5.0f, &Right, nullptr);

		static std::vector<CUIRect> s_SectionBoxesAimbot;
		for(CUIRect &Section : s_SectionBoxesAimbot)
		{
			float Padding = MarginBetweenViews * 0.6666f;
			Section.w += Padding;
			Section.h += Padding;
			Section.x -= Padding * 0.50f;
			Section.y -= Padding * 0.50f;
			Section.y -= PrevScrollOffset.y - ScrollOffset.y;
			Section.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), IGraphics::CORNER_ALL, 10.0f);
		}
		PrevScrollOffset = ScrollOffset;
		s_SectionBoxesAimbot.clear();

		const std::string m_Modes[] = {"Closest", "Closest To Mouse", "Freezed", "Dont Freezed", "Random"}; 
		char aBuf[64];

		Left.HSplitTop(10.0f, &Button, &Left);
		Right.HSplitTop(10.0f, &Button, &Right);

		s_SectionBoxesAimbot.push_back(Left);	
		Ui()->DoLabel_AutoLineSize(Localize("Main"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClHookSpammer, Localize("Hook Spammer"), g_Config.m_ClHookSpammer, &Button))
		{
			g_Config.m_ClHookSpammer ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClHookBot, Localize("Auto Hook Tile"), g_Config.m_ClHookBot, &Button))
		{
			g_Config.m_ClHookBot ^= 1;
		}
		if(g_Config.m_ClHookBot)
		{
			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClHookBotFov, &g_Config.m_ClHookBotFov, &Button, Localize("Fov"), 1, 360);
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderAimFov, Localize("Aim FOV Lines"), g_Config.m_ClRenderAimFov, &Button))
		{
			g_Config.m_ClRenderAimFov ^= 1;
		}		

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderESP, Localize("Show ESP box"), g_Config.m_ClRenderESP, &Button))
		{
			g_Config.m_ClRenderESP ^= 1;
		}
		if(g_Config.m_ClRenderESP)
		{
			static CButtonContainer s_HookColor, s_WeaponColor;
			
			ColorRGBA GreenDefault(0.78f, 1.0f, 0.8f, 1.0f);
			DoLine_ColorPicker(&s_WeaponColor, ColorPickerLineSize, ColorPickerLabelSize, ColorPickerLineSpacing, &Left, Localize("Weapon ESP Color"), &g_Config.m_ClRenderESPWeapon, GreenDefault, false);			
			DoLine_ColorPicker(&s_HookColor, ColorPickerLineSize, ColorPickerLabelSize, ColorPickerLineSpacing, &Left, Localize("Hook ESP Color"), &g_Config.m_ClRenderESPHook, GreenDefault, false);
			
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClSimulatePressEnable, Localize("Simulate a Press"), g_Config.m_ClSimulatePressEnable, &Button))
			g_Config.m_ClSimulatePressEnable ^= 1;
		Ui()->DoToolTip(&g_Config.m_ClSimulatePressEnable, &Button, Localize("Waits for x ticks before releasing the fire button"));

		if(g_Config.m_ClSimulatePressEnable)
		{
			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClSimulatePressMinShootDelay, &g_Config.m_ClSimulatePressMinShootDelay, &Button, Localize("Min Shoot Delay"), 1, 100);

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClSimulatePressMaxShootDelay, &g_Config.m_ClSimulatePressMaxShootDelay, &Button, Localize("Max Shoot Delay"), 1, 100);

		}

		s_SectionBoxesAimbot.back().h = Left.y - s_SectionBoxesAimbot.back().y;

		//FngMain
		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesAimbot.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Fng"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClFngTeammode, Localize("Team Mode"), g_Config.m_ClFngTeammode, &Button))
		{
			g_Config.m_ClFngTeammode ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTriggerBot, Localize("Trigger Bot"), g_Config.m_ClTriggerBot, &Button))
		{
			g_Config.m_ClTriggerBot ^= 1;
		}

		s_SectionBoxesAimbot.back().h = Left.y - s_SectionBoxesAimbot.back().y;

		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesAimbot.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Auto Shot"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClFngAutoShot, Localize("Enable"), g_Config.m_ClFngAutoShot, &Button))
		{
			g_Config.m_ClFngAutoShot ^= 1;
		}
		if(g_Config.m_ClFngAutoShot)
		{
			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClFngAutoSwitchLaser, Localize("Auto Laser"), g_Config.m_ClFngAutoSwitchLaser, &Button))
			{
				g_Config.m_ClFngAutoSwitchLaser ^= 1;
			}

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClFngAutoShotFov, &g_Config.m_ClFngAutoShotFov, &Button, Localize("FOV"), 1, 360);

			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClFngAutoShotUseWallshots, Localize("Use Wallshots"), g_Config.m_ClFngAutoShotUseWallshots, &Button))
			{
				g_Config.m_ClFngAutoShotUseWallshots ^= 1;
			}

			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClFngAutoShotOnlyWallshots, Localize("Only Wallshots"), g_Config.m_ClFngAutoShotOnlyWallshots, &Button))
			{
				g_Config.m_ClFngAutoShotOnlyWallshots ^= 1;
			}
		}

		s_SectionBoxesAimbot.back().h = Left.y - s_SectionBoxesAimbot.back().y;

		/*
		 * Right 
		 */

		s_SectionBoxesAimbot.push_back(Right);	
		Ui()->DoLabel_AutoLineSize(Localize("Hook"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClHookAimbot, Localize("Enable"), g_Config.m_ClHookAimbot, &Button))
		{
			g_Config.m_ClHookAimbot ^= 1;
		}
		if(g_Config.m_ClHookAimbot)
		{

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClHookAimbotSilence, Localize("Silence"), g_Config.m_ClHookAimbotSilence, &Button))
			{
				g_Config.m_ClHookAimbotSilence ^= 1;
			}	

			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Priority: %s", m_Modes[g_Config.m_ClHookAimbotPriority - 1].c_str());	
			if(DoButton_CheckBox_Number(&g_Config.m_ClHookAimbotPriority, aBuf, g_Config.m_ClHookAimbotPriority, &Button))
			{
				if(g_Config.m_ClHookAimbotPriority == 5)
					g_Config.m_ClHookAimbotPriority = 1;
				else
					g_Config.m_ClHookAimbotPriority++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClHookAimbotFov, &g_Config.m_ClHookAimbotFov, &Button, Localize("Fov"), 1, 360);


			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClHookAimbotIgnoreFriends, Localize("Ignore Friends"), g_Config.m_ClHookAimbotIgnoreFriends, &Button))
			{
				g_Config.m_ClHookAimbotIgnoreFriends ^= 1;
			}	

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClAimbotAccuracy, &g_Config.m_ClAimbotAccuracy, &Button, Localize("Hook Accuracy"), 1, 200);

		}	

		s_SectionBoxesAimbot.back().h = Right.y - s_SectionBoxesAimbot.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesAimbot.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Hammer"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClHammerAimbot, Localize("Enable"), g_Config.m_ClHammerAimbot, &Button))
		{
			g_Config.m_ClHammerAimbot ^= 1;
		}
		if(g_Config.m_ClHammerAimbot)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClHammerAimbotSilence, Localize("Silence"), g_Config.m_ClHammerAimbotSilence, &Button))
			{
				g_Config.m_ClHammerAimbotSilence ^= 1;
			}	

			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Priority: %s", m_Modes[g_Config.m_ClHammerAimbotPriority - 1].c_str());
			if(DoButton_CheckBox_Number(&g_Config.m_ClHammerAimbotPriority, aBuf, g_Config.m_ClHammerAimbotPriority, &Button))
			{
				if(g_Config.m_ClHammerAimbotPriority == 5)
					g_Config.m_ClHammerAimbotPriority = 1;
				else
					g_Config.m_ClHammerAimbotPriority++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClHammerAimbotFov, &g_Config.m_ClHammerAimbotFov, &Button, Localize("Fov"), 1, 360);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClHammerAimbotIgnoreFriends, Localize("Ignore Friends"), g_Config.m_ClHammerAimbotIgnoreFriends, &Button))
			{
				g_Config.m_ClHammerAimbotIgnoreFriends ^= 1;
			}	

		}

		s_SectionBoxesAimbot.back().h = Right.y - s_SectionBoxesAimbot.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesAimbot.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Gun"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClGunAimbot, Localize("Enable"), g_Config.m_ClGunAimbot, &Button))
		{
			g_Config.m_ClGunAimbot ^= 1;
		}
		if(g_Config.m_ClGunAimbot)
		{

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClGunAimbotSilence, Localize("Silence"), g_Config.m_ClGunAimbotSilence, &Button))
			{
				g_Config.m_ClGunAimbotSilence ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Priority: %s", m_Modes[g_Config.m_ClGunAimbotPriority - 1].c_str());
			if(DoButton_CheckBox_Number(&g_Config.m_ClGunAimbotPriority, aBuf, g_Config.m_ClGunAimbotPriority, &Button))
			{
				if(g_Config.m_ClGunAimbotPriority == 5)
					g_Config.m_ClGunAimbotPriority = 1;
				else
					g_Config.m_ClGunAimbotPriority++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClGunAimbotFov, &g_Config.m_ClGunAimbotFov, &Button, Localize("Fov"), 1, 360);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClGunAimbotIgnoreFriends, Localize("Ignore Friends"), g_Config.m_ClGunAimbotIgnoreFriends, &Button))
			{
				g_Config.m_ClGunAimbotIgnoreFriends ^= 1;
			}		

		}

		s_SectionBoxesAimbot.back().h = Right.y - s_SectionBoxesAimbot.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesAimbot.push_back(Right);
		
		Ui()->DoLabel_AutoLineSize(Localize("Shotgun"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClShotgunAimbot, Localize("Enable"), g_Config.m_ClShotgunAimbot, &Button))
		{
			g_Config.m_ClShotgunAimbot ^= 1;
		}
		if(g_Config.m_ClShotgunAimbot)
		{

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClShotgunAimbotSilence, Localize("Silence"), g_Config.m_ClShotgunAimbotSilence, &Button))
			{
				g_Config.m_ClShotgunAimbotSilence ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Priority: %s", m_Modes[g_Config.m_ClShotgunAimbotPriority - 1].c_str());
			if(DoButton_CheckBox_Number(&g_Config.m_ClShotgunAimbotPriority, aBuf, g_Config.m_ClShotgunAimbotPriority, &Button))
			{
				if(g_Config.m_ClShotgunAimbotPriority == 5)
					g_Config.m_ClShotgunAimbotPriority = 1;
				else
					g_Config.m_ClShotgunAimbotPriority++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClShotgunAimbotFov, &g_Config.m_ClShotgunAimbotFov, &Button, Localize("Fov"), 1, 360);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClShotgunAimbotIgnoreFriends, Localize("Ignore Friends"), g_Config.m_ClShotgunAimbotIgnoreFriends, &Button))
			{
				g_Config.m_ClShotgunAimbotIgnoreFriends ^= 1;
			}		

		}

		s_SectionBoxesAimbot.back().h = Right.y - s_SectionBoxesAimbot.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesAimbot.push_back(Right);

		Ui()->DoLabel_AutoLineSize(Localize("Grenade"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClGrenadeAimbot, Localize("Enable"), g_Config.m_ClGrenadeAimbot, &Button))
		{
			g_Config.m_ClGrenadeAimbot ^= 1;
		}
		if(g_Config.m_ClGrenadeAimbot)
		{

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClGrenadeAimbotSilence, Localize("Silence"), g_Config.m_ClGrenadeAimbotSilence, &Button))
			{
				g_Config.m_ClGrenadeAimbotSilence ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Priority: %s", m_Modes[g_Config.m_ClGrenadeAimbotPriority - 1].c_str());
			if(DoButton_CheckBox_Number(&g_Config.m_ClGrenadeAimbotPriority, aBuf, g_Config.m_ClGrenadeAimbotPriority, &Button))
			{
				if(g_Config.m_ClGrenadeAimbotPriority == 5)
					g_Config.m_ClGrenadeAimbotPriority = 1;
				else
					g_Config.m_ClGrenadeAimbotPriority++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClGrenadeAimbotFov, &g_Config.m_ClGrenadeAimbotFov, &Button, Localize("Fov"), 1, 360);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClGrenadeAimbotIgnoreFriends, Localize("Ignore Friends"), g_Config.m_ClGrenadeAimbotIgnoreFriends, &Button))
			{
				g_Config.m_ClGrenadeAimbotIgnoreFriends ^= 1;
			}		

		}

		s_SectionBoxesAimbot.back().h = Right.y - s_SectionBoxesAimbot.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesAimbot.push_back(Right);

		Ui()->DoLabel_AutoLineSize(Localize("Laser"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClLaserAimbot, Localize("Enable"), g_Config.m_ClLaserAimbot, &Button))
		{
			g_Config.m_ClLaserAimbot ^= 1;
		}
		if(g_Config.m_ClLaserAimbot)
		{

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClLaserAimbotSilence, Localize("Silence"), g_Config.m_ClLaserAimbotSilence, &Button))
			{
				g_Config.m_ClLaserAimbotSilence ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Priority: %s", m_Modes[g_Config.m_ClLaserAimbotPriority - 1].c_str());	
			if(DoButton_CheckBox_Number(&g_Config.m_ClLaserAimbotPriority, aBuf, g_Config.m_ClLaserAimbotPriority, &Button))
			{
				if(g_Config.m_ClLaserAimbotPriority == 5)
					g_Config.m_ClLaserAimbotPriority = 1;
				else
					g_Config.m_ClLaserAimbotPriority++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClLaserAimbotFov, &g_Config.m_ClLaserAimbotFov, &Button, Localize("Fov"), 1, 360);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClLaserAimbotIgnoreFriends, Localize("Ignore Friends"), g_Config.m_ClLaserAimbotIgnoreFriends, &Button))
			{
				g_Config.m_ClLaserAimbotIgnoreFriends ^= 1;
			}		

		}

		s_SectionBoxesAimbot.back().h = Right.y - s_SectionBoxesAimbot.back().y;

		CUIRect ScrollRegion;
		ScrollRegion.x = MainView.x;
		ScrollRegion.y = std::max(Left.y, Right.y) + 5.0f * 2.0f;
		ScrollRegion.w = MainView.w;
		ScrollRegion.h = 0.0f;
		s_ScrollRegion.AddRect(ScrollRegion);

		s_ScrollRegion.End();

	}
	else if(s_CurTab == GCLIENT_TAB_MAIN)
	{
		CUIRect Main;

		vec2 ScrollOffset = vec2(0.0f, 0.0f);
		static vec2 PrevScrollOffset = vec2(0.0f, 0.0f);

		static CScrollRegion s_ScrollRegion;
		CScrollRegionParams ScrollParams;
		ScrollParams.m_ScrollUnit = 60.0f;
		ScrollParams.m_ScrollbarMargin = 5.0f;
		s_ScrollRegion.Begin(&MainView, &ScrollParams);

		//MainView.y += ScrollOffset.y;

		MainView.VSplitRight(5.0f, &MainView, nullptr); // Padding for scrollbar
		MainView.VSplitLeft(5.0f, nullptr, &MainView); // Padding for scrollbar

		MainView.VSplitMid(&Left, &Right, MarginBetweenViews);
		Left.VSplitLeft(5.0f, nullptr, &Left);
		Right.VSplitRight(5.0f, &Right, nullptr);

		static std::vector<CUIRect> s_SectionBoxesMain;
		for(CUIRect &Section : s_SectionBoxesMain)
		{
			float Padding = MarginBetweenViews * 0.6666f;
			Section.w += Padding;
			Section.h += Padding;
			Section.x -= Padding * 0.50f;
			Section.y -= Padding * 0.50f;
			Section.y -= PrevScrollOffset.y - ScrollOffset.y;
			Section.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), IGraphics::CORNER_ALL, 10.0f);
		}
		PrevScrollOffset = ScrollOffset;
		s_SectionBoxesMain.clear();

		Left.HSplitTop(10.0f, &Button, &Left);
		s_SectionBoxesMain.push_back(Left);

		Ui()->DoLabel_AutoLineSize(Localize("Bots"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoAled, Localize("Auto Aled"), g_Config.m_ClAutoAled, &Button))
		{
			g_Config.m_ClAutoAled ^= 1;
		}
		
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoRehook, Localize("Auto Rehook"), g_Config.m_ClAutoRehook, &Button))
		{
			g_Config.m_ClAutoRehook ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClGrenadeSave, Localize("Auto Grenade Save"), g_Config.m_ClGrenadeSave, &Button))
		{
			g_Config.m_ClGrenadeSave ^= 1;
		}	

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClSpamFire, Localize("Auto Spam Fire"), g_Config.m_ClSpamFire, &Button))
		{
			g_Config.m_ClSpamFire ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoSpamJump, Localize("Auto Spam Jump"), g_Config.m_ClAutoSpamJump, &Button))
		{
			g_Config.m_ClAutoSpamJump ^= 1;
		}
		
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRapidFire, Localize("Rapid Fire"), g_Config.m_ClRapidFire, &Button))
		{
			g_Config.m_ClRapidFire ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoStop, Localize("Auto Stop"), g_Config.m_ClAutoStop, &Button))
		{
			g_Config.m_ClAutoStop ^= 1;
		}

		if(g_Config.m_ClAutoStop)
		{
			Left.VSplitLeft(20.0f, 0, &Left);
			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClAutoStopGround, Localize("On Ground"), g_Config.m_ClAutoStopGround, &Button))
			{
				g_Config.m_ClAutoStopGround ^= 1;
			}

			Left.x -= 20.0f;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClFlybot, Localize("Flybot Gores"), g_Config.m_ClFlybot, &Button))
		{
			g_Config.m_ClFlybot ^= 1;
		}
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClJetRide, Localize("Jet Ride"), g_Config.m_ClJetRide, &Button))
		{
			g_Config.m_ClJetRide ^= 1;
		}

		s_SectionBoxesMain.back().h = Left.y - s_SectionBoxesMain.back().y;


		Right.HSplitTop(10.0f, &Button, &Right);
		s_SectionBoxesMain.push_back(Right);

		Ui()->DoLabel_AutoLineSize(Localize("Other"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClSkinRandomaizer, Localize("Skin Randomaizer"), g_Config.m_ClSkinRandomaizer, &Button))
		{
			g_Config.m_ClSkinRandomaizer ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClSendInputAlways, Localize("Send Input Always"), g_Config.m_ClSendInputAlways, &Button))
		{
			g_Config.m_ClSendInputAlways ^= 1;
		}	

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClAntiAfk, Localize("Anti Afk"), g_Config.m_ClAntiAfk, &Button))
		{
			g_Config.m_ClAntiAfk ^= 1;
		}

		if(g_Config.m_ClAntiAfk)
		{
			Right.VSplitLeft(20.0f, nullptr, &Right);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAntiAfkDummy, Localize("Dummy"), g_Config.m_ClAntiAfkDummy, &Button))
			{
				g_Config.m_ClAntiAfkDummy ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClAntiAfkSec, &g_Config.m_ClAntiAfkSec, &Button, Localize("Interval(in sec)"), 1, 100);
			Right.x -= 20.0f;
		}

		s_SectionBoxesMain.back().h = Right.y - s_SectionBoxesMain.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesMain.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Fake Aim"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClFakeAim, Localize("Enable"), g_Config.m_ClFakeAim, &Button))
		{
			g_Config.m_ClFakeAim ^= 1;
		}
		if(g_Config.m_ClFakeAim)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClShowFakeAim, Localize("Show Fake Aim"), g_Config.m_ClShowFakeAim, &Button))
			{
				g_Config.m_ClShowFakeAim ^= 1;
			}
			
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClFakeAimDummy, Localize("Dummy"), g_Config.m_ClFakeAimDummy, &Button))
			{
				g_Config.m_ClFakeAimDummy ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			char aBuf[64];
			std::string m_Modes[] = {"Spin", "Inverted", "Random", "Robot", "Closest Player"};
			str_format(aBuf, sizeof(aBuf), "Fake Aim Mode: %s", m_Modes[g_Config.m_ClFakeMode - 1].c_str());
			
			if(DoButton_CheckBox_Number(&g_Config.m_ClFakeMode, aBuf, g_Config.m_ClFakeMode, &Button))
			{
				if(g_Config.m_ClFakeMode == 5)
					g_Config.m_ClFakeMode = 1;
				else
					g_Config.m_ClFakeMode++;
			}
			
			//Right.HSplitTop(20.0f, &Button, &Right);
			//Ui()->DoScrollbarOption(&g_Config.m_ClFakeMode, &g_Config.m_ClFakeMode, &Button, Localize("Fake Aim Mode"), 1, 3);
			
			if(g_Config.m_ClFakeMode == 1)
			{
				Right.HSplitTop(20.0f, &Button, &Right);
				Ui()->DoScrollbarOption(&g_Config.m_ClFakeAimSpeed, &g_Config.m_ClFakeAimSpeed, &Button, Localize("Fake Aim Speed"), 1, 60);
			}
		}

		s_SectionBoxesMain.back().h = Right.y - s_SectionBoxesMain.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesMain.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Emote Spammer"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClEmoteSpammer, Localize("Enable"), g_Config.m_ClEmoteSpammer, &Button))
		{
			g_Config.m_ClEmoteSpammer ^= 1;
		}
		if(g_Config.m_ClEmoteSpammer)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClEmoteSpammerSpeed, &g_Config.m_ClEmoteSpammerSpeed, &Button, Localize("Speed"), 1, 500);
			
			if(g_Config.m_ClEmoteSpammerEmote > 0)
			{
				Right.HSplitTop(20.0f, &Button, &Right);
				Ui()->DoScrollbarOption(&g_Config.m_ClEmoteSpammerEmote, &g_Config.m_ClEmoteSpammerEmote, &Button, Localize("Emote"), 0, 15);
			}
			else
			{
				Right.HSplitTop(20.0f, &Button, &Right);
				Ui()->DoScrollbarOption(&g_Config.m_ClEmoteSpammerEmote, &g_Config.m_ClEmoteSpammerEmote, &Button, Localize("Emote: random"), 0, 15);				
			}
			
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClEmoteSpammerDummy, Localize("Emote Spam With Dummy"), g_Config.m_ClEmoteSpammerDummy, &Button))
			{
				g_Config.m_ClEmoteSpammerDummy ^= 1;
			}			
		}		

		s_SectionBoxesMain.back().h = Right.y - s_SectionBoxesMain.back().y;
		

		//REPAIR THIS FUNCTION PLS !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

		// Right.HSplitTop(25.0f, &Button, &Right);
		// s_SectionBoxes.push_back(Right);
		// Ui()->DoLabel_AutoLineSize(Localize("Grenade Save"), HeadlineFontSize,
		// 	TEXTALIGN_ML, &Right, HeadlineHeight);		
			
		// Right.HSplitTop(20.0f, &Button, &Right);
		// if(DoButton_CheckBox(&g_Config.m_ClGrenadeSave, Localize("Grenade Save"), g_Config.m_ClGrenadeSave, &Button))
		// {
		// 	g_Config.m_ClGrenadeSave ^= 1;
		// }		
		
		// if(g_Config.m_ClGrenadeSave)
		// {
		// 	Right.HSplitTop(20.0f, &Button, &Right);
		// 	if(DoButton_CheckBox(&g_Config.m_ClGrenadeSaveAutoSwitch, Localize("Auto Grenade"), g_Config.m_ClGrenadeSaveAutoSwitch, &Button))
		// 	{
		// 		g_Config.m_ClGrenadeSaveAutoSwitch ^= 1;
		// 	}				
			
		// 	Right.HSplitTop(20.0f, &Button, &Right);
		// 	Ui()->DoScrollbarOption(&g_Config.m_ClGrenadeSaveFov, &g_Config.m_ClGrenadeSaveFov, &Button, Localize("Fov"), 1, 360);
		// }

		// s_SectionBoxes.back().h = Right.y - s_SectionBoxes.back().y;


		/*
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoShotgun, Localize("Auto shotgun bot if fire"), g_Config.m_ClAutoShotgun, &Button))
		{
			g_Config.m_ClAutoShotgun ^= 1;
		}
		if(g_Config.m_ClAutoShotgun)
		{
			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoShotgunMaxBounces, &g_Config.m_ClAutoShotgunMaxBounces, &Button, Localize("Max bounces"), 1, 10);			
		}
		*/
		
		
		//CUIRect UnFreeze, LeftLeft, RightRight;
		//MainView.HSplitTop(210.0f, &UnFreeze, &MainView);
		//UnFreeze.HSplitTop(125.0f, &Label, &UnFreeze);


		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesMain.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Auto Unfreeze"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);
		
		//UnFreeze.HSplitTop(75.0f, nullptr, &UnFreeze);
		//UnFreeze.VSplitMid(&LeftLeft, &RightRight, 20.0f);	

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoUnFreeze, Localize("Enable"), g_Config.m_ClAutoUnFreeze, &Button))
		{
			g_Config.m_ClAutoUnFreeze ^= 1;
		}

		if(g_Config.m_ClAutoUnFreeze)
		{
			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClAutoUnFreezeChangeLaser, Localize("Auto Laser"), g_Config.m_ClAutoUnFreezeChangeLaser, &Button))
			{
				g_Config.m_ClAutoUnFreezeChangeLaser ^= 1;
			}
			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClAutoUnFreezeSilence, Localize("Silence"), g_Config.m_ClAutoUnFreezeSilence, &Button))
			{
				g_Config.m_ClAutoUnFreezeSilence ^= 1;
			}
			
			Left.HSplitTop(20.0f, &Button, &Left);
			
			
			std::string m_Modes[] = { "Priority: Quickly", "Priority: Long", "Priority: Closest To Mouse" };
 			if(DoButton_CheckBox_Number(&g_Config.m_ClAutoUnFreezePriority, m_Modes[g_Config.m_ClAutoUnFreezePriority - 1].c_str(), g_Config.m_ClAutoUnFreezePriority, &Button))
			{
				if(g_Config.m_ClAutoUnFreezePriority == 3)
					g_Config.m_ClAutoUnFreezePriority = 1;
				else
					g_Config.m_ClAutoUnFreezePriority++;
			}

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoUnFreezeActivationTick, &g_Config.m_ClAutoUnFreezeActivationTick, &Button, Localize("Activation Tick"), 1, 10);

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoUnFreezeAccuracy, &g_Config.m_ClAutoUnFreezeAccuracy, &Button, Localize("Accuracy"), 1, 100);

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoUnFreezePredictTicks, &g_Config.m_ClAutoUnFreezePredictTicks, &Button, Localize("Ticks Predict"), 1, 200);
			
			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoUnFreezeFov, &g_Config.m_ClAutoUnFreezeFov, &Button, Localize("FOV"), 1, 360);

		}

		s_SectionBoxesMain.back().h = Left.y - s_SectionBoxesMain.back().y;

		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesMain.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Auto Shotgun"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClAutoShotgun, Localize("Enable"), g_Config.m_ClAutoShotgun, &Button))
		{
			g_Config.m_ClAutoShotgun ^= 1;
		}
		if(g_Config.m_ClAutoShotgun)
		{

			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_CheckBox(&g_Config.m_ClAutoShotgunSilence, Localize("Silence"), g_Config.m_ClAutoShotgunSilence, &Button))
			{
				g_Config.m_ClAutoShotgunSilence ^= 1;
			}

			Left.HSplitTop(20.0f, &Button, &Left);
			const char *m_ModesBounces[] = { "Bounces: Least", "Bounces: Most" };
 			if(DoButton_CheckBox_Number(&g_Config.m_ClAutoShotgunPriorityBounces, m_ModesBounces[g_Config.m_ClAutoShotgunPriorityBounces - 1], g_Config.m_ClAutoShotgunPriorityBounces, &Button))
			{
				if(g_Config.m_ClAutoShotgunPriorityBounces == 2)
					g_Config.m_ClAutoShotgunPriorityBounces = 1;
				else
					g_Config.m_ClAutoShotgunPriorityBounces++;
			}

			Left.HSplitTop(20.0f, &Button, &Left);
			const char *m_ModesSpeed[] = { "Speed: Least", "Speed: Most" };
 			if(DoButton_CheckBox_Number(&g_Config.m_ClAutoShotgunPrioritySpeed, m_ModesSpeed[g_Config.m_ClAutoShotgunPrioritySpeed - 1], g_Config.m_ClAutoShotgunPrioritySpeed, &Button))
			{
				if(g_Config.m_ClAutoShotgunPrioritySpeed == 2)
					g_Config.m_ClAutoShotgunPrioritySpeed = 1;
				else
					g_Config.m_ClAutoShotgunPrioritySpeed++;
			}

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoShotgunMaxPredTicks, &g_Config.m_ClAutoShotgunMaxPredTicks, &Button, Localize("Ticks"), 1, 100);

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoShotgunFov, &g_Config.m_ClAutoShotgunFov, &Button, Localize("FOV"), 1, 360);

		}
		s_SectionBoxesMain.back().h = Left.y - s_SectionBoxesMain.back().y;


		/*
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClAvoidFreeze, Localize("Avoid Freeze"), g_Config.m_ClAvoidFreeze, &Button))
		{
			g_Config.m_ClAvoidFreeze ^= 1;
		}

		if(g_Config.m_ClAvoidFreeze)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAvoidJumpSave, Localize("Jump Save"), g_Config.m_ClAvoidJumpSave, &Button))
			{
				g_Config.m_ClAvoidJumpSave ^= 1;
			}
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAvoidWeapons, Localize("Use weapon for avoid"), g_Config.m_ClAvoidWeapons, &Button))
			{
				g_Config.m_ClAvoidWeapons ^= 1;
			}
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAvoidFreezeDontPredIfLastAct, Localize("Predict if you last activity from you"), g_Config.m_ClAvoidFreezeDontPredIfLastAct, &Button))
			{
				g_Config.m_ClAvoidFreezeDontPredIfLastAct ^= 1;
			}
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAvoidDontPred, Localize("Predict if fall on tile"), g_Config.m_ClAvoidDontPred, &Button))
			{
				g_Config.m_ClAvoidDontPred ^= 1;
			}
			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClAvoidPredictionX, &g_Config.m_ClAvoidPredictionX, &Button, Localize("Max pred x ticks"), 1, 50);
			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClAvoidPredictionY, &g_Config.m_ClAvoidPredictionY, &Button, Localize("Max pred y ticks"), 1, 50);

		}
		
		*/

		//CUIRect DummyFunc;
		//MainView.HSplitTop(110.0f, &DummyFunc, &MainView);
		//DummyFunc.HSplitTop(30.0f, &Label, &DummyFunc);
		//Label.HSplitTop(150.0f, &Label, &DummyFunc);
		//Label.VSplitMid(nullptr, &Label, 20.0f);
		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesMain.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Dummy Functions"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		//DummyFunc.HSplitTop(-55.0f, nullptr, &DummyFunc);
		//DummyFunc.VSplitMid(&Left, &Right, 20.0f);
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClAutoUnFreezeLaser, Localize("Auto Dummy Unfreeze"), g_Config.m_ClAutoUnFreezeLaser, &Button))
		{
			g_Config.m_ClAutoUnFreezeLaser ^= 1;
		}

		if(g_Config.m_ClAutoUnFreezeLaser)
		{
			Right.VSplitLeft(20.0f, 0, &Right);
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAutoUnFreezeLaserFriends, Localize("Unfreeze Friends"), g_Config.m_ClAutoUnFreezeLaserFriends, &Button))
			{
				g_Config.m_ClAutoUnFreezeLaserFriends ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAutoUnFreezeLaserWallshots, Localize("Wallshot"), g_Config.m_ClAutoUnFreezeLaserWallshots, &Button))
			{
				g_Config.m_ClAutoUnFreezeLaserWallshots ^= 1;
			}

			Right.x -= 20.0f;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClDummyHookSave, Localize("Auto Hook Save"), g_Config.m_ClDummyHookSave, &Button))
		{
			g_Config.m_ClDummyHookSave ^= 1;
		}
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClDummyShotgunSave, Localize("Auto Shotgun Save"), g_Config.m_ClDummyShotgunSave, &Button))
		{
			g_Config.m_ClDummyShotgunSave ^= 1;
		}
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClStayOnDummy, Localize("Dummy Stay on Position"), g_Config.m_ClStayOnDummy, &Button))
		{
			g_Config.m_ClStayOnDummy ^= 1;
		}
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClHookFly, Localize("Hook Fly"), g_Config.m_ClHookFly, &Button))
		{
			g_Config.m_ClHookFly ^= 1;
		}
		s_SectionBoxesMain.back().h = Right.y - s_SectionBoxesMain.back().y;


		CUIRect ScrollRegion;
		ScrollRegion.x = MainView.x;
		ScrollRegion.y = std::max(Left.y, Right.y) + 5.0f * 2.0f;
		ScrollRegion.w = MainView.w;
		ScrollRegion.h = 0.0f;
		s_ScrollRegion.AddRect(ScrollRegion);

		s_ScrollRegion.End();

	}
	else if(s_CurTab == GCLIENT_TAB_AVOID)
	{

	}
	else if(s_CurTab == GClIENT_TAB_BINDS)
	{
		CUIRect Binds;
		//MainView.HSplitTop(110.0f, &Binds, &MainView);

		MainView.VSplitRight(5.0f, &MainView, nullptr); // Padding for scrollbar
		MainView.VSplitLeft(5.0f, nullptr, &MainView); // Padding for scrollbar

		MainView.VSplitMid(&Left, &Right, MarginBetweenViews);
		Left.VSplitLeft(5.0f, nullptr, &Left);
		Right.VSplitRight(5.0f, &Right, nullptr);

		Left.HSplitTop(5.0f, &Button, &Left);
		Right.HSplitTop(5.0f, &Button, &Right);

		//Binds	
		s_SectionBoxes.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Binds"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		static CButtonContainer s_ReaderButtonBalanceBot, s_ClearButtonBalanceBot;
		DoLine_KeyReader(Left, s_ReaderButtonBalanceBot, s_ClearButtonBalanceBot, Localize("Balance Bot"), "+toggle cheat_balance_bot 1 0");

		static CButtonContainer s_ReaderButtonToCenterTile, s_ClearButtonToCenterTile;
		DoLine_KeyReader(Left, s_ReaderButtonToCenterTile, s_ClearButtonToCenterTile, Localize("To center tile"), "+toggle cheat_to_center_tile 1 0");

		static CButtonContainer s_ReaderButtonAutoEdge, s_ClearButtonAutoEdge;
		DoLine_KeyReader(Left, s_ReaderButtonAutoEdge, s_ClearButtonAutoEdge, Localize("Edge Bot"), "+toggle cheat_autoedge 1 0");

		static CButtonContainer s_ReaderButtonPixelWalk, s_ClearButtonPixelWalk;
		DoLine_KeyReader(Left, s_ReaderButtonPixelWalk, s_ClearButtonPixelWalk, Localize("Pixel Walk"), "+toggle cheat_pixel_walk 1 0");

		static CButtonContainer s_ReaderButtonAutoTaserShot, s_ClearButtonAutoTaserShot;
		DoLine_KeyReader(Left, s_ReaderButtonAutoTaserShot, s_ClearButtonAutoTaserShot, Localize("Auto Taser Shot"), "taser_auto_shot");

		static CButtonContainer s_ReaderButtonSilentSpec, s_ClearButtonSilentSpec;
		DoLine_KeyReader(Left, s_ReaderButtonSilentSpec, s_ClearButtonSilentSpec, Localize("Silent Spectate"), "silent_spec");

		s_SectionBoxes.back().h = Left.y - s_SectionBoxes.back().y;

		//Binds	
		s_SectionBoxes.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("TClient Binds"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		static CButtonContainer s_ReaderButtonBindWheel, s_ClearButtonBindWheel;
		DoLine_KeyReader(Right, s_ReaderButtonBindWheel, s_ClearButtonBindWheel, Localize("Bind Wheel"), "+bindwheel ");

		s_SectionBoxes.back().h = Right.y - s_SectionBoxes.back().y;

	}
	else if(s_CurTab == GCLIENT_TAB_VISUALS)
	{
		
		const float ColorPickerLineSize = 25.0f;
		const float ColorPickerLabelSize = 13.0f;
		const float ColorPickerLineSpacing = 5.0f;				
		
		CUIRect Render;
		//MainView.HSplitTop(110.0f, &Render, &MainView);
		//Render.HSplitTop(30.0f, &Label, &Render);
		//Ui()->DoLabel(&Label, Localize("Weapon Lines"), 20.0f, TEXTALIGN_ML);
		//Label.VSplitMid(nullptr, &Label, 20.0f);
		//Ui()->DoLabel(&Label, Localize("Render"), 20.0f, TEXTALIGN_ML);

		vec2 ScrollOffset = vec2(0.0f, 0.0f);
		static vec2 PrevScrollOffset = vec2(0.0f, 0.0f);

		static CScrollRegion s_ScrollRegion;
		CScrollRegionParams ScrollParams;
		ScrollParams.m_ScrollUnit = 60.0f;
		ScrollParams.m_ScrollbarMargin = 5.0f;
		s_ScrollRegion.Begin(&MainView, &ScrollParams);

		MainView.VSplitRight(5.0f, &MainView, nullptr); // Padding for scrollbar
		MainView.VSplitLeft(5.0f, nullptr, &MainView); // Padding for scrollbar

		MainView.VSplitMid(&Left, &Right, MarginBetweenViews);
		Left.VSplitLeft(5.0f, nullptr, &Left);
		Right.VSplitRight(5.0f, &Right, nullptr);

		Left.HSplitTop(5.0f, &Button, &Left);
		Right.HSplitTop(5.0f, &Button, &Right);

		static std::vector<CUIRect> s_SectionBoxesVisuals;
		for(CUIRect &Section : s_SectionBoxesVisuals)
		{
			float Padding = MarginBetweenViews * 0.6666f;
			Section.w += Padding;
			Section.h += Padding;
			Section.x -= Padding * 0.50f;
			Section.y -= Padding * 0.50f;
			Section.y -= PrevScrollOffset.y - ScrollOffset.y;
			Section.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), IGraphics::CORNER_ALL, 10.0f);
		}
		PrevScrollOffset = ScrollOffset;
		s_SectionBoxesVisuals.clear();

		Left.HSplitTop(10.0f, &Button, &Left);
		Right.HSplitTop(10.0f, &Button, &Right);

		s_SectionBoxesVisuals.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Weapon Lines"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);
	
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderGunLines, Localize("Gun Lines"), g_Config.m_ClRenderGunLines, &Button))
		{
			g_Config.m_ClRenderGunLines ^= 1;
		}
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderShotgunLines, Localize("Shotgun Lines"), g_Config.m_ClRenderShotgunLines, &Button))
		{
			g_Config.m_ClRenderShotgunLines ^= 1;
		}
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderGrenadeLines, Localize("Grenade Lines"), g_Config.m_ClRenderGrenadeLines, &Button))
		{
			g_Config.m_ClRenderGrenadeLines ^= 1;
		}		
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderLaserLines, Localize("Laser Lines"), g_Config.m_ClRenderLaserLines, &Button))
		{
			g_Config.m_ClRenderLaserLines ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		Ui()->DoScrollbarOption(&g_Config.m_ClRenderWeaponLinesAlpha, &g_Config.m_ClRenderWeaponLinesAlpha, &Button, Localize("Alpha"), 1, 100);			

		s_SectionBoxesVisuals.back().h = Left.y - s_SectionBoxesVisuals.back().y;

		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesVisuals.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Trajectory"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);
	
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTrajectoryGun, Localize("Gun"), g_Config.m_ClTrajectoryGun, &Button))
		{
			g_Config.m_ClTrajectoryGun ^= 1;
		}
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTrajectoryShotgun, Localize("Shotgun"), g_Config.m_ClTrajectoryShotgun, &Button))
		{
			g_Config.m_ClTrajectoryShotgun ^= 1;
		}
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTrajectoryGrenade, Localize("Grenade"), g_Config.m_ClTrajectoryGrenade, &Button))
		{
			g_Config.m_ClTrajectoryGrenade ^= 1;
		}		
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTrajectoryLaser, Localize("Laser"), g_Config.m_ClTrajectoryLaser, &Button))
		{
			g_Config.m_ClTrajectoryLaser ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		Ui()->DoScrollbarOption(&g_Config.m_ClRenderTrajectoryAlpha, &g_Config.m_ClRenderTrajectoryAlpha, &Button, Localize("Alpha"), 1, 100);			


		s_SectionBoxesVisuals.back().h = Left.y - s_SectionBoxesVisuals.back().y;

		s_SectionBoxesVisuals.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Predict"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClPredictionPositions, Localize("Show Predict Position"), g_Config.m_ClPredictionPositions, &Button))
		{
			g_Config.m_ClPredictionPositions ^= 1;
		}
		if(g_Config.m_ClPredictionPositions)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClPredictionPositionsTicks, &g_Config.m_ClPredictionPositionsTicks, &Button, Localize("Max Prediction Ticks"), 1, 150);			
		}

		s_SectionBoxesVisuals.back().h = Right.y - s_SectionBoxesVisuals.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesVisuals.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Tee Trails"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderEffectTrail, Localize("Enable"), g_Config.m_ClRenderEffectTrail, &Button))
		{
			g_Config.m_ClRenderEffectTrail ^= 1;
		}

		if(g_Config.m_ClRenderEffectTrail)
		{
			const std::string TrailList[] = { "Smoke", "Projectile Dot", "Ninja" };

			Right.HSplitTop(20.0f, &Button, &Right);
			char aBuf[64];
			str_format(aBuf, sizeof(aBuf), "Type: %s", TrailList[g_Config.m_ClRenderCurrentTrail].c_str());	
			if(DoButton_CheckBox_Number(&g_Config.m_ClRenderCurrentTrail, aBuf, g_Config.m_ClRenderCurrentTrail, &Button))
			{
				if(g_Config.m_ClRenderCurrentTrail == 2)
					g_Config.m_ClRenderCurrentTrail = 0;
				else
					g_Config.m_ClRenderCurrentTrail++;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClRenderCurrentTrailOnOthers, Localize("Others"), g_Config.m_ClRenderCurrentTrailOnOthers, &Button))
			{
				g_Config.m_ClRenderCurrentTrailOnOthers ^= 1;
			}	

			static CButtonContainer s_StartColor;
			const ColorRGBA GreenDefault(0.78f, 1.0f, 0.8f, 1.0f);
			DoLine_ColorPicker(&s_StartColor, ColorPickerLineSize, ColorPickerLabelSize, ColorPickerLineSpacing, &Right, Localize("Color"), &g_Config.m_ClRenderColorTrain, GreenDefault, false);

		}

		s_SectionBoxesVisuals.back().h = Right.y - s_SectionBoxesVisuals.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesVisuals.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("ArrayList"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderFunctionList, Localize("Enable"), g_Config.m_ClRenderFunctionList, &Button))
		{
			g_Config.m_ClRenderFunctionList ^= 1;
		}

		if(g_Config.m_ClRenderFunctionList)
		{
			static CButtonContainer s_Color;
			ColorRGBA GreenDefault(0.78f, 1.0f, 0.8f, 1.0f);
			DoLine_ColorPicker(&s_Color, ColorPickerLineSize, ColorPickerLabelSize, ColorPickerLineSpacing, &Right, Localize("Color"), &g_Config.m_ClRenderFunctionListColor, GreenDefault, false);

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClRenderFunctionListFontSize, &g_Config.m_ClRenderFunctionListFontSize, &Button, Localize("Font Size"), 1, 10);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClRenderFunctionListRainbow, Localize("Rainbow"), g_Config.m_ClRenderFunctionListRainbow, &Button))
			{
				g_Config.m_ClRenderFunctionListRainbow ^= 1;
			}
		}

		s_SectionBoxesVisuals.back().h = Right.y - s_SectionBoxesVisuals.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesVisuals.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Spectator List"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClDrawSpectatorList, Localize("Enable"), g_Config.m_ClDrawSpectatorList, &Button))
		{
			g_Config.m_ClDrawSpectatorList ^= 1;
		}

		if(g_Config.m_ClDrawSpectatorList)
		{
			static CButtonContainer s_Color;
			ColorRGBA GreenDefault(0.78f, 1.0f, 0.8f, 1.0f);
			DoLine_ColorPicker(&s_Color, ColorPickerLineSize, ColorPickerLabelSize, ColorPickerLineSpacing, &Right, Localize("Color"), &g_Config.m_ClSpectatorListColor, GreenDefault, false);

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClSpectatorListRainbow, Localize("Rainbow"), g_Config.m_ClSpectatorListRainbow, &Button))
			{
				g_Config.m_ClSpectatorListRainbow ^= 1;
			}
		}

		s_SectionBoxesVisuals.back().h = Right.y - s_SectionBoxesVisuals.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesVisuals.push_back(Right); 
		Ui()->DoLabel_AutoLineSize(Localize("Optimization"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawProjectileTrail, Localize("Dont Render Projectile Trail"), g_Config.m_ClRenderDontDrawProjectileTrail, &Button))
		{
			g_Config.m_ClRenderDontDrawProjectileTrail ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawPickupAnimations, Localize("Dont Render Pickup Animation"), g_Config.m_ClRenderDontDrawPickupAnimations, &Button))
		{
			g_Config.m_ClRenderDontDrawPickupAnimations ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawProjectileAnimations, Localize("Dont Render Projectile Animation"), g_Config.m_ClRenderDontDrawProjectileAnimations, &Button))
		{
			g_Config.m_ClRenderDontDrawProjectileAnimations ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawExplosionSmoke, Localize("Dont Render Explosion Smoke"), g_Config.m_ClRenderDontDrawExplosionSmoke, &Button))
		{
			g_Config.m_ClRenderDontDrawExplosionSmoke ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawHammerHit, Localize("Dont Render Hammer Hit Effect"), g_Config.m_ClRenderDontDrawHammerHit, &Button))
		{
			g_Config.m_ClRenderDontDrawHammerHit ^= 1;
		}


		s_SectionBoxesVisuals.back().h = Right.y - s_SectionBoxesVisuals.back().y;
		
		/*
		//CUIRect Trail;
		//MainView.HSplitTop(210.0f, &Trail, &MainView);
		//Trail.HSplitTop(45.0f, &Label, &Trail);
		Left.HSplitTop(20.0f, &Button, &Left);
		Ui()->DoLabel_AutoLineSize(Localize("Effect Trail"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);
			
		Right.HSplitTop(20.0f, &Button, &Right);
		Ui()->DoLabel_AutoLineSize(Localize("Game Render"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		//Trail.HSplitTop(5.0f, nullptr, &Trail);
		//Trail.VSplitMid(&Left, &Right, 20.0f);
		
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClRenderEffectTrail, Localize("Enable Effect Trail"), g_Config.m_ClRenderEffectTrail, &Button))
		{
			g_Config.m_ClRenderEffectTrail ^= 1;
		}
		
		Left.HSplitTop(20.0f, &Button, &Left);
		Ui()->DoScrollbarOption(&g_Config.m_ClRenderCurrentTrail, &g_Config.m_ClRenderCurrentTrail, &Button, Localize("Effect Type"), 1, 5);		
		
		ColorRGBA GreenDefault(0.78f, 1.0f, 0.8f, 1.0f);
		static CButtonContainer s_EffectColor;
		DoLine_ColorPicker(&s_EffectColor, ColorPickerLineSize, ColorPickerLabelSize, ColorPickerLineSpacing, &Left, Localize("Effect Color"), &g_Config.m_ClRenderColorTrain, GreenDefault, false);
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawProjectileTrail, Localize("Dont Render Projectile Trails"), g_Config.m_ClRenderDontDrawProjectileTrail, &Button))
		{
			g_Config.m_ClRenderDontDrawProjectileTrail ^= 1;
		}
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawLaserHeads, Localize("Dont Render Laser Heads"), g_Config.m_ClRenderDontDrawLaserHeads, &Button))
		{
			g_Config.m_ClRenderDontDrawLaserHeads ^= 1;
		}
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawPickupAnimations, Localize("Dont Render Pickup Animations"), g_Config.m_ClRenderDontDrawPickupAnimations, &Button))
		{
			g_Config.m_ClRenderDontDrawPickupAnimations ^= 1;
		}
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawProjectileAnimations, Localize("Dont Render Projectile Animations"), g_Config.m_ClRenderDontDrawProjectileAnimations, &Button))
		{
			g_Config.m_ClRenderDontDrawProjectileAnimations ^= 1;
		}
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClRenderDontDrawExplosionSmoke, Localize("Dont Render Explosion Smoke"), g_Config.m_ClRenderDontDrawExplosionSmoke, &Button))
		{
			g_Config.m_ClRenderDontDrawExplosionSmoke ^= 1;
		}	
		*/	

		CUIRect ScrollRegion;
		ScrollRegion.x = MainView.x;
		ScrollRegion.y = std::max(Left.y, Right.y) + 5.0f * 2.0f;
		ScrollRegion.w = MainView.w;
		ScrollRegion.h = 0.0f;
		s_ScrollRegion.AddRect(ScrollRegion);

		s_ScrollRegion.End();
		
	}
	else if(s_CurTab == GCLIENT_TAB_TAS)
	{
		CUIRect TAS, LeftLeft, RightRight;

		//TAS.HSplitTop(30.0f, &Label, &TAS);
		//Ui()->DoLabel(&Label, Localize("Tas"), 20.0f, TEXTALIGN_ML);

		vec2 ScrollOffset = vec2(0.0f, 0.0f);
		static vec2 PrevScrollOffset = vec2(0.0f, 0.0f);

		static CScrollRegion s_ScrollRegion;
		CScrollRegionParams ScrollParams;
		ScrollParams.m_ScrollUnit = 60.0f;
		ScrollParams.m_ScrollbarMargin = 5.0f;
		s_ScrollRegion.Begin(&MainView, &ScrollParams);

		//MainView.y += ScrollOffset.y;

		MainView.VSplitRight(5.0f, &MainView, nullptr); // Padding for scrollbar
		MainView.VSplitLeft(5.0f, nullptr, &MainView); // Padding for scrollbar

		MainView.VSplitMid(&Left, &Right, MarginBetweenViews);
		Left.VSplitLeft(5.0f, nullptr, &Left);
		Right.VSplitRight(5.0f, &Right, nullptr);

		static std::vector<CUIRect> s_SectionBoxesTas;
		for(CUIRect &Section : s_SectionBoxesTas)
		{
			float Padding = MarginBetweenViews * 0.6666f;
			Section.w += Padding;
			Section.h += Padding;
			Section.x -= Padding * 0.50f;
			Section.y -= Padding * 0.50f;
			Section.y -= PrevScrollOffset.y - ScrollOffset.y;
			Section.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), IGraphics::CORNER_ALL, 10.0f);
		}
		PrevScrollOffset = ScrollOffset;
		s_SectionBoxesTas.clear();

		Left.HSplitTop(10.0f, &Button, &Left);
		Right.HSplitTop(10.0f, &Button, &Right);

		s_SectionBoxesTas.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Main"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);
		
		Left.HSplitTop(20.0f, &Button, &Left);
		Ui()->DoScrollbarOption(&g_Config.m_ClTasTPS, &g_Config.m_ClTasTPS, &Button, Localize("TPS"), 1, 50);

		Left.HSplitTop(10.0f, &Button, &Left);
		Left.VSplitMid(&LeftLeft, &RightRight, 8.0f);
		static CButtonContainer s_ButtonStartRecord, s_ButtonStartPlayback, s_ButtonSaveRecord, s_ButtonRestart;
		static CButtonContainer s_ButtonVoteYes, s_ButtonVoteNo;
		static bool Vote_YesOrNo = false;

		Left.HSplitTop(20.0f, &Button, &Left);

		LeftLeft.HSplitTop(20.0f, &Button, &LeftLeft);
		if(!GameClient()->m_TasRecorder.IsInWorld())
		{
			if(DoButton_Menu(&s_ButtonStartRecord, Localize("Enter TAS"), 0, &Button))
			{
				if(!GameClient()->m_TasRecorder.IsRecording())
				{
					GameClient()->m_TasRecorder.StartRecord(g_Config.m_ClTasCurrentFile);
					GameClient()->m_TasRecorderRender.ClearCharacers();
				}
				else
					GameClient()->m_TasRecorder.EnterTAS();
			}
		}
		else
		{
			if(DoButton_Menu(&s_ButtonStartRecord, Localize("Stop"), 0, &Button, 1U, nullptr, 15, 5.0f, 0.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 0.5f)))
			{
				GameClient()->m_TasRecorder.ExitTAS();
				GameClient()->m_TasRecorder.ConvertToInputArray();
				GameClient()->m_TasRecorderRender.RefreshCharacters(&GameClient()->m_TasRecorder.GetInputArray());
			}
		}

		RightRight.HSplitTop(20.0f, &Button, &RightRight);
		if(!GameClient()->m_TasRecorder.IsPlaying())
		{
			if(DoButton_Menu(&s_ButtonStartPlayback, Localize("Playback Replay"), 0, &Button))
			{
				GameClient()->m_TasRecorder.StartPlayback();
			}
		}
		else
		{
			if(DoButton_Menu(&s_ButtonStartPlayback, Localize("Stop Replay"), 0, &Button, 1U, nullptr, 15, 5.0f, 0.0f, ColorRGBA(1.0f, 0.0f, 0.0f, 0.5f)))
			{
				GameClient()->m_TasRecorder.StopPlayback();
			}
		}

		if(GameClient()->m_TasRecorder.IsRecording())
		{
			Left.HSplitTop(5.0f, &Button, &Left);
			Left.HSplitTop(20.0f, &Button, &Left);
			if(DoButton_Menu(&s_ButtonRestart, Localize("Delete TAS"), 0, &Button))
			{
				if(GameClient()->m_TasRecorder.IsInWorld())
					GameClient()->m_TasRecorder.RestartTAS();
				else
					GameClient()->m_TasRecorder.StopRecordWithoutSave();
			}
		}

		s_SectionBoxesTas.back().h = Left.y - s_SectionBoxesTas.back().y;


		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesTas.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Settings"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);


		bool CanChangeValue = !(GameClient()->m_TasRecorder.IsRecording() || GameClient()->m_TasRecorder.IsInWorld());

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTasDummyEnable, Localize("Dummy"), g_Config.m_ClTasDummyEnable, &Button) && CanChangeValue)
		{
			g_Config.m_ClTasDummyEnable ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTasPredictPlayers, Localize("Predict Players"), g_Config.m_ClTasPredictPlayers, &Button))
		{
			g_Config.m_ClTasPredictPlayers ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTasCheckStartPos, Localize("Check Start Position"), g_Config.m_ClTasCheckStartPos, &Button))
		{
			g_Config.m_ClTasCheckStartPos ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClTasAutoShowall, Localize("Auto /showall"), g_Config.m_ClTasAutoShowall, &Button))
		{
			g_Config.m_ClTasAutoShowall ^= 1;
		}

		s_SectionBoxesTas.back().h = Left.y - s_SectionBoxesTas.back().y;

		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxesTas.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Binds"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		static CButtonContainer s_ReaderButtonToTasRemoveLastTick, s_ClearButtonToTasRemoveLastTick;
		DoLine_KeyReader(Left, s_ReaderButtonToTasRemoveLastTick, s_ClearButtonToTasRemoveLastTick, Localize("Rewind"), "+toggle tas_rewind 1 0");

		static CButtonContainer s_ReaderButtonToTasForward, s_ClearButtonToTasForward;
		DoLine_KeyReader(Left, s_ReaderButtonToTasForward, s_ClearButtonToTasForward, Localize("Forward"), "+toggle tas_forward 1 0");

		static CButtonContainer s_ReaderButtonStartPlayback, s_ClearButtonStartPlayback;
		DoLine_KeyReader(Left, s_ReaderButtonStartPlayback, s_ClearButtonStartPlayback, Localize("Playback"), "tas_playback");

		static CButtonContainer s_ReaderButtonClearTas, s_ClearButtonClearTas;
		DoLine_KeyReader(Left, s_ReaderButtonClearTas, s_ClearButtonClearTas, Localize("Clear"), "tas_restart");

		static CButtonContainer s_ReaderButtonTasPause, s_ClearButtonTasPause;
		DoLine_KeyReader(Left, s_ReaderButtonTasPause, s_ClearButtonTasPause, Localize("Pause"), "tas_pause");		

		s_SectionBoxesTas.back().h = Left.y - s_SectionBoxesTas.back().y;

		s_SectionBoxesTas.push_back(Right);

		Ui()->DoLabel_AutoLineSize(Localize("Record"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		CUIRect InputRect, IconRect;

		Right.HSplitTop(20.0f, &Button, &Right);
		//Right.HSplitTop(5.0f, nullptr, &Right);
		Button.VSplitRight(20.0f, &InputRect, &IconRect);
		Button.VSplitRight(23.0f, &InputRect, nullptr); 
		static CLineInput s_HelpMessage(g_Config.m_ClTasCurrentFile, sizeof(g_Config.m_ClTasCurrentFile));
		s_HelpMessage.SetEmptyText(Localize("Current tas file name"));
		Ui()->DoEditBox(&s_HelpMessage, &InputRect, 14.0f);

		static CLineInput s_BackgroundEntitiesInput(g_Config.m_ClTasCurrentFile, sizeof(g_Config.m_ClTasCurrentFile));
		static CButtonContainer s_BackgroundEntitiesMapPicker, s_BackgroundEntitiesReload;

		if(Ui()->DoButton_FontIcon(&s_BackgroundEntitiesMapPicker, "\uF07B", 0, &IconRect, BUTTONFLAG_LEFT))
		{
		 	static SPopupMenuId s_PopupMapPickerId;
		 	static CPopupMapPickerContext s_PopupMapPickerContext;
		 	s_PopupMapPickerContext.m_pMenus = this;
		 	s_PopupMapPickerContext.TasListPopulate();
		 	Ui()->DoPopupMenu(&s_PopupMapPickerId, Ui()->MouseX(), Ui()->MouseY(), 300.0f, 250.0f, &s_PopupMapPickerContext, TasPopupMapPicker);
		}

		static CButtonContainer s_ButtonLoadTAS, s_ButtonSaveTAS;
		Right.HSplitTop(5.0f, &Button, &Right);
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_Menu(&s_ButtonLoadTAS, Localize("Load TAS"), 0, &Button))
		{
			GameClient()->m_TasRecorder.LoadFromFile(g_Config.m_ClTasCurrentFile);
			GameClient()->m_TasRecorder.RefreshRender();
		}	
		
		if(GameClient()->m_TasRecorder.IsRecording())
		{
			Right.HSplitTop(5.0f, &Button, &Right);
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_Menu(&s_ButtonSaveTAS, Localize("Save TAS"), 0, &Button))
			{
				GameClient()->m_TasRecorder.StopRecord();
				GameClient()->m_TasRecorder.RefreshRender();
				GameClient()->m_TasRecorder.LoadFromFile(g_Config.m_ClTasCurrentFile);
			}
		}

		s_SectionBoxesTas.back().h = Right.y - s_SectionBoxesTas.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesTas.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Tools"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		Ui()->DoScrollbarOption(&g_Config.m_ClTasAmountTicksBack, &g_Config.m_ClTasAmountTicksBack, &Button, Localize("Ticks"), 1, 10);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasAutoBack, Localize("Auto back"), g_Config.m_ClTasAutoBack, &Button))
		{
			g_Config.m_ClTasAutoBack ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasAutoForward, Localize("Auto Forward"), g_Config.m_ClTasAutoForward, &Button))
		{
			g_Config.m_ClTasAutoForward ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasPauseAfterBack, Localize("Auto Pause"), g_Config.m_ClTasPauseAfterBack, &Button))
		{
			g_Config.m_ClTasPauseAfterBack ^= 1;
		}

		s_SectionBoxesTas.back().h = Right.y - s_SectionBoxesTas.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesTas.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Auto Margin"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		char aBuf[64];
		std::string m_Modes[] = { "Off", "Auto Margin", "Custom Margin" };
		Right.HSplitTop(20.0f, &Button, &Right);
		str_format(aBuf, sizeof(aBuf), "Mode: %s", m_Modes[g_Config.m_ClTasAutoMarginMode].c_str());
		if(DoButton_CheckBox_Number(&g_Config.m_ClTasAutoMarginMode, aBuf, g_Config.m_ClTasAutoMarginMode, &Button))
		{
			if(g_Config.m_ClTasAutoMarginMode == 2)
				g_Config.m_ClTasAutoMarginMode = 0;
			else
				g_Config.m_ClTasAutoMarginMode++;
		}

		if(g_Config.m_ClTasAutoMarginMode == 2)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClTasAutoMarginCustomValue, &g_Config.m_ClTasAutoMarginCustomValue, &Button, Localize("Custom Margin"), 1, 300);
		}

		s_SectionBoxesTas.back().h = Right.y - s_SectionBoxesTas.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesTas.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Fake Aim"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasFakeAim, Localize("Enable"), g_Config.m_ClTasFakeAim, &Button))
		{
			g_Config.m_ClTasFakeAim ^= 1;
		}

		if(g_Config.m_ClTasFakeAim)
		{
			char aBuf[64];
			std::string m_Modes[] = { "Spin", "Smooth Aim", "Random" };
			Right.HSplitTop(20.0f, &Button, &Right);
			str_format(aBuf, sizeof(aBuf), "Mode: %s", m_Modes[g_Config.m_ClTasFakeAimMode].c_str());
			if(DoButton_CheckBox_Number(&g_Config.m_ClTasFakeAimMode, aBuf, g_Config.m_ClTasFakeAimMode, &Button))
			{
				if(g_Config.m_ClTasFakeAimMode == 2)
					g_Config.m_ClTasFakeAimMode = 0;
				else
					g_Config.m_ClTasFakeAimMode++;
			}

		}

		s_SectionBoxesTas.back().h = Right.y - s_SectionBoxesTas.back().y;

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxesTas.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Render"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasHUD, Localize("TAS HUD"), g_Config.m_ClTasHUD, &Button))
		{
			g_Config.m_ClTasHUD ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasInputHUD, Localize("TAS Input HUD"), g_Config.m_ClTasInputHUD, &Button))
		{
			g_Config.m_ClTasInputHUD ^= 1;
		}
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasDrawLines, Localize("Playback Lines"), g_Config.m_ClTasDrawLines, &Button))
		{
			g_Config.m_ClTasDrawLines ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasDrawStartPos, Localize("Show Start Position"), g_Config.m_ClTasDrawStartPos, &Button))
		{
			g_Config.m_ClTasDrawStartPos ^= 1;
		}

		Right.HSplitTop(20.0f, &Button, &Right);
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClTasPredictPosition, Localize("Predicted Position"), g_Config.m_ClTasPredictPosition, &Button))
		{
			g_Config.m_ClTasPredictPosition ^= 1;
		}
		if(g_Config.m_ClTasPredictPosition)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClTasPredictPositionTick, &g_Config.m_ClTasPredictPositionTick, &Button, Localize("Ticks"), 1, 50);
		}

		s_SectionBoxesTas.back().h = Right.y - s_SectionBoxesTas.back().y;

		CUIRect ScrollRegion;
		ScrollRegion.x = MainView.x;
		ScrollRegion.y = std::max(Left.y, Right.y) + 5.0f * 2.0f;
		ScrollRegion.w = MainView.w;
		ScrollRegion.h = 0.0f;
		s_ScrollRegion.AddRect(ScrollRegion);

		s_ScrollRegion.End();
		/*
		CUIRect EditBox, ReloadButton;
		Ui()->DoLabel(&Label, Localize("Map"), 14.0f, TEXTALIGN_ML);

		static CLineInput s_BackgroundEntitiesInput(g_Config.m_ClTasCurrentFile, sizeof(g_Config.m_ClTasCurrentFile));
		Ui()->DoEditBox(&s_BackgroundEntitiesInput, &EditBox, 14.0f);

		static CButtonContainer s_BackgroundEntitiesMapPicker, s_BackgroundEntitiesReload;

		if(Ui()->DoButton_FontIcon(&s_BackgroundEntitiesReload, FontIcon::ARROW_ROTATE_RIGHT, 0, &ReloadButton, BUTTONFLAG_LEFT))
		{
			GameClient()->m_Background.LoadBackground();
		}

		if(Ui()->DoButton_FontIcon(&s_BackgroundEntitiesMapPicker, FontIcon::FOLDER, 0, &Button, BUTTONFLAG_LEFT))
		{
			static SPopupMenuId s_PopupMapPickerId;
			static CPopupMapPickerContext s_PopupMapPickerContext;
			s_PopupMapPickerContext.m_pMenus = this;
			s_PopupMapPickerContext.MapListPopulate();
			Ui()->DoPopupMenu(&s_PopupMapPickerId, Ui()->MouseX(), Ui()->MouseY(), 300.0f, 250.0f, &s_PopupMapPickerContext, PopupMapPicker);
		}
		*/
		
		//Right.HSplitTop(20.0f, &Button, &Right);
		//Ui()->DoScrollbarOption(&g_Config.m_ClTasSetMarginOnStart, &g_Config.m_ClTasSetMarginOnStart, &Button, Localize("Default Margin on start"), 1, 500);

	}
	/*else if(s_CurTab == GCLIENT_TAB_KOG)
	{
		CUIRect Kog;
		MainView.HSplitTop(210.0f, &Kog, &MainView);
		Kog.HSplitTop(45.0f, &Label, &Kog);
		Ui()->DoLabel(&Label, Localize("KOG"), 20.0f, TEXTALIGN_ML);

		Kog.HSplitTop(5.0f, nullptr, &Kog);
		Kog.VSplitMid(&Left, &Right, 20.0f);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClKogUseMessage, Localize("Enable say to closest player help"), g_Config.m_ClKogUseMessage, &Button))
		{
			g_Config.m_ClKogUseMessage ^= 1;
		}

		if(g_Config.m_ClKogUseMessage)
		{
			Left.HSplitTop(20.0f, &Button, &Left);
			static CLineInput s_HelpMessage(g_Config.m_ClMessageForHelp, sizeof(g_Config.m_ClMessageForHelp));
			s_HelpMessage.SetEmptyText(Localize("Message"));
			Ui()->DoEditBox(&s_HelpMessage, &Button, 14.0f);

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClKogUseMessageDistance, &g_Config.m_ClKogUseMessageDistance, &Button, Localize("Max distance to player"), 1, 2000);
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClKogAutoSave, Localize("Autosave closest players"), g_Config.m_ClKogAutoSave, &Button))
		{
			g_Config.m_ClKogAutoSave ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClKogAutoSwitchWeapon, Localize("Auto change your weapon to hammer or laser"), g_Config.m_ClKogAutoSwitchWeapon, &Button))
		{
			g_Config.m_ClKogAutoSwitchWeapon ^= 1;
		}

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClKogUseLaserForUnfreeze, Localize("Use laser to unfreeze"), g_Config.m_ClKogUseLaserForUnfreeze, &Button))
		{
			g_Config.m_ClKogUseLaserForUnfreeze ^= 1;
		}

	}
	*/
	else if(s_CurTab == GCLIENT_TAB_OTHER)
	{	
		
		CUIRect Other;
		//MainView.HSplitTop(210.0f, &Other, &MainView);
		//Other.HSplitTop(45.0f, &Label, &Other);
		//Ui()->DoLabel(&Label, Localize("Others"), 20.0f, TEXTALIGN_ML);
		//Label.VSplitMid(nullptr, &Label, 20.0f);
		//Ui()->DoLabel(&Label, Localize("ID Stealer"), 20.0f, TEXTALIGN_ML);

		MainView.VSplitRight(5.0f, &MainView, nullptr); // Padding for scrollbar
		MainView.VSplitLeft(5.0f, nullptr, &MainView); // Padding for scrollbar

		MainView.VSplitMid(&Left, &Right, MarginBetweenViews);
		Left.VSplitLeft(5.0f, nullptr, &Left);
		Right.VSplitRight(5.0f, &Right, nullptr);

		Left.HSplitTop(5.0f, &Button, &Left);
		Right.HSplitTop(5.0f, &Button, &Right);

		s_SectionBoxes.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Others"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);

		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClHideChatBubble, Localize("Hide Chat Bubble"), g_Config.m_ClHideChatBubble, &Button))
		{
			g_Config.m_ClHideChatBubble ^= 1;
		}	
		Left.HSplitTop(20.0f, &Button, &Left);
		if(DoButton_CheckBox(&g_Config.m_ClSpamChatBubble, Localize("Spam Chat Bubble"), g_Config.m_ClSpamChatBubble, &Button))
		{
			g_Config.m_ClSpamChatBubble ^= 1;
		}	
		// Left.HSplitTop(20.0f, &Button, &Left);
		// if(DoButton_CheckBox(&g_Config.m_ClDontWorkUnActive, Localize("Dont Work If Hidden"), g_Config.m_ClDontWorkUnActive, &Button))
		// {
		// 	g_Config.m_ClDontWorkUnActive ^= 1;
		// }

		Left.HSplitTop(20.0f, &Button, &Left);
		Ui()->DoScrollbarOption(&g_Config.m_ClBalanceBotOffset, &g_Config.m_ClBalanceBotOffset, &Button, Localize("Balance Bot Offset"), 1, 28);		

		// Dont use anytime
		//Left.HSplitTop(20.0f, &Button, &Left);
		//Ui()->DoScrollbarOption(&g_Config.m_ClCustomMargin, &g_Config.m_ClCustomMargin, &Button, Localize("Custom margin"), 0, 300);
		
		Left.HSplitTop(20.0f, &Button, &Left);
		Left.HSplitTop(20.0f, &Button, &Left);

		Ui()->DoScrollbarOption(&g_Config.m_ClPingFake, &g_Config.m_ClPingFake, &Button, Localize("Fake Ping"), 0, 999);

		s_SectionBoxes.back().h = Left.y - s_SectionBoxes.back().y;

		Left.HSplitTop(25.0f, &Button, &Left);
		s_SectionBoxes.push_back(Left);
		Ui()->DoLabel_AutoLineSize(Localize("Spoofer"), HeadlineFontSize,
			TEXTALIGN_ML, &Left, HeadlineHeight);
		
		Left.HSplitTop(2.5f, nullptr, &Left);
		static std::vector<const char *> s_RainbowDropDownNames;
		s_RainbowDropDownNames = { "TClient", "Rushie Client", "Best Client", "Cactus Client", "StormA Client", "Entity Client", "ChillerBot-ux", "Own" };
		static CUi::SDropDownState s_RainbowDropDownState;
		static CScrollRegion s_RainbowDropDownScrollRegion;
		s_RainbowDropDownState.m_SelectionPopupContext.m_pScrollRegion = &s_RainbowDropDownScrollRegion;
		int RainbowSelectedOld = g_Config.m_ClSpooferMode;
		CUIRect RainbowDropDownRect;
		Left.HSplitTop(20.0f, &RainbowDropDownRect, &Left);
		const int RainbowSelectedNew = Ui()->DoDropDown(&RainbowDropDownRect, RainbowSelectedOld, s_RainbowDropDownNames.data(), s_RainbowDropDownNames.size(), s_RainbowDropDownState);
		if(RainbowSelectedOld != RainbowSelectedNew)
		{
			g_Config.m_ClSpooferMode = RainbowSelectedNew;
			GameClient()->RewriteDDNetVersionStr();
		}

		if(g_Config.m_ClSpooferMode == OWN_SPOOFER)
		{
			static int PresetConfig = TCLIENT_SPOOFER;

			Left.HSplitTop(2.5f, nullptr, &Left);
			static std::vector<const char *> s_PresetDropDownNames;
			s_PresetDropDownNames = { "Preset: TClient", "Preset: Rushie Client", "Preset: Best Client", "Preset: Cactus Client", "Preset: StormA Client", "Preset: Entity Client", "Preset: ChillerBot-ux" };
			static CUi::SDropDownState s_PresetDropDownState;
			static CScrollRegion s_PresetDropDownScrollRegion;
			s_PresetDropDownState.m_SelectionPopupContext.m_pScrollRegion = &s_PresetDropDownScrollRegion;
			int PresetSelectedOld = PresetConfig;
			CUIRect PresetDropDownRect;
			Left.HSplitTop(20.0f, &PresetDropDownRect, &Left);
			const int PresetSelectedNew = Ui()->DoDropDown(&PresetDropDownRect, PresetSelectedOld, s_PresetDropDownNames.data(), s_PresetDropDownNames.size(), s_PresetDropDownState);
			if(PresetSelectedOld != PresetSelectedNew)
			{
				switch(PresetSelectedNew)
				{
					case TCLIENT_SPOOFER: { 
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, TCLIENT_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 20010;
						g_Config.m_ClOwnSpooferFakeInfo = TCLIENT_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, TCLIENT_BUILD_DATE);	
						break; } // TClient

					case RUSHIE_SPOOFER: { 
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, RCLIENT_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 20021;
						g_Config.m_ClOwnSpooferFakeInfo = RUSHIE_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, RCLIENT_BUILD_DATE);	
						break; } // Rushie Client

					case STORMA_SPOOFER: { 
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, STA_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 17042;
						g_Config.m_ClOwnSpooferFakeInfo = STORMA_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, STA_BUILD_DATA);	
						break; } // StormA Client
						
					case ENTITY_SPOOFER: { 
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, ENTITY_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 20030;
						g_Config.m_ClOwnSpooferFakeInfo = ENTITY_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, ENTITY_BUILD_DATA);	
						break; } // Entity Client

					case BESTCLIENT_SPOOFER: { 
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, BCLIENT_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 20030;
						g_Config.m_ClOwnSpooferFakeInfo = BESTCLIENT_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, BCLIENT_BUILD_DATE);	
						break; } // BestClient

					case CACTUS_SPOOFER: {
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, CACTUS_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 20011;
						g_Config.m_ClOwnSpooferFakeInfo = CACTUS_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, CACTUS_BUILD_DATE);
						break; } // Cactus Client
						
					case CHILLERBOTUX_SPOOFER: { 
						str_copy(g_Config.m_ClOwnSpooferDDNetStr, CHILLERBOT_DDNET_STR);
						g_Config.m_ClOwnSpooferVersion = 19020;
						g_Config.m_ClOwnSpooferFakeInfo = OWN_SPOOFER;
						str_copy(g_Config.m_ClOwnSpooferFakeInfoStr, "none");	
						break; } // Chillerbot-ux

					default: break;
				}
				PresetConfig = PresetSelectedNew;
				GameClient()->RewriteDDNetVersionStr();
			}

			Left.HSplitTop(2.5f, nullptr, &Left);
			Left.HSplitTop(25.0f, &Button, &Left);
			static std::string m_PrevDDNetStr;
			static CLineInput s_DDNetStr(g_Config.m_ClOwnSpooferDDNetStr, sizeof(g_Config.m_ClOwnSpooferDDNetStr));
			s_DDNetStr.SetEmptyText("Fake DDNet Version String");
			Ui()->DoEditBox(&s_DDNetStr, &Button, 14.0f);

			if(!str_comp(m_PrevDDNetStr.c_str(), s_DDNetStr.GetString()))
				GameClient()->RewriteDDNetVersionStr();
			m_PrevDDNetStr = s_DDNetStr.GetString();

			Left.HSplitTop(20.0f, &Button, &Left);
			Ui()->DoScrollbarOption(&g_Config.m_ClOwnSpooferVersion, &g_Config.m_ClOwnSpooferVersion, &Button, Localize("Version"), 0, 99999);

			Left.HSplitTop(2.5f, nullptr, &Left);
			static std::vector<const char *> s_RainbowDropDownNames;
			s_RainbowDropDownNames = { "TClient", "Rushie Client", "Best Client", "Cactus Client", "StormA Client", "Entity Client", "ChillerBot-ux", "Off" };
			static CUi::SDropDownState s_RainbowDropDownState;
			static CScrollRegion s_RainbowDropDownScrollRegion;
			s_RainbowDropDownState.m_SelectionPopupContext.m_pScrollRegion = &s_RainbowDropDownScrollRegion;
			int RainbowSelectedOld = g_Config.m_ClOwnSpooferFakeInfo;
			CUIRect RainbowDropDownRect;
			Left.HSplitTop(20.0f, &RainbowDropDownRect, &Left);
			const int RainbowSelectedNew = Ui()->DoDropDown(&RainbowDropDownRect, RainbowSelectedOld, s_RainbowDropDownNames.data(), s_RainbowDropDownNames.size(), s_RainbowDropDownState);
			if(RainbowSelectedOld != RainbowSelectedNew)
			{
				g_Config.m_ClOwnSpooferFakeInfo = RainbowSelectedNew;
			}

			if(g_Config.m_ClOwnSpooferFakeInfo != OWN_SPOOFER)
			{
				Left.HSplitTop(2.5f, nullptr, &Left);
				Left.HSplitTop(25.0f, &Button, &Left);

				static CLineInput s_FakeStr(g_Config.m_ClOwnSpooferFakeInfoStr, sizeof(g_Config.m_ClOwnSpooferFakeInfoStr));
				s_FakeStr.SetEmptyText(Localize("Fake Start Info String"));
				Ui()->DoEditBox(&s_FakeStr, &Button, 14.0f);
			}

		}

		s_SectionBoxes.back().h = Left.y - s_SectionBoxes.back().y;

		s_SectionBoxes.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Id Stealer"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClIdStealer, Localize("Enable"), g_Config.m_ClIdStealer, &Button))
		{
			g_Config.m_ClIdStealer ^= 1;
		}
		if(g_Config.m_ClIdStealer)
		{
			Right.HSplitTop(20.0f, &Button, &Right);
			if(g_Config.m_ClIdStealerTargetID == -1)
				Ui()->DoScrollbarOption(&g_Config.m_ClIdStealerTargetID, &g_Config.m_ClIdStealerTargetID, &Button, Localize("Target ID: Closest"), -1, 64);
			else 
				Ui()->DoScrollbarOption(&g_Config.m_ClIdStealerTargetID, &g_Config.m_ClIdStealerTargetID, &Button, Localize("Target ID: "), -1, 64);
			
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClIdStealerName, Localize("Steal Name"), g_Config.m_ClIdStealerName, &Button))
			{
				g_Config.m_ClIdStealerName ^= 1;
			}		
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClIdStealerClan, Localize("Steal Clan"), g_Config.m_ClIdStealerClan, &Button))
			{
				g_Config.m_ClIdStealerClan ^= 1;
			}		
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClIdStealerSkin, Localize("Steal Skin"), g_Config.m_ClIdStealerSkin, &Button))
			{
				g_Config.m_ClIdStealerSkin ^= 1;
			}	
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClIdStealerCountry, Localize("Steal Country"), g_Config.m_ClIdStealerCountry, &Button))
			{
				g_Config.m_ClIdStealerCountry ^= 1;
			}			
			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClIdStealerUseCustomColor, Localize("Steal Custom Color"), g_Config.m_ClIdStealerUseCustomColor, &Button))
			{
				g_Config.m_ClIdStealerUseCustomColor ^= 1;
			}	
			if(g_Config.m_ClIdStealerUseCustomColor)
			{
				Right.HSplitTop(20.0f, &Button, &Right);
				if(DoButton_CheckBox(&g_Config.m_ClIdStealerBodyColor, Localize("Steal Body Color"), g_Config.m_ClIdStealerBodyColor, &Button))
				{
					g_Config.m_ClIdStealerBodyColor ^= 1;
				}	
				Right.HSplitTop(20.0f, &Button, &Right);
				if(DoButton_CheckBox(&g_Config.m_ClIdStealerFeeColor, Localize("Steal Fee Color"), g_Config.m_ClIdStealerFeeColor, &Button))
				{
					g_Config.m_ClIdStealerFeeColor ^= 1;
				}	
			}
			
	
		}
		s_SectionBoxes.back().h = Right.y - s_SectionBoxes.back().y;
		
		/*
		CUIRect FDDRace;
		MainView.HSplitTop(210.0f, &FDDRace, &MainView);
		FDDRace.HSplitTop(45.0f, &Label, &FDDRace);
		Label.VSplitMid(nullptr, &Label, 20.0f);
		Ui()->DoLabel(&Label, Localize("F-DDRace Farm"), 20.0f, TEXTALIGN_ML);

		FDDRace.HSplitTop(5.0f, nullptr, &FDDRace);
		FDDRace.VSplitMid(&Left, &Right, 20.0f);
		*/

		Right.HSplitTop(25.0f, &Button, &Right);
		s_SectionBoxes.push_back(Right);
		Ui()->DoLabel_AutoLineSize(Localize("Auto Drop Money"), HeadlineFontSize,
			TEXTALIGN_ML, &Right, HeadlineHeight);
		
		Right.HSplitTop(20.0f, &Button, &Right);
		if(DoButton_CheckBox(&g_Config.m_ClAutoDropMoney, Localize("Enable"), g_Config.m_ClAutoDropMoney, &Button))
		{
			g_Config.m_ClAutoDropMoney ^= 1;
		}
		
		if(g_Config.m_ClAutoDropMoney)
		{		

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAutoDropMoneyDummy, Localize("Dummy"), g_Config.m_ClAutoDropMoneyDummy, &Button))
			{
				g_Config.m_ClAutoDropMoneyDummy ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			if(DoButton_CheckBox(&g_Config.m_ClAutoDropMoneyOnlyDummy, Localize("Only Dummy"), g_Config.m_ClAutoDropMoneyOnlyDummy, &Button))
			{
				g_Config.m_ClAutoDropMoneyOnlyDummy ^= 1;
			}

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoDropMoneyAmount, &g_Config.m_ClAutoDropMoneyAmount, &Button, Localize("Money Amount"), 1, 100000);

			Right.HSplitTop(20.0f, &Button, &Right);
			Ui()->DoScrollbarOption(&g_Config.m_ClAutoDropMoneySpeed, &g_Config.m_ClAutoDropMoneySpeed, &Button, Localize("Drop Speed (in sec)"), 1, 120);
			
		}

		s_SectionBoxes.back().h = Right.y - s_SectionBoxes.back().y;
		
		
	}


}