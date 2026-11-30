#include "Renderer.h"
#include "Player.h"
#include "Level.h"
#include "Camera.h"
#include "Physics.h"
#include "Drone.h"
#include "DataFragment.h"
#include "MapManager.h"
#include "AudioEngine.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>

namespace {
    Rooftop::GameState g_gameState = Rooftop::GameState::MainMenu;
    Rooftop::Level g_level;
    Rooftop::Player g_player(Rooftop::Player::DEFAULT_SPAWN_X, Rooftop::Player::DEFAULT_SPAWN_Y);
    Rooftop::SecurityDrone g_drone;
    Rooftop::DataFragmentManager g_fragments;
    Rooftop::MapManager g_mapManager;
    Rooftop::AudioEngine g_audio;
    Rooftop::Camera g_camera(
        static_cast<float>(Rooftop::Renderer::VIRTUAL_WIDTH),
        static_cast<float>(Rooftop::Renderer::VIRTUAL_HEIGHT)
    );
    Rooftop::InputState g_input;

    // Individual key states for smooth movement and input guards
    bool g_keyA     = false;
    bool g_keyD     = false;
    bool g_keyS     = false;
    bool g_keyW     = false;
    bool g_keyLeft  = false;
    bool g_keyRight = false;
    bool g_keyDown  = false;
    bool g_keyUp    = false;
    bool g_keySpace = false;

    std::chrono::steady_clock::time_point g_lastFrameTime;
    bool g_timerInitialized = false;
    

    void syncContinuousInput() {
        g_input.moveLeft  = g_keyA || g_keyLeft;
        g_input.moveRight = g_keyD || g_keyRight;
        g_input.slideHeld = g_keyS || g_keyDown;
    }

    void clearTransientInput() {
        g_input.jumpPressed     = false;
        g_input.wallJumpPressed = false;
    }

    void resetAllInput() {
        g_keyA = false;
        g_keyD = false;
        g_keyS = false;
        g_keyW = false;
        g_keyLeft = false;
        g_keyRight = false;
        g_keyDown = false;
        g_keyUp = false;
        g_keySpace = false;
        g_input = Rooftop::InputState{};
    }

    void resetFrameClock() {
        g_lastFrameTime = std::chrono::steady_clock::now();
        g_timerInitialized = true;
    }

    void syncAudioHud() {
        Rooftop::Renderer::setAudioHudStatus(
            g_audio.isMuted(),
            static_cast<int>(g_audio.getMasterVolume() * 100.0f + 0.5f),
            static_cast<int>(g_audio.getMusicVolume() * 100.0f + 0.5f),
            static_cast<int>(g_audio.getSfxVolume() * 100.0f + 0.5f)
        );
    }

    Rooftop::MusicTrack musicForActiveMap() {
        switch (g_level.getMapId()) {
            case Rooftop::MapId::IndustrialWasteland: return Rooftop::MusicTrack::IndustrialWasteland;
            case Rooftop::MapId::NexusSpire:          return Rooftop::MusicTrack::NexusSpire;
            case Rooftop::MapId::NeonDistrict:
            default:                                  return Rooftop::MusicTrack::NeonDistrict;
        }
    }

    void syncMusicForState(bool forceRestart = false) {
        switch (g_gameState) {
            case Rooftop::GameState::MainMenu:
            case Rooftop::GameState::MapSelect:
                g_audio.setPaused(false);
                g_audio.setDroneAmbience(0.0f, false);
                g_audio.playMusic(Rooftop::MusicTrack::MainMenu, forceRestart);
                break;
            case Rooftop::GameState::Playing:
                g_audio.setPaused(false);
                g_audio.playMusic(musicForActiveMap(), forceRestart);
                break;
            case Rooftop::GameState::Paused:
                g_audio.setPaused(true);
                g_audio.setDroneAmbience(0.0f, false);
                break;
            case Rooftop::GameState::Victory:
                g_audio.setPaused(false);
                g_audio.setDroneAmbience(0.0f, false);
                g_audio.playMusic(Rooftop::MusicTrack::Victory, forceRestart);
                break;
            case Rooftop::GameState::GameOver:
                g_audio.setPaused(false);
                g_audio.setDroneAmbience(0.0f, false);
                g_audio.playMusic(Rooftop::MusicTrack::GameOver, forceRestart);
                break;
        }
    }

