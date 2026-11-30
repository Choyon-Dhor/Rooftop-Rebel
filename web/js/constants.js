// Exact 1:1 constants & enums matching Rooftop Rebels C++17 engine

export const VIRTUAL_WIDTH  = 1000;
export const VIRTUAL_HEIGHT = 600;

export const MapId = Object.freeze({
    NeonDistrict: 0,
    IndustrialWasteland: 1,
    NexusSpire: 2
});

export const MapTheme = Object.freeze({
    NeonDistrict: 0,
    IndustrialWasteland: 1,
    NexusSpire: 2
});

export const HazardKind = Object.freeze({
    StaticElectric: 0,
    SteamVent: 1,
    TimedLaser: 2,
    SteamBoost: 3
});

export const CollectibleType = Object.freeze({
    DataShard: 0,
    EnergyCore: 1,
    AccessKey: 2
});

export const CollapsingState = Object.freeze({
    Solid: 0,
    Shaking: 1,
    Collapsed: 2
});

export const ObstacleType = Object.freeze({
    LowObstacle: 0,
    StaticBarrier: 1,
    SlideBarrier: 2
});

export const GameState = Object.freeze({
    MainMenu: 0,
    MapSelect: 1,
    Playing: 2,
    Paused: 3,
    Victory: 4,
    GameOver: 5
});

export const FailureReason = Object.freeze({
    None: 0,
    FellOffLevel: 1,
    HitHazard: 2,
    HitDroneAttack: 3
});

export const FacingDirection = Object.freeze({
    Left: -1,
    Right: 1
});

export const AnimState = Object.freeze({
    Idle: 0,
    Run: 1,
    Jump: 2,
    Fall: 3,
    Slide: 4
});

export const WallContactSide = Object.freeze({
    None: 0,
    Left: 1,
    Right: 2
});

export const DroneState = Object.freeze({
    Following: 0,
    LockOn: 1,
    Attack: 2,
    Recovery: 3
});

export const PLAYER_CONST = Object.freeze({
    DEFAULT_SPAWN_X: 110.0,
    DEFAULT_SPAWN_Y: 210.0,
    DEFAULT_WIDTH: 20.0,
    STANDING_HEIGHT: 50.0,
    SLIDING_HEIGHT: 24.0,
    SLIDE_COOLDOWN_TIME: 0.06
});

export const PHYSICS_CONST = Object.freeze({
    GRAVITY: 1600.0,
    JUMP_VELOCITY: 635.0,
    MAX_RUN_SPEED: 215.0,
    GROUND_ACCEL: 1600.0,
    AIR_ACCEL: 1350.0,
    GROUND_FRICTION: 1800.0,
    SLIDE_FRICTION: 600.0,
    AIR_FRICTION: 300.0,
    MAX_FALL_SPEED: 900.0,
    JUMP_BUFFER_TIME: 0.10,
    WALL_SLIDE_SPEED: 140.0,
    WALL_JUMP_VELOCITY: 635.0,
    WALL_JUMP_SPEED_X: 215.0,
    WALL_JUMP_LOCK_TIME: 0.14,
    WALL_CONTACT_MARGIN: 2.5,
    MAX_DELTA_TIME: 0.05,
    MAX_SUBSTEP_DT: 1.0 / 120.0,
    LANDING_EPSILON: 0.01
});

export const LEVEL_CONST = Object.freeze({
    DEFAULT_LIVES: 3,
    RESPAWN_NOTICE_DURATION: 2.2
});

export const TOTAL_PLAYABLE_MAPS = 3;

export function makeAABB(x, y, width, height) {
    return {
        x, y, width, height,
        left()    { return this.x; },
        right()   { return this.x + this.width; },
        bottom()  { return this.y; },
        top()     { return this.y + this.height; },
        centerX() { return this.x + this.width * 0.5; },
        centerY() { return this.y + this.height * 0.5; }
    };
}

export function clamp(val, lo, hi) {
    return val < lo ? lo : (val > hi ? hi : val);
}

export function formatTime(timeSeconds) {
    let t = Number.isFinite(timeSeconds) && timeSeconds >= 0 ? timeSeconds : 0;
    const totalHundredths = Math.floor(t * 100.0 + 0.5);
    const minutes    = Math.floor(totalHundredths / 6000);
    const seconds    = Math.floor(totalHundredths / 100) % 60;
    const hundredths = totalHundredths % 100;
    return String(minutes).padStart(2, '0') + ':' +
           String(seconds).padStart(2, '0') + '.' +
           String(hundredths).padStart(2, '0');
}
