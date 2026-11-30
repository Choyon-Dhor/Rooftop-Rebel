#ifndef PLAYER_RENDERER_CPP_INCLUDED
#define PLAYER_RENDERER_CPP_INCLUDED

#include "PlayerRenderer.h"
#include <algorithm>
#include <cmath>

namespace Rooftop {

namespace {
    constexpr float PI_F          = 3.14159265f;
    constexpr float THIGH_LEN     = 10.5f;
    constexpr float SHIN_LEN      = 10.5f;
    constexpr float BOOT_SOLE_H   = 4.2f;
    constexpr float TORSO_LEN     = 14.2f;
    constexpr float SHOULDER_H    = 12.0f;
    constexpr float HEAD_H        = 10.2f;
    constexpr float UPPER_ARM_LEN = 7.2f;
    constexpr float FOREARM_LEN   = 7.0f;

    float clampF(float v, float lo, float hi) {
        return std::max(lo, std::min(hi, v));
    }
}

inline PlayerVisualState& PlayerRenderer::getState() {
    static PlayerVisualState s_state;
    return s_state;
}

inline float PlayerRenderer::degToRad(float deg) {
    return deg * (PI_F / 180.0f);
}

inline float PlayerRenderer::expSmoothingFactor(float rate, float dt) {
    if (dt <= 0.0f) {
        return 0.0f;
    }
    return 1.0f - std::exp(-rate * dt);
}

inline float PlayerRenderer::lerpFloat(float a, float b, float t) {
    return a + (b - a) * t;
}

inline CharacterPose PlayerRenderer::lerpPose(const CharacterPose& a, const CharacterPose& b, float t) {
    CharacterPose out;
    out.pelvisX          = lerpFloat(a.pelvisX, b.pelvisX, t);
    out.pelvisY          = lerpFloat(a.pelvisY, b.pelvisY, t);
    out.torsoLeanDeg     = lerpFloat(a.torsoLeanDeg, b.torsoLeanDeg, t);
    out.headPitchDeg     = lerpFloat(a.headPitchDeg, b.headPitchDeg, t);

    out.frontThighDeg    = lerpFloat(a.frontThighDeg, b.frontThighDeg, t);
    out.frontKneeDeg     = lerpFloat(a.frontKneeDeg, b.frontKneeDeg, t);
    out.frontAnkleDeg    = lerpFloat(a.frontAnkleDeg, b.frontAnkleDeg, t);

    out.backThighDeg     = lerpFloat(a.backThighDeg, b.backThighDeg, t);
    out.backKneeDeg      = lerpFloat(a.backKneeDeg, b.backKneeDeg, t);
    out.backAnkleDeg     = lerpFloat(a.backAnkleDeg, b.backAnkleDeg, t);

    out.frontShoulderDeg = lerpFloat(a.frontShoulderDeg, b.frontShoulderDeg, t);
    out.frontElbowDeg    = lerpFloat(a.frontElbowDeg, b.frontElbowDeg, t);

    out.backShoulderDeg  = lerpFloat(a.backShoulderDeg, b.backShoulderDeg, t);
    out.backElbowDeg     = lerpFloat(a.backElbowDeg, b.backElbowDeg, t);

    out.scaleX           = lerpFloat(a.scaleX, b.scaleX, t);
    out.scaleY           = lerpFloat(a.scaleY, b.scaleY, t);
    return out;
}

inline void PlayerRenderer::reset() {
    PlayerVisualState& s = getState();
    for (int i = 0; i < PlayerVisualState::MAX_IMPACT_WAVES; ++i) {
        s.impactWaves[i].active = false;
    }
    s.impactWaveHead    = 0;
    s.activeMode        = PlayerVisualMode::Idle;
    s.landingTimer      = 0.0f;
    s.landingStrength   = 0.0f;
    s.wallJumpTimer     = 0.0f;
    s.jumpLaunchTimer   = 0.0f;
    s.fastFactor        = 0.0f;
    s.runCyclePhase     = 0.0f;
    s.poseInitialized   = false;
    s.hasLiveUpdate     = false;
    s.prevGrounded      = true;
    s.prevVx            = 0.0f;
    s.prevVy            = 0.0f;
    s.prevWallSide      = WallContactSide::None;
    s.prevWallLockTimer = 0.0f;
    s.lastPlayerPtr     = nullptr;

    for (int i = 0; i < PlayerVisualState::MAX_SCARF_NODES; ++i) {
        s.scarf[i].x  = -static_cast<float>(i) * 4.2f;
        s.scarf[i].y  = 37.5f;
        s.scarf[i].vx = 0.0f;
        s.scarf[i].vy = 0.0f;
    }
}

inline void PlayerRenderer::spawnImpactWave(float x, float y, float dirX, float maxRadius, float duration,
                                            const Color& color, bool isWallKick) {
    PlayerVisualState& s = getState();
    ImpactWave& w = s.impactWaves[s.impactWaveHead];
    s.impactWaveHead = (s.impactWaveHead + 1) % PlayerVisualState::MAX_IMPACT_WAVES;

    w.x          = x;
    w.y          = y;
    w.dirX       = dirX;
    w.maxRadius  = maxRadius;
    w.maxLife    = duration;
    w.life       = duration;
    w.color      = color;
    w.isWallKick = isWallKick;
    w.active     = true;
}

inline PlayerVisualMode PlayerRenderer::resolveVisualMode(const Player& player, const PlayerVisualState& s) {
    if (player.isSliding()) {
        return PlayerVisualMode::Slide;
    }
    if (!player.isGrounded()) {
        if (s.wallJumpTimer > 0.0f || player.getWallJumpLockTimer() > 0.01f) {
            return PlayerVisualMode::WallJump;
        }
        if (player.isOnWallSurface() && player.getVy() < 120.0f) {
            return PlayerVisualMode::WallSlide;
        }
        return (player.getVy() >= 0.0f) ? PlayerVisualMode::Jump : PlayerVisualMode::Fall;
    }
    const float absVx = std::fabs(player.getVx());
    if (s.landingTimer > 0.03f && absVx < 145.0f) {
        return PlayerVisualMode::Landing;
    }
    if (absVx > 10.0f) {
        return (absVx >= 150.0f) ? PlayerVisualMode::FastRun : PlayerVisualMode::Run;
    }
    return PlayerVisualMode::Idle;
}

inline void PlayerRenderer::applyGroundPin(CharacterPose& pose, const Player& player, PlayerVisualMode mode) {
    // Only snap lowest foot to floor y=0 when grounded or transitioning cleanly near ground
    if (!player.isGrounded() || mode == PlayerVisualMode::Slide) {
        return;
    }

    auto computeFootBottomY = [&](float thighDeg, float kneeDeg) {
        const float thighRad = degToRad(thighDeg);
        const float shinRad  = degToRad(thighDeg - kneeDeg);
        const float dropY = THIGH_LEN * std::cos(thighRad) + SHIN_LEN * std::cos(shinRad);
        return pose.pelvisY - dropY - BOOT_SOLE_H;
    };

    const float frontBottom = computeFootBottomY(pose.frontThighDeg, pose.frontKneeDeg);
    const float backBottom  = computeFootBottomY(pose.backThighDeg, pose.backKneeDeg);
    const float lowestY     = std::min(frontBottom, backBottom);
    pose.pelvisY -= lowestY;
}

inline CharacterPose PlayerRenderer::evaluateTargetPose(const Player& player,
                                                        PlayerVisualMode mode,
                                                        float runPhase,
                                                        float animTime,
                                                        float fastFactor,
                                                        float landingTimer,
                                                        float landingStrength,
                                                        float wallJumpTimer,
                                                        float jumpLaunchTimer) {
    CharacterPose p;
    const float dirSign = (player.getFacing() == FacingDirection::Left) ? -1.0f : 1.0f;

    // Normalized landing crouch recovery envelope (peaks cleanly right after impact then springs back)
    float landBlend = 0.0f;
    if (landingTimer > 0.0f) {
        const float progress = clampF(landingTimer / 0.19f, 0.0f, 1.0f);
        landBlend = std::sin(progress * PI_F * 0.65f) * clampF(landingStrength, 0.35f, 1.0f);
    }

    switch (mode) {
        case PlayerVisualMode::Idle: {
            const float breath = std::sin(animTime * 3.4f);
            p.pelvisY          = 25.2f + breath * 0.55f;
            p.torsoLeanDeg     = 5.0f + breath * 1.4f;
            p.headPitchDeg     = 2.0f + breath * 0.8f;

            p.frontThighDeg    = 14.0f;
            p.frontKneeDeg     = 14.0f + breath * 2.5f;
            p.frontAnkleDeg    = 0.0f;

            p.backThighDeg     = -11.0f;
            p.backKneeDeg      = 12.0f + breath * 2.5f;
            p.backAnkleDeg     = 4.0f;

            p.frontShoulderDeg = 12.0f + breath * 2.0f;
            p.frontElbowDeg    = 34.0f + breath * 3.0f;
            p.backShoulderDeg  = -10.0f - breath * 2.0f;
            p.backElbowDeg     = 28.0f + breath * 2.0f;
            break;
        }

        case PlayerVisualMode::Landing: {
            // Deep athletic impact crouch & recovery
            p.pelvisY          = 25.0f - 5.8f * landBlend;
            p.torsoLeanDeg     = 8.0f + 18.0f * landBlend;
            p.headPitchDeg     = 4.0f + 4.0f * landBlend;

            p.frontThighDeg    = 18.0f + 26.0f * landBlend;
            p.frontKneeDeg     = 20.0f + 54.0f * landBlend;
            p.frontAnkleDeg    = -12.0f * landBlend;

            p.backThighDeg     = -14.0f - 16.0f * landBlend;
            p.backKneeDeg      = 18.0f + 50.0f * landBlend;
            p.backAnkleDeg     = 10.0f * landBlend;

            p.frontShoulderDeg = 15.0f + 24.0f * landBlend;
            p.frontElbowDeg    = 40.0f + 28.0f * landBlend;
            p.backShoulderDeg  = -15.0f - 32.0f * landBlend;
            p.backElbowDeg     = 35.0f + 24.0f * landBlend;

            p.scaleX           = 1.0f + 0.05f * landBlend;
            p.scaleY           = 1.0f - 0.07f * landBlend;
            break;
        }

        case PlayerVisualMode::Run:
        case PlayerVisualMode::FastRun: {
            const float absVx = std::fabs(player.getVx());
            const float spd   = clampF(absVx / 215.0f, 0.15f, 1.0f);
            const float boost = clampF(fastFactor, 0.0f, 1.0f);

            const float sF = std::sin(runPhase);
            const float cF = std::cos(runPhase);
            const float sB = -sF;
            const float cB = -cF;

            const float thighAmp = 28.0f + 16.0f * spd;
            p.pelvisY          = 24.8f - 2.6f * landBlend + std::fabs(cF) * 1.4f;
            p.torsoLeanDeg     = 10.0f + 14.0f * boost + 8.0f * landBlend;
            p.headPitchDeg     = 4.0f + 4.0f * boost;

            // Biomechanical alternating sprint cycle (knee flexes sharply during forward recovery whip)
            p.frontThighDeg    = 8.0f + thighAmp * sF;
            p.frontKneeDeg     = 16.0f + (56.0f + 18.0f * spd) * std::max(0.0f, cF)
                                 + 14.0f * std::max(0.0f, -sF) + 22.0f * landBlend;
            p.frontAnkleDeg    = -8.0f * sF;

            p.backThighDeg     = 8.0f + thighAmp * sB;
            p.backKneeDeg      = 16.0f + (56.0f + 18.0f * spd) * std::max(0.0f, cB)
                                 + 14.0f * std::max(0.0f, -sB) + 22.0f * landBlend;
            p.backAnkleDeg     = -8.0f * sB;

            // Counter-swinging sprinter arms
            const float armAmp = 28.0f + 20.0f * spd;
            p.frontShoulderDeg = 10.0f + armAmp * sB;
            p.frontElbowDeg    = 74.0f + 22.0f * spd + 18.0f * std::max(0.0f, sB);

            p.backShoulderDeg  = 10.0f + armAmp * sF;
            p.backElbowDeg     = 74.0f + 22.0f * spd + 18.0f * std::max(0.0f, sF);

            p.scaleY           = 1.0f - 0.04f * landBlend;
            break;
        }

        case PlayerVisualMode::Jump: {
            const float launch = clampF(jumpLaunchTimer / 0.14f, 0.0f, 1.0f);
            const float liftFactor = clampF(player.getVy() / 635.0f, 0.0f, 1.0f);

            p.pelvisY          = 25.8f;
            p.torsoLeanDeg     = 13.0f + 5.0f * liftFactor;
            p.headPitchDeg     = 3.0f;

            // Lead knee aggressively tucked; rear push-off leg extended diagonally back
            p.frontThighDeg    = 52.0f + 16.0f * liftFactor;
            p.frontKneeDeg     = 78.0f + 14.0f * liftFactor;
            p.frontAnkleDeg    = -10.0f;

            p.backThighDeg     = -24.0f - 10.0f * liftFactor;
            p.backKneeDeg      = 24.0f + 14.0f * (1.0f - liftFactor);
            p.backAnkleDeg     = -14.0f;

            // Arms positioned dynamically for airborne parkour balance
            p.frontShoulderDeg = 92.0f + 24.0f * liftFactor;
            p.frontElbowDeg    = 62.0f;

            p.backShoulderDeg  = -44.0f - 14.0f * liftFactor;
            p.backElbowDeg     = 42.0f;

            p.scaleX           = 1.0f - 0.05f * launch;
            p.scaleY           = 1.0f + 0.05f * launch;
            break;
        }

        case PlayerVisualMode::Fall: {
            const float fallFactor = clampF(-player.getVy() / 650.0f, 0.0f, 1.0f);
            const float flutter    = std::sin(animTime * 18.0f) * 3.0f * fallFactor;

            // Extended, open airborne drop-anticipation silhouette
            p.pelvisY          = 24.5f;
            p.torsoLeanDeg     = -5.0f + 4.0f * fallFactor;
            p.headPitchDeg     = 10.0f + 4.0f * fallFactor;

            p.frontThighDeg    = 28.0f + flutter;
            p.frontKneeDeg     = 26.0f - 6.0f * fallFactor;
            p.frontAnkleDeg    = -8.0f;

            p.backThighDeg     = -18.0f - flutter;
            p.backKneeDeg      = 28.0f - 8.0f * fallFactor;
            p.backAnkleDeg     = 6.0f;

            // Arms spread overhead for air stability
            p.frontShoulderDeg = 122.0f + 12.0f * fallFactor + flutter;
            p.frontElbowDeg    = 34.0f;

            p.backShoulderDeg  = -106.0f - 10.0f * fallFactor - flutter;
            p.backElbowDeg     = 36.0f;
            break;
        }

        case PlayerVisualMode::WallSlide: {
            // Determine whether the touched wall sits on local +X (in front) or -X (behind back)
            const float worldWallSide = (player.getWallContactSide() == WallContactSide::Right) ? 1.0f : -1.0f;
            const float localWallDir  = worldWallSide * dirSign;

            p.pelvisY          = 25.0f;
            p.torsoLeanDeg     = -14.0f * localWallDir;
            p.headPitchDeg     = -8.0f * localWallDir;

            // Front foot braced higher against wall face; other hanging lower
            p.frontThighDeg    = (localWallDir > 0.0f) ? 62.0f : -18.0f;
            p.frontKneeDeg     = (localWallDir > 0.0f) ? 84.0f : 32.0f;
            p.backThighDeg     = (localWallDir > 0.0f) ? 6.0f  : -58.0f;
            p.backKneeDeg      = (localWallDir > 0.0f) ? 34.0f : 78.0f;

            p.frontShoulderDeg = (localWallDir > 0.0f) ? 128.0f : -36.0f;
            p.frontElbowDeg    = 46.0f;
            p.backShoulderDeg  = (localWallDir > 0.0f) ? -38.0f : -124.0f;
            p.backElbowDeg     = (localWallDir > 0.0f) ? 52.0f : -46.0f;
            break;
        }

        case PlayerVisualMode::WallJump: {
            const float kickPhase = clampF(wallJumpTimer / 0.26f, 0.0f, 1.0f);

            // Body angled powerfully forward away from the kicked wall behind (-X in local facing space)
            p.pelvisY          = 25.5f;
            p.torsoLeanDeg     = 22.0f + 10.0f * kickPhase;
            p.headPitchDeg     = 4.0f;

            p.frontThighDeg    = 66.0f + 10.0f * kickPhase;
            p.frontKneeDeg     = 76.0f + 12.0f * kickPhase;
            p.frontAnkleDeg    = -10.0f;

            p.backThighDeg     = -44.0f - 12.0f * kickPhase;
            p.backKneeDeg      = 12.0f;
            p.backAnkleDeg     = -18.0f;

            p.frontShoulderDeg = 86.0f + 16.0f * kickPhase;
            p.frontElbowDeg    = 56.0f;
            p.backShoulderDeg  = -64.0f - 12.0f * kickPhase;
            p.backElbowDeg     = 28.0f;

            p.scaleX           = 1.0f - 0.04f * kickPhase;
            p.scaleY           = 1.0f + 0.05f * kickPhase;
            break;
        }

        case PlayerVisualMode::Slide: {
            // Low-profile baseball/parkour slide strictly within SLIDING_HEIGHT = 24px
            p.pelvisY          = 6.4f;
            p.torsoLeanDeg     = -56.0f;
            p.headPitchDeg     = -16.0f;

            // Front leg extended near floor; rear knee cocked compactly inside silhouette
            p.frontThighDeg    = 86.0f;
            p.frontKneeDeg     = 6.0f;
            p.frontAnkleDeg    = 12.0f;

            p.backThighDeg     = 112.0f;
            p.backKneeDeg      = 142.0f;
            p.backAnkleDeg     = 10.0f;

            p.frontShoulderDeg = 46.0f;
            p.frontElbowDeg    = 84.0f;
            p.backShoulderDeg  = -58.0f;
            p.backElbowDeg     = 16.0f;
            break;
        }
    }

    return p;
}

inline void PlayerRenderer::updateScarfSimulation(PlayerVisualState& s,
                                                  const Player& player,
                                                  const CharacterPose& pose,
                                                  float dt) {
    const float dirSign = (player.getFacing() == FacingDirection::Left) ? -1.0f : 1.0f;
    const float torsoRad = degToRad(pose.torsoLeanDeg);

    // Anchor node 0 directly behind collar bone
    const float anchorX = pose.pelvisX + 12.6f * std::sin(torsoRad) - 2.0f * std::cos(torsoRad);
    const float anchorY = pose.pelvisY + 12.6f * std::cos(torsoRad) * pose.scaleY;

    s.scarf[0].x = anchorX;
    s.scarf[0].y = anchorY;

    // Velocity relative to player's facing direction drives natural aerodynamic trail
    const float localVx = player.getVx() * dirSign;
    const float localVy = player.getVy();

    const float baseWindX = -localVx * 0.22f - (28.0f + s.fastFactor * 48.0f);
    const float baseWindY = -localVy * 0.14f + 5.0f;
    const float segLen    = 4.1f + s.fastFactor * 1.45f;
    const float waveFreq  = 6.5f + s.fastFactor * 14.0f + (player.isGrounded() ? 0.0f : 4.5f);
    const float waveAmp   = 0.32f + s.fastFactor * 0.22f;

    const float blend = (dt > 0.0f) ? expSmoothingFactor(15.0f, dt) : 1.0f;
    s.scarf[0].x = anchorX;
    s.scarf[0].y = anchorY;

    for (int i = 1; i < PlayerVisualState::MAX_SCARF_NODES; ++i) {
        const ScarfNode& prev = s.scarf[i - 1];
        ScarfNode& cur        = s.scarf[i];

        // Target aerodynamic airflow direction + traveling wave ripple per link
        const float fi = static_cast<float>(i);
        const float windMag = std::max(1.0f, std::sqrt(baseWindX * baseWindX + baseWindY * baseWindY));
        const float dirX = baseWindX / windMag;
        const float dirY = baseWindY / windMag + std::sin(s.envAnimTime * waveFreq - fi * 1.15f) * waveAmp;

        const float dMag = std::max(0.001f, std::sqrt(dirX * dirX + dirY * dirY));
        const float targetX = prev.x + (dirX / dMag) * segLen;
        const float targetY = std::max(1.2f, prev.y + (dirY / dMag) * segLen);

        // Smooth frame-rate-independent chase & rigid length normalization
        cur.x = lerpFloat(cur.x, targetX, blend);
        cur.y = lerpFloat(cur.y, targetY, blend);

        float rx = cur.x - prev.x;
        float ry = cur.y - prev.y;
        float rLen = std::sqrt(rx * rx + ry * ry);
        if (rLen < 0.001f) {
            rx = dirX / dMag;
            ry = dirY / dMag;
            rLen = 1.0f;
        }
        cur.x = prev.x + (rx / rLen) * segLen;
        cur.y = std::max(1.2f, prev.y + (ry / rLen) * segLen);
    }
}

inline void PlayerRenderer::computeAnalyticScarf(const Player& player,
                                                 const CharacterPose& pose,
                                                 float animTime,
                                                 ScarfNode outNodes[PlayerVisualState::MAX_SCARF_NODES]) {
    const float dirSign  = (player.getFacing() == FacingDirection::Left) ? -1.0f : 1.0f;
    const float torsoRad = degToRad(pose.torsoLeanDeg);
    const float anchorX  = pose.pelvisX + 12.6f * std::sin(torsoRad) - 2.0f * std::cos(torsoRad);
    const float anchorY  = pose.pelvisY + 12.6f * std::cos(torsoRad) * pose.scaleY;

    const float localVx  = player.getVx() * dirSign;
    const float localVy  = player.getVy();
    const float speedX   = clampF(std::fabs(localVx) / 215.0f, 0.0f, 1.0f);
    const float segLen   = 4.1f + speedX * 1.4f;

    outNodes[0].x = anchorX;
    outNodes[0].y = anchorY;
    for (int i = 1; i < PlayerVisualState::MAX_SCARF_NODES; ++i) {
        const float fi = static_cast<float>(i);
        const float wave = std::sin(animTime * (5.5f + speedX * 12.0f) - fi * 1.15f) * (1.2f + speedX * 1.8f);
        const float lift = clampF(-localVy * 0.015f, -3.0f, 3.0f) + wave;
        outNodes[i].x = outNodes[i - 1].x - segLen * (0.88f + 0.12f * speedX);
        outNodes[i].y = std::max(1.2f, outNodes[i - 1].y + lift * 0.45f);
    }
}

inline PlayerFrameEvents PlayerRenderer::update(const Player& player, float dt, GameState state) {
    PlayerVisualState& s = getState();
    PlayerFrameEvents events;

    if (!s.initialized) {
        reset();
        s.initialized   = true;
        s.prevGrounded  = player.isGrounded();
        s.prevVx        = player.getVx();
        s.prevVy        = player.getVy();
        s.prevWallSide  = player.getWallContactSide();
        s.prevWallLockTimer = player.getWallJumpLockTimer();
        s.lastPlayerPtr = &player;

        const PlayerVisualMode initMode = resolveVisualMode(player, s);
        s.activeMode = initMode;
        s.currentPose = evaluateTargetPose(player, initMode, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        applyGroundPin(s.currentPose, player, initMode);
        updateScarfSimulation(s, player, s.currentPose, 0.0f);
        s.poseInitialized = true;
        s.hasLiveUpdate   = true;
        return events;
    }

    s.lastPlayerPtr = &player;
    s.hasLiveUpdate = true;

    // Advance active impact shockwaves continuously outside pause
    if (state != GameState::Paused) {
        for (int i = 0; i < PlayerVisualState::MAX_IMPACT_WAVES; ++i) {
            ImpactWave& w = s.impactWaves[i];
            if (w.active) {
                w.life -= dt;
                if (w.life <= 0.0f) {
                    w.active = false;
                }
            }
        }
    }

    // Freeze pose & locomotion clocks while game is paused
    if (state == GameState::Paused) {
        return events;
    }

    s.envAnimTime += dt;

    if (state == GameState::Playing) {
        // Detect sharp landing impact
        if (!s.prevGrounded && player.isGrounded()) {
            const float severity = clampF((-s.prevVy - 80.0f) / 480.0f, 0.35f, 1.0f);
            s.landingTimer    = 0.19f;
            s.landingStrength = severity;
            events.landedThisStep = true;
            events.impactSeverity = severity;
            spawnImpactWave(player.getX(), player.getY() + 0.5f, 1.0f,
                            18.0f + 16.0f * severity, 0.21f,
                            Color(0.05f, 0.96f, 1.0f, 1.0f), false);
        }

        // Detect ground jump takeoff
        if (s.prevGrounded && !player.isGrounded() && player.getVy() > 240.0f) {
            s.jumpLaunchTimer = 0.14f;
            events.jumpedThisStep = true;
        }

        // Detect wall jump impulse
        const bool wallReleasedToJump = (s.prevWallSide != WallContactSide::None &&
                                         player.getWallContactSide() == WallContactSide::None &&
                                         player.getVy() > 300.0f);
        const bool wallLockTriggered  = (player.getWallJumpLockTimer() > s.prevWallLockTimer + 0.04f);
        if (wallReleasedToJump || wallLockTriggered) {
            s.wallJumpTimer = 0.28f;
            events.wallJumpedThisStep = true;
            float awayDir = (player.getFacing() == FacingDirection::Right) ? 1.0f : -1.0f;
            if (s.prevWallSide == WallContactSide::Left) {
                awayDir = 1.0f;
            } else if (s.prevWallSide == WallContactSide::Right) {
                awayDir = -1.0f;
            }
            events.wallKickDirX = awayDir;
            events.wallContactX = player.getX() - awayDir * (player.getWidth() * 0.5f);
            spawnImpactWave(events.wallContactX, player.getY() + 24.0f, awayDir,
                            26.0f, 0.24f, Color(0.18f, 1.0f, 0.62f, 1.0f), true);
        }
    }

    // Advance timed pose modifiers
    if (s.landingTimer > 0.0f)    s.landingTimer    = std::max(0.0f, s.landingTimer - dt);
    if (s.wallJumpTimer > 0.0f)   s.wallJumpTimer   = std::max(0.0f, s.wallJumpTimer - dt);
    if (s.jumpLaunchTimer > 0.0f) s.jumpLaunchTimer = std::max(0.0f, s.jumpLaunchTimer - dt);

    // Smooth fast-speed energy blend [0..1]
    const float absVx = std::fabs(player.getVx());
    const float targetFast = clampF((absVx - 135.0f) / 80.0f, 0.0f, 1.0f);
    s.fastFactor = lerpFloat(s.fastFactor, targetFast, expSmoothingFactor(12.0f, dt));

    // Advance running cycle phase smoothly at speed-proportional rate
    if (player.isGrounded() && !player.isSliding() && absVx > 10.0f) {
        const float spd = clampF(absVx / 215.0f, 0.0f, 1.0f);
        s.runCyclePhase += dt * (7.5f + spd * 11.0f);
        if (s.runCyclePhase > PI_F * 2.0f) {
            s.runCyclePhase -= PI_F * 2.0f;
        }
    }

    // Resolve target state & smooth transition blend rate
    const PlayerVisualMode targetMode = resolveVisualMode(player, s);
    float rate = 16.0f;
    if (targetMode == PlayerVisualMode::Slide || s.activeMode == PlayerVisualMode::Slide) {
        rate = 28.0f; // Crisp slide entry/exit within 24px tunnel clearance
    } else if (targetMode == PlayerVisualMode::WallJump || targetMode == PlayerVisualMode::Landing) {
        rate = 22.0f;
    } else if (targetMode == PlayerVisualMode::Idle && s.activeMode == PlayerVisualMode::Run) {
        rate = 12.0f;
    }
    s.activeMode = targetMode;

    CharacterPose targetPose = evaluateTargetPose(player, targetMode, s.runCyclePhase, s.envAnimTime,
                                                  s.fastFactor, s.landingTimer, s.landingStrength,
                                                  s.wallJumpTimer, s.jumpLaunchTimer);

    if (!s.poseInitialized) {
        s.currentPose     = targetPose;
        s.poseInitialized = true;
    } else {
        s.currentPose = lerpPose(s.currentPose, targetPose, expSmoothingFactor(rate, dt));
    }
    applyGroundPin(s.currentPose, player, targetMode);
    updateScarfSimulation(s, player, s.currentPose, dt);

    s.prevGrounded      = player.isGrounded();
    s.prevVx            = player.getVx();
    s.prevVy            = player.getVy();
    s.prevWallSide      = player.getWallContactSide();
    s.prevWallLockTimer = player.getWallJumpLockTimer();

    return events;
}

inline void PlayerRenderer::drawQuadLocal(float x1, float y1, float x2, float y2,
                                          float x3, float y3, float x4, float y4,
                                          float z, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
        glVertex3f(x1, y1, z);
        glVertex3f(x2, y2, z);
        glVertex3f(x3, y3, z);
        glVertex3f(x4, y4, z);
    glEnd();
}

inline void PlayerRenderer::drawRectLocal(float x, float y, float w, float h, float z, const Color& color) {
    drawQuadLocal(x, y, x + w, y, x + w, y + h, x, y + h, z, color);
}

inline void PlayerRenderer::drawArmChain(float shoulderX, float shoulderY, float z,
                                         float shoulderDeg, float elbowDeg,
                                         bool isFrontArm, float speedGlow) {
    const Color suitDark     = isFrontArm ? Color(0.16f, 0.20f, 0.30f, 1.0f) : Color(0.11f, 0.14f, 0.22f, 1.0f);
    const Color armorShell   = isFrontArm ? Color(0.90f, 0.94f, 0.99f, 1.0f) : Color(0.68f, 0.74f, 0.84f, 1.0f);
    const Color gloveDark    = isFrontArm ? Color(0.14f, 0.16f, 0.24f, 1.0f) : Color(0.10f, 0.12f, 0.18f, 1.0f);
    const Color trimColor    = isFrontArm
                                   ? Color(0.05f, 0.96f, 1.0f, 0.92f + 0.08f * speedGlow)
                                   : Color(1.00f, 0.18f, 0.68f, 0.82f);

    glPushMatrix();
    glTranslatef(shoulderX, shoulderY, z);
    glRotatef(shoulderDeg, 0.0f, 0.0f, 1.0f);

    // Sculpted shoulder pauldron & upper sleeve
    drawQuadLocal(-2.8f, 1.6f, 2.8f, 1.6f, 2.3f, -2.4f, -2.5f, -2.4f, 0.04f, armorShell);
    drawRectLocal(-2.2f, -0.4f, 4.4f, 1.2f, 0.07f, Color(1.00f, 0.20f, 0.68f, isFrontArm ? 0.90f : 0.65f));
    drawQuadLocal(-2.1f, -1.8f, 2.1f, -1.8f, 1.8f, -UPPER_ARM_LEN, -1.8f, -UPPER_ARM_LEN, 0.0f, suitDark);

    // Elbow pivot -> forearm bracer + fingerless tech glove
    glTranslatef(0.0f, -UPPER_ARM_LEN, 0.0f);
    glRotatef(elbowDeg, 0.0f, 0.0f, 1.0f);

    drawRectLocal(-2.1f, -1.4f, 4.2f, 2.6f, 0.03f, Color(0.24f, 0.29f, 0.40f, 1.0f)); // Elbow pad
    drawQuadLocal(-2.0f, -1.0f, 2.0f, -1.0f, 1.7f, -FOREARM_LEN + 1.5f, -1.7f, -FOREARM_LEN + 1.5f, 0.02f, armorShell);

    // Cyber wrist emitter cuff
    drawRectLocal(-2.0f, -FOREARM_LEN + 1.4f, 4.0f, 1.5f, 0.06f, trimColor);

    // Futuristic padded runner glove & knuckle strip
    drawQuadLocal(-1.8f, -FOREARM_LEN + 1.2f, 1.9f, -FOREARM_LEN + 1.2f,
                   2.2f, -FOREARM_LEN - 2.4f, -1.6f, -FOREARM_LEN - 2.4f, 0.04f, gloveDark);
    drawRectLocal(0.5f, -FOREARM_LEN - 1.5f, 1.5f, 1.2f, 0.07f, trimColor);

    glPopMatrix();
}

inline void PlayerRenderer::drawLegChain(float pelvisX, float pelvisY, float z,
                                         float thighDeg, float kneeDeg, float ankleDeg,
                                         bool isFrontLeg, bool drawThruster, float thrusterIntensity) {
    const Color pantsDark   = isFrontLeg ? Color(0.15f, 0.19f, 0.29f, 1.0f) : Color(0.10f, 0.13f, 0.20f, 1.0f);
    const Color armorPlate  = isFrontLeg ? Color(0.86f, 0.91f, 0.98f, 1.0f) : Color(0.62f, 0.68f, 0.78f, 1.0f);
    const Color bootBody    = isFrontLeg ? Color(0.20f, 0.24f, 0.34f, 1.0f) : Color(0.14f, 0.17f, 0.25f, 1.0f);
    const Color bootTrim    = Color(0.05f, 0.96f, 1.0f, isFrontLeg ? 0.98f : 0.72f);
    const Color kneeTrim    = Color(1.00f, 0.18f, 0.68f, isFrontLeg ? 0.94f : 0.68f);

    glPushMatrix();
    glTranslatef(pelvisX, pelvisY, z);
    glRotatef(thighDeg, 0.0f, 0.0f, 1.0f);

    // Tapered athletic thigh & tactical cargo strap
    drawQuadLocal(-3.2f, 1.0f, 3.2f, 1.0f, 2.5f, -THIGH_LEN, -2.5f, -THIGH_LEN, 0.0f, pantsDark);
    drawRectLocal(-2.8f, -THIGH_LEN * 0.55f, 5.6f, 1.4f, 0.03f, Color(0.96f, 0.76f, 0.18f, isFrontLeg ? 0.90f : 0.65f));

    // Knee pivot -> knee armor pad + shin greave
    glTranslatef(0.0f, -THIGH_LEN, 0.0f);
    glRotatef(-kneeDeg, 0.0f, 0.0f, 1.0f);

    // Shin underside & forward titanium cyber-greave
    drawQuadLocal(-2.3f, 0.2f, 2.3f, 0.2f, 1.9f, -SHIN_LEN, -2.0f, -SHIN_LEN, 0.0f, pantsDark);
    drawQuadLocal(0.0f, -0.8f, 2.5f, -1.2f, 2.2f, -SHIN_LEN + 1.2f, 0.0f, -SHIN_LEN + 1.4f, 0.03f, armorPlate);

    // Angular armored knee guard
    drawQuadLocal(-2.2f, 1.8f, 2.9f, 1.4f, 2.6f, -1.8f, -2.2f, -1.4f, 0.06f, armorPlate);
    drawRectLocal(-1.2f, -0.4f, 3.6f, 1.1f, 0.09f, kneeTrim);

    // Ankle pivot -> futuristic sneaker-boot with sloped toe box & glowing sole
    glTranslatef(0.0f, -SHIN_LEN, 0.0f);
    glRotatef(ankleDeg, 0.0f, 0.0f, 1.0f);

    // Boot silhouette (heel back -2.8, high tongue +0.6, aerodynamic toe forward +6.8)
    drawQuadLocal(-2.8f, -BOOT_SOLE_H + 1.2f, 6.8f, -BOOT_SOLE_H + 1.2f,
                   4.8f, -0.4f, -2.4f, 0.8f, 0.02f, bootBody);
    // White futuristic sneaker upper overlay & ankle strap
    drawQuadLocal(-2.4f, 0.4f, 3.2f, 0.0f, 5.2f, -2.4f, -1.2f, -2.2f, 0.05f, armorPlate);
    // Glowing cyan shock-absorbing sole rail
    drawRectLocal(-2.9f, -BOOT_SOLE_H, 9.8f, 1.4f, 0.07f, bootTrim);

    // Subtle jump / wall-jump sole thruster exhaust
    if (drawThruster && thrusterIntensity > 0.05f) {
        glDepthMask(GL_FALSE);
        const float plumeH = 4.5f + 5.5f * thrusterIntensity;
        glBegin(GL_TRIANGLES);
            glColor4f(0.10f, 0.98f, 1.00f, 0.75f * thrusterIntensity);
            glVertex3f(-2.0f, -BOOT_SOLE_H, 0.06f);
            glVertex3f(5.5f, -BOOT_SOLE_H, 0.06f);
            glColor4f(1.00f, 0.22f, 0.72f, 0.0f);
            glVertex3f(1.0f, -BOOT_SOLE_H - plumeH, 0.06f);
        glEnd();
        glDepthMask(GL_TRUE);
    }

    glPopMatrix();
}

inline void PlayerRenderer::drawTorsoAndArmor(float torsoLeanDeg, float zBase, float glowPulse, float fastFactor) {
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, zBase);
    glRotatef(-torsoLeanDeg, 0.0f, 0.0f, 1.0f);

    // Athletic tapered core undersuit & tactical utility belt
    drawQuadLocal(-4.8f, -1.0f, 4.8f, -1.0f, 6.2f, 8.0f, -5.8f, 8.0f, 0.0f, Color(0.14f, 0.18f, 0.28f, 1.0f));
    drawRectLocal(-5.2f, -1.2f, 10.4f, 2.4f, 0.04f, Color(0.10f, 0.12f, 0.20f, 1.0f));
    drawRectLocal(0.5f, -0.9f, 3.8f, 1.8f, 0.08f, Color(0.05f, 0.96f, 1.0f, 0.92f)); // Belt clasp glow

    // Cropped futuristic Cyberpunk Jacket (Titanium-White shell + Slate underlayer + Solar-Gold trim)
    drawQuadLocal(-5.8f, 3.0f, 6.2f, 3.0f, 7.6f, TORSO_LEN, -7.2f, TORSO_LEN, 0.03f, Color(0.88f, 0.92f, 0.98f, 1.0f));
    drawQuadLocal(-5.6f, 3.0f, 0.6f, 3.0f, -0.5f, TORSO_LEN, -7.0f, TORSO_LEN, 0.06f, Color(0.22f, 0.27f, 0.40f, 1.0f));

    // Solar-gold upper chest / shoulder tactical piping
    drawQuadLocal(-7.1f, TORSO_LEN - 2.6f, 7.5f, TORSO_LEN - 2.6f,
                   7.6f, TORSO_LEN, -7.2f, TORSO_LEN, 0.09f, Color(0.98f, 0.78f, 0.18f, 1.0f));

    // Popped high-tech jacket collar wrapping neck
    drawQuadLocal(-5.0f, TORSO_LEN - 0.5f, 4.2f, TORSO_LEN - 0.5f,
                   3.2f, TORSO_LEN + 2.6f, -5.8f, TORSO_LEN + 2.6f, 0.07f, Color(0.22f, 0.27f, 0.40f, 1.0f));
    drawRectLocal(-5.4f, TORSO_LEN + 1.8f, 8.2f, 0.9f, 0.10f, Color(1.00f, 0.18f, 0.68f, 0.92f));

    // Glowing electric cyan chest power conduit & spine energy nodes
    const float coreAlpha = clampF(0.75f + 0.15f * glowPulse + 0.10f * fastFactor, 0.7f, 1.0f);
    drawRectLocal(2.2f, 4.2f, 1.6f, 7.2f, 0.11f, Color(0.05f, 0.96f, 1.0f, coreAlpha));
    drawRectLocal(-1.8f, 6.8f, 4.0f, 1.4f, 0.11f, Color(0.05f, 0.96f, 1.0f, coreAlpha));

    // Subtle soft glow aura around chest power conduit
    glDepthMask(GL_FALSE);
    drawRectLocal(1.2f, 3.4f, 3.6f, 8.8f, 0.13f, Color(0.05f, 0.96f, 1.0f, 0.20f + 0.12f * fastFactor));
    glDepthMask(GL_TRUE);

    glPopMatrix();
}

inline void PlayerRenderer::drawCyberHelmet(float headPitchDeg, float zBase, float glowPulse) {
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, zBase);
    glRotatef(-headPitchDeg, 0.0f, 0.0f, 1.0f);