    void enterMapSelect() {
        g_level.stopTimer();
        resetAllInput();
        g_mapManager.selectMap(g_mapManager.getActiveIndex());
        g_gameState = Rooftop::GameState::MapSelect;
        g_audio.playSfx(Rooftop::SoundEffect::UiConfirm, 0.85f);
        syncMusicForState(false);
    }

    void startOrRestartRun() {
        g_mapManager.reloadCurrentMission(g_level, g_player, g_camera, g_drone, g_fragments);
        g_level.startTimer();
        Rooftop::Renderer::clearVisualEffects();
        clearTransientInput();
        resetFrameClock();
        g_gameState = Rooftop::GameState::Playing;
        g_audio.playSfx(Rooftop::SoundEffect::MissionStart, 0.90f);
        syncMusicForState(false);
    }

    void launchSelectedMap() {
        const int sel = g_mapManager.getSelectedIndex();
        if (!g_mapManager.loadMission(sel, g_level, g_player, g_camera, g_drone, g_fragments)) {
            return;
        }
        g_level.startTimer();
        Rooftop::Renderer::clearVisualEffects();
        clearTransientInput();
        resetFrameClock();
        g_gameState = Rooftop::GameState::Playing;
        g_audio.playSfx(Rooftop::SoundEffect::MissionStart, 0.95f);
        syncMusicForState(false);
    }

    void advanceToNextMission() {
        if (!g_mapManager.loadNextMission(g_level, g_player, g_camera, g_drone, g_fragments)) {
            return;
        }
        g_level.startTimer();
        Rooftop::Renderer::clearVisualEffects();
        clearTransientInput();
        resetFrameClock();
        g_gameState = Rooftop::GameState::Playing;
        g_audio.playSfx(Rooftop::SoundEffect::MissionStart, 0.95f);
        syncMusicForState(false);
    }

    void pauseRun() {
        if (g_gameState == Rooftop::GameState::Playing) {
            g_level.pauseTimer();
            g_gameState = Rooftop::GameState::Paused;
            g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.75f);
            syncMusicForState(false);
        }
    }

    void resumeRun() {
        if (g_gameState == Rooftop::GameState::Paused) {
            g_level.resumeTimer();
            resetFrameClock();
            g_gameState = Rooftop::GameState::Playing;
            g_audio.playSfx(Rooftop::SoundEffect::UiConfirm, 0.75f);
            syncMusicForState(false);
        }
    }

    void continueFromCheckpoint() {
        g_level.setLives(g_mapManager.getActiveMapDefinition().defaultLives);
        g_level.respawnPlayer(g_player);
        g_drone.resetBehindPlayer(g_player);
        g_fragments.clearTransientEffects();
        g_level.resumeTimer();
        g_camera.snapTo(g_player.getX(), g_player.getY(), g_level.getMinX(), g_level.getMaxX());
        Rooftop::Renderer::clearVisualEffects();
        clearTransientInput();
        resetFrameClock();
        g_gameState = Rooftop::GameState::Playing;
        g_audio.playSfx(Rooftop::SoundEffect::PlayerRespawn, 0.90f);
        syncMusicForState(false);
    }
}

void displayCallback() {
    // Rendering is kept strictly separate from physics and timer updates
    Rooftop::Renderer::renderScene(g_player, g_level, g_camera, g_gameState, &g_drone, &g_fragments, &g_mapManager);
}

void reshapeCallback(int width, int height) {
    Rooftop::Renderer::handleReshape(width, height);
    glutPostRedisplay();
}

