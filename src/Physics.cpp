#ifndef PHYSICS_CPP_INCLUDED
#define PHYSICS_CPP_INCLUDED

#include "Physics.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Rooftop {

inline bool Physics::intersectsAABB(const AABB& a, const AABB& b) {
    return (a.left()   < b.right())  &&
           (a.right()  > b.left())   &&
           (a.bottom() < b.top())    &&
           (a.top()    > b.bottom());
}

inline bool Physics::overlapsHorizontally(float leftA, float rightA, float leftB, float rightB) {
    return (rightA > leftB) && (leftA < rightB);
}

inline bool Physics::computeAABBOverlap(const AABB& a, const AABB& b, float& outOverlapX, float& outOverlapY) {
    if (!intersectsAABB(a, b)) {
        outOverlapX = 0.0f;
        outOverlapY = 0.0f;
        return false;
    }
    const float overlapLeft  = a.right() - b.left();
    const float overlapRight = b.right() - a.left();
    outOverlapX = (overlapLeft < overlapRight) ? -overlapLeft : overlapRight;

    const float overlapBottom = a.top() - b.bottom();
    const float overlapTop    = b.top() - a.bottom();
    outOverlapY = (overlapBottom < overlapTop) ? -overlapBottom : overlapTop;
    return true;
}

inline bool Physics::canStandUp(const Player& player, const Level& level) {
    constexpr float INSET = 0.5f;
    const AABB standingBox = player.getStandingHitbox();
    const AABB testBox{
        standingBox.x + INSET,
        standingBox.y + INSET,
        standingBox.width - 2.0f * INSET,
        standingBox.height - 2.0f * INSET
    };

    const std::vector<Obstacle>& obstacles = level.getObstacles();
    for (size_t i = 0; i < obstacles.size(); ++i) {
        if (intersectsAABB(testBox, obstacles[i].bounds)) {
            return false;
        }
    }

    const std::vector<WallJumpSurface>& walls = level.getWallJumpSurfaces();
    for (size_t i = 0; i < walls.size(); ++i) {
        if (intersectsAABB(testBox, walls[i].bounds)) {
            return false;
        }
    }

    return true;
}

inline const std::vector<Platform>& Physics::getDefaultPlatforms() {
    static const std::vector<Platform> s_platforms = {
        {  40.0f, 210.0f, 250.0f, 210.0f },
        { 340.0f, 160.0f, 230.0f, 160.0f },
        { 615.0f, 270.0f, 185.0f, 270.0f },
        { 840.0f, 195.0f, 130.0f, 195.0f }
    };
    return s_platforms;
}

inline void Physics::update(Player& player,
                            InputState& input,
                            Level& level,
                            float deltaTime) {
    if (deltaTime <= 0.0f) {
        return;
    }

    if (deltaTime > MAX_DELTA_TIME) {
        deltaTime = MAX_DELTA_TIME;
    }

    if (input.jumpPressed) {
        player.bufferJump(JUMP_BUFFER_TIME);
        input.jumpPressed = false;
    }

    if (input.wallJumpPressed) {
        player.bufferWallJump(JUMP_BUFFER_TIME);
        input.wallJumpPressed = false;
    }

    float remainingTime = deltaTime;
    while (remainingTime > 0.0f) {
        float stepDt = (remainingTime > MAX_SUBSTEP_DT) ? MAX_SUBSTEP_DT : remainingTime;
        stepLevelPhysics(player, input, level, stepDt);
        remainingTime -= stepDt;
    }
}

inline void Physics::update(Player& player,
                            InputState& input,
                            const std::vector<Platform>& platforms,
                            float deltaTime) {
    if (deltaTime <= 0.0f) {
        return;
    }

    if (deltaTime > MAX_DELTA_TIME) {
        deltaTime = MAX_DELTA_TIME;
    }

    if (input.jumpPressed) {
        player.bufferJump(JUMP_BUFFER_TIME);
        input.jumpPressed = false;
    }

    float remainingTime = deltaTime;
    while (remainingTime > 0.0f) {
        float stepDt = (remainingTime > MAX_SUBSTEP_DT) ? MAX_SUBSTEP_DT : remainingTime;
        stepPhysics(player, input, platforms, stepDt);
        remainingTime -= stepDt;
    }
}

