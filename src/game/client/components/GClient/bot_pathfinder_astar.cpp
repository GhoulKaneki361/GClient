#include "../controls.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <math.h>

#include <game/collision.h>
#include <game/client/render.h>
#include <game/client/components/players.h>
#include <game/client/gameclient.h>
#include "bot_pathfinder_astar.h"

#include <stdio.h>

#include <queue>
#include <vector>
#include <stack>

using namespace std;

#define STEP 32.0f         //tilewidth
#define MAX_X (int)(Collision()->GetWidth())
#define MAX_Y (int)(Collision()->GetHeight())

void CPathfinderAstar::OnUpdate()
{
	//if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
	//	return;

    //if(Input()->KeyIsPressed(KEY_MOUSE_1) && Client()->GameTick(g_Config.m_ClDummy) % 50 == 0)
    //   astar_pathfinder();
}

void CPathfinderAstar::OnRender()
{
    //dbg_msg("TEST", "%d", used_path.size());
    drawpath(used_path);
}

void CPathfinderAstar::astar_pathfinder()
{
    vec2 finishPos = vec2(0, 0);
    if(FindFinish(&finishPos))
    {
	    const vec2 StartPos = GameClient()->m_PredictedChar.m_Pos;
	    const vec2 EndPos = finishPos;

        find_path(StartPos, EndPos);
    }
}

bool CPathfinderAstar::is_destination(int x, int y, int ex, int ey) 
{
    return x == ex && y == ey;
}

bool CPathfinderAstar::is_valid(float x, float y)
{
    const int tile = Collision()->GetAnyTile(x, y);
    if(tile == TILE_SOLID || tile == TILE_NOHOOK || tile == TILE_FREEZE || tile == TILE_DFREEZE || tile == TILE_DEATH)
        return false;
    return true;
}

float CPathfinderAstar::heuristic(int x, int y, int ex, int ey) 
{
    //using manhatten distance here, since teeworlds is made of blocks
    return round_to_int(abs(static_cast<float>(ex - x)) + abs(static_cast<float>(ey - y)));
}

bool CPathfinderAstar::FindFinish(vec2 *Pos)
{
    for(int x = 0; x < MAX_X; x++)
    {
        for(int y = 0; y < MAX_Y; y++)
        {
            const int i = y * Collision()->GetWidth() + x;
            const vec2 TilePos = Collision()->GetPos(i);

            const int Index = Collision()->GetMapIndex(TilePos);
            if(Collision()->GetTileIndex(Index) == TILE_FINISH || Collision()->GetFrontTileIndex(Index) == TILE_FINISH)
            {
                *Pos = TilePos;
                return true;
            }
        }
    }
    return false;
}

