// 1:1 port of Player, Level, Camera, SecurityDrone, and DataFragmentManager

import {
    VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
    MapId, MapTheme, HazardKind, CollectibleType, CollapsingState,
    FailureReason, FacingDirection, AnimState, WallContactSide, DroneState,
    PLAYER_CONST, PHYSICS_CONST, LEVEL_CONST, makeAABB, clamp
} from './constants.js';

export function createMovingPlatform(startX, startY, endX, endY, width, height, cyclePeriod, initialPhase = 0.0) {
    const mp = {
        startX, startY, endX, endY, width, height, cyclePeriod, initialPhase,
        x: startX, y: startY, deltaX: 0, deltaY: 0, timeAcc: 0,
        left() { return this.x; },
        right() { return this.x + this.width; },
        topY() { return this.y; },
        evaluateAt(t) {
            if (this.cyclePeriod <= 0.001) {
                this.x = this.startX;
                this.y = this.startY;
                return;
            }
            const omega = 6.2831853 * (t / this.cyclePeriod);
            const u = 0.5 * (1.0 - Math.cos(omega));
            this.x = this.startX + (this.endX - this.startX) * u;
            this.y = this.startY + (this.endY - this.startY) * u;
        },
        reset() {
            this.deltaX = 0;
            this.deltaY = 0;
            this.timeAcc = this.cyclePeriod > 0 ? this.initialPhase * this.cyclePeriod : 0;
            this.evaluateAt(this.timeAcc);
        },
        update(dt) {
            const prevX = this.x;
            const prevY = this.y;
            this.timeAcc += dt;
            if (this.cyclePeriod > 0.001) {
                this.timeAcc = this.timeAcc % this.cyclePeriod;
                if (this.timeAcc < 0) this.timeAcc += this.cyclePeriod;
            }
            this.evaluateAt(this.timeAcc);
            this.deltaX = this.x - prevX;
            this.deltaY = this.y - prevY;
        }
    };
    mp.reset();
    return mp;
}

export function createCollapsingPlatform(x, y, width, height = 16, collapseDelay = 0.62, respawnDelay = 2.35) {
    return {
        x, y, width, height, collapseDelay, respawnDelay,
        state: CollapsingState.Solid,
        stateTimer: 0,
        left() { return this.x; },
        right() { return this.x + this.width; },
        topY() { return this.y; },
        isSolid() { return this.state !== CollapsingState.Collapsed; },
        reset() {
            this.state = CollapsingState.Solid;
            this.stateTimer = 0;
        },
        trigger() {
            if (this.state === CollapsingState.Solid) {
                this.state = CollapsingState.Shaking;
                this.stateTimer = 0;
            }
        },
        update(dt) {
            if (this.state === CollapsingState.Shaking) {
                this.stateTimer += dt;
                if (this.stateTimer >= this.collapseDelay) {
                    this.state = CollapsingState.Collapsed;
                    this.stateTimer = 0;
                }
            } else if (this.state === CollapsingState.Collapsed) {
                this.stateTimer += dt;
                if (this.stateTimer >= this.respawnDelay) {
                    this.state = CollapsingState.Solid;
                    this.stateTimer = 0;
                }
            }
        }
    };
}

export function createHazard(bounds, kind = HazardKind.StaticElectric,
                             cyclePeriod = 0, activeOffset = 0, warningDuration = 0.45,
                             activeDuration = 1.20, initialPhase = 0, boostVelocity = 760.0) {
    return {
        bounds, kind, cyclePeriod, activeOffset, warningDuration, activeDuration, initialPhase,
        phaseTimer: initialPhase,
        boostVelocity,
        reset() {
            this.phaseTimer = this.initialPhase;
        },
        update(dt) {
            if (this.kind === HazardKind.StaticElectric || this.cyclePeriod <= 0.001) return;
            this.phaseTimer = (this.phaseTimer + dt) % this.cyclePeriod;
            if (this.phaseTimer < 0) this.phaseTimer += this.cyclePeriod;
        },
        localCycleTime() {
            if (this.cyclePeriod <= 0.001) return 0;
            let t = (this.phaseTimer - this.activeOffset) % this.cyclePeriod;
            if (t < 0) t += this.cyclePeriod;
            return t;
        },
        isWarningNow() {
            if (this.kind === HazardKind.StaticElectric || this.cyclePeriod <= 0.001) return false;
            return this.localCycleTime() < this.warningDuration;
        },
        isActivePhaseNow() {
            if (this.kind === HazardKind.StaticElectric || this.cyclePeriod <= 0.001) return true;
            const t = this.localCycleTime();
            return t >= this.warningDuration && t < (this.warningDuration + this.activeDuration);
        },
        isHazardousNow() {
            if (this.kind === HazardKind.SteamBoost) return false;
            return this.isActivePhaseNow();
        },
        isBoostActiveNow() {
            return this.kind === HazardKind.SteamBoost && this.isActivePhaseNow();
        }
    };
}