void keyboardDownCallback(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    // Global exit on Escape (and Q)
    if (key == 27 || key == 'q' || key == 'Q') {
        glutLeaveMainLoop();
        return;
    }

    // Global audio controls (mute, music volume, SFX volume, master volume)
    if (key == 'v' || key == 'V') {
        g_audio.toggleMute();
        syncAudioHud();
        return;
    }
    if (key == '-' || key == '_') {
        g_audio.setMusicVolume(g_audio.getMusicVolume() - 0.10f);
        syncAudioHud();
        return;
    }
    if (key == '=' || key == '+') {
        g_audio.setMusicVolume(g_audio.getMusicVolume() + 0.10f);
        syncAudioHud();
        return;
    }
    if (key == '[') {
        g_audio.setSfxVolume(g_audio.getSfxVolume() - 0.10f);
        g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.70f);
        syncAudioHud();
        return;
    }
    if (key == ']') {
        g_audio.setSfxVolume(g_audio.getSfxVolume() + 0.10f);
        g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.70f);
        syncAudioHud();
        return;
    }
    if (key == '9') {
        g_audio.setMasterVolume(g_audio.getMasterVolume() - 0.10f);
        syncAudioHud();
        return;
    }
    if (key == '0') {
        g_audio.setMasterVolume(g_audio.getMasterVolume() + 0.10f);
        syncAudioHud();
        return;
    }

    // Track continuous movement/parkour keys regardless of state
    switch (key) {
        case 'a':
        case 'A':
            g_keyA = true;
            syncContinuousInput();
            break;
        case 'd':
        case 'D':
            g_keyD = true;
            syncContinuousInput();
            break;
        case 's':
        case 'S':
            g_keyS = true;
            syncContinuousInput();
            break;
        case 'w':
        case 'W':
            if (!g_keyW && g_gameState == Rooftop::GameState::Playing) {
                g_input.wallJumpPressed = true;
            }
            g_keyW = true;
            break;
        default:
            break;
    }

    // State machine input handling
    switch (g_gameState) {
        case Rooftop::GameState::MainMenu:
            if (key == 13 || key == '\n' || key == 'm' || key == 'M') {
                enterMapSelect();
            } else if (key == ' ' || key == 'r' || key == 'R') {
                g_keySpace = (key == ' ');
                launchSelectedMap();
            }
            break;

        case Rooftop::GameState::MapSelect:
            if (key >= '1' && key <= '3') {
                const int target = static_cast<int>(key - '1');
                if (target != g_mapManager.getSelectedIndex()) {
                    g_mapManager.selectMap(target);
                    g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.85f);
                }
            } else if (key == 'a' || key == 'A') {
                g_mapManager.cycleSelection(-1);
                g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.85f);
            } else if (key == 'd' || key == 'D') {
                g_mapManager.cycleSelection(1);
                g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.85f);
            } else if (key == 13 || key == '\n' || key == ' ') {
                g_keySpace = (key == ' ');
                launchSelectedMap();
            } else if (key == 'm' || key == 'M' || key == 'b' || key == 'B') {
                resetAllInput();
                g_gameState = Rooftop::GameState::MainMenu;
                g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.80f);
                syncMusicForState(false);
            }
            break;

        case Rooftop::GameState::Playing:
            if (key == ' ') {
                if (!g_keySpace) {
                    g_input.jumpPressed = true;
                }
                g_keySpace = true;
                g_input.jumpHeld = true;
            } else if (key == 'p' || key == 'P') {
                pauseRun();
            } else if (key == 'r' || key == 'R') {
                startOrRestartRun();
            }
            break;

        case Rooftop::GameState::Paused:
            if (key == 'p' || key == 'P') {
                resumeRun();
            } else if (key == 'r' || key == 'R') {
                startOrRestartRun();
            } else if (key == 'm' || key == 'M') {
                enterMapSelect();
            }
            break;

        case Rooftop::GameState::Victory:
            if (key == 'n' || key == 'N') {
                advanceToNextMission();
            } else if (key == 'm' || key == 'M') {
                enterMapSelect();
            } else if (key == 'r' || key == 'R' || key == 13 || key == '\n' || key == ' ') {
                g_keySpace = (key == ' ');
                startOrRestartRun();
            }
            break;

        case Rooftop::GameState::GameOver:
            if (key == 'r' || key == 'R') {
                startOrRestartRun();
            } else if (key == 'm' || key == 'M') {
                enterMapSelect();
            } else if (key == 13 || key == '\n' || key == ' ') {
                g_keySpace = (key == ' ');
                continueFromCheckpoint();
            }
            break;
    }
}

