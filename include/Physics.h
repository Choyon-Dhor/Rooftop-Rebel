#ifndef PHYSICS_H
#define PHYSICS_H

#include "Player.h"
#include "Level.h"
#include <vector>

namespace Rooftop {

class Physics {
public:
    // Physics constants (upward-positive world coordinate system)
    static constexpr float GRAVITY           = 1600.0f;
    static constexpr float JUMP_VELOCITY     = 635.0f;
    static constexpr float MAX_RUN_SPEED     = 215.0f;
    static constexpr float GROUND_ACCEL      = 1600.0f;
    static constexpr float AIR_ACCEL         = 1350.0f;
    static constexpr float GROUND_FRICTION   = 1800.0f;
    static constexpr float SLIDE_FRICTION    = 600.0f;
    static constexpr float AIR_FRICTION      = 300.0f;
    static constexpr float MAX_FALL_SPEED    = 900.0f;
    static constexpr float JUMP_BUFFER_TIME  = 0.10f;

    // Wall-jump constants for designated wall-jump surfaces
    static constexpr float WALL_SLIDE_SPEED     = 140.0f;
    static constexpr float WALL_JUMP_VELOCITY   = 635.0f;
    static constexpr float WALL_JUMP_SPEED_X    = 215.0f;
    static constexpr float WALL_JUMP_LOCK_TIME  = 0.14f;
    static constexpr float WALL_CONTACT_MARGIN  = 2.5f;

    // Frame-time safety & consistency constants
    static constexpr float MAX_DELTA_TIME   = 0.05f;          // Safe max frame delta (50 ms)
    static constexpr float MAX_SUBSTEP_DT   = 1.0f / 120.0f;  // Max internal physics sub-step
    static constexpr float LANDING_EPSILON  = 0.01f;

    // Default world bounds (Milestone 2 compatibility)
    static constexpr float WORLD_MIN_X      = 0.0f;
    static constexpr float WORLD_MAX_X      = 1000.0f;
    static constexpr float ABYSS_RESET_Y    = -80.0f;

    // Reusable AABB / rectangle collision helpers
    static bool intersectsAABB(const AABB& a, const AABB& b);
    static bool overlapsHorizontally(float leftA, float rightA, float leftB, float rightB);
    static bool computeAABBOverlap(const AABB& a, const AABB& b, float& outOverlapX, float& outOverlapY);

    // Check if the player has vertical clearance to restore standing height without intersecting a low ceiling
    static bool canStandUp(const Player& player, const Level& level);

    // Retrieve default platform definitions
    static const std::vector<Platform>& getDefaultPlatforms();

    // Milestone 3 & 4: Full Level-aware physics, parkour, & collision update
    static void update(Player& player,
                       InputState& input,
                       Level& level,
                       float deltaTime);

    // Milestone 2 compatibility: platform-list physics update
    static void update(Player& player,
                       InputState& input,
                       const std::vector<Platform>& platforms,
                       float deltaTime);

    // Swept platform-top landing check & resolution while descending
    static bool resolvePlatformLanding(Player& player,
                                       float prevFeetY,
                                       float newFeetY,
                                       const std::vector<Platform>& platforms,
                                       const std::vector<Obstacle>* obstacles = nullptr,
                                       const std::vector<WallJumpSurface>* wallSurfaces = nullptr,
                                       const std::vector<MovingPlatform>* movingPlatforms = nullptr,
                                       std::vector<CollapsingPlatform>* collapsingPlatforms = nullptr);

private:
    static void stepLevelPhysics(Player& player,
                                 const InputState& input,
                                 Level& level,
                                 float dt);

    static void stepPhysics(Player& player,
                            const InputState& input,
                            const std::vector<Platform>& platforms,
                            float dt);

    static void updateSlidingState(Player& player,
                                   const InputState& input,
                                   const Level& level,
                                   float dt);

    static void resolveHorizontalSolidCollisions(Player& player,
                                                 const std::vector<Obstacle>& obstacles,
                                                 const std::vector<WallJumpSurface>& wallSurfaces);

    static void resolveCeilingCollisions(Player& player,
                                         float prevTopY,
                                         const std::vector<Obstacle>& obstacles,
                                         const std::vector<WallJumpSurface>& wallSurfaces);

    static void updateWallSurfaceContact(Player& player,
                                         const std::vector<WallJumpSurface>& wallSurfaces);
};

} // namespace Rooftop

#include "../src/Physics.cpp"

#endif // PHYSICS_H
