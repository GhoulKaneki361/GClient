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

#define STEP 32         //tilewidth
#define MAX_X (int)Collision()->GetWidth()
#define MAX_Y (int)Collision()->GetHeight()

void CPathfinderAstar::OnUpdate()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

    if(Input()->KeyIsPressed(KEY_MOUSE_1) && Client()->GameTick(g_Config.m_ClDummy) % 50 == 0)
       astar_pathfinder();
}

void CPathfinderAstar::OnRender()
{
    //dbg_msg("TEST", "%d", used_path.size());
    drawpath(used_path);
}

void CPathfinderAstar::astar_pathfinder()
{
    //if(!Config()->m_Pathfinder)
        //eturn;

    vec2 finishPos = vec2(0, 0);
    if(FindFinish(&finishPos))
    {
        vec2 start = GameClient()->m_LocalCharacterPos;
        vec2 end = finishPos;

        find_path(start, end);
    }
    //}
}

bool CPathfinderAstar::is_destination(int x, int y, int ex, int ey) 
{
    if(x == ex && y == ey)
        return true;
    return false;
}

bool CPathfinderAstar::is_valid(float x, float y)
{
    int tile = Collision()->GetAnyTile(x, y);
    if(tile == TILE_SOLID || tile == TILE_NOHOOK || tile == TILE_FREEZE || tile == TILE_DFREEZE || tile == TILE_DEATH)
    {
        //if(x < start.x - 32*MAX_X/2 || x >= start.x + 32*MAX_X/2 || y < start.y - 32*MAX_Y/2 || y >= start.y + 32*MAX_Y/2)
            //return false;
        return false;
    }
    return true;
}

float CPathfinderAstar::heuristic(int x, int y, int ex, int ey) 
{
    //using manhatten distance here, since teeworlds is made of blocks
    return round_to_int(abs(static_cast<float>(ex - x)) + abs(static_cast<float>(ey - y)));
}

bool CPathfinderAstar::FindFinish(vec2 *Pos)
{
    for(int x = 0; x < Collision()->GetWidth(); x++)
    {
        for(int y = 0; y < Collision()->GetHeight(); y++)
        {
            int i = y * Collision()->GetWidth() + x;
            vec2 TilePos = Collision()->GetPos(i);

            int TileIndex = Collision()->GetAnyTile(round_to_int(TilePos.x), round_to_int(TilePos.y));

            if(TileIndex == TILE_FINISH)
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
    /// set start and end pos to each tile center so we do not run into funny things

    //static vec2 s_start = vec2(0,0);
    //static vec2 s_end = vec2(0,0);

    // we do the following since we always want to have the rounded down value of each x and y to get the correct tile
    /*
    int xdif = start.x / 32.0f;
    int ydif = start.y / 32.0f;
    start = vec2(xdif*32.0f, ydif*32.0f);
    xdif = end.x / 32.0f;
    ydif = end.y / 32.0f;
    end = vec2(xdif*32.0f, ydif*32.0f);
    */

    //if(s_start == start && s_end == end)
       //return;

    used_path.clear();

    //get tile middle
        //end.x += 16; end.y += 16;
        //start.x += 16; start.y += 16;
    ///

    int sx = (int)std::floorf(start.x / 32.0f);
    int sy = (int)std::floorf(start.y / 32.0f);

    int ex = (int)std::floorf(end.x / 32.0f);
    int ey = (int)std::floorf(end.y / 32.0f);

    if(ex < 0 || ex >= MAX_X || ey < 0 || ey >= MAX_Y)
        return;

    start = vec2(sx * 32.0f + 16.0f, sy * 32.0f + 16.0f);
    end = vec2(ex * 32.0f + 16.0f, ey * 32.0f + 16.0f);

    if(!is_valid(end.x, end.y))      //no valid end? dont even try to find a path
        return;

    if(!is_valid(start.x, start.y))  //why should be try to find a path when we cant move
        return;

    if(is_destination(sx, sy, ex, ey))  //self explanatory
        return;

    std::vector<std::vector<bool>> closedlist(MAX_X, std::vector<bool>(MAX_Y, false));  //list of already evaluated tiles

    //initialize the map
    std::vector<std::vector<node>> map(MAX_X, std::vector<node>(MAX_Y, node{}));                   //our map
    std::vector<std::vector<vec2>> camefrom(MAX_X, std::vector<vec2>(MAX_Y, vec2{0, 0}));   //to rebuild path later, each new found tile has to come from somewhere, the algorithm gives us the correct order

    for(int x = 0; x < MAX_X; x++)         //initialize our map
        for(int y = 0; y < MAX_Y; y++)
        {
            map[x][y].fcost = 1e9f; //very high numbers yees
            map[x][y].gcost = 1e9f;
            map[x][y].hcost = 1e9f;
            map[x][y].x = 32.0f * x + 16.0f;      //we use this in is_valid and is_destination
            map[x][y].y = 32.0f * y + 16.0f;      //adding these just makes the code more readable and understandable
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
    int x = sx; 
    int y = sy;

    map[x][y].fcost = 0.0f;
    map[x][y].gcost = 0.0f;
    map[x][y].hcost = 0.0f;

    priority_queue<node, vector<node>, greater<node>> openlist;
    openlist.push(map[x][y]);

    unsigned int Iterations = 0;
    while(!openlist.empty())
    {
        if(Iterations >= 100000)
        {
            dbg_msg("A* Pathfinder", "Iterations >= 100000, break");
            break;
        }

        node tile = openlist.top(); // node can be seen as a plain tile just with more attributes
        openlist.pop();             //overloaded < operator to always give us the tile with the lowest fscore

        int x = tile.x_array;       
        int y = tile.y_array;

        //if(closedlist[x][y]) 
        //    continue;

        closedlist[x][y] = true;

        if(!is_valid(map[x][y].x, map[x][y].y))      //self explanatory
            continue;

        if(is_destination(x, y, ex, ey))
        {
            stack<node> s_path;
            int lx = x, ly = y;
            while(camefrom[x][y].x != -1 && camefrom[x][y].y != -1)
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
        int alength = 4;//we know its 4 so lets not fuck around with: sizeof(openlist[x][y].neighbours)/sizeof(vec2);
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

            //if(closedlist[dx][dy])
            //    continue;

            if(map[dx][dy].gcost > gnew)
            {
                map[dx][dy].gcost = gnew;
                map[dx][dy].hcost = hnew;
                map[dx][dy].fcost = fnew;
                
                camefrom[dx][dy] = vec2(x, y);

                openlist.push(map[dx][dy]);
            }

        }
        Iterations++;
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