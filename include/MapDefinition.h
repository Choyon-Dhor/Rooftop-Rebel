#ifndef MAP_DEFINITION_H
#define MAP_DEFINITION_H

#include "Player.h"
#include <cmath>
#include <string>
#include <vector>

namespace Rooftop {

enum class MapId {
    NeonDistrict = 0,
    IndustrialWasteland = 1,
    NexusSpire = 2
};

enum class MapTheme {
    NeonDistrict = 0,
    IndustrialWasteland = 1,
    NexusSpire = 2
};

enum class HazardKind {
    StaticElectric = 0,
    SteamVent = 1,
    TimedLaser = 2,
    SteamBoost = 3
};

enum class CollectibleType {
    DataShard = 0,
    EnergyCore = 1,
    AccessKey = 2
};

enum class CollapsingState {
    Solid = 0,
    Shaking = 1,
    Collapsed = 2
};

// Represents a static rooftop platform with horizontal span [x, x + width] and walkable surface height y
struct Platform {
    float x;
    float y;
    float width;
    float height;

    float left()  const { return x; }
    float right() const { return x + width; }
    float topY()  const { return y; }
};

// Represents an oscillating crane / lift / cargo platform that moves between two world endpoints
struct MovingPlatform {
    float startX = 0.0f;
    float startY = 0.0f;
    float endX = 0.0f;
    float endY = 0.0f;
    float width = 120.0f;
    float height = 18.0f;
    float cyclePeriod = 4.0f;
    float initialPhase = 0.0f;

    float x = 0.0f;
    float y = 0.0f;
    float deltaX = 0.0f;
    float deltaY = 0.0f;
    float timeAcc = 0.0f;

    float left()  const { return x; }
    float right() const { return x + width; }
    float topY()  const { return y; }

    void reset() {
        deltaX = 0.0f;
        deltaY = 0.0f;
        timeAcc = (cyclePeriod > 0.0f) ? initialPhase * cyclePeriod : 0.0f;
        evaluateAt(timeAcc);
    }

    void update(float dt) {
        float prevX = x;
        float prevY = y;
        timeAcc += dt;
        if (cyclePeriod > 0.001f) {
            timeAcc = std::fmod(timeAcc, cyclePeriod);
            if (timeAcc < 0.0f) timeAcc += cyclePeriod;
        }
        evaluateAt(timeAcc);
        deltaX = x - prevX;
        deltaY = y - prevY;
    }

private:
    void evaluateAt(float t) {
        if (cyclePeriod <= 0.001f) {
            x = startX;
            y = startY;
            return;
        }
        float omega = 6.2831853f * (t / cyclePeriod);
        float u = 0.5f * (1.0f - std::cos(omega));
        x = startX + (endX - startX) * u;
        y = startY + (endY - startY) * u;
    }
};

// Represents a fragile catwalk/plate that shakes briefly on player landing, drops out, and later resets
struct CollapsingPlatform {
    float x = 0.0f;
    float y = 0.0f;
    float width = 100.0f;
    float height = 16.0f;
    float collapseDelay = 0.55f;
    float respawnDelay  = 2.60f;
    CollapsingState state = CollapsingState::Solid;
    float stateTimer = 0.0f;

    float left()  const { return x; }
    float right() const { return x + width; }
    float topY()  const { return y; }
    bool isSolid() const { return state != CollapsingState::Collapsed; }

    void reset() {
        state = CollapsingState::Solid;
        stateTimer = 0.0f;
    }

    void trigger() {
        if (state == CollapsingState::Solid) {
            state = CollapsingState::Shaking;
            stateTimer = 0.0f;
        }
    }

    void update(float dt) {
        if (state == CollapsingState::Shaking) {
            stateTimer += dt;
            if (stateTimer >= collapseDelay) {
                state = CollapsingState::Collapsed;
                stateTimer = 0.0f;
            }
        } else if (state == CollapsingState::Collapsed) {
            stateTimer += dt;
            if (stateTimer >= respawnDelay) {
                state = CollapsingState::Solid;
                stateTimer = 0.0f;
            }
        }
    }
};

enum class ObstacleType {
    LowObstacle,
    StaticBarrier,
    SlideBarrier
};

struct Obstacle {
    AABB bounds;
    ObstacleType type;
};

struct Hazard {
    AABB bounds{ 0.0f, 0.0f, 0.0f, 0.0f };
    HazardKind kind = HazardKind::StaticElectric;
    float cyclePeriod = 0.0f;
    float activeOffset = 0.0f;
    float warningDuration = 0.45f;
    float activeDuration = 1.20f;
    float initialPhase = 0.0f;
    float phaseTimer = 0.0f;
    float boostVelocity = 760.0f;