export class Player {
    constructor(startX = PLAYER_CONST.DEFAULT_SPAWN_X, startY = PLAYER_CONST.DEFAULT_SPAWN_Y) {
        this.width = PLAYER_CONST.DEFAULT_WIDTH;
        this.reset(startX, startY);
    }

    reset(spawnX = PLAYER_CONST.DEFAULT_SPAWN_X, spawnY = PLAYER_CONST.DEFAULT_SPAWN_Y) {
        this.x = spawnX;
        this.y = spawnY;
        this.vx = 0;
        this.vy = 0;
        this.width = PLAYER_CONST.DEFAULT_WIDTH;
        this.height = PLAYER_CONST.STANDING_HEIGHT;
        this.grounded = true;
        this.sliding = false;
        this.wallContactSide = WallContactSide.None;
        this.wallNormalX = 0;
        this.facing = FacingDirection.Right;
        this.animState = AnimState.Idle;
        this.animTime = 0;
        this.jumpBufferTimer = 0;
        this.wallJumpBufferTimer = 0;
        this.wallJumpLockTimer = 0;
        this.slideCooldownTimer = 0;
        this.respawnGuardTimer = 0.45;
    }

    getHitbox() {
        return makeAABB(this.x - this.width * 0.5, this.y, this.width, this.height);
    }

    getStandingHitbox() {
        return makeAABB(this.x - this.width * 0.5, this.y, this.width, PLAYER_CONST.STANDING_HEIGHT);
    }

    setSliding(sliding) {
        this.sliding = sliding;
        this.height = sliding ? PLAYER_CONST.SLIDING_HEIGHT : PLAYER_CONST.STANDING_HEIGHT;
    }

    isOnWallSurface() {
        return this.wallContactSide !== WallContactSide.None;
    }

    setWallContactSide(side) {
        this.wallContactSide = side;
        this.wallNormalX = side === WallContactSide.Left ? 1 : (side === WallContactSide.Right ? -1 : 0);
    }

    updateAnimation(dt) {
        this.animTime += dt;
        if (this.sliding) {
            this.animState = AnimState.Slide;
        } else if (!this.grounded) {
            this.animState = this.vy > 0 ? AnimState.Jump : AnimState.Fall;
        } else if (Math.abs(this.vx) > 8.0) {
            this.animState = AnimState.Run;
        } else {
            this.animState = AnimState.Idle;
        }
    }
}

export class Level {
    constructor() {
        this.mapId = MapId.NeonDistrict;
        this.theme = MapTheme.NeonDistrict;
        this.mapTitle = 'MAP 01: NEON DISTRICT';
        this.sectorSubtitle = 'SECTOR 07 // NEON HORIZON RUN';
        this.bestTimeKey = 'rooftop_best_0';
        this.cameraConfig = {
            followVertical: false, followThresholdX: 380, followSpeedX: 12,
            followAnchorY: 230, followSpeedY: 8, minY: 0, maxY: 0
        };
        this.platforms = [];
        this.movingPlatforms = [];
        this.collapsingPlatforms = [];
        this.obstacles = [];
        this.hazards = [];
        this.wallJumpSurfaces = [];
        this.checkpoints = [];
        this.finishPoint = { bounds: makeAABB(3040, 245, 44, 90) };
        this.minX = 0;
        this.maxX = 3200;
        this.fallLimitY = -90;
        this.startX = PLAYER_CONST.DEFAULT_SPAWN_X;
        this.startY = PLAYER_CONST.DEFAULT_SPAWN_Y;
        this.defaultLives = LEVEL_CONST.DEFAULT_LIVES;
        this.bestTime = -1;
        this.reset();
    }

