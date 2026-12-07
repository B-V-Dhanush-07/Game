#include "Renderer.hpp"

bool Renderer::Initialize(SDL_Window* window){
    renderer = SDL_CreateRenderer(window,nullptr);
    if(!renderer){
        SDL_Log("Failed to create renderer : %s",SDL_GetError());
        return false;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    return true;
}

void Renderer::Shutdown(){
    if(renderer){
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
}

void Renderer::Clear(){
    SDL_SetRenderDrawColor(renderer,10,10,16,255);
    SDL_RenderClear(renderer);
}

void Renderer::Present(){
    SDL_RenderPresent(renderer);
}

SDL_Renderer* Renderer::GetSDLRenderer() const{
    return renderer;
}

void Renderer::SetLogicalSize(int width, int height){
    SDL_SetRenderLogicalPresentation(renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

void Renderer::DrawTexture(const Texture& texture,const SDL_FRect& destination,const SDL_FRect* source,SDL_FlipMode flip){
    if(!texture.Get()){
        return;
    }
    SDL_RenderTextureRotated(renderer,texture.Get(),source,&destination,0.0,nullptr,flip);
}   

void Renderer::DrawRect(const SDL_FRect& rect, Uint8 r, Uint8 g,Uint8 b, Uint8 a){
    SDL_SetRenderDrawColor(renderer,r,g,b,a);
    SDL_RenderFillRect(renderer, &rect);
}