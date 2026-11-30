// Exact 1:1 port of Rooftop::Physics (sub-stepped <= 1/120s trapezoidal integration)

import {
    PLAYER_CONST, PHYSICS_CONST, FailureReason, FacingDirection, WallContactSide, clamp
} from './constants.js';

export function intersectsAABB(a, b) {
    return a.left() < b.right() && a.right() > b.left() &&
           a.bottom() < b.top() && a.top() > b.bottom();
}

export function overlapsHorizontally(leftA, rightA, leftB, rightB) {
    return leftA < rightB && rightA > leftB;
}

export function canStandUp(player, level) {
    const standing = player.getStandingHitbox();
    for (const obs of level.obstacles) {
        if (intersectsAABB(standing, obs.bounds)) return false;
    }
    for (const w of level.wallJumpSurfaces) {
        if (intersectsAABB(standing, w.bounds)) return false;
    }
    return true;
}

function updateSlidingState(player, input, level, dt) {
    if (player.slideCooldownTimer > 0) {
        player.slideCooldownTimer = Math.max(0, player.slideCooldownTimer - dt);
    }
    if (player.grounded && input.slideHeld) {
        if (!player.sliding && player.slideCooldownTimer <= 0) {
            player.setSliding(true);
        }
    } else if (player.sliding) {
        if (!player.grounded || canStandUp(player, level)) {
            player.setSliding(false);
            player.slideCooldownTimer = PLAYER_CONST.SLIDE_COOLDOWN_TIME;
        }
    }
}

function resolveHorizontalSolidCollisions(player, obstacles, walls) {
    const resolveBox = (box) => {
        const pb = player.getHitbox();
        if (!intersectsAABB(pb, box)) return;
        const overlapX = Math.min(pb.right(), box.right()) - Math.max(pb.left(), box.left());
        const overlapY = Math.min(pb.top(), box.top()) - Math.max(pb.bottom(), box.bottom());
        if (overlapX <= 0 || overlapY <= 0) return;
        if (overlapY <= 2.0 && pb.bottom() >= box.top() - 2.0) return;
        if (player.x < box.centerX()) {
            player.x = box.left() - player.width * 0.5;
            if (player.vx > 0) player.vx = 0;
        } else {
            player.x = box.right() + player.width * 0.5;
            if (player.vx < 0) player.vx = 0;
        }
    };
    for (const obs of obstacles) resolveBox(obs.bounds);
    for (const w of walls) resolveBox(w.bounds);
}

function resolveCeilingCollisions(player, prevTopY, obstacles, walls) {
    if (player.vy <= 0) return;
    const pb = player.getHitbox();
    const checkBox = (box) => {
        if (!overlapsHorizontally(pb.left(), pb.right(), box.left(), box.right())) return;
        if (prevTopY <= box.bottom() + PHYSICS_CONST.LANDING_EPSILON &&
            pb.top() >= box.bottom() - PHYSICS_CONST.LANDING_EPSILON) {
            player.y = box.bottom() - player.height;
            player.vy = 0;
        }
    };
    for (const obs of obstacles) checkBox(obs.bounds);
    for (const w of walls) checkBox(w.bounds);
}

function updateWallSurfaceContact(player, walls) {
    if (player.grounded) {
        player.setWallContactSide(WallContactSide.None);
        return;
    }
    const pb = player.getHitbox();
    for (const w of walls) {
        const wall = w.bounds;
        if (pb.top() <= wall.bottom() + 4.0 || pb.bottom() >= wall.top() - 4.0) continue;
        if (player.vx >= -50.0 && Math.abs(pb.right() - wall.left()) <= PHYSICS_CONST.WALL_CONTACT_MARGIN) {
            player.setWallContactSide(WallContactSide.Right);
            return;
        }
        if (player.vx <= 50.0 && Math.abs(pb.left() - wall.right()) <= PHYSICS_CONST.WALL_CONTACT_MARGIN) {
            player.setWallContactSide(WallContactSide.Left);
            return;
        }
    }
    player.setWallContactSide(WallContactSide.None);
}

