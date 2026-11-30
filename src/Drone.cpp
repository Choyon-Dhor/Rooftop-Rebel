#ifndef DRONE_CPP_INCLUDED
#define DRONE_CPP_INCLUDED

#include "Drone.h"
#include "Physics.h"
#include <algorithm>
#include <cmath>

namespace Rooftop {

namespace {
    float clampDroneF(float v, float lo, float hi) {
        return std::max(lo, std::min(hi, v));
    }
}

inline SecurityDrone::SecurityDrone()
    : m_state(DroneState::Recovery),
      m_x(Player::DEFAULT_SPAWN_X - FOLLOW_DIST_DEFAULT),
      m_y(clampDroneF(Player::DEFAULT_SPAWN_Y + HOVER_OFFSET_Y, MIN_ALTITUDE_Y, MAX_ALTITUDE_Y)),
      m_vx(0.0f),
      m_vy(0.0f),
      m_tiltDeg(0.0f),
      m_propellerAngleDeg(0.0f),
      m_searchlightAngleDeg(0.0f),
      m_hoverTime(0.0f),
      m_stateTimer(RECOVERY_DURATION),
      m_cooldownTimer(TARGET_COOLDOWN_MAX),
      m_aimX(Player::DEFAULT_SPAWN_X),
      m_aimY(Player::DEFAULT_SPAWN_Y + 33.0f),
      m_exhaustTimer(0.0f),
      m_prevPlayerX(Player::DEFAULT_SPAWN_X),
      m_prevPlayerY(Player::DEFAULT_SPAWN_Y),
      m_prevRespawnNotice(0.0f),
      m_trackingPlayerInitialized(false),
      m_rngSeed(9001u),
      m_particleHead(0),
      m_config() {
}

inline void SecurityDrone::configure(const DroneConfig& config) {
    m_config = config;
}

inline float SecurityDrone::nextRand01() {
    m_rngSeed = m_rngSeed * 1664525u + 1013904223u;
    return static_cast<float>((m_rngSeed >> 8) & 0xFFFFu) / 65535.0f;
}

inline void SecurityDrone::resetBehindPlayer(const Player& player) {
    m_state               = DroneState::Recovery;
    m_x                   = player.getX() - m_config.followDistDefault;
    m_y                   = clampDroneF(player.getY() + m_config.hoverOffsetY,
                                        m_config.minAltitudeY, m_config.maxAltitudeY);
    m_vx                  = 0.0f;
    m_vy                  = 0.0f;
    m_tiltDeg             = 0.0f;
    m_stateTimer          = m_config.recoveryDuration;
    m_cooldownTimer       = m_config.cooldownMax;
    m_aimX                = player.getX();
    m_aimY                = player.getY() + 33.0f;
    m_exhaustTimer        = 0.0f;
    m_projectile.active   = false;
    m_prevPlayerX         = player.getX();
    m_prevPlayerY         = player.getY();
    m_trackingPlayerInitialized = true;

    for (int i = 0; i < MAX_DRONE_PARTICLES; ++i) {
        m_particles[i].active = false;
        m_particles[i].life   = 0.0f;
    }
    m_particleHead = 0;
}

inline const char* SecurityDrone::getStateLabel() const {
    switch (m_state) {
        case DroneState::Following: return "TRACKING";
        case DroneState::LockOn:    return "LOCKING";
        case DroneState::Attack:    return "ATTACKING";
        case DroneState::Recovery:  return "TRACKING";
    }
    return "TRACKING";
}

inline float SecurityDrone::getLockOnProgress() const {
    if (m_state != DroneState::LockOn) {
        return 0.0f;
    }
    const float denom = std::max(0.05f, m_config.lockOnDuration);
    return clampDroneF(1.0f - (m_stateTimer / denom), 0.0f, 1.0f);
}

inline bool SecurityDrone::isAimLocked() const {
    return (m_state == DroneState::LockOn) && (m_stateTimer <= m_config.lockOnFreezeWindow);
}

inline float SecurityDrone::getDistanceToPlayer(const Player& player) const {
    const float dx = player.getX() - m_x;
    const float dy = (player.getY() + 25.0f) - m_y;
    return std::sqrt(dx * dx + dy * dy);
}

inline float SecurityDrone::getThreatNormalized(const Player& player) const {
    if (m_state == DroneState::Attack) {
        return 1.0f;
    }
    const float dx = std::fabs(player.getX() - m_x);
    float proximity = clampDroneF((340.0f - dx) / (340.0f - 170.0f), 0.0f, 1.0f);
    if (m_state == DroneState::LockOn) {
        proximity = std::max(proximity, 0.55f + 0.45f * getLockOnProgress());
    }
    return proximity;
}

inline void SecurityDrone::emitExhaustEmber() {
    DroneParticle& p = m_particles[m_particleHead];
    m_particleHead = (m_particleHead + 1) % MAX_DRONE_PARTICLES;

    const float side = (m_particleHead % 2 == 0) ? -17.0f : 17.0f;
    p.active        = true;
    p.isImpactSpark = false;
    p.x             = m_x + side + (nextRand01() - 0.5f) * 4.0f;
    p.y             = m_y - 2.0f;
    p.vx            = m_vx * 0.2f + (nextRand01() - 0.5f) * 24.0f - 22.0f;
    p.vy            = -35.0f - nextRand01() * 35.0f;
    p.size          = 2.0f + nextRand01() * 1.8f;
    p.maxLife       = 0.16f + nextRand01() * 0.14f;
    p.life          = p.maxLife;
}

inline void SecurityDrone::spawnImpactSparks(float x, float y, float normalDirX, int count) {
    for (int i = 0; i < count; ++i) {
        DroneParticle& p = m_particles[m_particleHead];
        m_particleHead = (m_particleHead + 1) % MAX_DRONE_PARTICLES;

        p.active        = true;
        p.isImpactSpark = true;
        p.x             = x + (nextRand01() - 0.5f) * 6.0f;
        p.y             = y + (nextRand01() - 0.5f) * 6.0f;
        p.vx            = normalDirX * (55.0f + nextRand01() * 135.0f) + (nextRand01() - 0.5f) * 60.0f;
        p.vy            = (nextRand01() - 0.35f) * 165.0f;
        p.size          = 2.4f + nextRand01() * 2.4f;
        p.maxLife       = 0.22f + nextRand01() * 0.18f;
        p.life          = p.maxLife;
    }
}

inline void SecurityDrone::updateFollowingMotion(const Player& player, float dt) {
    // Simple rubber-band pursuit distance in [FOLLOW_DIST_CLOSE, FOLLOW_DIST_FAR]:
    // Slow/hesitating runners let the drone close to ~185u; full-speed sprinters stretch it to ~295u.
    const float absVx     = std::fabs(player.getVx());
    const float speedNorm = clampDroneF(absVx / Physics::MAX_RUN_SPEED, 0.0f, 1.0f);
    float desiredDist     = m_config.followDistClose + (m_config.followDistFar - m_config.followDistClose) * speedNorm;
    if (m_state == DroneState::LockOn) {
        desiredDist = std::min(desiredDist, m_config.followDistDefault - 10.0f);
    }

    const float targetX = player.getX() - desiredDist;
    const float hoverY  = std::sin(m_hoverTime * 2.9f) * 7.5f + std::cos(m_hoverTime * 5.1f) * 2.5f;
    const float targetY = clampDroneF(player.getY() + m_config.hoverOffsetY + hoverY,
                                      m_config.minAltitudeY, m_config.maxAltitudeY);

    const float dx = targetX - m_x;
    const float dy = targetY - m_y;

    // Clamped chase speed guarantees smooth pursuit without teleportation
    const float maxCatchupVx = (m_state == DroneState::Recovery)
                                   ? (m_config.maxChaseSpeedX - 10.0f)
                                   : (m_config.maxChaseSpeedX + 40.0f);
    const float desiredVx    = clampDroneF(dx * 3.1f, -260.0f, maxCatchupVx);
    const float desiredVy    = clampDroneF(dy * 4.2f, -240.0f, 240.0f);

    const float velAlpha = 1.0f - std::exp(-7.5f * dt);
    m_vx += (desiredVx - m_vx) * velAlpha;
    m_vy += (desiredVy - m_vy) * velAlpha;

    m_x += m_vx * dt;
    m_y = clampDroneF(m_y + m_vy * dt, m_config.minAltitudeY, m_config.maxAltitudeY);

    // Keep chassis behind player's horizontal corridor without sudden snaps
    const float maxAllowedX = player.getX() - 155.0f;
    if (m_x > maxAllowedX) {
        m_x = maxAllowedX;
        if (m_vx > 0.0f) {
            m_vx = 0.0f;
        }
    }

    const float focusPitch = (m_state == DroneState::LockOn || m_state == DroneState::Attack) ? 5.0f : 0.0f;
    const float targetTilt = clampDroneF((m_vx - 110.0f) * 0.07f + focusPitch, -14.0f, 18.0f);
    m_tiltDeg += (targetTilt - m_tiltDeg) * (1.0f - std::exp(-10.0f * dt));
}

inline void SecurityDrone::fireEnergyPulse() {
    const float muzzleX = m_x + 15.0f;
    const float muzzleY = m_y - 6.0f;
    float dx = m_aimX - muzzleX;
    float dy = m_aimY - muzzleY;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) {
        dx = 1.0f;
        dy = 0.0f;
        len = 1.0f;
    }

