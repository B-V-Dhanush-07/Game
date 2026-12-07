#pragma once

#include <SDL3/SDL.h>

class Time {
    public :
        void Update();
        float GetDeltaTime() const;
        
    private:
        Uint64 lastCounter = 0;
        Uint64 frequency = 0;

        float deltaTime = 0.0f;
};