function resolvePlatformLanding(player, prevFeetY, newFeetY, level) {
    if (player.vy > 0) {
        player.grounded = false;
        return false;
    }
    const halfW = player.width * 0.5;
    const pLeft = player.x - halfW;
    const pRight = player.x + halfW;

    let found = false;
    let bestY = 0;
    let landedCol = null;

    const checkSurface = (sLeft, sRight, sTopY, colPtr) => {
        if (!overlapsHorizontally(pLeft, pRight, sLeft, sRight)) return;
        if (prevFeetY >= sTopY - PHYSICS_CONST.LANDING_EPSILON &&
            newFeetY <= sTopY + PHYSICS_CONST.LANDING_EPSILON) {
            if (!found || sTopY > bestY) {
                found = true;
                bestY = sTopY;
                landedCol = colPtr;
            }
        }
    };

    for (const p of level.platforms) checkSurface(p.left(), p.right(), p.topY(), null);
    for (const mp of level.movingPlatforms) checkSurface(mp.left(), mp.right(), mp.topY(), null);
    for (const cp of level.collapsingPlatforms) {
        if (cp.isSolid()) checkSurface(cp.left(), cp.right(), cp.topY(), cp);
    }
    for (const obs of level.obstacles) checkSurface(obs.bounds.left(), obs.bounds.right(), obs.bounds.top(), null);
    for (const w of level.wallJumpSurfaces) checkSurface(w.bounds.left(), w.bounds.right(), w.bounds.top(), null);

    if (found) {
        player.y = bestY;
        player.vy = 0;
        player.grounded = true;
        if (landedCol) landedCol.trigger();
        return true;
    }
    player.grounded = false;
    return false;
}