    m_projectile.active     = true;
    m_projectile.x          = muzzleX;
    m_projectile.y          = muzzleY;
    m_projectile.vx         = (dx / len) * m_config.projectileSpeed;
    m_projectile.vy         = (dy / len) * m_config.projectileSpeed;
    m_projectile.halfWidth  = 11.0f;
    m_projectile.halfHeight = 4.5f;
    m_projectile.maxLife    = 1.65f;
    m_projectile.life       = m_projectile.maxLife;
}

inline void SecurityDrone::updateProjectile(Player& player, Level& level, float dt) {
    if (!m_projectile.active) {
        return;
    }

    m_projectile.life -= dt;
    if (m_projectile.life <= 0.0f) {
        m_projectile.active = false;
        return;
    }

    // Two sub-steps prevent high-speed pulse from tunneling past solid obstacles or the player hitbox
    const float subDt = dt * 0.5f;
    for (int step = 0; step < 2; ++step) {
        m_projectile.x += m_projectile.vx * subDt;
        m_projectile.y += m_projectile.vy * subDt;

        const AABB projBox = m_projectile.getBounds();

        // Check collision against existing player hitbox while respecting respawn protection
        if (player.getRespawnGuardTimer() <= 0.0f && Physics::intersectsAABB(projBox, player.getHitbox())) {
            const float hitX = m_projectile.x;
            const float hitY = m_projectile.y;
            m_projectile.active = false;

            const bool outOfLives = level.handlePlayerFailure(player, FailureReason::HitDroneAttack);
            resetBehindPlayer(player);
            if (!outOfLives) {
                spawnImpactSparks(hitX, hitY, -1.0f, 14);
            }
            return;
        }

        // Check collisions against static obstacles, barriers, and wall-jump structures
        const std::vector<Obstacle>& obstacles = level.getObstacles();
        for (size_t i = 0; i < obstacles.size(); ++i) {
            if (Physics::intersectsAABB(projBox, obstacles[i].bounds)) {
                spawnImpactSparks(m_projectile.x, m_projectile.y, -1.0f, 12);
                m_projectile.active = false;
                return;
            }
        }

        const std::vector<WallJumpSurface>& walls = level.getWallJumpSurfaces();
        for (size_t i = 0; i < walls.size(); ++i) {
            if (Physics::intersectsAABB(projBox, walls[i].bounds)) {
                spawnImpactSparks(m_projectile.x, m_projectile.y, -1.0f, 12);
                m_projectile.active = false;
                return;
            }
        }

        // Check collisions with rooftop deck surfaces
        const std::vector<Platform>& platforms = level.getPlatforms();
        for (size_t i = 0; i < platforms.size(); ++i) {
            const AABB deckBox{
                platforms[i].left(),
                platforms[i].topY() - 48.0f,
                platforms[i].width,
                48.0f
            };
            if (Physics::intersectsAABB(projBox, deckBox)) {
                spawnImpactSparks(m_projectile.x, m_projectile.y, -1.0f, 12);
                m_projectile.active = false;
                return;
            }
        }

        const std::vector<MovingPlatform>& moving = level.getMovingPlatforms();
        for (size_t i = 0; i < moving.size(); ++i) {
            const AABB moveBox{ moving[i].left(), moving[i].topY() - moving[i].height, moving[i].width, moving[i].height };
            if (Physics::intersectsAABB(projBox, moveBox)) {
                spawnImpactSparks(m_projectile.x, m_projectile.y, -1.0f, 10);
                m_projectile.active = false;
                return;
            }
        }

        const std::vector<CollapsingPlatform>& collapsing = level.getCollapsingPlatforms();
        for (size_t i = 0; i < collapsing.size(); ++i) {
            if (!collapsing[i].isSolid()) {
                continue;
            }
            const AABB colBox{ collapsing[i].left(), collapsing[i].topY() - collapsing[i].height, collapsing[i].width, collapsing[i].height };
            if (Physics::intersectsAABB(projBox, colBox)) {
                spawnImpactSparks(m_projectile.x, m_projectile.y, -1.0f, 10);
                m_projectile.active = false;
                return;
            }
        }
    }
}