    loadFromDefinition(def) {
        this.mapId          = def.id;
        this.theme          = def.theme;
        this.mapTitle       = def.title;
        this.sectorSubtitle = def.sectorSubtitle;
        this.bestTimeKey    = 'rooftop_best_' + def.id;
        this.cameraConfig   = { ...def.camera };

        this.platforms           = def.platforms.map(p => ({ ...p, left() { return this.x; }, right() { return this.x + this.width; }, topY() { return this.y; } }));
        this.movingPlatforms     = def.movingPlatforms.map(m => createMovingPlatform(m.startX, m.startY, m.endX, m.endY, m.width, m.height, m.cyclePeriod, m.initialPhase));
        this.collapsingPlatforms = def.collapsingPlatforms.map(c => createCollapsingPlatform(c.x, c.y, c.width, c.height, c.collapseDelay, c.respawnDelay));
        this.obstacles           = def.obstacles.map(o => ({ bounds: makeAABB(o.x, o.y, o.w, o.h), type: o.type }));
        this.hazards             = def.hazards.map(h => createHazard(makeAABB(h.x, h.y, h.w, h.h), h.kind, h.cyclePeriod, h.activeOffset, h.warningDuration, h.activeDuration, h.initialPhase || 0, h.boostVelocity || 760));
        this.wallJumpSurfaces    = def.wallJumpSurfaces.map(w => ({ bounds: makeAABB(w.x, w.y, w.w, w.h) }));
        this.checkpoints         = def.checkpoints.map(c => ({ bounds: makeAABB(c.x, c.y, c.w, c.h), respawnX: c.respawnX, respawnY: c.respawnY, activated: false }));
        this.finishPoint         = { bounds: makeAABB(def.finishPoint.x, def.finishPoint.y, def.finishPoint.w, def.finishPoint.h) };

        this.minX         = def.minX;
        this.maxX         = def.maxX;
        this.fallLimitY   = def.fallLimitY;
        this.startX       = def.startX;
        this.startY       = def.startY;
        this.defaultLives = def.defaultLives || LEVEL_CONST.DEFAULT_LIVES;

        this.loadBestTime();
        this.reset();
    }

    reset() {
        this.respawnX = this.startX;
        this.respawnY = this.startY;
        this.activeCheckpointIndex = -1;
        this.lives = this.defaultLives;
        this.completed = false;
        this.elapsedTime = 0;
        this.finalTime = 0;
        this.timerRunning = false;
        this.newBestRecord = false;
        this.lastFailureReason = FailureReason.None;
        this.respawnNoticeTimer = 0;

        for (const cp of this.checkpoints) cp.activated = false;
        for (const mp of this.movingPlatforms) mp.reset();
        for (const cp of this.collapsingPlatforms) cp.reset();
        for (const hz of this.hazards) hz.reset();
    }

    updateDynamicElements(dt) {
        if (dt <= 0) return;
        for (const mp of this.movingPlatforms) mp.update(dt);
        for (const cp of this.collapsingPlatforms) cp.update(dt);
        for (const hz of this.hazards) hz.update(dt);
    }

    activateCheckpoint(index) {
        if (index < 0 || index >= this.checkpoints.length) return;
        this.checkpoints[index].activated = true;
        this.activeCheckpointIndex = index;
        this.respawnX = this.checkpoints[index].respawnX;
        this.respawnY = this.checkpoints[index].respawnY;
    }

    getActivatedCheckpointCount() {
        let c = 0;
        for (const cp of this.checkpoints) if (cp.activated) c++;
        return c;
    }

    respawnPlayer(player) {
        player.reset(this.respawnX, this.respawnY);
    }

    handlePlayerFailure(player, reason = FailureReason.FellOffLevel) {
        this.respawnPlayer(player);
        for (const cp of this.collapsingPlatforms) cp.reset();
        this.lastFailureReason = reason;
        this.respawnNoticeTimer = LEVEL_CONST.RESPAWN_NOTICE_DURATION;
        if (this.lives > 0) this.lives--;
        if (this.lives <= 0) this.timerRunning = false;
        return this.lives <= 0;
    }

    startTimer()  { this.elapsedTime = 0; this.finalTime = 0; this.newBestRecord = false; this.timerRunning = true; }
    pauseTimer()  { this.timerRunning = false; }
    resumeTimer() { if (!this.completed) this.timerRunning = true; }
    stopTimer()   { this.timerRunning = false; }

    updateTimer(dt) {
        if (dt <= 0) return;
        if (this.respawnNoticeTimer > 0) {
            this.respawnNoticeTimer = Math.max(0, this.respawnNoticeTimer - dt);
            if (this.respawnNoticeTimer <= 0) this.lastFailureReason = FailureReason.None;
        }
        if (this.timerRunning && !this.completed) {
            this.elapsedTime += dt;
        }
    }