    void reset() {
        phaseTimer = initialPhase;
    }

    void update(float dt) {
        if (kind == HazardKind::StaticElectric || cyclePeriod <= 0.001f) {
            return;
        }
        phaseTimer = std::fmod(phaseTimer + dt, cyclePeriod);
        if (phaseTimer < 0.0f) {
            phaseTimer += cyclePeriod;
        }
    }

    float localCycleTime() const {
        if (cyclePeriod <= 0.001f) {
            return 0.0f;
        }
        float t = std::fmod(phaseTimer - activeOffset, cyclePeriod);
        if (t < 0.0f) {
            t += cyclePeriod;
        }
        return t;
    }

    bool isWarningNow() const {
        if (kind == HazardKind::StaticElectric || cyclePeriod <= 0.001f) {
            return false;
        }
        return localCycleTime() < warningDuration;
    }

    bool isActivePhaseNow() const {
        if (kind == HazardKind::StaticElectric || cyclePeriod <= 0.001f) {
            return true;
        }
        float t = localCycleTime();
        return t >= warningDuration && t < (warningDuration + activeDuration);
    }

    bool isHazardousNow() const {
        if (kind == HazardKind::SteamBoost) {
            return false;
        }
        return isActivePhaseNow();
    }

    bool isBoostActiveNow() const {
        return (kind == HazardKind::SteamBoost) && isActivePhaseNow();
    }
};

struct WallJumpSurface {
    AABB bounds;
};

struct Checkpoint {
    AABB bounds;
    float respawnX;
    float respawnY;
    bool activated;
};

struct FinishPoint {
    AABB bounds;
};

struct CameraConfig {
    bool  followVertical   = false;
    float followThresholdX = 380.0f;
    float followSpeedX     = 12.0f;
    float followAnchorY    = 230.0f;
    float followSpeedY     = 8.0f;
    float minY             = 0.0f;
    float maxY             = 0.0f;
};

struct DroneConfig {
    bool  enabled             = true;
    float followDistClose     = 185.0f;
    float followDistDefault   = 245.0f;
    float followDistFar       = 295.0f;
    float hoverOffsetY        = 50.0f;
    float minAltitudeY        = 125.0f;
    float maxAltitudeY        = 445.0f;
    float lockOnDuration      = 1.25f;
    float lockOnFreezeWindow  = 0.25f;
    float attackDuration      = 0.32f;
    float recoveryDuration    = 0.85f;
    float cooldownMin         = 2.10f;
    float cooldownMax         = 2.85f;
    float projectileSpeed     = 520.0f;
    float maxChaseSpeedX      = 275.0f;
};

struct DataFragmentConfig {
    float x      = 0.0f;
    float y      = 0.0f;
    float radius = 22.0f;
    CollectibleType type = CollectibleType::DataShard;
};

struct MapDefinition {
    MapId id = MapId::NeonDistrict;
    MapTheme theme = MapTheme::NeonDistrict;
    std::string title;
    std::string sectorSubtitle;
    std::string description;
    std::string difficultyLabel;
    std::string estimatedTimeLabel;
    std::string bestTimeFile;

    float minX = 0.0f;
    float maxX = 3200.0f;
    float fallLimitY = -80.0f;
    float startX = Player::DEFAULT_SPAWN_X;
    float startY = Player::DEFAULT_SPAWN_Y;
    int   defaultLives = 3;

    std::vector<Platform> platforms;
    std::vector<MovingPlatform> movingPlatforms;
    std::vector<CollapsingPlatform> collapsingPlatforms;
    std::vector<Obstacle> obstacles;
    std::vector<Hazard> hazards;
    std::vector<WallJumpSurface> wallJumpSurfaces;
    std::vector<Checkpoint> checkpoints;
    FinishPoint finishPoint{ AABB{ 3040.0f, 245.0f, 44.0f, 90.0f } };

    CameraConfig camera;
    DroneConfig drone;
    DataFragmentConfig fragments[3];
    std::vector<DataFragmentConfig> collectibles;
};

static constexpr int TOTAL_PLAYABLE_MAPS = 3;

} // namespace Rooftop

#endif // MAP_DEFINITION_H
