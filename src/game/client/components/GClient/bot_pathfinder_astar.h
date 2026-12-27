
//Made by GhoulKaneki

#ifndef BOT_PATHFINDER_ASTAR_H
#define BOT_PATHFINDER_ASTAR_H

#include <engine/shared/protocol.h>
#include <game/client/prediction/gameworld.h>
#include <vector>
#include <fstream>
#include <string>
#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>

struct node
{
    float x;
    float y;
    int x_array;
    int y_array;
    float gcost;
    float hcost;
    float fcost;

    vec2 neighbours[4] = {};
};

inline bool operator > (const node& lhs, const node& rhs)
{
    return lhs.fcost > rhs.fcost;
}

class CPathfinderAstar : public CComponent
{

    private:
        std::vector<vec2> used_path;

    public:
        int Sizeof() const { return sizeof(*this); }

        void OnUpdate() override;
        void OnRender() override;

        bool PathEmpty() const { return used_path.empty(); }

        void astar_pathfinder();
        bool is_destination(int x, int y, int ex, int ey) ;
        bool is_valid(float x, float y);
        float heuristic(int x, int y, int ex, int ey);
        void find_path(vec2 start, vec2 end);
        void drawpath(std::vector<vec2> path);

        bool FindFinish(vec2 *Pos);
};

#endif