    loadBestTime() {
        this.bestTime = -1;
        try {
            if (typeof localStorage !== 'undefined') {
                const raw = localStorage.getItem(this.bestTimeKey);
                const val = parseFloat(raw);
                if (Number.isFinite(val) && val > 0.05 && val < 36000) this.bestTime = val;
            }
        } catch (_) {}
    }

    saveBestTime(timeSeconds) {
        if (!Number.isFinite(timeSeconds) || timeSeconds <= 0.05 || timeSeconds >= 36000) return;
        if (this.bestTime <= 0 || timeSeconds < this.bestTime) {
            this.bestTime = timeSeconds;
            this.newBestRecord = true;
            try {
                if (typeof localStorage !== 'undefined') {
                    localStorage.setItem(this.bestTimeKey, String(this.bestTime));
                }
            } catch (_) {}
        }
    }

    completeLevel() {
        if (this.completed) return false;
        this.completed = true;
        this.timerRunning = false;
        this.finalTime = this.elapsedTime;
        if (this.finalTime > 0) this.saveBestTime(this.finalTime);
        return true;
    }

    getProgressFraction(playerX) {
        if (this.completed) return 1.0;
        const span = this.finishPoint.bounds.centerX() - this.startX;
        if (span <= 1.0) return 0.0;
        return clamp((playerX - this.startX) / span, 0.0, 1.0);
    }

    getProgressPercent(playerX) {
        return Math.floor(this.getProgressFraction(playerX) * 100.0 + 0.5);
    }
}

export class Camera {
    constructor(viewportWidth = VIRTUAL_WIDTH, viewportHeight = VIRTUAL_HEIGHT) {
        this.x = 0;
        this.y = 0;
        this.viewportWidth = viewportWidth;
        this.viewportHeight = viewportHeight;
        this.config = {
            followVertical: false, followThresholdX: 380, followSpeedX: 12,
            followAnchorY: 230, followSpeedY: 8, minY: 0, maxY: 0
        };
    }

    configure(cfg) {
        this.config = { ...cfg };
        this.y = this.config.minY;
    }

    computeClampedTargetX(playerX, minX, maxX) {
        let desired = minX;
        if (playerX > this.config.followThresholdX) {
            desired = playerX - this.config.followThresholdX;
        }
        const maxCamX = Math.max(minX, maxX - this.viewportWidth);
        return clamp(desired, minX, maxCamX);
    }

    computeClampedTargetY(playerY) {
        if (!this.config.followVertical) return this.config.minY;
        const desired = playerY - this.config.followAnchorY;
        const maxCamY = Math.max(this.config.minY, this.config.maxY);
        return clamp(desired, this.config.minY, maxCamY);
    }

    snapTo(playerX, playerY, minX, maxX) {
        this.x = this.computeClampedTargetX(playerX, minX, maxX);
        this.y = this.computeClampedTargetY(playerY);
    }

    update(playerX, playerY, dt, minX, maxX) {
        if (dt <= 0) return;
        const tx = this.computeClampedTargetX(playerX, minX, maxX);
        const ax = Math.min(1.0, this.config.followSpeedX * dt);
        this.x += (tx - this.x) * ax;
        if (Math.abs(tx - this.x) < 0.05) this.x = tx;
        this.x = clamp(this.x, minX, Math.max(minX, maxX - this.viewportWidth));

        if (!this.config.followVertical) {
            this.y = this.config.minY;
            return;
        }
        const ty = this.computeClampedTargetY(playerY);
        const ay = Math.min(1.0, this.config.followSpeedY * dt);
        this.y += (ty - this.y) * ay;
        if (Math.abs(ty - this.y) < 0.05) this.y = ty;
        this.y = clamp(this.y, this.config.minY, Math.max(this.config.minY, this.config.maxY));
    }
}

export class SecurityDrone {
    constructor() {
        this.config = {
            enabled: true, followDistClose: 185, followDistDefault: 245, followDistFar: 295,
            hoverOffsetY: 50, minAltitudeY: 125, maxAltitudeY: 445,
            lockOnDuration: 1.25, lockOnFreezeWindow: 0.25, attackDuration: 0.32,
            recoveryDuration: 0.85, cooldownMin: 2.10, cooldownMax: 2.85,
            projectileSpeed: 520, maxChaseSpeedX: 275
        };
        this.particles = Array.from({ length: 40 }, () => ({
            x: 0, y: 0, vx: 0, vy: 0, size: 2.5, life: 0, maxLife: 0.3, isImpactSpark: false, active: false
        }));
        this.particleHead = 0;
        this.rngSeed = 207713;
        this.projectile = {
            x: 0, y: 0, vx: 0, vy: 0, halfWidth: 11, halfHeight: 4.5, life: 0, maxLife: 1.65, active: false,
            getBounds() { return makeAABB(this.x - this.halfWidth, this.y - this.halfHeight, this.halfWidth * 2, this.halfHeight * 2); }
        };
        this.resetState(0, 260);
    }

