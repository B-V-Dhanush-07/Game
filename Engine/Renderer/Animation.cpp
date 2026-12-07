#include "Animation.hpp"

void Animation::Set(int frameWidth,int frameHeight,int frameCount,int rows,int columns,float frameDuration){
    if (frameWidth <= 0 || frameHeight <= 0 || frameCount <= 0 || columns <= 0 || rows <= 0 || frameDuration <= 0.0f){
        return;
    }

    this->frameWidth = frameWidth;
    this->frameHeight = frameHeight;
    this->frameCount = frameCount;
    this->columns = columns;
    this->rows = rows;
    this->frameDuration = frameDuration;

    currentFrame = 0;
    currentRow = 0;
    elapsedTime = 0.0f;
    finished = false;
}

void Animation::Update(float deltaTime){
    if(finished || frameCount <= 1 || frameDuration <= 0.0f){
        return;
    }
    elapsedTime += deltaTime;
    while(elapsedTime >= frameDuration){
        elapsedTime -= frameDuration;
        currentFrame++;
        if(currentFrame >= frameCount){
            if(looping){
            currentFrame = 0;
            }
            else{
                currentFrame = frameCount-1;
                finished = true;
                elapsedTime = 0.0f;
                break;
            }
        }
    }
}

SDL_FRect Animation::GetSourceRect() const{
    SDL_FRect source;

    int column = currentFrame%columns;

    source.x = static_cast<float>(column * frameWidth);
    source.y = static_cast<float>(currentRow * frameHeight);
    source.w = static_cast<float>(frameWidth);
    source.h = static_cast<float>(frameHeight);

    return source;
}

void Animation::Reset(){
    currentFrame = 0;
    elapsedTime = 0.0f;
}

void Animation::SetRow(int row){
    if(row < 0 || row >= rows){
        return;
    }
    currentRow = row;
    Reset();
}

void Animation::SetLooping(bool value) {
    looping = value;
    finished = false;
}

bool Animation::IsFinished() const {
    return finished;
}