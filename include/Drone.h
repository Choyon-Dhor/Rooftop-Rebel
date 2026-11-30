#ifndef DRONE_H
#define DRONE_H

#include "Player.h"
#include "Level.h"

namespace Rooftop {

enum class DroneState {
    Following,
    LockOn,
    Attack,
    Recovery
};

struct DroneProjectile {
    float x;
    float y;
    float vx;
    float vy;
    float halfWidth;
    float halfHeight;
    float life;
    float maxLife;
    bool active;

    DroneProjectile()
        : x(0.0f),
          y(0.0f),
          vx(0.0f),
          vy(0.0f),
          halfWidth(12.0f),
          halfHeight(4.5f),
          life(0.0f),
          maxLife(1.6f),
          active(false) {}

    AABB getBounds() const {
        return AABB{ x - halfWidth, y - halfHeight, halfWidth * 2.0f, halfHeight * 2.0f };
    }
};

struct DroneParticle {
    float x;
    float y;
    float vx;
    float vy;
    float size;
    float life;
    float maxLife;
    bool isImpactSpark;
    bool active;

    DroneParticle()
        : x(0.0f),
          y(0.0f),
          vx(0.0f),
          vy(0.0f),
          size(2.5f),
          life(0.0f),
          maxLife(0.3f),
          isImpactSpark(false),
          active(false) {}
};

class SecurityDrone {
public:
    // Pursuit, rubber-band & timing tuning constants
    static constexpr float FOLLOW_DIST_CLOSE       = 185.0f;
    static constexpr float FOLLOW_DIST_DEFAULT     = 245.0f;
    static constexpr float FOLLOW_DIST_FAR         = 295.0f;
    static constexpr float HOVER_OFFSET_Y          = 50.0f;
    static constexpr float MIN_ALTITUDE_Y          = 125.0f;
    static constexpr float MAX_ALTITUDE_Y          = 445.0f;

    static constexpr float LOCKON_DURATION         = 1.25f;
    static constexpr float LOCKON_FREEZE_WINDOW    = 0.25f;
    static constexpr float ATTACK_DURATION         = 0.32f;
    static constexpr float RECOVERY_DURATION       = 0.85f;
    static constexpr float TARGET_COOLDOWN_MIN     = 2.10f;
    static constexpr float TARGET_COOLDOWN_MAX     = 2.85f;
    static constexpr float PROJECTILE_SPEED        = 520.0f;
    static constexpr int   MAX_DRONE_PARTICLES     = 40;

    SecurityDrone();

    void configure(const DroneConfig& config);
    const DroneConfig& getConfig() const { return m_config; }
    bool isEnabled() const { return m_config.enabled; }

    void resetBehindPlayer(const Player& player);
    void disruptByAccessKey();
    void update(Player& player, Level& level, float deltaTime);

    // AI & state queries
    DroneState getState() const { return m_state; }
    const char* getStateLabel() const;

    float getX() const { return m_x; }
    float getY() const { return m_y; }
    float getVx() const { return m_vx; }
    float getVy() const { return m_vy; }
    float getTiltDeg() const { return m_tiltDeg; }
    float getPropellerAngleDeg() const { return m_propellerAngleDeg; }
    float getSearchlightAngleDeg() const { return m_searchlightAngleDeg; }
    float getHoverTime() const { return m_hoverTime; }

    // Targeting & combat state queries
    float getAimX() const { return m_aimX; }
    float getAimY() const { return m_aimY; }
    float getLockOnProgress() const;
    bool isAimLocked() const;
    float getStateTimer() const { return m_stateTimer; }
    float getCooldownTimer() const { return m_cooldownTimer; }

    // HUD & proximity metrics
    float getDistanceToPlayer(const Player& player) const;
    float getThreatNormalized(const Player& player) const;

    const DroneProjectile& getProjectile() const { return m_projectile; }
    const DroneParticle* getParticles() const { return m_particles; }

    // Test & debug inspection helpers (strictly bounded)
    void setPositionForTest(float x, float y) { m_x = x; m_y = y; }

private:
    float nextRand01();
    void updateFollowingMotion(const Player& player, float dt);
    void fireEnergyPulse();
    void updateProjectile(Player& player, Level& level, float dt);
    void updateParticles(float dt);
    void emitExhaustEmber();
    void spawnImpactSparks(float x, float y, float normalDirX, int count);

    DroneState m_state;
    float m_x;
    float m_y;
    float m_vx;
    float m_vy;
    float m_tiltDeg;
    float m_propellerAngleDeg;
    float m_searchlightAngleDeg;
    float m_hoverTime;

    float m_stateTimer;
    float m_cooldownTimer;
    float m_aimX;
    float m_aimY;

    float m_exhaustTimer;
    float m_prevPlayerX;
    float m_prevPlayerY;
    float m_prevRespawnNotice;
    bool m_trackingPlayerInitialized;
    unsigned int m_rngSeed;

    DroneProjectile m_projectile;
    DroneParticle m_particles[MAX_DRONE_PARTICLES];
    int m_particleHead;
    DroneConfig m_config;
};

} // namespace Rooftop

#include "../src/Drone.cpp"

#endif // DRONE_H