function stepLevelPhysics(player, input, level, dt) {
    if (level.completed || level.lives <= 0) return;

    level.updateTimer(dt);
    if (player.respawnGuardTimer > 0) player.respawnGuardTimer = Math.max(0, player.respawnGuardTimer - dt);
    if (player.wallJumpLockTimer > 0) player.wallJumpLockTimer = Math.max(0, player.wallJumpLockTimer - dt);

    let ridingIdx = -1;
    if (player.grounded) {
        const halfW = player.width * 0.5;
        const pLeft = player.x - halfW;
        const pRight = player.x + halfW;
        for (let i = 0; i < level.movingPlatforms.length; ++i) {
            const mp = level.movingPlatforms[i];
            if (Math.abs(player.y - mp.topY()) <= 0.15 && overlapsHorizontally(pLeft, pRight, mp.left(), mp.right())) {
                ridingIdx = i;
                break;
            }
        }
    }

    level.updateDynamicElements(dt);

    if (ridingIdx >= 0) {
        const mp = level.movingPlatforms[ridingIdx];
        const halfW = player.width * 0.5;
        player.x = clamp(player.x + mp.deltaX, level.minX + halfW, level.maxX - halfW);
        player.y += mp.deltaY;
    }

    updateSlidingState(player, input, level, dt);

    const movingLeft  = input.moveLeft && !input.moveRight;
    const movingRight = input.moveRight && !input.moveLeft;
    const accel    = player.grounded ? PHYSICS_CONST.GROUND_ACCEL : PHYSICS_CONST.AIR_ACCEL;
    const friction = player.grounded
        ? (player.sliding ? PHYSICS_CONST.SLIDE_FRICTION : PHYSICS_CONST.GROUND_FRICTION)
        : PHYSICS_CONST.AIR_FRICTION;

    const prevVx = player.vx;
    let vx = prevVx;
    if (player.wallJumpLockTimer <= 0) {
        if (movingLeft) {
            player.facing = FacingDirection.Left;
            vx -= (vx > 0 ? (accel + friction) : accel) * dt;
            if (vx < -PHYSICS_CONST.MAX_RUN_SPEED) vx = -PHYSICS_CONST.MAX_RUN_SPEED;
        } else if (movingRight) {
            player.facing = FacingDirection.Right;
            vx += (vx < 0 ? (accel + friction) : accel) * dt;
            if (vx > PHYSICS_CONST.MAX_RUN_SPEED) vx = PHYSICS_CONST.MAX_RUN_SPEED;
        } else {
            if (vx > 0) vx = Math.max(0, vx - friction * dt);
            else if (vx < 0) vx = Math.min(0, vx + friction * dt);
        }
        player.vx = vx;
    }

    const halfW = player.width * 0.5;
    let newX = player.x + 0.5 * (prevVx + player.vx) * dt;
    if (newX < level.minX + halfW) { newX = level.minX + halfW; player.vx = 0; }
    else if (newX > level.maxX - halfW) { newX = level.maxX - halfW; player.vx = 0; }
    player.x = newX;

    resolveHorizontalSolidCollisions(player, level.obstacles, level.wallJumpSurfaces);
    updateWallSurfaceContact(player, level.wallJumpSurfaces);
    updateSlidingState(player, input, level, 0);

    const wantsGroundJump = player.jumpBufferTimer > 0;
    const wantsWallJump   = player.wallJumpBufferTimer > 0 || player.jumpBufferTimer > 0;

    if (player.grounded && wantsGroundJump && canStandUp(player, level)) {
        player.setSliding(false);
        player.vy = PHYSICS_CONST.JUMP_VELOCITY;
        player.grounded = false;
        player.setWallContactSide(WallContactSide.None);
        player.jumpBufferTimer = 0;
        player.wallJumpBufferTimer = 0;
    } else if (!player.grounded && player.isOnWallSurface() && wantsWallJump) {
        const awayDir = player.wallContactSide === WallContactSide.Left ? 1.0 : -1.0;
        player.vy = PHYSICS_CONST.WALL_JUMP_VELOCITY;
        player.vx = awayDir * PHYSICS_CONST.WALL_JUMP_SPEED_X;
        player.facing = awayDir > 0 ? FacingDirection.Right : FacingDirection.Left;
        player.wallJumpLockTimer = PHYSICS_CONST.WALL_JUMP_LOCK_TIME;
        player.setWallContactSide(WallContactSide.None);
        player.jumpBufferTimer = 0;
        player.wallJumpBufferTimer = 0;
    } else {
        if (player.jumpBufferTimer > 0) player.jumpBufferTimer = Math.max(0, player.jumpBufferTimer - dt);
        if (player.wallJumpBufferTimer > 0) player.wallJumpBufferTimer = Math.max(0, player.wallJumpBufferTimer - dt);
    }

    const prevY = player.y;
    const prevTopY = prevY + player.height;
    const prevVy = player.vy;
    let newVy = prevVy - PHYSICS_CONST.GRAVITY * dt;
    if (!player.grounded && player.isOnWallSurface() && newVy < -PHYSICS_CONST.WALL_SLIDE_SPEED) {
        newVy = -PHYSICS_CONST.WALL_SLIDE_SPEED;
    }
    if (newVy < -PHYSICS_CONST.MAX_FALL_SPEED) newVy = -PHYSICS_CONST.MAX_FALL_SPEED;
    player.vy = newVy;
    player.y = prevY + 0.5 * (prevVy + newVy) * dt;

    resolveCeilingCollisions(player, prevTopY, level.obstacles, level.wallJumpSurfaces);

    const landed = resolvePlatformLanding(player, prevY, player.y, level);
    if (landed) {
        player.setWallContactSide(WallContactSide.None);
        player.wallJumpLockTimer = 0;
        updateSlidingState(player, input, level, 0);
        if (player.jumpBufferTimer > 0 && canStandUp(player, level)) {
            player.setSliding(false);
            player.vy = PHYSICS_CONST.JUMP_VELOCITY;
            player.grounded = false;
            player.jumpBufferTimer = 0;
        }
    } else {
        updateWallSurfaceContact(player, level.wallJumpSurfaces);
    }

    player.updateAnimation(dt);

    const pb = player.getHitbox();
    for (let i = 0; i < level.checkpoints.length; ++i) {
        if (intersectsAABB(pb, level.checkpoints[i].bounds)) {
            level.activateCheckpoint(i);
        }
    }

    if (intersectsAABB(pb, level.finishPoint.bounds)) {
        level.completeLevel();
        return;
    }

    for (const haz of level.hazards) {
        if (haz.isBoostActiveNow() && intersectsAABB(pb, haz.bounds)) {
            if (player.vy < haz.boostVelocity) {
                player.vy = haz.boostVelocity;
                player.grounded = false;
                player.setSliding(false);
            }
            continue;
        }
        if (player.respawnGuardTimer <= 0 && haz.isHazardousNow() && intersectsAABB(pb, haz.bounds)) {
            level.handlePlayerFailure(player, FailureReason.HitHazard);
            return;
        }
    }

    if (player.y < level.fallLimitY) {
        level.handlePlayerFailure(player, FailureReason.FellOffLevel);
    }
}

export function updatePhysics(player, input, level, deltaTime) {
    if (input.jumpPressed) {
        player.jumpBufferTimer = PHYSICS_CONST.JUMP_BUFFER_TIME;
        input.jumpPressed = false;
    }
    if (input.wallJumpPressed) {
        player.wallJumpBufferTimer = PHYSICS_CONST.JUMP_BUFFER_TIME;
        input.wallJumpPressed = false;
    }

    if (deltaTime <= 0) return;
    let remaining = Math.min(deltaTime, PHYSICS_CONST.MAX_DELTA_TIME);
    while (remaining > 0.000001) {
        const step = Math.min(remaining, PHYSICS_CONST.MAX_SUBSTEP_DT);
        stepLevelPhysics(player, input, level, step);
        remaining -= step;
        if (level.completed || level.lives <= 0) break;
    }
}