inline void Physics::updateSlidingState(Player& player,
                                        const InputState& input,
                                        const Level& level,
                                        float dt) {
    player.updateSlideCooldownTimer(dt);

    if (player.isGrounded() && input.slideHeld) {
        // Activate sliding while grounded and slide key (S/Down) is held
        if (!player.isSliding() && player.getSlideCooldownTimer() <= 0.0f) {
            player.setSliding(true);
        }
    } else if (player.isSliding()) {
        // Restore standing height only when safe (prevent standing up inside a low ceiling)
        if (canStandUp(player, level)) {
            player.setSliding(false);
            player.setSlideCooldownTimer(Player::SLIDE_COOLDOWN_TIME);
        }
    }
}

inline void Physics::resolveHorizontalSolidCollisions(Player& player,
                                                      const std::vector<Obstacle>& obstacles,
                                                      const std::vector<WallJumpSurface>& wallSurfaces) {
    constexpr float VERTICAL_INSET = 0.5f;
    const float halfWidth = player.getWidth() * 0.5f;

    auto resolveAgainstBox = [&](const AABB& box) {
        const AABB playerBox = player.getHitbox();
        // Strict vertical overlap with small inset prevents false horizontal pushes when standing on top
        const bool overlapsY = (playerBox.bottom() + VERTICAL_INSET < box.top()) &&
                               (playerBox.top() - VERTICAL_INSET > box.bottom());
        if (!overlapsY) {
            return;
        }

        if (overlapsHorizontally(playerBox.left(), playerBox.right(), box.left(), box.right())) {
            if (playerBox.centerX() < box.centerX()) {
                player.setX(box.left() - halfWidth);
                if (player.getVx() > 0.0f) {
                    player.setVx(0.0f);
                }
            } else {
                player.setX(box.right() + halfWidth);
                if (player.getVx() < 0.0f) {
                    player.setVx(0.0f);
                }
            }
        }
    };

    for (size_t i = 0; i < obstacles.size(); ++i) {
        resolveAgainstBox(obstacles[i].bounds);
    }
    for (size_t i = 0; i < wallSurfaces.size(); ++i) {
        resolveAgainstBox(wallSurfaces[i].bounds);
    }
}

inline void Physics::resolveCeilingCollisions(Player& player,
                                              float prevTopY,
                                              const std::vector<Obstacle>& obstacles,
                                              const std::vector<WallJumpSurface>& wallSurfaces) {
    if (player.getVy() <= 0.0f) {
        return;
    }

    const float halfWidth   = player.getWidth() * 0.5f;
    const float playerLeft  = player.getX() - halfWidth + 0.5f;
    const float playerRight = player.getX() + halfWidth - 0.5f;
    const float newTopY     = player.getY() + player.getHeight();

    auto checkUnderside = [&](const AABB& box) {
        if (!overlapsHorizontally(playerLeft, playerRight, box.left(), box.right())) {
            return;
        }
        if (prevTopY <= box.bottom() + LANDING_EPSILON && newTopY > box.bottom()) {
            player.setY(box.bottom() - player.getHeight());
            player.setVy(0.0f);
        }
    };

    for (size_t i = 0; i < obstacles.size(); ++i) {
        checkUnderside(obstacles[i].bounds);
    }
    for (size_t i = 0; i < wallSurfaces.size(); ++i) {
        checkUnderside(wallSurfaces[i].bounds);
    }
}