void keyboardUpCallback(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    switch (key) {
        case 'a':
        case 'A':
            g_keyA = false;
            syncContinuousInput();
            break;
        case 'd':
        case 'D':
            g_keyD = false;
            syncContinuousInput();
            break;
        case 's':
        case 'S':
            g_keyS = false;
            syncContinuousInput();
            break;
        case 'w':
        case 'W':
            g_keyW = false;
            break;
        case ' ':
            g_keySpace = false;
            g_input.jumpHeld = false;
            break;
        default:
            break;
    }
}

void specialDownCallback(int key, int x, int y) {
    (void)x;
    (void)y;

    if (key == GLUT_KEY_LEFT) {
        if (g_gameState == Rooftop::GameState::MapSelect && !g_keyLeft) {
            g_mapManager.cycleSelection(-1);
            g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.85f);
        }
        g_keyLeft = true;
        syncContinuousInput();
    } else if (key == GLUT_KEY_RIGHT) {
        if (g_gameState == Rooftop::GameState::MapSelect && !g_keyRight) {
            g_mapManager.cycleSelection(1);
            g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.85f);
        }
        g_keyRight = true;
        syncContinuousInput();
    } else if (key == GLUT_KEY_DOWN) {
        g_keyDown = true;
        syncContinuousInput();
    } else if (key == GLUT_KEY_UP) {
        if (!g_keyUp && g_gameState == Rooftop::GameState::Playing) {
            g_input.wallJumpPressed = true;
        }
        g_keyUp = true;
    }
}

void specialUpCallback(int key, int x, int y) {
    (void)x;
    (void)y;

    if (key == GLUT_KEY_LEFT) {
        g_keyLeft = false;
        syncContinuousInput();
    } else if (key == GLUT_KEY_RIGHT) {
        g_keyRight = false;
        syncContinuousInput();
    } else if (key == GLUT_KEY_DOWN) {
        g_keyDown = false;
        syncContinuousInput();
    } else if (key == GLUT_KEY_UP) {
        g_keyUp = false;
    }
}

void mouseCallback(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }
    if (g_gameState == Rooftop::GameState::MainMenu) {
        bool selectClicked = false;
        bool launchClicked = false;
        if (Rooftop::Renderer::hitTestMainMenu(x, y, selectClicked, launchClicked)) {
            if (selectClicked) {
                enterMapSelect();
            } else if (launchClicked) {
                launchSelectedMap();
            }
            glutPostRedisplay();
        }
    } else if (g_gameState == Rooftop::GameState::MapSelect) {
        int cardIdx = -1;
        bool deployClicked = false;
        bool backClicked = false;
        if (Rooftop::Renderer::hitTestMapSelect(x, y, cardIdx, deployClicked, backClicked)) {
            if (cardIdx >= 0) {
                if (cardIdx == g_mapManager.getSelectedIndex()) {
                    launchSelectedMap();
                } else {
                    g_mapManager.selectMap(cardIdx);
                    g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.85f);
                }
            } else if (deployClicked) {
                launchSelectedMap();
            } else if (backClicked) {
                resetAllInput();
                g_gameState = Rooftop::GameState::MainMenu;
                g_audio.playSfx(Rooftop::SoundEffect::UiNavigate, 0.80f);
                syncMusicForState(false);
            }
            glutPostRedisplay();
        }
    }
}

