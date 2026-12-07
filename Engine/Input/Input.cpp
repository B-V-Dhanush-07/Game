#include "Input.hpp"

void Input::Update(){
    // Store the previous frame's keyboard state
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++){
        previousState[i] = currentState[i];
    }

    // Get the current keyboard state
    keyboardState = SDL_GetKeyboardState(nullptr);

    if (!keyboardState){
        return;
    }

    // Update current keyboard state
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++){
        currentState[i] = keyboardState[i];
    }
}

bool Input::IsKeyDown(SDL_Keycode key) const {
    SDL_Scancode scancode = SDL_GetScancodeFromKey(key,nullptr);

    if (scancode == SDL_SCANCODE_UNKNOWN){
        return false;
    }
    return currentState[scancode];
}

bool Input::IsKeyPressed(SDL_Keycode key) const {
    SDL_Scancode scancode = SDL_GetScancodeFromKey(key,nullptr);

    if (scancode == SDL_SCANCODE_UNKNOWN){
        return false;
    }
    return currentState[scancode] && !previousState[scancode];
}

bool Input::IsKeyReleased(SDL_Keycode key) const {
    SDL_Scancode scancode = SDL_GetScancodeFromKey(key,nullptr);

    if (scancode == SDL_SCANCODE_UNKNOWN){
        return false;
    }
    return !currentState[scancode] && previousState[scancode];
}