inline void SecurityDrone::updateParticles(float dt) {
    for (int i = 0; i < MAX_DRONE_PARTICLES; ++i) {
        DroneParticle& p = m_particles[i];
        if (p.active) {
            p.x    += p.vx * dt;
            p.y    += p.vy * dt;
            p.vy   -= (p.isImpactSpark ? 360.0f : 90.0f) * dt;
            p.life -= dt;
            if (p.life <= 0.0f) {
                p.active = false;
            }
        }
    }
}

inline void SecurityDrone::disruptByAccessKey() {
    m_projectile.active = false;
    if (m_config.enabled) {
        m_state         = DroneState::Recovery;
        m_stateTimer    = 2.2f;
        m_cooldownTimer = std::max(m_cooldownTimer, 3.2f);
        spawnImpactSparks(m_x, m_y, -1.0f, 16);
    }
}

inline void SecurityDrone::update(Player& player, Level& level, float deltaTime) {
    if (!m_config.enabled || deltaTime <= 0.0f || level.isCompleted() || level.getLives() <= 0) {
        return;
    }

    float dt = deltaTime;
    if (dt > Physics::MAX_DELTA_TIME) {
        dt = Physics::MAX_DELTA_TIME;
    }

    // Automatically re-anchor safely behind the player after any pit, hazard, or menu respawn
    if (!m_trackingPlayerInitialized) {
        m_prevPlayerX         = player.getX();
        m_prevPlayerY         = player.getY();
        m_prevRespawnNotice   = level.getRespawnNoticeTimer();
        m_trackingPlayerInitialized = true;
    } else {
        const float playerJumpDist = std::fabs(player.getX() - m_prevPlayerX) +
                                     std::fabs(player.getY() - m_prevPlayerY);
        const bool externalRespawn = (playerJumpDist > 100.0f) ||
                                     (level.getRespawnNoticeTimer() > m_prevRespawnNotice + 0.4f);
        if (externalRespawn) {
            resetBehindPlayer(player);
        }
    }

    m_hoverTime += dt;
    const float propRate = (m_state == DroneState::Attack)
                               ? 1520.0f
                               : (m_state == DroneState::LockOn ? 1240.0f : 980.0f);
    m_propellerAngleDeg = std::fmod(m_propellerAngleDeg + dt * propRate, 360.0f);
    m_searchlightAngleDeg = std::sin(m_hoverTime * 2.1f) * 14.0f;

    // Emit subtle thruster exhaust embers
    m_exhaustTimer += dt;
    if (m_exhaustTimer >= 0.045f) {
        m_exhaustTimer = 0.0f;
        emitExhaustEmber();
    }

    // Maintain smooth pursuit behind player
    updateFollowingMotion(player, dt);

    // AI state transitions
    switch (m_state) {
        case DroneState::Following: {
            if (m_cooldownTimer > 0.0f) {
                m_cooldownTimer = std::max(0.0f, m_cooldownTimer - dt);
            }

            // Acquire target only when respawn protection & fresh-spawn grace period have elapsed
            const float distX = player.getX() - m_x;
            const float minEngageX = std::max(70.0f, m_config.followDistClose - 75.0f);
            const bool inRange = (distX >= minEngageX && distX <= 360.0f);
            const bool safeToTarget = (player.getRespawnGuardTimer() <= 0.0f) &&
                                      (level.getRespawnNoticeTimer() <= 0.7f) &&
                                      !m_projectile.active;

            if (m_cooldownTimer <= 0.0f && inRange && safeToTarget) {
                m_state      = DroneState::LockOn;
                m_stateTimer = m_config.lockOnDuration;
                m_aimX       = player.getX();
                // Aim at standing chest elevation so Slide (height 24) ducks under cleanly
                m_aimY       = player.getY() + 33.0f;
            }
            break;
        }

        case DroneState::LockOn: {
            m_stateTimer -= dt;
            // Track during initial telegraph window; freeze aim prior to firing so jump/slide evasion works cleanly
            if (m_stateTimer > m_config.lockOnFreezeWindow) {
                const float aimFollow = 1.0f - std::exp(-11.0f * dt);
                const float desiredAimX = player.getX() + player.getVx() * 0.12f;
                const float desiredAimY = player.getY() + 33.0f;
                m_aimX += (desiredAimX - m_aimX) * aimFollow;
                m_aimY += (desiredAimY - m_aimY) * aimFollow;
            }

            if (m_stateTimer <= 0.0f) {
                fireEnergyPulse();
                m_state      = DroneState::Attack;
                m_stateTimer = m_config.attackDuration;
            }
            break;
        }

        case DroneState::Attack: {
            m_stateTimer -= dt;
            if (m_stateTimer <= 0.0f) {
                m_state      = DroneState::Recovery;
                m_stateTimer = m_config.recoveryDuration;
            }
            break;
        }

        case DroneState::Recovery: {
            m_stateTimer -= dt;
            if (m_stateTimer <= 0.0f) {
                m_state         = DroneState::Following;
                m_cooldownTimer = m_config.cooldownMin + nextRand01() * (m_config.cooldownMax - m_config.cooldownMin);
            }
            break;
        }
    }

    updateProjectile(player, level, dt);
    updateParticles(dt);

    m_prevPlayerX       = player.getX();
    m_prevPlayerY       = player.getY();
    m_prevRespawnNotice = level.getRespawnNoticeTimer();
}

} // namespace Rooftop

#endif // DRONE_CPP_INCLUDED
