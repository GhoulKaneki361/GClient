//
// Created by Niklas on 12.02.2020.
//

#include "../controls.h"

#include <math.h>

#include <engine/shared/config.h>

#include <game/collision.h>
#include <game/client/gameclient.h>
#include <cstdio>

#include <game/client/prediction/entities/character.h>
#include <game/client/prediction/gameworld.h>

#define lifetime GameClient()->m_aTuning[g_Config.m_ClDummy].m_GrenadeLifetime              // 2.0f
#define curvature GameClient()->m_aTuning[g_Config.m_ClDummy].m_GrenadeCurvature            // 7.0f
#define speed GameClient()->m_aTuning[g_Config.m_ClDummy].m_GrenadeSpeed                    // 1000.0f

#define local_id GameClient()->m_Snap.m_LocalClientId                   // so we dont try to shoot for ourselves
#define local_position GameClient()->m_PredictedChar.m_Pos
#define local_velocity GameClient()->m_PredictedChar.m_Vel

#define targetdist length(m_aMousePos[g_Config.m_ClDummy])                               // just to make sure the vec isnt too small to be used in game and mousepos saves us against detection

vec2 CControls::GrenadeAimbot() {

    double angle = 0;
    vec2 player = GetPlayer(&angle);
    if(player != vec2(0, 0))
    {
        vec2 shoot_at = normalize(direction(angle)) * targetdist;
        return shoot_at;
    }
    return vec2(0, 0);
}

