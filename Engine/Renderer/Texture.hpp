#pragma once
#include <SDL3/SDL.h>
#include <string>

class Texture{
    public :
        Texture() = default;
        ~Texture();

        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;

        bool Load(SDL_Renderer* renderer, const std::string& path);
        void Destroy();

        SDL_Texture* Get() const;
        int GetWidth() const;
        int GetHeight() const;
    private:
        SDL_Texture* texture = nullptr;
        int width = 0;
        int height = 0;
};