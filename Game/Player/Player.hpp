#pragma once

#include <SDL3/SDL.h>

#include <Engine/Input/Input.hpp>
#include <Engine/Time/Time.hpp>
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Art/Animation.hpp"
#include "Game/Levels/TileMap.hpp"
#include "Game/Player/Health.hpp"

class Player {
    public :
        Player();
        void ReadMovement(int direction, int climb, bool jumpPressed, bool held, bool dash);
        void ReadInput(const Input& input);   // once per frame
        void Update(float dt, const TileMap& map, float speedScale = 1.0f, float wind = 0.0f, bool swimming = false);                // fixed step
        void Render(Renderer& renderer,const Camera& camera);
        bool BeginThrow(Element element);
        bool BeginStrike(Element element);
        std::optional<Element> TakeStrike();
        struct ReleasedThrow { SDL_FPoint hand; Element element; bool right; };
        std::optional<ReleasedThrow> TakeThrow();
        void Restart();
        void StartSection(bool resetHealth);
        void PlaceAt(float centerX, float floorY);
        static constexpr float BodySize = 90.0f;
        float HorizontalSpeed() const { return velX; }
        bool IsFacingRight() const { return facingRight; }

        // Small damage. Ignored while invulnerable. sourceX = world X of whatever hurt us, so the pushback goes away from it
        bool TakeDamage(int amount, float sourceX);
        void ApplyMud(float seconds);
        void ElementImpulse(float horizontal, float vertical);
        // Lethal event: lose the whole current heart and respawn.
        void Die();

        const SDL_FRect& GetRect() const{
            return rect;
        }

        const Health& GetHealth() const  {
            return health;
        }

        void GetCheckPointTile(int& col,int& row) const {
            col = cpCol;
            row = cpRow;
        }

    private:
        bool BeginAttack(Art::Motion motion, Element element);
        bool IsAttacking() const;
        bool AtContact(Art::Motion motion, float contact) const;
        bool StepLocomotion(float dt, const TileMap& map, float speedScale, float wind, bool swimming);
        bool StepLadder(float dt, const TileMap& map);
        int InputWall(const TileMap& map) const;
        void ResolveX(const TileMap& map);
        void ResolveY(const TileMap& map);
        void TickTimers(float dt);
        void HandleCheckpoint(const TileMap& map);
        void HandleHazards(const TileMap& map);
        void OnHeartLost();
        void Respawn();

        SDL_FRect Hurtbox() const; //smaller thaan the sprite : firer haazards 

        SDL_FRect rect;
        std::optional<Element> attackElement;
        bool attackReleased = false;
        Art::Motion action = Art::Motion::Idle;
        float animationClock = 0.0f;
        float actionTime = 0.0f;
        float actionDuration = 0.0f;

        float spawnX = 128.0f;
        float spawnY = 300.0f;
        float respawnX = spawnX;     // where we come back: spawn or last checkpoint
        float respawnY = spawnY;
        int   cpCol = -1;
        int   cpRow = -1;

        float velX = 0.0f;
        float velY = 0.0f;
        float moveInput = 0.0f;
        bool  jumpHeld = false;
        bool  onGround = false;
        bool  facingRight = true;

        int climbInput = 0;
        bool climbing = false;
        float ladderLock = 0.0f;
        std::optional<float> oneWaySupport;
        std::optional<float> ignoredPlatform;
        bool dashPressed = false;
        bool airJumpAvailable = true;
        bool airDashAvailable = true;
        bool wallSliding = false;
        float dashTime = 0.0f;
        float dashCooldown = 0.0f;
        float wallJumpLock = 0.0f;

        float coyoteTimer = 0.0f;
        float jumpBufferTimer = 0.0f;

        Health health;
        float invulnTimer = 0.0f;     // > 0: non-lethal damage is ignored
        bool  respawnGrace = false;   // true when the invulnerability came from respawning
        float knockbackTimer = 0.0f;
        float knockbackVelX = 0.0f;
        float inputLockTimer = 0.0f;
        float mudTimer = 0.0f;

        // Tunable numbers (move to JSON later)
        static constexpr float runSpeed       = 420.0f;
        static constexpr float gravity        = 2400.0f;
        static constexpr float jumpSpeed      = 1200.0f;
        static constexpr float coyoteTime     = 0.1f;
        static constexpr float jumpBufferTime = 0.12f;
        static constexpr float dashDuration = 0.17f;
        static constexpr float dashSpeed = 1050.0f;
        static constexpr float dashRecovery = 0.9f;

        // Hazards and health (values from Game_logic.md section 12)
        static constexpr int   hazardDamage    = 25;
        static constexpr float hitInvulnTime   = 1.0f;
        static constexpr float respawnInvulnTime = 2.0f;
        static constexpr float knockbackTime   = 0.25f;
        static constexpr float knockbackSpeed  = (3.0f * TileMap::TileSize) / 0.25f; // 3 tiles in 0.25 s
        static constexpr float inputLockTime   = 0.3f;
        static constexpr float hurtboxInset    = 10.0f;
        static constexpr float pitMargin       = 200.0f;  // px below the level before we count it as a fall
};