vec2 CControls::GetPlayer(double *RecAngle){ // now we add the Highangles to this function

    // first we want to get just any player to shoot at to get the calculation right, after that we think about predicting /*****DONE*****/

    // int dist = speed*lifetime; //nades wont fly much further unless they fall and accelerate but even then we most likely wont get the player info cause they will be too far away for us to even render
    // ^ Plus we dont want to distinguish players by body-to-body distance but by the angle we are aiming at, so it somewhat looks intended when we shoot players we couldnt even see before
    // we eliminate mouseflicking to a certain point and bypass possible detections

    //double range = Config()->m_AimbotRange/2;                                       //we look for players within a cone as wide as AimbotRange tells us
    //double mouse_angle = GetAngle(m_MousePos);
    vec2 final_player_position = vec2(0, 0);
	
	vec2 MousePos = (g_Config.m_ClGrenadeAimbotPriority == 2) ? m_aMousePos[g_Config.m_ClDummy] : vec2(0,0);	
	float Range = 100000.f;
	int ID = -1;
	CGameWorld::CEntityIterator Iter(&GameClient()->m_PredictedWorld, GameClient()->m_PredictedWorld.ENTTYPE_CHARACTER);
	for(Iter; CCharacter *player = dynamic_cast<CCharacter *>(Iter.Next());)
	{
		int i = player->GetId();
		if(i == local_id)
			continue;
		
		if(!GameClient()->m_aClients[i].m_Active)
			continue;
		
        const vec2 m_Pos = GameClient()->m_PredictedChar.m_Pos + normalize(player->GetPos() - GameClient()->m_PredictedChar.m_Pos) * 28.0f * 0.75f;
		const vec2 TargetPos = player->GetPos() + normalize(GameClient()->m_PredictedChar.m_Pos - player->GetPos()) * 28.0f * 0.75f;

        const vec2 m_RenderPos = GameClient()->m_aClients[i].m_RenderPos;
		
		if(!InFov(g_Config.m_ClGrenadeAimbotFov/2, m_RenderPos - m_Pos))
			continue;
		
		CGameClient::CClientData *tCharacter = &GameClient()->m_aClients[local_id];
		CGameClient::CClientData *pCharacter = &GameClient()->m_aClients[i];
		
		bool IsOneSolo = tCharacter->m_Solo || pCharacter->m_Solo;
		bool IsOneSpec = tCharacter->m_Spec || pCharacter->m_Spec;
		
		if(IsOneSolo || IsOneSpec)
			continue;
		
		if((!GameClient()->m_Teams.SameTeam(local_id, i)) || tCharacter->m_GrenadeHitDisabled)
			continue;
		
		if(g_Config.m_ClGrenadeAimbotIgnoreFriends && GameClient()->Friends()->IsFriend(GameClient()->m_aClients[i].m_aName, GameClient()->m_aClients[i].m_aClan, true))
			continue;
		
		float dist = distance(TargetPos, MousePos + m_Pos);
		
		if(g_Config.m_ClGrenadeAimbotPriority == 1) // Closest to me
		{
			if(dist < Range)
			{
				Range = dist;
				ID = i;
			}
		}	
		else if(g_Config.m_ClGrenadeAimbotPriority == 2) // Closest to my mouse pos
		{
			if(distance(TargetPos, m_aMousePos[g_Config.m_ClDummy] + m_Pos) < Range)
			{
				Range = dist;
				ID = i;
			}
		}
		else if(g_Config.m_ClGrenadeAimbotPriority == 3) // target id freezed
		{
			if(player->Core()->m_FreezeEnd > 0 || player->Core()->m_DeepFrozen)
			{
				if(dist < Range)
				{
					Range = dist;
					ID = i;
				}	
			}	
		}
		else if(g_Config.m_ClGrenadeAimbotPriority == 4) // target id not freezed
		{
			if(player->Core()->m_FreezeEnd <= 0)
			{
				if(dist < Range)
				{
					Range = dist;
					ID = i;
				}	
			}
		}
		else if(g_Config.m_ClGrenadeAimbotPriority == 5) // random player
		{
			Range = dist;
			ID = i;
		}
	 
	}
	
	if(ID == -1)
		return vec2(0,0);

    //int iterations = MAX_CLIENTS+MAX_CLIENTS;
    for(int j = 0; j < 2; j++) { // we want two loops: one for lowangles and one for high angles, we want to loop through all the possible low angles, since they are easier ones to actually hit
        //int i = (j >= MAX_CLIENTS) ? (j-MAX_CLIENTS) : j;
        /*
         * now how to we start predicting every player
         * we basically want to calculate an angle for every player and predict used player for the amount of time t the projectile flies
         *
         * we COULD just loop through every of the 100 positions and calculate the time t and compare it with the position inside the array
         * -> we NEED time t to be the same as how long we predict a player
         * ^ bad idea, can be done better but backup plan if everything else fails ( need to see the performance of looping so much )
         *
         * IDEA: we can recalculate the angle to shoot a player and predict for the time t over and over again until its the same
         * we get closer to the best angle with every loop and it shouldnt take more than 5-10 loops ( instead of up to 100 )
         *
         * EDIT: instead of checking for time t = predictiontime we can just check when the predicted position doesnt change anymore
         *       that's when we got the point we want to shoot at
         */
		
		//int PredTicks = Client()->PredGameTick(g_Config.m_ClDummy) - Client()->GameTick(g_Config.m_ClDummy);
		
        //CNetObj_Character player_char = GameClient()->m_Snap.m_aCharacters[ID].m_Cur;   // we do this to fill the predictedpositionarray given in controls.h -> we will save performance on the long term
        std::vector<CCharacterCore> m_CharArray(100);
        PredictPosition(ID, 100, m_CharArray.data());                                // we will always predict 100 ticks for each player for now
		
        vec2 player_position = m_CharArray[0].m_Pos;                              // we just start calculating for the current player position
        int flight_time = 0;
        double aim_at_angle = 0.0f;

        /**************************************************************************************************************/ // LOW ANGLES
        if(j == 0) {
            for (int x = 0; x < 50; x++) {                                               // iterations we go through to get a better prediction and 20 should be more than enough
                //while(last_flight_time != flight_time)                                    // <-somehow this crashes on me altho it should rarely ever go beyond 10 iterations, tell me if u find out why it crashes
                if (flight_time == -1)                                                  //code crashed when run because m_PredPositionArray doesnt have a -1st entry that flight_time can return
                    break;
                player_position = m_CharArray[flight_time].m_Pos;
				
				vec2 my_predicted_pos = local_position /* - local_velocity * (flight_time / (float)SERVER_TICK_SPEED) */;

                aim_at_angle = CalculateAngleLow(player_position - my_predicted_pos);
                flight_time = GetTimeOfFlight(aim_at_angle, player_position);
            }
        }
        /**************************************************************************************************************/ // HIGH ANGLES
        else if(j == 1 && final_player_position == vec2(0, 0)) {        //only loop when we havent found anyone to shoot at yet
            for (int x = 0; x < 50; x++) {                                               // iterations we go through to get a better prediction and 20 should be more than enough
                //while(last_flight_time != flight_time)                                    // <-somehow this crashes on me altho it should rarely ever go beyond 10 iterations, tell me if u find out why it crashes
                if (flight_time == -1)                                                  //code crashed when run because m_PredPositionArray doesnt have a -1st entry that flight_time can return
                    break;
                player_position = m_CharArray[flight_time].m_Pos;

				vec2 my_predicted_pos = local_position /* - local_velocity * (flight_time / (float)SERVER_TICK_SPEED) */;
				
                aim_at_angle = CalculateAngleHigh(player_position - my_predicted_pos);
                flight_time = GetTimeOfFlight(aim_at_angle, player_position);
            }
        }
		else
			continue;

        /* make sure we seek the desired player in relation to our current angle of aim */
        //double angle_difference = pi - abs(abs(aim_at_angle - mouse_angle) - pi);  // formula to get the smaller angle between two

        //we use this if for both anglethingies
        if(!CanReachDest(aim_at_angle, flight_time, player_position) || flight_time == -1) {
            continue;
        }

        final_player_position = player_position;
        *RecAngle = aim_at_angle;

    }

    if(final_player_position != vec2(0 ,0))
        return final_player_position;

    return vec2(0, 0);
}

