#pragma once

#include <SDL3/SDL.h>

class Input{
public:
    void Update();

    bool IsKeyDown(SDL_Keycode key) const;
    bool IsKeyPressed(SDL_Keycode key) const;
    bool IsKeyReleased(SDL_Keycode key) const;

private:
    const bool* keyboardState = nullptr;

    bool previousState[SDL_SCANCODE_COUNT]{};
    bool currentState[SDL_SCANCODE_COUNT]{};
};