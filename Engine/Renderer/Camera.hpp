#pragma once
#include <algorithm>

struct Camera {
    float x = 0.0f;
    float y = 0.0f;

    void Follow(float targetX, float targetY,float viewW,float viewH,float levelW,float levelH, float dt){
        float goalX = targetX - viewW*0.5f;
        float goalY = targetY - viewH*0.5f; //Ideal cam position.

        goalX = std::clamp(goalX,0.0f,std::max(0.0f,levelW-viewW));
        goalY = std::clamp(goalY,0.0f,std::max(0.0f,levelH-viewH)); //Clamp between boundaries.

        float t = std::min(1.0f,8.0f*dt);
        x += (goalX - x)*t;
        y += (goalY - y)*t;
    }
};