    // Armored neck stem overlapping collar seamlessly
    drawRectLocal(-2.6f, -1.8f, 5.2f, 3.4f, 0.0f, Color(0.14f, 0.18f, 0.28f, 1.0f));

    // Sculpted aerodynamic titanium-white cyberpunk helmet shell (octagon silhouette)
    glColor4f(0.93f, 0.96f, 1.00f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex3f(-4.6f, 0.8f, 0.04f);
        glVertex3f( 4.6f, 0.8f, 0.04f);
        glVertex3f( 5.8f, 3.6f, 0.04f);
        glVertex3f( 5.4f, 7.4f, 0.04f);
        glVertex3f( 2.8f, HEAD_H, 0.04f);
        glVertex3f(-3.8f, HEAD_H, 0.04f);
        glVertex3f(-5.8f, 7.2f, 0.04f);
        glVertex3f(-5.4f, 2.8f, 0.04f);
    glEnd();

    // Slate jaw/chin guard & ear-pod sensor housing
    drawQuadLocal(-4.5f, 0.8f, 4.6f, 0.8f, 5.7f, 3.4f, -3.2f, 3.0f, 0.08f, Color(0.18f, 0.22f, 0.34f, 1.0f));
    drawRectLocal(-3.2f, 3.2f, 3.4f, 3.2f, 0.10f, Color(0.24f, 0.30f, 0.44f, 1.0f));
    drawRectLocal(-2.2f, 4.2f, 1.4f, 1.4f, 0.13f, Color(1.00f, 0.18f, 0.68f, 0.95f)); // Ear-com magenta dot

    // Rear helmet aero-fin accent
    drawQuadLocal(-5.8f, 7.6f, -2.5f, HEAD_H, -6.2f, HEAD_H + 0.8f, -7.2f, 8.8f, 0.06f, Color(1.00f, 0.20f, 0.68f, 0.96f));

    // Recessed dark visor housing + vibrant glowing electric cyan visor strip
    drawQuadLocal(0.8f, 4.2f, 5.9f, 4.0f, 5.6f, 7.2f, 1.2f, 7.2f, 0.10f, Color(0.05f, 0.12f, 0.24f, 1.0f));
    const float vGlow = 0.88f + 0.12f * glowPulse;
    drawQuadLocal(1.4f, 4.7f, 5.9f, 4.6f, 5.7f, 6.7f, 1.6f, 6.8f, 0.13f, Color(0.05f, 0.96f, 1.0f, vGlow));
    // Crisp white specular glint across visor
    drawRectLocal(2.2f, 6.1f, 2.8f, 0.55f, 0.16f, Color(0.95f, 1.00f, 1.00f, 0.96f));

    // Soft additive visor bloom halo
    glDepthMask(GL_FALSE);
    drawQuadLocal(0.6f, 3.8f, 6.8f, 3.7f, 6.5f, 7.6f, 0.8f, 7.6f, 0.18f,
                  Color(0.05f, 0.96f, 1.0f, 0.28f + 0.10f * glowPulse));
    glDepthMask(GL_TRUE);

    glPopMatrix();
}

inline void PlayerRenderer::drawScarfRibbon(const ScarfNode nodes[PlayerVisualState::MAX_SCARF_NODES],
                                            float zBase, float fastFactor, float glowPulse) {
    // Tapered twin-color futuristic energy scarf + glowing cyan edge trim
    for (int i = 0; i < PlayerVisualState::MAX_SCARF_NODES - 1; ++i) {
        const ScarfNode& a = nodes[i];
        const ScarfNode& b = nodes[i + 1];

        const float frac0 = static_cast<float>(i) / static_cast<float>(PlayerVisualState::MAX_SCARF_NODES - 1);
        const float frac1 = static_cast<float>(i + 1) / static_cast<float>(PlayerVisualState::MAX_SCARF_NODES - 1);
        const float halfH0 = 2.6f - frac0 * 1.6f;
        const float halfH1 = 2.6f - frac1 * 1.6f;

        const Color col0(1.00f, 0.16f + frac0 * 0.12f, 0.62f + frac0 * 0.24f, 0.96f);
        const Color col1(0.96f, 0.20f + frac1 * 0.12f, 0.72f + frac1 * 0.22f, 0.92f - frac1 * 0.18f);

        glBegin(GL_QUADS);
            glColor4f(col0.r, col0.g, col0.b, col0.a);
            glVertex3f(a.x, a.y - halfH0, zBase);
            glVertex3f(a.x, a.y + halfH0, zBase);
            glColor4f(col1.r, col1.g, col1.b, col1.a);
            glVertex3f(b.x, b.y + halfH1, zBase);
            glVertex3f(b.x, b.y - halfH1, zBase);
        glEnd();
    }

    // Trailing sharp scarf tail tip at last node
    const ScarfNode& endN = nodes[PlayerVisualState::MAX_SCARF_NODES - 1];
    const ScarfNode& prevN = nodes[PlayerVisualState::MAX_SCARF_NODES - 2];
    const float dx = endN.x - prevN.x;
    const float dy = endN.y - prevN.y;
    glBegin(GL_TRIANGLES);
        glColor4f(0.96f, 0.24f, 0.86f, 0.90f);
        glVertex3f(endN.x, endN.y + 1.1f, zBase);
        glVertex3f(endN.x, endN.y - 1.1f, zBase);
        glColor4f(0.05f, 0.96f, 1.00f, 0.85f);
        glVertex3f(endN.x + dx * (0.9f + fastFactor * 0.6f), endN.y + dy * 0.9f, zBase);
    glEnd();

    // Glowing cyan energy piping along the top ridge of the scarf
    glDepthMask(GL_FALSE);
    glLineWidth(1.4f + fastFactor * 0.7f);
    glColor4f(0.05f, 0.96f, 1.00f, 0.65f + 0.25f * fastFactor + 0.08f * glowPulse);
    glBegin(GL_LINE_STRIP);
        for (int i = 0; i < PlayerVisualState::MAX_SCARF_NODES; ++i) {
            const float frac = static_cast<float>(i) / static_cast<float>(PlayerVisualState::MAX_SCARF_NODES - 1);
            const float halfH = 2.6f - frac * 1.6f;
            glVertex3f(nodes[i].x, nodes[i].y + halfH, zBase + 0.04f);
        }
    glEnd();
    glDepthMask(GL_TRUE);
}

inline void PlayerRenderer::draw(const Player& player) {
    const PlayerVisualState& s = getState();
    const float x = player.getX();
    const float y = player.getY();
    const float dirSign = (player.getFacing() == FacingDirection::Left) ? -1.0f : 1.0f;

    // Grounded contact shadow seated onto the 2.5D rooftop top deck
    if (player.isGrounded()) {
        glDepthMask(GL_FALSE);
        const float shadowW = player.isSliding() ? 30.0f : 22.0f;
        CityRenderer::drawRect3D(x - shadowW * 0.5f, y - 1.6f, 1.35f, shadowW, 3.2f,
                                 Color(0.02f, 0.03f, 0.08f, 0.82f));
        glDepthMask(GL_TRUE);
    }

    // Use smoothed state when updated for this player instance; otherwise synthesize deterministically
    CharacterPose pose;
    ScarfNode localScarf[PlayerVisualState::MAX_SCARF_NODES];
    float fastFactor = 0.0f;
    float glowTime   = player.getAnimTime();
    PlayerVisualMode mode = PlayerVisualMode::Idle;

    if (s.hasLiveUpdate && s.lastPlayerPtr == &player) {
        pose       = s.currentPose;
        fastFactor = s.fastFactor;
        glowTime   = s.envAnimTime;
        mode       = s.activeMode;
        for (int i = 0; i < PlayerVisualState::MAX_SCARF_NODES; ++i) {
            localScarf[i] = s.scarf[i];
        }
    } else {
        mode = resolveVisualMode(player, s);
        const float absVx = std::fabs(player.getVx());
        fastFactor = clampF((absVx - 135.0f) / 80.0f, 0.0f, 1.0f);
        const float runPhase = player.getAnimTime() * (7.5f + clampF(absVx / 215.0f, 0.0f, 1.0f) * 11.0f);
        pose = evaluateTargetPose(player, mode, runPhase, player.getAnimTime(),
                                  fastFactor, 0.0f, 0.0f, 0.0f, 0.0f);
        applyGroundPin(pose, player, mode);
        computeAnalyticScarf(player, pose, player.getAnimTime(), localScarf);
    }

    const float glowPulse = 0.5f + 0.5f * std::sin(glowTime * 4.5f);
    const float torsoRad  = degToRad(pose.torsoLeanDeg);

    // Shoulder & collar positions derived cleanly from torso spine vector
    const float shoulderX = pose.pelvisX + SHOULDER_H * std::sin(torsoRad);
    const float shoulderY = pose.pelvisY + SHOULDER_H * std::cos(torsoRad);
    const float collarX   = pose.pelvisX + TORSO_LEN * std::sin(torsoRad);
    const float collarY   = pose.pelvisY + TORSO_LEN * std::cos(torsoRad);

    const bool drawJet = (mode == PlayerVisualMode::Jump || mode == PlayerVisualMode::WallJump);
    const float jetStrength = (mode == PlayerVisualMode::WallJump)
                                  ? 1.0f
                                  : clampF(player.getVy() / 635.0f, 0.25f, 1.0f);

    glPushMatrix();
    glTranslatef(x, y, 5.0f);
    glScalef(dirSign * pose.scaleX, pose.scaleY, 1.0f);

    // Subtle energy slipstream lines anchored at torso/boots during fast sprinting or jumping
    if (fastFactor > 0.35f || mode == PlayerVisualMode::WallJump) {
        glDepthMask(GL_FALSE);
        const float streakAlpha = clampF(0.28f * fastFactor + (mode == PlayerVisualMode::WallJump ? 0.35f : 0.0f), 0.0f, 0.55f);
        CityRenderer::drawLine3D(-6.0f, collarY - 1.0f, -0.25f, -24.0f - 10.0f * fastFactor, collarY - 2.0f, -0.25f,
                                 Color(0.05f, 0.96f, 1.0f, streakAlpha), 1.4f);
        CityRenderer::drawLine3D(-4.0f, pose.pelvisY + 4.0f, -0.25f, -20.0f - 8.0f * fastFactor, pose.pelvisY + 3.0f, -0.25f,
                                 Color(1.00f, 0.18f, 0.68f, streakAlpha * 0.85f), 1.2f);
        glDepthMask(GL_TRUE);
    }

    // Staggered local Z layers inside [4.3..5.9] prevent all limb/torso Z-fighting under GL_DEPTH_TEST
    drawArmChain(shoulderX - 1.2f, shoulderY, -0.60f, pose.backShoulderDeg, pose.backElbowDeg, false, fastFactor);
    drawLegChain(pose.pelvisX - 1.4f, pose.pelvisY, -0.35f,
                 pose.backThighDeg, pose.backKneeDeg, pose.backAnkleDeg, false, drawJet, jetStrength);

    drawScarfRibbon(localScarf, -0.15f, fastFactor, glowPulse);

    glPushMatrix();
    glTranslatef(pose.pelvisX, pose.pelvisY, 0.0f);
    drawTorsoAndArmor(pose.torsoLeanDeg, 0.05f, glowPulse, fastFactor);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(collarX, collarY, 0.12f);
    drawCyberHelmet(pose.headPitchDeg, 0.0f, glowPulse);
    glPopMatrix();

    drawLegChain(pose.pelvisX + 1.0f, pose.pelvisY, 0.42f,
                 pose.frontThighDeg, pose.frontKneeDeg, pose.frontAnkleDeg, true, drawJet, jetStrength);
    drawArmChain(shoulderX + 1.0f, shoulderY, 0.68f, pose.frontShoulderDeg, pose.frontElbowDeg, true, fastFactor);

    glPopMatrix();
}

inline void PlayerRenderer::drawGhostSilhouette(float x, float y, float z,
                                                float torsoLeanDeg, float dirSign,
                                                bool sliding, bool wallJumping,
                                                const Color& primaryColor,
                                                const Color& accentColor) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(dirSign, 1.0f, 1.0f);

