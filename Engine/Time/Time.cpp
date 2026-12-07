#include "Time.hpp"

void Time::Update(){
    Uint64 currentCounter = SDL_GetPerformanceCounter();
    if(lastCounter == 0){
        lastCounter = currentCounter;
    }

    if(frequency == 0){
        frequency = SDL_GetPerformanceFrequency();
    }

    deltaTime = static_cast<float>(currentCounter - lastCounter)/static_cast<float>(frequency);
    lastCounter = currentCounter;

    // Avoid huge steps after a window drag or breakpoint.
    if(deltaTime > 0.25f){
        deltaTime = 0.25f;
    }
}

float Time::GetDeltaTime() const{
    return deltaTime;
}