int CControls::GetTimeOfFlight(double angle, vec2 destination){
    vec2 dir = normalize(direction(angle));
    vec2 start_projectile_position = local_position + dir*28.0f*0.75f;
    vec2 last_projectile_position = start_projectile_position;

    // we try to get the time the nades flying in the air
    for (float i = 0.0f; i < lifetime*(float)SERVER_TICK_SPEED; i++) { // t so we know how long we have to check the trajectory // 100
        vec2 current_projectile_position = CalcPos(start_projectile_position, dir, curvature, speed, i/(float)SERVER_TICK_SPEED);
        /*
         * to check how long a nade flew
         *
         * i/SERVER_TICK_SPEED is further used with *= speed so we get a range of 0.0 to 2.0 * 1000(=speed) -> 0.0ms to 2000.0ms which is 0 to 2 secs or 200 ticks (which is what we use)
         *
         * */

        vec2 closest_point; //This is a good way to ensure not getting -1 returned
        //Since we basically loop just 100 times we do not get every EXACT point, so we connect them
		
		//if(Collision()->IntersectLine(current_projectile_position, last_projectile_position, nullptr, nullptr) > 0)
		//	return -1;
		
		if(closest_point_on_line(current_projectile_position, last_projectile_position, destination, closest_point))
		{
			last_projectile_position = current_projectile_position;
	
			if (distance(closest_point, destination) < 28.0f)
				return i;
			
		}
        /*
         *  okay i honestly dont know why we have to return i here, i thought we'd need 100*i/SERVER_TICK_SPEED
         *  but it predicts too far
         *  but apparently i is the right call, tell me why if u can xd
         *  we only need the array to be 100 entries big now
         * */
    }

    return -1;
}

bool CControls::CanReachDest(double angle, int t, vec2 destination){ //TODO: add playerevasion
//returns a time we can use to choose our target
    // Here we just loop through the trajectory our projectile and check if it will intersect with a wall or a teammate and if it can reach its target

    vec2 dir = normalize(direction(angle));
    vec2 start_projectile_position = GameClient()->m_LocalCharacterPos + dir*28.0f*0.75f;
    vec2 previous_projectile_position = start_projectile_position;

    for (float i = 0.0f; i < t; i++){ // t so we know how long we have to check the trajectory
        vec2 current_projectile_position = CalcPos(start_projectile_position, dir, curvature, speed, i/(float)SERVER_TICK_SPEED);//SERVER_TICK_SPEED*lifetime gives us the actual time a grenade lives before it explodes
        if(Collision()->IntersectLine(previous_projectile_position, current_projectile_position, nullptr, nullptr) > 0)
            return false;
        previous_projectile_position = current_projectile_position;
    }

    return true;

}

double CControls::CalculateAngleLow(vec2 player_position) { // There are 2 angles we can get using the formula given below

    //Here we want to Calculate the angle we have to use to hit a target with our grenade projectile

    // the formula would be "angle = atan((pow(gspeed, 2) - /* + */ sqrt(pow(gspeed, 4) - gcurvature*(gcurvature * pow(pos.x, 2) + 2 * pos.y * pow(gspeed, 2))))/(gcurvature * pos.x));"
    // we just have to make it work, cuz teeworlds' angles goddamn suck
    // edit: copy Nobys GetAngle and GetDirection to gamecore.h and steal it ( ty noby )

    //The formula is right but the values dont match, even CalcPos shows that Curvature is divided by 10000 before being used, this cannot be applied here just like that

    /*
     *
     * for g;
     *
     * Look at this shit - gamecore.h calcpos()
     *
     * the function it uses to calculate the y position of a projectile is supposed to be -1/2g * t^2 + v0 * t + y0 where Curvature/10000 is used
     *
     * -1/2g is given as curvature/10000
     * solving the forumla gives g = -curvature/5000
     *
     * and for SOME reason it does "Time *= Speed;"
     *
     * since we go from t0 and want the initial speed we just use speed*speed
     *
     * source https://en.wikipedia.org/wiki/Projectile_motion
     *
     *
     * */

    float v = speed;
    float g = -curvature / 5000.0f * (v*v);

    double angle = atan((pow(v, 2) -/* + */ sqrt(pow(v, 4) - g * (g * pow(player_position.x, 2) + 2 * player_position.y * pow(v, 2))))/(g * player_position.x));

    if(player_position.x < 0.0f)
        angle+=pi;

    return angle;

}

double CControls::CalculateAngleHigh(vec2 player_position) {

    // we want to use low angles first, since they will be much easier to hit

    float v = speed;
    float g = -curvature / 5000.0f * (v*v);

    double angle = atan((pow(v, 2) +/* - */ sqrt(pow(v, 4) - g * (g * pow(player_position.x, 2) + 2 * player_position.y * pow(v, 2))))/(g * player_position.x));

    if(player_position.x < 0.0f)
        angle+=pi;

    return angle;

}