    configure(cfg) {
        this.config = { ...this.config, ...cfg };
    }

    nextRand01() {
        this.rngSeed = (Math.imul(this.rngSeed, 1664525) + 1013904223) >>> 0;
        return ((this.rngSeed >>> 8) & 0xFFFF) / 65535.0;
    }

    resetState(x, y) {
        this.state = DroneState.Following;
        this.x = x;
        this.y = y;
        this.vx = 0;
        this.vy = 0;
        this.tiltDeg = 0;
        this.propellerAngleDeg = 0;
        this.searchlightAngleDeg = 0;
        this.hoverTime = 0;
        this.aimX = x + 180;
        this.aimY = y - 20;
        this.stateTimer = 0;
        this.cooldownTimer = 1.6;
        this.exhaustTimer = 0;
        this.projectile.active = false;
        this.trackingInit = false;
        this.prevPlayerX = 0;
        this.prevPlayerY = 0;
        this.prevRespawnNotice = 0;
        for (const p of this.particles) p.active = false;
    }

    resetBehindPlayer(player) {
        const y = clamp(player.y + this.config.hoverOffsetY, this.config.minAltitudeY, this.config.maxAltitudeY);
        this.resetState(player.x - this.config.followDistDefault, y);
        this.trackingInit = true;
        this.prevPlayerX = player.x;
        this.prevPlayerY = player.y;
    }

    disruptByAccessKey() {
        this.projectile.active = false;
        if (this.config.enabled) {
            this.state = DroneState.Recovery;
            this.stateTimer = 2.2;
            this.cooldownTimer = Math.max(this.cooldownTimer, 3.2);
            this.spawnImpactSparks(this.x, this.y, -1.0, 16);
        }
    }

    getStateLabel() {
        switch (this.state) {
            case DroneState.LockOn:   return 'LOCK-ON';
            case DroneState.Attack:   return 'FIRING';
            case DroneState.Recovery: return 'COOLDOWN';
            default:                  return 'TRACKING';
        }
    }

    isAimLocked() {
        return this.state === DroneState.LockOn && this.stateTimer <= this.config.lockOnFreezeWindow;
    }

    getLockOnProgress() {
        if (this.state !== DroneState.LockOn || this.config.lockOnDuration <= 0.001) return 0;
        return clamp(1.0 - (this.stateTimer / this.config.lockOnDuration), 0, 1);
    }

    getDistanceToPlayer(player) {
        return Math.hypot(player.x - this.x, (player.y + 25) - this.y);
    }

    getThreatNormalized(player) {
        const d = this.getDistanceToPlayer(player);
        return clamp(1.0 - (d - 140.0) / 280.0, 0, 1);
    }

    emitExhaustEmber() {
        const p = this.particles[this.particleHead];
        this.particleHead = (this.particleHead + 1) % this.particles.length;
        p.active = true;
        p.isImpactSpark = false;
        p.x = this.x - 10 + (this.nextRand01() - 0.5) * 14;
        p.y = this.y - 4 + (this.nextRand01() - 0.5) * 4;
        p.vx = -40 - this.nextRand01() * 35;
        p.vy = -25 - this.nextRand01() * 25;
        p.size = 1.8 + this.nextRand01() * 1.4;
        p.maxLife = 0.22 + this.nextRand01() * 0.14;
        p.life = p.maxLife;
    }

    spawnImpactSparks(x, y, normalDirX, count) {
        for (let i = 0; i < count; ++i) {
            const p = this.particles[this.particleHead];
            this.particleHead = (this.particleHead + 1) % this.particles.length;
            p.active = true;
            p.isImpactSpark = true;
            p.x = x;
            p.y = y;
            p.vx = normalDirX * (55 + this.nextRand01() * 135) + (this.nextRand01() - 0.5) * 60;
            p.vy = (this.nextRand01() - 0.35) * 165;
            p.size = 2.4 + this.nextRand01() * 2.4;
            p.maxLife = 0.22 + this.nextRand01() * 0.18;
            p.life = p.maxLife;
        }
    }

