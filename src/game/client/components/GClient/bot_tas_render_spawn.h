//Made by GhoulKaneki

#ifndef TAS_RECORDER_RENDER_H
#define TAS_RECORDER_RENDER_H

#include <engine/shared/protocol.h>
#include <game/client/prediction/gameworld.h>
#include <vector>
#include <fstream>
#include <string>
#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>

class CTasRecorderSpawnRender : public CComponent
{

    private:
        std::vector<CTasInput> m_RenderPos{2};
        std::vector<CTasInput> m_DummyRenderPos{2};


    public:
        int Sizeof() const override { return sizeof(*this); }

        void RefreshCharacters();
        void RefreshCharacters(std::vector<CTasInput> *Input);
        void ClearCharacers();

        void RenderPickupRadius();

        void OnRender() override;
        void OnInit() override;
        void OnUpdate() override;



};

#endif