#include "Player.hpp"
#include <cmath>
#include <algorithm>

Player::Player(){
    rect.x = spawnX;
    rect.y = spawnY;
    rect.w = 90.0f;
    rect.h = 90.0f;
}

bool Player::BeginAttack(Art::Motion motion, Element element) {
    if (health.IsDead() || inputLockTimer > 0.0f || IsAttacking()) return false;
    attackElement = element;
    attackReleased = false;
    action = motion;
    actionDuration = motion == Art::Motion::Strike ? 0.32f : 0.34f;
    actionTime = actionDuration;
    return true;
}

bool Player::BeginThrow(Element element) { return BeginAttack(Art::Motion::Throw, element); }
bool Player::BeginStrike(Element element) { return BeginAttack(Art::Motion::Strike, element); }

bool Player::IsAttacking() const {
    return (action == Art::Motion::Throw || action == Art::Motion::Strike) && actionTime > 0.0f;
}

bool Player::AtContact(Art::Motion motion, float contact) const {
    return action == motion && !attackReleased && attackElement && 1.0f - actionTime / actionDuration >= contact;
}

std::optional<Element> Player::TakeStrike() {
    if (!AtContact(Art::Motion::Strike, Art::BladeContact)) return std::nullopt;
    attackReleased = true;
    return attackElement;
}