inline void Physics::updateWallSurfaceContact(Player& player,
                                              const std::vector<WallJumpSurface>& wallSurfaces) {
    if (player.isGrounded()) {
        player.setWallContactSide(WallContactSide::None);
        return;
    }

    const AABB playerBox = player.getHitbox();
    for (size_t i = 0; i < wallSurfaces.size(); ++i) {
        const AABB& wall = wallSurfaces[i].bounds;
        const bool overlapsY = (playerBox.bottom() + 1.0f < wall.top()) &&
                               (playerBox.top() - 1.0f > wall.bottom());
        if (!overlapsY) {
            continue;
        }

        // Player's right side touches left face of wall (only latch when not kicking away to the left)
        if (player.getVx() >= -50.0f && std::fabs(playerBox.right() - wall.left()) <= WALL_CONTACT_MARGIN) {
            player.setWallContactSide(WallContactSide::Right);
            return;
        }
        // Player's left side touches right face of wall (only latch when not kicking away to the right)
        if (player.getVx() <= 50.0f && std::fabs(playerBox.left() - wall.right()) <= WALL_CONTACT_MARGIN) {
            player.setWallContactSide(WallContactSide::Left);
            return;
        }
    }

    // Reset wall-contact state immediately when the player leaves the wall
    player.setWallContactSide(WallContactSide::None);
}

