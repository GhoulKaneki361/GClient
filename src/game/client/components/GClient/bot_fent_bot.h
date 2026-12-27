//Made by GhoulKaneki

#ifndef BOT_FENTBOT_H
#define BOT_FENTBOT_H

#include <engine/shared/protocol.h>
#include <game/client/prediction/gameworld.h>
#include <vector>
#include <fstream>
#include <string>
#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>

struct CTasFrame
{
	CNetObj_PlayerInput m_Input;
	vec2 m_Pos;
	vec2 m_PrevPos;
	int m_WeekStrong;

	CTasFrame() : m_Pos({0.0f, 0.0f}), m_PrevPos({0.0f, 0.0f}), m_WeekStrong(0) {} 
};

struct CTasInput
{
	CTasFrame m_Frame;
	CTasFrame m_DummyFrame;
};

class CFentBot : public CComponent
{
    private:
        bool m_Searhing;

        std::vector<vec2> m_Ways;
        std::vector<vec2> m_SavedWays;
        CGameWorld m_GameWorld;

        std::vector<CTasInput> m_InputArray;
        std::vector<CGameWorld> m_WorldArray;

        CCharacter *m_FentCharacter;
        CCharacter *GetFentCharacter();


    public:
        int Sizeof() const { return sizeof(*this); }

        void OnInit() override;
	    void OnUpdate() override;

        void DoWay();
        void StartSearchWay();
        CNetObj_PlayerInput GetRandomInput();


};

#endif