    if (sliding) {
        drawQuadLocal(-10.0f, 1.0f, 14.0f, 1.0f, 8.0f, 13.0f, -13.0f, 15.0f, 0.0f, primaryColor);
        drawRectLocal(-11.0f, 13.0f, 9.0f, 9.0f, 0.05f, accentColor);
    } else {
        glPushMatrix();
        glTranslatef(0.0f, 24.0f, 0.0f);
        glRotatef(-torsoLeanDeg, 0.0f, 0.0f, 1.0f);
        // Tapered cyber runner torso & helmet afterimage silhouette
        drawQuadLocal(-5.0f, -19.0f, 5.0f, -19.0f, 4.5f, 0.0f, -4.5f, 0.0f, 0.0f, accentColor);
        drawQuadLocal(-5.8f, 0.0f, 5.8f, 0.0f, 7.2f, 14.0f, -7.2f, 14.0f, 0.04f, primaryColor);
        drawRectLocal(-4.5f, 14.5f, 9.0f, 9.5f, 0.08f, primaryColor);
        if (wallJumping) {
            drawRectLocal(1.5f, 18.0f, 5.0f, 2.2f, 0.12f, Color(0.95f, 1.0f, 1.0f, primaryColor.a));
        }
        glPopMatrix();
    }

    glPopMatrix();
}