void timerCallback(int value) {
    (void)value;

    const auto now = std::chrono::steady_clock::now();
    float deltaTime = 0.0f;
    if (g_timerInitialized) {
        deltaTime = std::chrono::duration<float>(now - g_lastFrameTime).count();
    } else {
        g_timerInitialized = true;
    }
    g_lastFrameTime = now;

    // Advance atmospheric effects, rain, holo-signs, flying traffic, and UI pulses on real dt
    Rooftop::Renderer::updateEnvironment(deltaTime, g_gameState);

    // Only advance physics, timer, drone AI, and camera while in the Playing state
    // (Ensures MainMenu and Paused time are never counted and drone freezes when paused)
    if (g_gameState == Rooftop::GameState::Playing) {
        const float clampedDt = (deltaTime > Rooftop::Physics::MAX_DELTA_TIME)
                                    ? Rooftop::Physics::MAX_DELTA_TIME
                                    : deltaTime;

        // Snapshot pre-step state for clean edge-triggered action SFX
        const bool  wasGrounded      = g_player.isGrounded();
        const bool  wasSliding       = g_player.isSliding();
        const float prevWallLock     = g_player.getWallJumpLockTimer();
        const int   prevLives        = g_level.getLives();
        const int   prevCheckpoints  = g_level.getActivatedCheckpointCount();
        const bool  wasCompleted     = g_level.isCompleted();
        const Rooftop::DroneState prevDroneState = g_drone.getState();
        const bool  prevProjActive   = g_drone.getProjectile().active;

        const auto& collapsingBefore = g_level.getCollapsingPlatforms();
        std::vector<Rooftop::CollapsingState> prevCollapsing(collapsingBefore.size());
        for (size_t i = 0; i < collapsingBefore.size(); ++i) {
            prevCollapsing[i] = collapsingBefore[i].state;
        }
        const auto& hazardsBefore = g_level.getHazards();
        std::vector<bool> prevHazardActive(hazardsBefore.size(), false);
        for (size_t i = 0; i < hazardsBefore.size(); ++i) {
            prevHazardActive[i] = hazardsBefore[i].isHazardousNow();
        }

        Rooftop::Physics::update(g_player, g_input, g_level, deltaTime);
        g_drone.update(g_player, g_level, clampedDt);

        if (!g_level.isCompleted() && g_level.getLives() > 0) {
            g_fragments.update(g_player, clampedDt);
            Rooftop::CollectibleType collectedType = Rooftop::CollectibleType::DataShard;
            if (g_fragments.consumeJustCollected(collectedType)) {
                if (collectedType == Rooftop::CollectibleType::EnergyCore) {
                    if (g_level.getLives() < 4) {
                        g_level.setLives(g_level.getLives() + 1);
                    }
                    g_player.setRespawnGuardTimer(std::max(g_player.getRespawnGuardTimer(), 2.0f));
                    g_audio.playSfx(Rooftop::SoundEffect::CollectCore, 0.95f);
                } else if (collectedType == Rooftop::CollectibleType::AccessKey) {
                    g_drone.disruptByAccessKey();
                    g_audio.playSfx(Rooftop::SoundEffect::CollectKey, 0.95f);
                } else {
                    g_audio.playSfx(Rooftop::SoundEffect::CollectShard, 0.90f);
                }
            }
        }
        g_camera.update(g_player.getX(), g_player.getY(), clampedDt, g_level.getMinX(), g_level.getMaxX());

        // --- Player Action SFX ---
        if (wasGrounded && !g_player.isGrounded() && g_player.getVy() > 400.0f) {
            if (g_player.getVy() > Rooftop::Physics::JUMP_VELOCITY + 40.0f) {
                g_audio.playSfx(Rooftop::SoundEffect::SteamBoostLaunch, 0.92f);
            } else {
                g_audio.playSfx(Rooftop::SoundEffect::PlayerJump, 0.85f);
            }
        } else if (!wasGrounded && !g_player.isGrounded() && prevWallLock <= 0.0f && g_player.getWallJumpLockTimer() > 0.0f) {
            g_audio.playSfx(Rooftop::SoundEffect::PlayerWallJump, 0.90f);
        }
        if (!wasGrounded && g_player.isGrounded()) {
            g_audio.playSfx(Rooftop::SoundEffect::PlayerLand, 0.78f);
        }
        if (!wasSliding && g_player.isSliding()) {
            g_audio.playSfx(Rooftop::SoundEffect::PlayerSlide, 0.80f);
        }
        if (g_player.isGrounded() && !g_player.isSliding() && std::fabs(g_player.getVx()) > 110.0f) {
            g_audio.playSfx(Rooftop::SoundEffect::PlayerFootstep, 0.55f);
        }

        // --- Environment SFX ---
        if (g_level.getActivatedCheckpointCount() > prevCheckpoints) {
            g_audio.playSfx(Rooftop::SoundEffect::CheckpointActivate, 0.92f);
        }
        if (g_player.isGrounded()) {
            const auto& mps = g_level.getMovingPlatforms();
            for (size_t i = 0; i < mps.size(); ++i) {
                if (std::fabs(g_player.getY() - mps[i].topY()) <= 1.0f &&
                    g_player.getX() >= mps[i].left() - 12.0f && g_player.getX() <= mps[i].right() + 12.0f) {
                    g_audio.playSfx(Rooftop::SoundEffect::MovingPlatformHum, 0.48f);
                    break;
                }
            }
        }
        const auto& collapsingAfter = g_level.getCollapsingPlatforms();
        for (size_t i = 0; i < collapsingAfter.size() && i < prevCollapsing.size(); ++i) {
            if (prevCollapsing[i] == Rooftop::CollapsingState::Solid &&
                collapsingAfter[i].state == Rooftop::CollapsingState::Shaking) {
                g_audio.playSfx(Rooftop::SoundEffect::CollapsingCrack, 0.85f);
            }
        }
        const auto& hazardsAfter = g_level.getHazards();
        for (size_t i = 0; i < hazardsAfter.size() && i < prevHazardActive.size(); ++i) {
            if (std::fabs(hazardsAfter[i].bounds.centerX() - g_player.getX()) > 520.0f) {
                continue;
            }
            const bool nowActive = hazardsAfter[i].isHazardousNow();
            if (hazardsAfter[i].kind == Rooftop::HazardKind::SteamVent && !prevHazardActive[i] && nowActive) {
                g_audio.playSfx(Rooftop::SoundEffect::SteamVentBurst, 0.65f);
            } else if (hazardsAfter[i].kind == Rooftop::HazardKind::TimedLaser) {
                if (!prevHazardActive[i] && nowActive) {
                    g_audio.playSfx(Rooftop::SoundEffect::LaserActivate, 0.58f);
                } else if (prevHazardActive[i] && !nowActive) {
                    g_audio.playSfx(Rooftop::SoundEffect::LaserDeactivate, 0.45f);
                }
            }
        }

        // --- Drone SFX & Hover Ambience ---
        if (g_drone.isEnabled()) {
            const float dist = g_drone.getDistanceToPlayer(g_player);
            const float prox = std::max(0.0f, std::min(1.0f, 1.0f - dist / 460.0f));
            const bool alert = (g_drone.getState() == Rooftop::DroneState::LockOn ||
                                g_drone.getState() == Rooftop::DroneState::Attack);
            g_audio.setDroneAmbience(prox, alert);

            if (prevDroneState != Rooftop::DroneState::LockOn &&
                g_drone.getState() == Rooftop::DroneState::LockOn) {
                g_audio.playSfx(Rooftop::SoundEffect::DroneLockWarning, 0.85f);
            }
            if (!prevProjActive && g_drone.getProjectile().active) {
                g_audio.playSfx(Rooftop::SoundEffect::DroneAttackLaunch, 0.90f);
            } else if (prevProjActive && !g_drone.getProjectile().active && g_level.getLives() == prevLives) {
                g_audio.playSfx(Rooftop::SoundEffect::DroneProjectileImpact, 0.78f);
            }
        } else {
            g_audio.setDroneAmbience(0.0f, false);
        }

        // --- Damage & Respawn SFX ---
        if (g_level.getLives() < prevLives) {
            if (g_level.getLastFailureReason() == Rooftop::FailureReason::HitDroneAttack) {
                g_audio.playSfx(Rooftop::SoundEffect::DroneStrike, 0.95f);
            } else {
                g_audio.playSfx(Rooftop::SoundEffect::PlayerDamage, 0.92f);
            }
            if (g_level.getLives() > 0) {
                g_audio.playSfx(Rooftop::SoundEffect::PlayerRespawn, 0.72f);
            }
        }

        // Transition to Victory or GameOver exactly once when condition is met
        if (!wasCompleted && g_level.isCompleted()) {
            g_level.stopTimer();
            g_mapManager.recordMissionCompletion(
                g_mapManager.getActiveIndex(),
                g_level.getFinalTime(),
                g_fragments.getCollectedCount(),
                Rooftop::MapManager::DEFAULT_PROGRESS_FILE,
                g_fragments.getTotalScore()
            );
            g_gameState = Rooftop::GameState::Victory;
            g_audio.playSfx(Rooftop::SoundEffect::ExtractionActivate, 0.95f);
            g_audio.playSfx(Rooftop::SoundEffect::VictorySting, 0.90f);
            syncMusicForState(true);
        } else if (g_level.getLives() <= 0) {
            g_level.pauseTimer();
            g_gameState = Rooftop::GameState::GameOver;
            g_audio.playSfx(Rooftop::SoundEffect::GameOverSting, 0.92f);
            syncMusicForState(true);
        }
    }

    glutPostRedisplay();
    glutTimerFunc(8, timerCallback, 0);
}