    fireEnergyPulse() {
        const mx = this.x + 15.0;
        const my = this.y - 6.0;
        let dx = this.aimX - mx;
        let dy = this.aimY - my;
        let len = Math.hypot(dx, dy);
        if (len < 1.0) { dx = 1.0; dy = 0.0; len = 1.0; }
        this.projectile.active = true;
        this.projectile.x = mx;
        this.projectile.y = my;
        this.projectile.vx = (dx / len) * this.config.projectileSpeed;
        this.projectile.vy = (dy / len) * this.config.projectileSpeed;
        this.projectile.life = 1.65;
        this.projectile.maxLife = 1.65;
    }

    update(player, level, deltaTime, intersectsAABB) {
        if (!this.config.enabled || deltaTime <= 0 || level.completed || level.lives <= 0) return;
        const dt = Math.min(deltaTime, PHYSICS_CONST.MAX_DELTA_TIME);

        if (!this.trackingInit) {
            this.prevPlayerX = player.x;
            this.prevPlayerY = player.y;
            this.prevRespawnNotice = level.respawnNoticeTimer;
            this.trackingInit = true;
        } else {
            const jumpDist = Math.abs(player.x - this.prevPlayerX) + Math.abs(player.y - this.prevPlayerY);
            if (jumpDist > 100.0 || level.respawnNoticeTimer > this.prevRespawnNotice + 0.4) {
                this.resetBehindPlayer(player);
            }
        }

        this.hoverTime += dt;
        const propRate = this.state === DroneState.Attack ? 1520 : (this.state === DroneState.LockOn ? 1240 : 980);
        this.propellerAngleDeg = (this.propellerAngleDeg + dt * propRate) % 360;
        this.searchlightAngleDeg = Math.sin(this.hoverTime * 2.1) * 14.0;

        this.exhaustTimer += dt;
        if (this.exhaustTimer >= 0.045) {
            this.exhaustTimer = 0;
            this.emitExhaustEmber();
        }

        // Smooth rubber-band pursuit
        const speedNorm = clamp(Math.abs(player.vx) / PHYSICS_CONST.MAX_RUN_SPEED, 0, 1);
        let desiredDist = this.config.followDistClose + (this.config.followDistFar - this.config.followDistClose) * speedNorm;
        if (this.state === DroneState.LockOn) desiredDist = Math.min(desiredDist, this.config.followDistDefault - 10);

        const targetX = player.x - desiredDist;
        const hoverY  = Math.sin(this.hoverTime * 2.9) * 7.5 + Math.cos(this.hoverTime * 5.1) * 2.5;
        const targetY = clamp(player.y + this.config.hoverOffsetY + hoverY, this.config.minAltitudeY, this.config.maxAltitudeY);

        const maxCatchupVx = this.state === DroneState.Recovery ? (this.config.maxChaseSpeedX - 10) : (this.config.maxChaseSpeedX + 40);
        const desiredVx = clamp((targetX - this.x) * 3.1, -260, maxCatchupVx);
        const desiredVy = clamp((targetY - this.y) * 4.2, -240, 240);
        const velAlpha = 1.0 - Math.exp(-7.5 * dt);
        this.vx += (desiredVx - this.vx) * velAlpha;
        this.vy += (desiredVy - this.vy) * velAlpha;
        this.x += this.vx * dt;
        this.y = clamp(this.y + this.vy * dt, this.config.minAltitudeY, this.config.maxAltitudeY);

        const maxAllowedX = player.x - 155.0;
        if (this.x > maxAllowedX) {
            this.x = maxAllowedX;
            if (this.vx > 0) this.vx = 0;
        }

        const focusPitch = (this.state === DroneState.LockOn || this.state === DroneState.Attack) ? 5.0 : 0.0;
        const targetTilt = clamp((this.vx - 110.0) * 0.07 + focusPitch, -14.0, 18.0);
        this.tiltDeg += (targetTilt - this.tiltDeg) * (1.0 - Math.exp(-10.0 * dt));

        // State machine
        if (this.state === DroneState.Following) {
            if (this.cooldownTimer > 0) this.cooldownTimer = Math.max(0, this.cooldownTimer - dt);
            const distX = player.x - this.x;
            const minEngageX = Math.max(70, this.config.followDistClose - 75);
            if (this.cooldownTimer <= 0 && distX >= minEngageX && distX <= 360 &&
                player.respawnGuardTimer <= 0 && level.respawnNoticeTimer <= 0.7 && !this.projectile.active) {
                this.state = DroneState.LockOn;
                this.stateTimer = this.config.lockOnDuration;
                this.aimX = player.x;
                this.aimY = player.y + 33.0;
            }
        } else if (this.state === DroneState.LockOn) {
            this.stateTimer -= dt;
            if (this.stateTimer > this.config.lockOnFreezeWindow) {
                const af = 1.0 - Math.exp(-11.0 * dt);
                this.aimX += ((player.x + player.vx * 0.12) - this.aimX) * af;
                this.aimY += ((player.y + 33.0) - this.aimY) * af;
            }
            if (this.stateTimer <= 0) {
                this.fireEnergyPulse();
                this.state = DroneState.Attack;
                this.stateTimer = this.config.attackDuration;
            }
        } else if (this.state === DroneState.Attack) {
            this.stateTimer -= dt;
            if (this.stateTimer <= 0) {
                this.state = DroneState.Recovery;
                this.stateTimer = this.config.recoveryDuration;
            }
        } else if (this.state === DroneState.Recovery) {
            this.stateTimer -= dt;
            if (this.stateTimer <= 0) {
                this.state = DroneState.Following;
                this.cooldownTimer = this.config.cooldownMin + this.nextRand01() * (this.config.cooldownMax - this.config.cooldownMin);
            }
        }

        // Projectile sub-stepped collision
        if (this.projectile.active) {
            this.projectile.life -= dt;
            if (this.projectile.life <= 0) {
                this.projectile.active = false;
            } else {
                const subDt = dt * 0.5;
                for (let step = 0; step < 2 && this.projectile.active; ++step) {
                    this.projectile.x += this.projectile.vx * subDt;
                    this.projectile.y += this.projectile.vy * subDt;
                    const pbox = this.projectile.getBounds();

                    if (player.respawnGuardTimer <= 0 && intersectsAABB(pbox, player.getHitbox())) {
                        const hx = this.projectile.x, hy = this.projectile.y;
                        this.projectile.active = false;
                        const ool = level.handlePlayerFailure(player, FailureReason.HitDroneAttack);
                        this.resetBehindPlayer(player);
                        if (!ool) this.spawnImpactSparks(hx, hy, -1.0, 14);
                        break;
                    }
                    let blocked = false;
                    for (const obs of level.obstacles) {
                        if (intersectsAABB(pbox, obs.bounds)) { blocked = true; break; }
                    }
                    if (!blocked) {
                        for (const w of level.wallJumpSurfaces) {
                            if (intersectsAABB(pbox, w.bounds)) { blocked = true; break; }
                        }
                    }
                    if (!blocked) {
                        for (const pl of level.platforms) {
                            if (intersectsAABB(pbox, makeAABB(pl.left(), pl.topY() - 48, pl.width, 48))) { blocked = true; break; }
                        }
                    }
                    if (!blocked) {
                        for (const mp of level.movingPlatforms) {
                            if (intersectsAABB(pbox, makeAABB(mp.left(), mp.topY() - mp.height, mp.width, mp.height))) { blocked = true; break; }
                        }
                    }
                    if (!blocked) {
                        for (const cp of level.collapsingPlatforms) {
                            if (cp.isSolid() && intersectsAABB(pbox, makeAABB(cp.left(), cp.topY() - cp.height, cp.width, cp.height))) { blocked = true; break; }
                        }
                    }
                    if (blocked) {
                        this.spawnImpactSparks(this.projectile.x, this.projectile.y, -1.0, 12);
                        this.projectile.active = false;
                    }
                }
            }
        }

        for (const p of this.particles) {
            if (!p.active) continue;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vy -= (p.isImpactSpark ? 360.0 : 90.0) * dt;
            p.life -= dt;
            if (p.life <= 0) p.active = false;
        }

        this.prevPlayerX = player.x;
        this.prevPlayerY = player.y;
        this.prevRespawnNotice = level.respawnNoticeTimer;
    }
}