inline void Physics::stepLevelPhysics(Player& player,
                                      const InputState& input,
                                      Level& level,
                                      float dt) {
    if (level.isCompleted() || level.getLives() <= 0) {
        return;
    }

    level.updateTimer(dt);
    player.updateRespawnGuardTimer(dt);
    player.updateWallJumpLockTimer(dt);

    // Identify if player is standing atop a moving platform prior to stepping it this substep
    int ridingMovingIndex = -1;
    if (player.isGrounded()) {
        const float halfW = player.getWidth() * 0.5f;
        const float pLeft = player.getX() - halfW;
        const float pRight = player.getX() + halfW;
        const std::vector<MovingPlatform>& mpsBefore = level.getMovingPlatforms();
        for (size_t i = 0; i < mpsBefore.size(); ++i) {
            if (std::fabs(player.getY() - mpsBefore[i].topY()) <= 0.15f &&
                overlapsHorizontally(pLeft, pRight, mpsBefore[i].left(), mpsBefore[i].right())) {
                ridingMovingIndex = static_cast<int>(i);
                break;
            }
        }
    }

    // Advance moving platforms, collapsing timers, and periodic hazards cleanly per substep
    level.updateDynamicElements(dt);

    if (ridingMovingIndex >= 0) {
        const MovingPlatform& mp = level.getMovingPlatforms()[static_cast<size_t>(ridingMovingIndex)];
        const float halfW = player.getWidth() * 0.5f;
        const float carriedX = std::max(level.getMinX() + halfW,
                                        std::min(level.getMaxX() - halfW, player.getX() + mp.deltaX));
        player.setX(carriedX);
        player.setY(player.getY() + mp.deltaY);
    }

    // 1. Update sliding state (activation while grounded, ceiling check before standing up)
    updateSlidingState(player, input, level, dt);

    // 2. Horizontal movement: acceleration, turn braking, and friction
    const bool movingLeft  = input.moveLeft && !input.moveRight;
    const bool movingRight = input.moveRight && !input.moveLeft;
    const float accel      = player.isGrounded() ? GROUND_ACCEL : AIR_ACCEL;
    const float friction   = player.isGrounded()
                                 ? (player.isSliding() ? SLIDE_FRICTION : GROUND_FRICTION)
                                 : AIR_FRICTION;

    const float prevVx = player.getVx();
    float vx = prevVx;
    // During brief wall-jump impulse lock, preserve horizontal velocity away from the wall
    if (player.getWallJumpLockTimer() <= 0.0f) {
        if (movingLeft) {
            player.setFacing(FacingDirection::Left);
            if (vx > 0.0f) {
                vx -= (accel + friction) * dt;
            } else {
                vx -= accel * dt;
            }
            if (vx < -MAX_RUN_SPEED) {
                vx = -MAX_RUN_SPEED;
            }
        } else if (movingRight) {
            player.setFacing(FacingDirection::Right);
            if (vx < 0.0f) {
                vx += (accel + friction) * dt;
            } else {
                vx += accel * dt;
            }
            if (vx > MAX_RUN_SPEED) {
                vx = MAX_RUN_SPEED;
            }
        } else {
            if (vx > 0.0f) {
                vx = std::max(0.0f, vx - friction * dt);
            } else if (vx < 0.0f) {
                vx = std::min(0.0f, vx + friction * dt);
            }
        }
        player.setVx(vx);
    }

    // Advance horizontal position using trapezoidal integration and clamp to level boundaries
    float newX = player.getX() + 0.5f * (prevVx + player.getVx()) * dt;
    const float halfWidth = player.getWidth() * 0.5f;
    if (newX < level.getMinX() + halfWidth) {
        newX = level.getMinX() + halfWidth;
        player.setVx(0.0f);
    } else if (newX > level.getMaxX() - halfWidth) {
        newX = level.getMaxX() - halfWidth;
        player.setVx(0.0f);
    }
    player.setX(newX);

    // Resolve horizontal collisions against solid obstacles and designated wall-jump surfaces
    resolveHorizontalSolidCollisions(player, level.getObstacles(), level.getWallJumpSurfaces());
    updateWallSurfaceContact(player, level.getWallJumpSurfaces());

    // Re-check sliding after horizontal movement (if player slid out from beneath a barrier while key released)
    updateSlidingState(player, input, level, 0.0f);

    // 3. Jump or Wall-Jump impulse
    const bool wantsGroundJump = (player.getJumpBufferTimer() > 0.0f);
    const bool wantsWallJump   = (player.getWallJumpBufferTimer() > 0.0f) || (player.getJumpBufferTimer() > 0.0f);

    if (player.isGrounded() && wantsGroundJump && canStandUp(player, level)) {
        player.setSliding(false);
        player.setVy(JUMP_VELOCITY);
        player.setGrounded(false);
        player.setWallContactSide(WallContactSide::None);
        player.clearJumpBuffer();
        player.clearWallJumpBuffer();
    } else if (!player.isGrounded() && player.isOnWallSurface() && wantsWallJump) {
        // Wall jump: apply upward impulse and horizontal impulse away from the wall
        const float awayDir = (player.getWallContactSide() == WallContactSide::Left) ? 1.0f : -1.0f;
        player.setVy(WALL_JUMP_VELOCITY);
        player.setVx(awayDir * WALL_JUMP_SPEED_X);
        player.setFacing(awayDir > 0.0f ? FacingDirection::Right : FacingDirection::Left);
        player.setWallJumpLockTimer(WALL_JUMP_LOCK_TIME);
        player.setWallContactSide(WallContactSide::None);
        player.clearJumpBuffer();
        player.clearWallJumpBuffer();
    } else {
        player.updateJumpBuffer(dt);
        player.updateWallJumpBuffer(dt);
    }

    // 4. Gravity, wall-slide damping, and vertical movement
    const float prevY    = player.getY();
    const float prevTopY = prevY + player.getHeight();
    const float prevVy   = player.getVy();

    float newVy = prevVy - GRAVITY * dt;
    if (!player.isGrounded() && player.isOnWallSurface() && newVy < -WALL_SLIDE_SPEED) {
        newVy = -WALL_SLIDE_SPEED;
    }
    if (newVy < -MAX_FALL_SPEED) {
        newVy = -MAX_FALL_SPEED;
    }
    player.setVy(newVy);

    const float newY = prevY + 0.5f * (prevVy + newVy) * dt;
    player.setY(newY);

    // Resolve upward head-bonk against low ceilings
    resolveCeilingCollisions(player, prevTopY, level.getObstacles(), level.getWallJumpSurfaces());

    // 5. Platform and solid-top surface landing detection and resolution
    const bool landed = resolvePlatformLanding(
        player,
        prevY,
        player.getY(),
        level.getPlatforms(),
        &level.getObstacles(),
        &level.getWallJumpSurfaces(),
        &level.getMovingPlatforms(),
        &level.getCollapsingPlatformsMutable()
    );

    if (landed) {
        player.setWallContactSide(WallContactSide::None);
        player.setWallJumpLockTimer(0.0f);
        updateSlidingState(player, input, level, 0.0f);
        if (player.getJumpBufferTimer() > 0.0f && canStandUp(player, level)) {
            player.setSliding(false);
            player.setVy(JUMP_VELOCITY);
            player.setGrounded(false);
            player.clearJumpBuffer();
        }
    } else {
        updateWallSurfaceContact(player, level.getWallJumpSurfaces());
    }

    // 6. Update animation state
    player.updateAnimation(dt);

    // 7. Checkpoint activation & Finish detection
    const AABB playerHitbox = player.getHitbox();
    const std::vector<Checkpoint>& checkpoints = level.getCheckpoints();
    for (size_t i = 0; i < checkpoints.size(); ++i) {
        if (intersectsAABB(playerHitbox, checkpoints[i].bounds)) {
            level.activateCheckpoint(static_cast<int>(i));
        }
    }

    if (intersectsAABB(playerHitbox, level.getFinishPoint().bounds)) {
        level.completeLevel();
        return;
    }

    // 8. Hazard & Steam Boost check (with post-respawn guard & dynamic phase state check)
    const std::vector<Hazard>& hazards = level.getHazards();
    for (size_t i = 0; i < hazards.size(); ++i) {
        const Hazard& haz = hazards[i];
        if (haz.isBoostActiveNow() && intersectsAABB(playerHitbox, haz.bounds)) {
            if (player.getVy() < haz.boostVelocity) {
                player.setVy(haz.boostVelocity);
                player.setGrounded(false);
                player.setSliding(false);
            }
            continue;
        }
        if (player.getRespawnGuardTimer() <= 0.0f && haz.isHazardousNow() && intersectsAABB(playerHitbox, haz.bounds)) {
            level.handlePlayerFailure(player, FailureReason::HitHazard);
            return;
        }
    }

    // 9. Detect when player falls below the level
    if (player.getY() < level.getFallLimitY()) {
        level.handlePlayerFailure(player, FailureReason::FellOffLevel);
    }
}