inline void PlayerRenderer::drawImpactWaves() {
    const PlayerVisualState& s = getState();
    for (int i = 0; i < PlayerVisualState::MAX_IMPACT_WAVES; ++i) {
        const ImpactWave& w = s.impactWaves[i];
        if (!w.active || w.life <= 0.0f) {
            continue;
        }
        const float progress = 1.0f - clampF(w.life / w.maxLife, 0.0f, 1.0f);
        const float alpha    = (1.0f - progress) * (1.0f - progress);
        const float radius   = 4.0f + w.maxRadius * std::sin(progress * PI_F * 0.5f);
        const float z        = 6.4f;

        if (w.isWallKick) {
            // Directional crescent wave blasting away from the wall face
            const float tipX = w.x + w.dirX * radius;
            const float h    = 12.0f + 16.0f * progress;
            CityRenderer::drawGlowingLine3D(w.x, w.y - h, z, tipX, w.y, z,
                                            Color(w.color.r, w.color.g, w.color.b, alpha * 0.90f), 1.8f);
            CityRenderer::drawGlowingLine3D(tipX, w.y, z, w.x, w.y + h, z,
                                            Color(w.color.r, w.color.g, w.color.b, alpha * 0.90f), 1.8f);
            CityRenderer::drawLine3D(w.x, w.y, z + 0.1f, tipX + w.dirX * 8.0f, w.y, z + 0.1f,
                                     Color(1.00f, 0.20f, 0.70f, alpha * 0.85f), 1.6f);
        } else {
            // Horizontal rooftop landing shockwave & twin dust chevrons
            CityRenderer::drawGlowingLine3D(w.x - radius, w.y + 1.0f, z, w.x + radius, w.y + 1.0f, z,
                                            Color(w.color.r, w.color.g, w.color.b, alpha * 0.85f), 1.8f);
            const float wingY = 3.0f + 8.0f * progress;
            CityRenderer::drawLine3D(w.x - radius * 0.55f, w.y + 1.5f, z,
                                     w.x - radius, w.y + wingY, z,
                                     Color(1.00f, 0.78f, 0.18f, alpha * 0.75f), 1.4f);
            CityRenderer::drawLine3D(w.x + radius * 0.55f, w.y + 1.5f, z,
                                     w.x + radius, w.y + wingY, z,
                                     Color(1.00f, 0.78f, 0.18f, alpha * 0.75f), 1.4f);
        }
    }
}

} // namespace Rooftop

#endif // PLAYER_RENDERER_CPP_INCLUDED