std::optional<Player::ReleasedThrow> Player::TakeThrow() {
    if (!AtContact(Art::Motion::Throw, Art::ThrowRelease)) return std::nullopt;
    attackReleased = true;
    const Art::Pose release{Art::Motion::Throw, animationClock, Art::ThrowRelease, facingRight};
    return ReleasedThrow{Art::ThrowHand(rect, release), *attackElement, facingRight};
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
    if(inputLockTimer <= 0.0f && !IsAttacking()){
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
    mudTimer = std::max(0.0f, mudTimer - dt);
    if(invulnTimer <= 0.0f){
        respawnGrace = false;
    }
}

void Player::Update(float dt, const TileMap& map, float speedScale, float wind, bool swimming) {
    animationClock += dt;
    actionTime = std::max(0.0f, actionTime - dt);
    const bool wasGrounded = onGround;
    const float oldVerticalSpeed = velY;
    TickTimers(dt);
    if (health.IsDead()) {
        return;
    }
    velX = knockbackTimer > 0.0f ? knockbackVelX : moveInput * runSpeed * speedScale * (mudTimer > 0.0f ? 0.30f : 1.0f) + wind;
    if (inputLockTimer > 0.0f && knockbackTimer <= 0.0f) {
        velX = 0.0f;
    }

    // Timers
    if(onGround){
        coyoteTimer = coyoteTime;
    }
    else{
        coyoteTimer -= dt;
    }
    
    jumpBufferTimer -= dt;

    // Jump: buffered press + still within coyote time
    if(inputLockTimer <= 0.0f && mudTimer <= 0.0f && jumpBufferTimer > 0.0f && coyoteTimer > 0.0f){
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
    if (swimming) {
        const float desired = jumpHeld ? -290.0f : 150.0f;
        velY += std::clamp(desired - velY, -980.0f * dt, 980.0f * dt);
    } else {
        velY += gravity * dt;
    }

    const float oldFeet = rect.y + rect.h;
    const float startX = rect.x;
    rect.x += velX * dt;
    // Lift the body before testing walls, so the seam at the high end of a ramp is walkable.
    const float rampStep = std::abs(rect.x - startX) + 1.0f;
    if (onGround && velY >= 0.0f) {
        const auto ramp = map.RampFloor(rect, oldFeet - rampStep, oldFeet);
        if (ramp) {
            SDL_FRect lifted = rect;
            lifted.y = *ramp - lifted.h;
            if (!map.Touches(lifted, Tile::Solid)) rect.y = lifted.y;
        }
    }
    ResolveX(map);

    const bool wasSupported = onGround && velY >= 0.0f;
    const float feetBeforeFall = rect.y + rect.h;
    rect.y += velY * dt;
    onGround = false;
    ResolveY(map);
    if (velY >= 0.0f) {
        const float feet = rect.y + rect.h;
        const auto ramp = map.RampFloor(rect, feetBeforeFall - 0.01f,
                                        feet + (wasSupported && !onGround ? rampStep : 0.0f));
        if (ramp) {
            SDL_FRect landed = rect;
            landed.y = *ramp - landed.h;
            // A neighboring uphill tile may already provide a higher support.
            if (!map.Touches(landed, Tile::Solid)) {
                rect.y = landed.y;
                velY = 0.0f;
                onGround = true;
            }
        }
    }
    if (!wasGrounded && onGround && oldVerticalSpeed > 280.0f && actionTime <= 0.0f) {
        action = Art::Motion::Land;
        actionTime = actionDuration = 0.15f;
    }

    HandleCheckpoint(map);
    HandleHazards(map);
    if (rect.y > map.PixelHeight() + pitMargin) {
        Die();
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

SDL_FRect Player::Hurtbox() const {
    return {rect.x + hurtboxInset, rect.y + hurtboxInset,
            rect.w - 2.0f * hurtboxInset, rect.h - hurtboxInset};
}

void Player::HandleCheckpoint(const TileMap& map) {
    int col, row;
    if (onGround && map.Touches(rect, Tile::Checkpoint, &col, &row) &&
        (cpCol != col || cpRow != row)) {
        cpCol = col;
        cpRow = row;
        respawnX = std::max(0.0f, (col + 0.5f) * TileMap::TileSize - rect.w * 0.5f);
        respawnY = (row + 1) * TileMap::TileSize - rect.h;
    }
}

void Player::HandleHazards(const TileMap& map) {
    const auto box = Hurtbox();
    if (map.Touches(box, Tile::Spike)) {
        if (!respawnGrace) Die();
    } else {
        int col;
        if (map.Touches(box, Tile::Hazard, &col)) TakeDamage(hazardDamage, (col + 0.5f) * TileMap::TileSize);
    }
}

bool Player::TakeDamage(int amount, float sourceX) {
    if (amount <= 0 || invulnTimer > 0.0f || health.IsDead()) {
        return false;
    }
    if (health.Damage(amount)) {
        OnHeartLost();
        return false;
    }
    action = Art::Motion::Hurt;
    actionTime = actionDuration = 0.25f;
    invulnTimer = hitInvulnTime;
    knockbackTimer = knockbackTime;
    inputLockTimer = inputLockTime;
    knockbackVelX = rect.x + rect.w * 0.5f < sourceX ? -knockbackSpeed : knockbackSpeed;
    return true;
}

void Player::ApplyMud(float seconds) {
    mudTimer = std::max(mudTimer, seconds);
}

void Player::ElementImpulse(float horizontal, float vertical) {
    if (health.IsDead()) return;
    knockbackVelX = horizontal;
    knockbackTimer = std::max(knockbackTimer, 0.20f);
    if (vertical < 0.0f) {
        velY = std::min(velY, vertical);
        onGround = false;
        coyoteTimer = 0.0f;
    }
}

void Player::Die() {
    if (!health.IsDead()) {
        health.LoseHeart();
        OnHeartLost();
    }
}

void Player::OnHeartLost() {
    if (health.IsDead()) {
        action = Art::Motion::Defeated;
        actionTime = actionDuration = 0.60f;
    } else {
        Respawn();
        invulnTimer = respawnInvulnTime;
        respawnGrace = true;
    }
}

void Player::Restart() {
    StartSection(true);
}

void Player::PlaceAt(float centerX, float floorY) {
    cpCol = cpRow = -1;
    respawnX = centerX - rect.w * 0.5f;
    respawnY = floorY - rect.h;
    Respawn();
}

void Player::StartSection(bool resetHealth) {
    if (resetHealth) health.Reset();
    respawnX = spawnX;
    respawnY = spawnY;
    cpCol = cpRow = -1;
    facingRight = true;
    moveInput = 0.0f;
    jumpHeld = false;
    respawnGrace = false;
    invulnTimer = 0.0f;
    Respawn();
}

void Player::Respawn(){
    rect.x = respawnX;
    rect.y = respawnY;
    velX = 0.0f;
    velY = 0.0f;
    onGround = false;
    coyoteTimer = 0.0f;
    jumpBufferTimer = 0.0f;
    knockbackTimer = 0.0f;
    inputLockTimer = 0.0f;
    actionTime = 0.0f;
    mudTimer = 0.0f;
    attackElement.reset();
}

void Player::Render(Renderer& renderer, const Camera& camera) {
    Art::Pose pose{Art::Motion::Idle, animationClock, 0.0f, facingRight};
    if (health.IsDead() || actionTime > 0.0f) {
        pose.motion = action;
        pose.progress = 1.0f - actionTime / actionDuration;
    } else if (!onGround) {
        pose.motion = velY < 0.0f ? Art::Motion::Rise : Art::Motion::Fall;
    } else if (std::abs(velX) > 25.0f) {
        pose.motion = Art::Motion::Run;
    }
    Art::DrawFigure(renderer, camera, rect, Art::Figure::Hero, pose, {255, 198, 121, 255});
    if (mudTimer > 0.0f)
        Art::DrawResidue(renderer, camera, {rect.x + rect.w * 0.5f, rect.y + rect.h - 3},
                         Element::Mud, animationClock, std::min(1.0f, mudTimer * 3.0f), 0.55f);
    if (pose.motion == Art::Motion::Throw && attackElement)
        Art::DrawThrowEnergy(renderer, camera, rect, pose, *attackElement);
}