inline void Physics::stepPhysics(Player& player,
                                 const InputState& input,
                                 const std::vector<Platform>& platforms,
                                 float dt) {
    const bool movingLeft  = input.moveLeft && !input.moveRight;
    const bool movingRight = input.moveRight && !input.moveLeft;
    const float accel      = player.isGrounded() ? GROUND_ACCEL : AIR_ACCEL;
    const float friction   = player.isGrounded() ? GROUND_FRICTION : AIR_FRICTION;

    const float prevVx = player.getVx();
    float vx = prevVx;
    if (movingLeft) {
        player.setFacing(FacingDirection::Left);
        if (vx > 0.0f) {
            vx -= (accel + friction) * dt;
        } else {
            vx -= accel * dt;
        }
        if (vx < -MAX_RUN_SPEED) {
            vx = -MAX_RUN_SPEED;
        }
    } else if (movingRight) {
        player.setFacing(FacingDirection::Right);
        if (vx < 0.0f) {
            vx += (accel + friction) * dt;
        } else {
            vx += accel * dt;
        }
        if (vx > MAX_RUN_SPEED) {
            vx = MAX_RUN_SPEED;
        }
    } else {
        if (vx > 0.0f) {
            vx = std::max(0.0f, vx - friction * dt);
        } else if (vx < 0.0f) {
            vx = std::min(0.0f, vx + friction * dt);
        }
    }
    player.setVx(vx);

    float newX = player.getX() + 0.5f * (prevVx + vx) * dt;
    const float halfWidth = player.getWidth() * 0.5f;
    if (newX < WORLD_MIN_X + halfWidth) {
        newX = WORLD_MIN_X + halfWidth;
        player.setVx(0.0f);
    } else if (newX > WORLD_MAX_X - halfWidth) {
        newX = WORLD_MAX_X - halfWidth;
        player.setVx(0.0f);
    }
    player.setX(newX);

    if (player.isGrounded() && player.getJumpBufferTimer() > 0.0f) {
        player.setVy(JUMP_VELOCITY);
        player.setGrounded(false);
        player.clearJumpBuffer();
    } else {
        player.updateJumpBuffer(dt);
    }

    const float prevY  = player.getY();
    const float prevVy = player.getVy();

    float newVy = prevVy - GRAVITY * dt;
    if (newVy < -MAX_FALL_SPEED) {
        newVy = -MAX_FALL_SPEED;
    }
    player.setVy(newVy);

    const float newY = prevY + 0.5f * (prevVy + newVy) * dt;
    player.setY(newY);

    const bool landed = resolvePlatformLanding(player, prevY, newY, platforms);
    if (landed && player.getJumpBufferTimer() > 0.0f) {
        player.setVy(JUMP_VELOCITY);
        player.setGrounded(false);
        player.clearJumpBuffer();
    }

    player.updateAnimation(dt);

    if (player.getY() < ABYSS_RESET_Y) {
        player.reset();
    }
}

