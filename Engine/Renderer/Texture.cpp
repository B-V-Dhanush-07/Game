#include "Texture.hpp"
#include <SDL3_image/SDL_image.h>

Texture::~Texture(){
    Destroy();
}

bool Texture::Load(SDL_Renderer* renderer,const std::string& path){
    Destroy();
    texture = IMG_LoadTexture(renderer,path.c_str());
    if(!texture){
        SDL_Log("Failed to load texture %s : %s",path.c_str(),SDL_GetError());
        return false;
    }
    float textureWidth = 0.0f;
    float textureHeight = 0.0f;

    SDL_GetTextureSize(texture,&textureWidth,&textureHeight);
    width = static_cast<int>(textureWidth);
    height = static_cast<int>(textureHeight);
    return true; 
}

void Texture::Destroy(){
    if(texture){
        SDL_DestroyTexture(texture);
        texture = nullptr;
    }
    width = 0;
    height = 0;
}

SDL_Texture* Texture::Get() const{
    return texture;
}

int Texture::GetWidth() const{
    return width;
}

int Texture::GetHeight() const{
    return height;
}