void CPathfinderAstar::find_path(vec2 start, vec2 end)
{
    used_path.clear();

    const int sx = (int)std::floorf(start.x / STEP);
    const int sy = (int)std::floorf(start.y / STEP);

    const int ex = (int)std::floorf(end.x / STEP);
    const int ey = (int)std::floorf(end.y / STEP);

    if(ex < 0 || ex >= MAX_X || ey < 0 || ey >= MAX_Y)
        return;

    start = vec2(sx * STEP + 16.0f, sy * STEP + 16.0f);
    end = vec2(ex * STEP + 16.0f, ey * STEP + 16.0f);

    if(!is_valid(end.x, end.y))      //no valid end? dont even try to find a path
        return;

    if(!is_valid(start.x, start.y))  //why should be try to find a path when we cant move
        return;

    if(is_destination(sx, sy, ex, ey))  //self explanatory
        return;

    std::vector<std::vector<bool>> closedlist(MAX_X, std::vector<bool>(MAX_Y, false));  //list of already evaluated tiles

    //initialize the map
    std::vector<std::vector<node>> map(MAX_X, std::vector<node>(MAX_Y, node{})); //our map
    std::vector<std::vector<ivec2>> camefrom(MAX_X, std::vector<ivec2>(MAX_Y, ivec2{0, 0})); //to rebuild path later, each new found tile has to come from somewhere, the algorithm gives us the correct order

    for(int x = 0; x < MAX_X; x++)         //initialize our map
        for(int y = 0; y < MAX_Y; y++)
        {
            map[x][y].fcost = (float)INT_MAX; //very high numbers yees
            map[x][y].gcost = (float)INT_MAX;
            map[x][y].hcost = (float)INT_MAX;
            map[x][y].x = STEP * x + 16.0f;      //we use this in is_valid and is_destination
            map[x][y].y = STEP * y + 16.0f;      //adding these just makes the code more readable and understandable
            map[x][y].x_array = x;                          //this is what we use in closedlist, openlist and camefrom
            map[x][y].y_array = y;

            map[x][y].neighbours[0] = vec2(x - 1, y);       //the neighbours each tile has, we dont want to go diagonal 
            map[x][y].neighbours[1] = vec2(x + 1, y);
            map[x][y].neighbours[2] = vec2(x, y - 1);
            map[x][y].neighbours[3] = vec2(x, y + 1);

            camefrom[x][y].x = -1;
            camefrom[x][y].y = -1;

            closedlist[x][y] = false;
        }

    //initialize starting point
    int StartX = sx; 
    int StartY = sy;

    map[StartX][StartY].fcost = 0.0f;
    map[StartX][StartY].gcost = 0.0f;
    map[StartX][StartY].hcost = 0.0f;

    priority_queue<node, vector<node>, greater<node>> openlist;
    openlist.push(map[StartX][StartY]);

    int iterations = 0;
    while(!openlist.empty())
    {
        if(iterations >= 100000)
        {
            dbg_msg("A* Pathfinder", "Iterations >= 100000, break");
            break;
        }

        node tile = openlist.top(); // node can be seen as a plain tile just with more attributes
        openlist.pop();             //overloaded < operator to always give us the tile with the lowest fscore

        int x = tile.x_array;       
        int y = tile.y_array;

        if(closedlist[x][y]) 
            continue;

        closedlist[x][y] = true;

        if(!is_valid(map[x][y].x, map[x][y].y))      //self explanatory
            continue;

        if(is_destination(x, y, ex, ey))
        {
            stack<node> s_path;
            int lx = x, ly = y;
	        while((x >= 0 && x < MAX_X && y >= 0 && y < MAX_Y) && (camefrom[x][y].x != -1 && camefrom[x][y].y != -1))
            {        //while there is an x and y from which we can come from (we initialized everything with -1)
                node temp = map[x][y];
                //we go from end to start right now, we dont want that since we want to move along the tiles, which is hard if you start at the end, rite
                s_path.push(temp);           //add node(tile) to stack
                x = camefrom[x][y].x;                   //that is what we need camefrom, to easily get the path from our end to start
                y = camefrom[x][y].y;

                /* we do a workaround here, because for NO REASON, there are diagonal nodes in the final path
                    we are just going to find the node between them which is valid and hope there is one
                */

                if(abs(x - lx) == 1 && abs(y - ly) == 1)
                {
                    if((lx >= 0 && lx < MAX_X) && is_valid(map[lx][y].x, map[lx][y].y))
                        s_path.push(map[lx][y]);
                    else if((ly >= 0 && ly < MAX_Y) && is_valid(map[x][ly].x, map[x][ly].y))
                        s_path.push(map[x][ly]);
                }

                lx = x; ly = y;
            }

            //now we add everything from stack to used_path and have the correct order
            while(!s_path.empty())
            {
                vec2 top = vec2(s_path.top().x, s_path.top().y);      //we only need the actual positions of each node
                s_path.pop();
                used_path.emplace_back(top);
            }

            return;
        }

        ///here we loop through each neighbour and check which we can use
        const int alength = 4;//we know its 4 so lets not fuck around with: sizeof(openlist[x][y].neighbours)/sizeof(vec2);
        for(int i = 0; i < alength; i++)
        {
            int dx = map[x][y].neighbours[i].x;             //temporary
            int dy = map[x][y].neighbours[i].y;

            int mx = map[x][y].x_array;
            int my = map[x][y].y_array;

            if(dx < 0 || dx >= MAX_X || dy < 0 || dy >= MAX_Y)      // make sure we're in legit bounds
                continue;
            
            float gnew, hnew, fnew;
            gnew = tile.gcost + 1.0f;
            hnew = heuristic(mx, my, ex, ey);
            fnew = gnew + hnew;

            if(map[dx][dy].gcost > gnew)
            {
                map[dx][dy].gcost = gnew;
                map[dx][dy].hcost = hnew;
                map[dx][dy].fcost = fnew;
                
                camefrom[dx][dy] = ivec2(x, y);

                openlist.push(map[dx][dy]);
            }

        }
        iterations++;
    }

}

void CPathfinderAstar::drawpath(std::vector<vec2> path)
{
    if(used_path.empty())
        return;

    for(vec2 &pos : used_path)
    {
        GameClient()->m_Controls.DrawBox(pos, 14, ColorRGBA(1.0f, 0.0f, 0.0f, 1.0f));    
    }
}