export class DataFragmentManager {
    constructor() {
        this.configs = [];
        this.fragments = [];
        this.particles = Array.from({ length: 48 }, () => ({
            x: 0, y: 0, vx: 0, vy: 0, size: 2.5, life: 0, maxLife: 0.4, isMagenta: false, active: false
        }));
        this.burstWave = { x: 0, y: 0, age: 0, duration: 0.45, active: false };
        this.particleHead = 0;
        this.rngSeed = 4242;
        this.reset();
    }

    configure(configs) {
        this.configs = configs.map(c => ({ x: c.x, y: c.y, radius: c.radius || 22, type: c.type ?? CollectibleType.DataShard }));
        this.reset();
    }

    reset() {
        this.fragments = this.configs.map(c => ({ x: c.x, y: c.y, radius: c.radius, type: c.type, collected: false }));
        this.collectedCount = 0;
        this.score = 0;
        this.justCollected = false;
        this.lastCollectedType = CollectibleType.DataShard;
        this.animTime = 0;
        this.rngSeed = 4242;
        this.clearTransientEffects();
    }

    clearTransientEffects() {
        this.noticeTimer = 0;
        this.justCollected = false;
        this.burstWave.active = false;
        this.burstWave.age = 0;
        this.particleHead = 0;
        for (const p of this.particles) { p.active = false; p.life = 0; }
    }