inline bool Physics::resolvePlatformLanding(Player& player,
                                            float prevFeetY,
                                            float newFeetY,
                                            const std::vector<Platform>& platforms,
                                            const std::vector<Obstacle>* obstacles,
                                            const std::vector<WallJumpSurface>* wallSurfaces,
                                            const std::vector<MovingPlatform>* movingPlatforms,
                                            std::vector<CollapsingPlatform>* collapsingPlatforms) {
    if (player.getVy() > 0.0f) {
        player.setGrounded(false);
        return false;
    }

    const float halfWidth   = player.getWidth() * 0.5f;
    const float playerLeft  = player.getX() - halfWidth;
    const float playerRight = player.getX() + halfWidth;

    bool foundLanding = false;
    float bestLandingY = 0.0f;
    CollapsingPlatform* landedCollapsing = nullptr;

    auto checkSurface = [&](float surfaceLeft, float surfaceRight, float surfaceTopY, CollapsingPlatform* colPtr) {
        if (!overlapsHorizontally(playerLeft, playerRight, surfaceLeft, surfaceRight)) {
            return;
        }
        const bool crossedTop = (prevFeetY >= (surfaceTopY - LANDING_EPSILON)) &&
                                (newFeetY  <= (surfaceTopY + LANDING_EPSILON));
        if (crossedTop) {
            if (!foundLanding || surfaceTopY > bestLandingY) {
                foundLanding     = true;
                bestLandingY     = surfaceTopY;
                landedCollapsing = colPtr;
            }
        }
    };

    for (size_t i = 0; i < platforms.size(); ++i) {
        checkSurface(platforms[i].left(), platforms[i].right(), platforms[i].topY(), nullptr);
    }

    if (movingPlatforms != nullptr) {
        for (size_t i = 0; i < movingPlatforms->size(); ++i) {
            const MovingPlatform& mp = (*movingPlatforms)[i];
            checkSurface(mp.left(), mp.right(), mp.topY(), nullptr);
        }
    }

    if (collapsingPlatforms != nullptr) {
        for (size_t i = 0; i < collapsingPlatforms->size(); ++i) {
            CollapsingPlatform& cp = (*collapsingPlatforms)[i];
            if (cp.isSolid()) {
                checkSurface(cp.left(), cp.right(), cp.topY(), &cp);
            }
        }
    }

    if (obstacles != nullptr) {
        for (size_t i = 0; i < obstacles->size(); ++i) {
            const AABB& box = (*obstacles)[i].bounds;
            checkSurface(box.left(), box.right(), box.top(), nullptr);
        }
    }

    if (wallSurfaces != nullptr) {
        for (size_t i = 0; i < wallSurfaces->size(); ++i) {
            const AABB& box = (*wallSurfaces)[i].bounds;
            checkSurface(box.left(), box.right(), box.top(), nullptr);
        }
    }

    if (foundLanding) {
        player.setY(bestLandingY);
        player.setVy(0.0f);
        player.setGrounded(true);
        if (landedCollapsing != nullptr) {
            landedCollapsing->trigger();
        }
        return true;
    }

    player.setGrounded(false);
    return false;
}

} // namespace Rooftop

#endif // PHYSICS_CPP_INCLUDED
