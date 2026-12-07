#pragma once
#include <SDL3/SDL.h>

class Animation{
    public :
        void Set(int frameWidth,int frameHeight,int frameCount,int rows,int columns ,float frameDuration);
        void Update(float deltaTime);

        SDL_FRect GetSourceRect() const;
        void Reset();

        void SetRow(int row);

        void SetLooping (bool looping);
        bool IsFinished() const;
    
    private:
        int frameWidth = 0;
        int frameHeight = 0;
        
        int frameCount = 0;
        int currentFrame = 0;

        int columns = 0;
        int rows = 0;
        int currentRow = 0;

        float frameDuration = 0.0f;
        float elapsedTime = 0.0f;

        bool looping = true;
        bool finished = false;
};