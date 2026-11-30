#ifndef PLAYER_RENDERER_H
#define PLAYER_RENDERER_H

#include "CityRenderer.h"
#include "Player.h"

namespace Rooftop {

enum class PlayerVisualMode {
    Idle,
    Run,
    FastRun,
    Jump,
    Fall,
    Slide,
    Landing,
    WallSlide,
    WallJump
};

struct CharacterPose {
    float pelvisX;
    float pelvisY;
    float torsoLeanDeg;
    float headPitchDeg;

    float frontThighDeg;
    float frontKneeDeg;
    float frontAnkleDeg;

    float backThighDeg;
    float backKneeDeg;
    float backAnkleDeg;

    float frontShoulderDeg;
    float frontElbowDeg;

    float backShoulderDeg;
    float backElbowDeg;

    float scaleX;
    float scaleY;

    CharacterPose()
        : pelvisX(0.0f),
          pelvisY(25.0f),
          torsoLeanDeg(4.0f),
          headPitchDeg(-2.0f),
          frontThighDeg(10.0f),
          frontKneeDeg(14.0f),
          frontAnkleDeg(2.0f),
          backThighDeg(-10.0f),
          backKneeDeg(12.0f),
          backAnkleDeg(0.0f),
          frontShoulderDeg(10.0f),
          frontElbowDeg(28.0f),
          backShoulderDeg(-12.0f),
          backElbowDeg(24.0f),
          scaleX(1.0f),
          scaleY(1.0f) {}
};

struct ScarfNode {
    float x;
    float y;
    float vx;
    float vy;

    ScarfNode() : x(0.0f), y(38.0f), vx(0.0f), vy(0.0f) {}
};

struct ImpactWave {
    float x;
    float y;
    float life;
    float maxLife;
    float maxRadius;
    float dirX;
    Color color;
    bool isWallKick;
    bool active;

    ImpactWave()
        : x(0.0f),
          y(0.0f),
          life(0.0f),
          maxLife(0.20f),
          maxRadius(28.0f),
          dirX(1.0f),
          color(0.05f, 0.96f, 1.0f, 1.0f),
          isWallKick(false),
          active(false) {}
};

struct PlayerVisualState {
    static constexpr int MAX_SCARF_NODES  = 6;
    static constexpr int MAX_IMPACT_WAVES = 8;

    CharacterPose currentPose;
    ScarfNode scarf[MAX_SCARF_NODES];
    ImpactWave impactWaves[MAX_IMPACT_WAVES];
    int impactWaveHead;

    PlayerVisualMode activeMode;
    float envAnimTime;
    float runCyclePhase;
    float landingTimer;
    float landingStrength;
    float wallJumpTimer;
    float jumpLaunchTimer;
    float fastFactor;
    float blendSpeed;

    bool initialized;
    bool poseInitialized;
    bool hasLiveUpdate;
    bool prevGrounded;
    float prevVx;
    float prevVy;
    WallContactSide prevWallSide;
    float prevWallLockTimer;
    const Player* lastPlayerPtr;

    PlayerVisualState()
        : impactWaveHead(0),
          activeMode(PlayerVisualMode::Idle),
          envAnimTime(0.0f),
          runCyclePhase(0.0f),
          landingTimer(0.0f),
          landingStrength(0.0f),
          wallJumpTimer(0.0f),
          jumpLaunchTimer(0.0f),
          fastFactor(0.0f),
          blendSpeed(16.0f),
          initialized(false),
          poseInitialized(false),
          hasLiveUpdate(false),
          prevGrounded(true),
          prevVx(0.0f),
          prevVy(0.0f),
          prevWallSide(WallContactSide::None),
          prevWallLockTimer(0.0f),
          lastPlayerPtr(nullptr) {}
};

struct PlayerFrameEvents {
    bool landedThisStep;
    bool jumpedThisStep;
    bool wallJumpedThisStep;
    float impactSeverity;
    float wallKickDirX;
    float wallContactX;

    PlayerFrameEvents()
        : landedThisStep(false),
          jumpedThisStep(false),
          wallJumpedThisStep(false),
          impactSeverity(0.0f),
          wallKickDirX(1.0f),
          wallContactX(0.0f) {}
};

class PlayerRenderer {
public:
    static PlayerVisualState& getState();
    static void reset();
    static PlayerFrameEvents update(const Player& player, float dt, GameState state);
    static void draw(const Player& player);
    static void drawGhostSilhouette(float x, float y, float z,
                                    float torsoLeanDeg, float dirSign,
                                    bool sliding, bool wallJumping,
                                    const Color& primaryColor,
                                    const Color& accentColor);
    static void drawImpactWaves();

private:
    static float degToRad(float deg);
    static float expSmoothingFactor(float rate, float dt);
    static float lerpFloat(float a, float b, float t);
    static CharacterPose lerpPose(const CharacterPose& a, const CharacterPose& b, float t);

    static PlayerVisualMode resolveVisualMode(const Player& player, const PlayerVisualState& s);
    static CharacterPose evaluateTargetPose(const Player& player,
                                            PlayerVisualMode mode,
                                            float runPhase,
                                            float animTime,
                                            float fastFactor,
                                            float landingTimer,
                                            float landingStrength,
                                            float wallJumpTimer,
                                            float jumpLaunchTimer);
    static void applyGroundPin(CharacterPose& pose, const Player& player, PlayerVisualMode mode);
    static void updateScarfSimulation(PlayerVisualState& s, const Player& player, const CharacterPose& pose, float dt);
    static void spawnImpactWave(float x, float y, float dirX, float maxRadius, float duration,
                                const Color& color, bool isWallKick);

    // 2.5D Polygon & Hierarchical Limb Drawers
    static void drawQuadLocal(float x1, float y1, float x2, float y2,
                              float x3, float y3, float x4, float y4,
                              float z, const Color& color);
    static void drawRectLocal(float x, float y, float w, float h, float z, const Color& color);
    static void drawArmChain(float shoulderX, float shoulderY, float z,
                             float shoulderDeg, float elbowDeg,
                             bool isFrontArm, float speedGlow);
    static void drawLegChain(float pelvisX, float pelvisY, float z,
                             float thighDeg, float kneeDeg, float ankleDeg,
                             bool isFrontLeg, bool drawThruster, float thrusterIntensity);
    static void drawTorsoAndArmor(float torsoLeanDeg, float zBase, float glowPulse, float fastFactor);
    static void drawCyberHelmet(float headPitchDeg, float zBase, float glowPulse);
    static void drawScarfRibbon(const ScarfNode nodes[PlayerVisualState::MAX_SCARF_NODES],
                                float zBase, float fastFactor, float glowPulse);
    static void computeAnalyticScarf(const Player& player, const CharacterPose& pose,
                                     float animTime, ScarfNode outNodes[PlayerVisualState::MAX_SCARF_NODES]);
};

} // namespace Rooftop

#include "../src/PlayerRenderer.cpp"

#endif // PLAYER_RENDERER_H
