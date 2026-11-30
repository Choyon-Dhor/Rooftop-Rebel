#ifndef PLAYER_H
#define PLAYER_H

namespace Rooftop {

struct AABB {
    float x;      // Left X coordinate in world space
    float y;      // Bottom Y coordinate in upward-positive world space
    float width;  // Horizontal width
    float height; // Vertical height

    float left()    const { return x; }
    float right()   const { return x + width; }
    float bottom()  const { return y; }
    float top()     const { return y + height; }
    float centerX() const { return x + width * 0.5f; }
    float centerY() const { return y + height * 0.5f; }
};

enum class FacingDirection {
    Left,
    Right
};

enum class AnimState {
    Idle,
    Run,
    Jump,
    Fall,
    Slide
};

enum class WallContactSide {
    None,
    Left,  // Wall is touching the player's left side (impulse away is +X)
    Right  // Wall is touching the player's right side (impulse away is -X)
};

struct InputState {
    bool moveLeft        = false;
    bool moveRight       = false;
    bool slideHeld       = false; // S or Down key held
    bool jumpHeld        = false; // Space key held
    bool jumpPressed     = false; // Space fresh press
    bool wallJumpPressed = false; // W or Up fresh press
};

class Player {
public:
    static constexpr float DEFAULT_SPAWN_X     = 110.0f;
    static constexpr float DEFAULT_SPAWN_Y     = 210.0f;
    static constexpr float DEFAULT_WIDTH       = 20.0f;
    static constexpr float STANDING_HEIGHT     = 50.0f;
    static constexpr float SLIDING_HEIGHT      = 24.0f;
    static constexpr float DEFAULT_HEIGHT      = STANDING_HEIGHT;
    static constexpr float SLIDE_COOLDOWN_TIME = 0.06f;

    Player(float startX = DEFAULT_SPAWN_X, float startY = DEFAULT_SPAWN_Y);

    void reset(float spawnX = DEFAULT_SPAWN_X, float spawnY = DEFAULT_SPAWN_Y);

    // Position accessors (x = horizontal center, y = bottom of feet)
    float getX() const { return m_x; }
    float getY() const { return m_y; }
    void setX(float x) { m_x = x; }
    void setY(float y) { m_y = y; }

    // Velocity accessors
    float getVx() const { return m_vx; }
    float getVy() const { return m_vy; }
    void setVx(float vx) { m_vx = vx; }
    void setVy(float vy) { m_vy = vy; }

    // Dimensions & collision hitboxes (kept separate from decorative player drawing)
    float getWidth() const { return m_width; }
    float getHeight() const { return m_height; }
    float getStandingHeight() const { return STANDING_HEIGHT; }
    float getSlidingHeight() const { return SLIDING_HEIGHT; }

    AABB getHitbox() const {
        return AABB{ m_x - m_width * 0.5f, m_y, m_width, m_height };
    }

    AABB getStandingHitbox() const {
        return AABB{ m_x - m_width * 0.5f, m_y, m_width, STANDING_HEIGHT };
    }

    // Grounded state
    bool isGrounded() const { return m_grounded; }
    void setGrounded(bool grounded) { m_grounded = grounded; }

    // Sliding state (reduces collision-box height while preserving bottom y)
    bool isSliding() const { return m_sliding; }
    void setSliding(bool sliding);

    // Designated wall-jump contact state
    bool isOnWallSurface() const { return m_wallContactSide != WallContactSide::None; }
    WallContactSide getWallContactSide() const { return m_wallContactSide; }
    int getWallNormalX() const { return m_wallNormalX; }
    void setWallContactSide(WallContactSide side);
    void setOnWallSurface(bool onWall, int normalX = 0);

    // Facing direction
    FacingDirection getFacing() const { return m_facing; }
    void setFacing(FacingDirection facing) { m_facing = facing; }

    // Animation state & timer
    AnimState getAnimState() const { return m_animState; }
    void setAnimState(AnimState state) { m_animState = state; }
    float getAnimTime() const { return m_animTime; }
    void updateAnimation(float dt);

    // Jump & wall-jump buffer timers
    void bufferJump(float bufferDuration);
    void updateJumpBuffer(float dt);
    void clearJumpBuffer();
    float getJumpBufferTimer() const { return m_jumpBufferTimer; }

    void bufferWallJump(float bufferDuration);
    void updateWallJumpBuffer(float dt);
    void clearWallJumpBuffer();
    float getWallJumpBufferTimer() const { return m_wallJumpBufferTimer; }

    // Timers for wall-jump impulse lock, slide cooldown, and respawn guard
    float getWallJumpLockTimer() const { return m_wallJumpLockTimer; }
    void setWallJumpLockTimer(float duration) { m_wallJumpLockTimer = duration; }
    void updateWallJumpLockTimer(float dt);

    float getSlideCooldownTimer() const { return m_slideCooldownTimer; }
    void setSlideCooldownTimer(float duration) { m_slideCooldownTimer = duration; }
    void updateSlideCooldownTimer(float dt);

    float getRespawnGuardTimer() const { return m_respawnGuardTimer; }
    void setRespawnGuardTimer(float duration) { m_respawnGuardTimer = duration; }
    void updateRespawnGuardTimer(float dt);

private:
    float m_x;
    float m_y;
    float m_vx;
    float m_vy;
    float m_width;
    float m_height;
    bool m_grounded;
    bool m_sliding;
    WallContactSide m_wallContactSide;
    int m_wallNormalX;
    FacingDirection m_facing;
    AnimState m_animState;
    float m_animTime;
    float m_jumpBufferTimer;
    float m_wallJumpBufferTimer;
    float m_wallJumpLockTimer;
    float m_slideCooldownTimer;
    float m_respawnGuardTimer;
};

} // namespace Rooftop

#include "../src/Player.cpp"

#endif // PLAYER_H
