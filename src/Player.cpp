#ifndef PLAYER_CPP_INCLUDED
#define PLAYER_CPP_INCLUDED

#include "Player.h"
#include <cmath>
#include <algorithm>

namespace Rooftop {

inline Player::Player(float startX, float startY)
    : m_x(startX),
      m_y(startY),
      m_vx(0.0f),
      m_vy(0.0f),
      m_width(DEFAULT_WIDTH),
      m_height(STANDING_HEIGHT),
      m_grounded(true),
      m_sliding(false),
      m_wallContactSide(WallContactSide::None),
      m_wallNormalX(0),
      m_facing(FacingDirection::Right),
      m_animState(AnimState::Idle),
      m_animTime(0.0f),
      m_jumpBufferTimer(0.0f),
      m_wallJumpBufferTimer(0.0f),
      m_wallJumpLockTimer(0.0f),
      m_slideCooldownTimer(0.0f),
      m_respawnGuardTimer(0.0f) {
}

inline void Player::reset(float spawnX, float spawnY) {
    m_x = spawnX;
    m_y = spawnY;
    m_vx = 0.0f;
    m_vy = 0.0f;
    m_width = DEFAULT_WIDTH;
    m_height = STANDING_HEIGHT;
    m_grounded = true;
    m_sliding = false;
    m_wallContactSide = WallContactSide::None;
    m_wallNormalX = 0;
    m_facing = FacingDirection::Right;
    m_animState = AnimState::Idle;
    m_animTime = 0.0f;
    m_jumpBufferTimer = 0.0f;
    m_wallJumpBufferTimer = 0.0f;
    m_wallJumpLockTimer = 0.0f;
    m_slideCooldownTimer = 0.0f;
    m_respawnGuardTimer = 0.20f;
}

inline void Player::setSliding(bool sliding) {
    m_sliding = sliding;
    // Preserve m_y (bottom of collision box) while adjusting collision height
    m_height = sliding ? SLIDING_HEIGHT : STANDING_HEIGHT;
}

inline void Player::setWallContactSide(WallContactSide side) {
    m_wallContactSide = side;
    if (side == WallContactSide::Left) {
        m_wallNormalX = 1; // Wall on left -> kick right (+1)
    } else if (side == WallContactSide::Right) {
        m_wallNormalX = -1; // Wall on right -> kick left (-1)
    } else {
        m_wallNormalX = 0;
    }
}

inline void Player::setOnWallSurface(bool onWall, int normalX) {
    if (!onWall || normalX == 0) {
        setWallContactSide(WallContactSide::None);
    } else if (normalX > 0) {
        setWallContactSide(WallContactSide::Left);
    } else {
        setWallContactSide(WallContactSide::Right);
    }
}

inline void Player::updateAnimation(float dt) {
    constexpr float RUN_ANIM_SPEED_THRESHOLD = 10.0f;
    m_animTime += dt;

    if (!m_grounded) {
        if (m_vy >= 0.0f) {
            m_animState = AnimState::Jump;
        } else {
            m_animState = AnimState::Fall;
        }
    } else if (m_sliding) {
        m_animState = AnimState::Slide;
    } else {
        if (std::fabs(m_vx) > RUN_ANIM_SPEED_THRESHOLD) {
            m_animState = AnimState::Run;
        } else {
            m_animState = AnimState::Idle;
        }
    }
}

inline void Player::bufferJump(float bufferDuration) {
    m_jumpBufferTimer = bufferDuration;
}

inline void Player::updateJumpBuffer(float dt) {
    if (m_jumpBufferTimer > 0.0f) {
        m_jumpBufferTimer = std::max(0.0f, m_jumpBufferTimer - dt);
    }
}

inline void Player::clearJumpBuffer() {
    m_jumpBufferTimer = 0.0f;
}

inline void Player::bufferWallJump(float bufferDuration) {
    m_wallJumpBufferTimer = bufferDuration;
}

inline void Player::updateWallJumpBuffer(float dt) {
    if (m_wallJumpBufferTimer > 0.0f) {
        m_wallJumpBufferTimer = std::max(0.0f, m_wallJumpBufferTimer - dt);
    }
}

inline void Player::clearWallJumpBuffer() {
    m_wallJumpBufferTimer = 0.0f;
}

inline void Player::updateWallJumpLockTimer(float dt) {
    if (m_wallJumpLockTimer > 0.0f) {
        m_wallJumpLockTimer = std::max(0.0f, m_wallJumpLockTimer - dt);
    }
}

inline void Player::updateSlideCooldownTimer(float dt) {
    if (m_slideCooldownTimer > 0.0f) {
        m_slideCooldownTimer = std::max(0.0f, m_slideCooldownTimer - dt);
    }
}

inline void Player::updateRespawnGuardTimer(float dt) {
    if (m_respawnGuardTimer > 0.0f) {
        m_respawnGuardTimer = std::max(0.0f, m_respawnGuardTimer - dt);
    }
}

} // namespace Rooftop

#endif // PLAYER_CPP_INCLUDED
