#include "Player.hpp"
#include <cmath>
#include <algorithm>

Player::Player(){
    rect.x = spawnX;
    rect.y = spawnY;
    rect.w = 90.0f;
    rect.h = 90.0f;
}

bool Player::Initialize(SDL_Renderer* renderer){
    if(!playerTexture.Load(renderer,"Assets/Player/Knight.png")){
        return false;
    }
    animation.Set(playerTexture.GetWidth(),playerTexture.GetHeight(),1,1,1,0.15f);
    return true;
}

void Player::ReadInput(const Input& input){
    moveInput = 0.0f;
    if(input.IsKeyDown(SDLK_D)){
        moveInput += 1.0f;
    }
    if(input.IsKeyDown(SDLK_A)){ 
        moveInput -= 1.0f;
    }

    //While pushed back we do not turn around.
    if(inputLockTimer <= 0.0f){
        if(moveInput > 0.0f){
            facingRight = true;
        }
        else if(moveInput < 0.0f) {
            facingRight = false;
        }
    }
    
    if(input.IsKeyPressed(SDLK_SPACE)){
        jumpBufferTimer = jumpBufferTime;   // remember the press for 0.1 s
    }
    jumpHeld = input.IsKeyDown(SDLK_SPACE);
}

void Player::TickTimers(float dt){
    invulnTimer = std::max(0.0f,invulnTimer-dt);
    knockbackTimer = std::max(0.0f,knockbackTimer - dt);
    inputLockTimer = std::max(0.0f,inputLockTimer - dt);
    if(invulnTimer <= 0.0f){
        respawnGrace = false;
    }
}

void Player::Update(float dt,const TileMap& map){
    animation.Update(dt);
    TickTimers(dt);
    // Horizontal
    velX = moveInput * runSpeed;

    // Timers
    if(onGround){
        coyoteTimer = coyoteTime;
    }
    else{
        coyoteTimer -= dt;
    }
    
    jumpBufferTimer -= dt;

    // Jump: buffered press + still within coyote time
    if(jumpBufferTimer > 0.0f && coyoteTimer > 0.0f){
        velY = -jumpSpeed;
        onGround = false;
        coyoteTimer = 0.0f;
        jumpBufferTimer = 0.0f;
    }

    // Variable jump height: releasing early caps the upward speed
    if(!jumpHeld && velY < -jumpSpeed * 0.5f){
        velY = -jumpSpeed * 0.5f;
    }

    // Gravity and movement
    velY += gravity * dt;

    rect.x += velX * dt;
    ResolveX(map);

    rect.y += velY * dt;
    onGround = false;
    ResolveY(map);

    // Floor
    if(rect.y > map.PixelHeight() + 3000.0f){
        Respawn();
    }
}

void Player::ResolveX(const TileMap& map){
    const int ts = TileMap::TileSize;
    const float eps = 0.01f; // so touching an edge does not count as overlap

    const int left = static_cast<int>(std::floor(rect.x/ts));
    const int right = static_cast<int>(std::floor((rect.x+rect.w - eps) / ts));
    const int top = static_cast<int>(std::floor(rect.y/ts));
    const int bottom = static_cast<int>(std::floor((rect.y+rect.h - eps) / ts));

    for(int row = top; row <= bottom;++row){
        for(int col = left;col <= right;col++){
            if(!map.IsSolid(col,row)){
                continue;
            }
            if(velX > 0.0f){
                rect.x = static_cast<float>(col*ts) - rect.w; //push out to the left
            }
            else if(velX < 0.0f){ 
                rect.x = static_cast<float>((col+1)*ts); //Push out to the right
            }
            velX = 0.0f;
            return;
        }
    }
}

void Player::ResolveY(const TileMap& map){
    const int ts = TileMap::TileSize;
    const float eps = 0.01f; // so touching an edge does not count as overlap

    const int left = static_cast<int>(std::floor(rect.x/ts));
    const int right = static_cast<int>(std::floor((rect.x+rect.w - eps) / ts));
    const int top = static_cast<int>(std::floor(rect.y/ts));
    const int bottom = static_cast<int>(std::floor((rect.y+rect.h - eps) / ts));

    for(int row = top; row <= bottom;++row){
        for(int col = left;col <= right;col++){
            if(!map.IsSolid(col,row)){
                continue;
            }
            if(velY > 0.0f){
                rect.y = static_cast<float>(row*ts) - rect.h; //land on top
                onGround = true;
            }
            else if(velY < 0.0f){ 
                rect.y = static_cast<float>((row+1)*ts); //bump head
            }
            velY = 0.0f;
            return;
        }
    }
}

void Player::Respawn(){
    rect.x = spawnX;
    rect.y = spawnY;
    velX = 0.0f;
    velY = 0.0f;
}

void Player::Shutdown(){
    playerTexture.Destroy();
}

void Player::Render(Renderer& renderer,const Camera& camera){
    SDL_FRect source = animation.GetSourceRect();
    SDL_FlipMode flip = facingRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;

    SDL_FRect dest = rect;
    dest.x = std::round(rect.x - camera.x);
    dest.y = std::round(rect.y-camera.y);

    renderer.DrawTexture(playerTexture, dest, &source, flip);
}