    getTotalCount(type = null) {
        if (type === null) return this.fragments.length;
        return this.fragments.filter(f => f.type === type).length;
    }

    getCollectedCount(type = null) {
        if (type === null) return this.collectedCount;
        return this.fragments.filter(f => f.collected && f.type === type).length;
    }

    consumeJustCollected() {
        if (!this.justCollected) return null;
        this.justCollected = false;
        return this.lastCollectedType;
    }

    getNoticeText() {
        if (this.lastCollectedType === CollectibleType.EnergyCore) return 'ENERGY CORE // +1 LIFE & BOOST';
        if (this.lastCollectedType === CollectibleType.AccessKey)  return 'NEXUS ACCESS KEY // DRONE JAMMED';
        return 'DATA FRAGMENT SECURED';
    }

    nextRand01() {
        this.rngSeed = (Math.imul(this.rngSeed, 1664525) + 1013904223) >>> 0;
        return ((this.rngSeed >>> 8) & 0xFFFF) / 65535.0;
    }

    spawnCollectionBurst(x, y, type) {
        this.burstWave = { x, y, age: 0, duration: 0.45, active: true };
        for (let i = 0; i < 18; ++i) {
            const p = this.particles[this.particleHead];
            this.particleHead = (this.particleHead + 1) % this.particles.length;
            const angle = (6.2831853 * i) / 18.0 + (this.nextRand01() - 0.5) * 0.25;
            const speed = 85 + this.nextRand01() * 145;
            p.active = true;
            p.isMagenta = (type === CollectibleType.AccessKey) ? (i % 2 === 0) : (i % 3 === 0);
            p.x = x + Math.cos(angle) * 4;
            p.y = y + Math.sin(angle) * 4;
            p.vx = Math.cos(angle) * speed;
            p.vy = Math.sin(angle) * speed + 24;
            p.size = 2.6 + this.nextRand01() * 2.4;
            p.maxLife = 0.34 + this.nextRand01() * 0.24;
            p.life = p.maxLife;
        }
    }

    update(player, deltaTime) {
        if (deltaTime <= 0) return;
        const dt = Math.min(deltaTime, PHYSICS_CONST.MAX_DELTA_TIME);
        this.animTime += dt;
        if (this.noticeTimer > 0) this.noticeTimer = Math.max(0, this.noticeTimer - dt);
        if (this.burstWave.active) {
            this.burstWave.age += dt;
            if (this.burstWave.age >= this.burstWave.duration) this.burstWave.active = false;
        }
        for (const p of this.particles) {
            if (!p.active) continue;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vx *= Math.max(0, 1.0 - 2.2 * dt);
            p.vy -= 180.0 * dt;
            p.life -= dt;
            if (p.life <= 0) p.active = false;
        }

        const box = player.getHitbox();
        for (const frag of this.fragments) {
            if (frag.collected) continue;
            const cx = clamp(frag.x, box.left(), box.right());
            const cy = clamp(frag.y, box.bottom(), box.top());
            const dx = frag.x - cx;
            const dy = frag.y - cy;
            if (dx * dx + dy * dy <= frag.radius * frag.radius) {
                frag.collected = true;
                this.collectedCount++;
                this.lastCollectedType = frag.type;
                this.justCollected = true;
                this.score += frag.type === CollectibleType.AccessKey ? 400 : (frag.type === CollectibleType.EnergyCore ? 250 : 150);
                this.noticeTimer = 2.2;
                this.spawnCollectionBurst(frag.x, frag.y, frag.type);
            }
        }
    }
}
