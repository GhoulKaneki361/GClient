// made by GhoulKaneki

#ifndef GCLIENT_RENDER_SPECTATORLIST
#define GCLIENT_RENDER_SPECTATORLIST

#include <game/client/component.h>

#include <string>

struct SpecCharacter
{
    int ID = -1;
    bool InSpectators = false;
    std::string Name = "";

    SpecCharacter(int ID, bool Spectator, std::string Name)
    {
        this->ID = ID;
        this->InSpectators = Spectator;
        this->Name = Name;
    }
};

class CSpectatorList : public CComponent
{
    private:
        std::vector<SpecCharacter> m_SpecCharacters;

    public:
        int Sizeof() const override { return sizeof(*this); }

        void OnRender() override; 
};

#endif