void closeCallback() {
    g_audio.shutdown();
    std::cout << "[Rooftop Rebels] Window closed callback executed." << std::endl;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(Rooftop::Renderer::VIRTUAL_WIDTH, Rooftop::Renderer::VIRTUAL_HEIGHT);
    glutInitWindowPosition(80, 60);

    int windowId = glutCreateWindow("Rooftop Rebels v2.0 - Cyberpunk 2.5D");
    if (windowId < 1) {
        std::cerr << "Error: Failed to create FreeGLUT window." << std::endl;
        return 1;
    }

    Rooftop::Renderer::init();
    g_audio.init(true);
    syncAudioHud();

    g_mapManager.loadProgress();
    g_mapManager.loadMission(0, g_level, g_player, g_camera, g_drone, g_fragments);
    g_gameState = Rooftop::GameState::MainMenu;
    syncMusicForState(true);

    glutIgnoreKeyRepeat(1);

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardDownCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialDownCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutMouseFunc(mouseCallback);

    resetFrameClock();
    glutTimerFunc(8, timerCallback, 0);

    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutCloseFunc(closeCallback);

    std::cout << "===========================================================" << std::endl;
    std::cout << "  ROOFTOP REBELS - Cyberpunk Parkour Time Trial            " << std::endl;
    std::cout << "===========================================================" << std::endl;
    std::cout << "Virtual Resolution : " << Rooftop::Renderer::VIRTUAL_WIDTH << " x " << Rooftop::Renderer::VIRTUAL_HEIGHT << std::endl;
    std::cout << "Controls           : [A/D] or [Left/Right] Move, [Space] Jump, [S/Down] Slide," << std::endl;
    std::cout << "                     [W/Up] Wall Jump, [P] Pause/Resume, [R] Restart, [Esc] Exit." << std::endl;
    std::cout << "===========================================================" << std::endl;

    glutMainLoop();

    g_audio.shutdown();
    std::cout << "[Rooftop Rebels] Main loop finished safely. Exiting." << std::endl;
    return 0;
}
