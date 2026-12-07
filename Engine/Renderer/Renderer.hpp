#pragma once
#include <SDL3/SDL.h>
#include "Texture.hpp"

class Renderer{
    public :
        bool  Initialize(SDL_Window* window);
        void Shutdown();
        void SetLogicalSize(int width, int height);
        void DrawRect(const SDL_FRect& rect, Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255);

        void Clear();
        void Present();
        SDL_Renderer* GetSDLRenderer() const;

       
        void DrawTexture(const Texture& texture,const SDL_FRect& destiantion,const SDL_FRect* source = nullptr,SDL_FlipMode flip = SDL_FLIP_NONE);
    
    private :
        SDL_Renderer* renderer = nullptr;
};