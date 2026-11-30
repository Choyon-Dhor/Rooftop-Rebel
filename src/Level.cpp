#ifndef LEVEL_CPP_INCLUDED
#define LEVEL_CPP_INCLUDED

#include "Level.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

namespace Rooftop {

inline Level::Level()
    : m_finishPoint{ AABB{ 3040.0f, 245.0f, 44.0f, 90.0f } },
      m_mapId(MapId::NeonDistrict),
      m_theme(MapTheme::NeonDistrict),
      m_mapTitle("NEON DISTRICT"),
      m_sectorSubtitle("SECTOR 07 // TIME TRIAL EDITION"),
      m_bestTimeFile(BEST_TIME_FILE),
      m_cameraConfig(),
      m_startX(Player::DEFAULT_SPAWN_X),
      m_startY(Player::DEFAULT_SPAWN_Y),
      m_respawnX(Player::DEFAULT_SPAWN_X),
      m_respawnY(Player::DEFAULT_SPAWN_Y),
      m_minX(DEFAULT_MIN_X),
      m_maxX(DEFAULT_MAX_X),
      m_fallLimitY(DEFAULT_FALL_LIMIT_Y),
      m_activeCheckpointIndex(-1),
      m_defaultLives(DEFAULT_LIVES),
      m_lives(DEFAULT_LIVES),
      m_completed(false),
      m_elapsedTime(0.0f),
      m_finalTime(0.0f),
      m_bestTime(-1.0f),
      m_timerRunning(false),
      m_newBestRecord(false),
      m_lastFailureReason(FailureReason::None),
      m_respawnNoticeTimer(0.0f) {
    loadBestTime(m_bestTimeFile.c_str());
    initDefaultLevel();
}

inline void Level::loadFromDefinition(const MapDefinition& def) {
    m_mapId          = def.id;
    m_theme          = def.theme;
    m_mapTitle       = def.title.empty() ? "NEON DISTRICT" : def.title;
    m_sectorSubtitle = def.sectorSubtitle.empty() ? "SECTOR 07 // TIME TRIAL EDITION" : def.sectorSubtitle;
    m_bestTimeFile   = def.bestTimeFile.empty() ? BEST_TIME_FILE : def.bestTimeFile;
    m_cameraConfig   = def.camera;

    m_platforms           = def.platforms;
    m_movingPlatforms     = def.movingPlatforms;
    m_collapsingPlatforms = def.collapsingPlatforms;
    m_obstacles           = def.obstacles;
    m_hazards             = def.hazards;
    m_wallJumpSurfaces    = def.wallJumpSurfaces;
    m_checkpoints         = def.checkpoints;
    m_finishPoint         = def.finishPoint;

    m_minX         = def.minX;
    m_maxX         = def.maxX;
    m_fallLimitY   = def.fallLimitY;
    m_startX       = def.startX;
    m_startY       = def.startY;
    m_defaultLives = (def.defaultLives > 0) ? def.defaultLives : DEFAULT_LIVES;

    loadBestTime(m_bestTimeFile.c_str());
    reset();
}

inline void Level::initDefaultLevel() {
    m_platforms.clear();
    m_movingPlatforms.clear();
    m_collapsingPlatforms.clear();
    m_obstacles.clear();
    m_hazards.clear();
    m_wallJumpSurfaces.clear();
    m_checkpoints.clear();

    m_mapId          = MapId::NeonDistrict;
    m_theme          = MapTheme::NeonDistrict;
    m_mapTitle       = "NEON DISTRICT";
    m_sectorSubtitle = "SECTOR 07 // TIME TRIAL EDITION";
    m_bestTimeFile   = BEST_TIME_FILE;
    m_cameraConfig   = CameraConfig{};

    m_minX         = DEFAULT_MIN_X;
    m_maxX         = DEFAULT_MAX_X;
    m_fallLimitY   = DEFAULT_FALL_LIMIT_Y;
    m_defaultLives = DEFAULT_LIVES;

    // Start & initial respawn point on Rooftop 1
    m_startX                = Player::DEFAULT_SPAWN_X;
    m_startY                = Player::DEFAULT_SPAWN_Y;
    m_respawnX              = m_startX;
    m_respawnY              = m_startY;
    m_activeCheckpointIndex = -1;
    m_lives                 = m_defaultLives;
    m_completed             = false;

    m_elapsedTime        = 0.0f;
    m_finalTime          = 0.0f;
    m_timerRunning       = false;
    m_newBestRecord      = false;
    m_lastFailureReason  = FailureReason::None;
    m_respawnNoticeTimer = 0.0f;

    loadBestTime(m_bestTimeFile.c_str());

    // ---------------------------------------------------------
    // 1. Playable Multi-Rooftop Platforms (separated by gaps)
    // ---------------------------------------------------------
    m_platforms = {
        {   40.0f, 210.0f, 320.0f, 210.0f }, // Rooftop 1: Start & Slide Gate Sector [40..360]
        {  420.0f, 165.0f, 330.0f, 165.0f }, // Rooftop 2: Low Obstacle Deck [420..750]
        {  815.0f, 235.0f, 370.0f, 235.0f }, // Rooftop 3: Static Barrier Deck [815..1185]
        { 1250.0f, 195.0f, 360.0f, 195.0f }, // Rooftop 4: Checkpoint 1 & Hazard Plaza [1250..1610]
        { 1675.0f, 185.0f, 315.0f, 185.0f }, // Rooftop 5: Slide Gate & Wall-Jump Approach [1675..1990]
        { 2049.0f, 310.0f, 371.0f, 310.0f }, // Rooftop 6: High Overwatch & Checkpoint 2 [2049..2420]
        { 2485.0f, 220.0f, 335.0f, 220.0f }, // Rooftop 7: Lower Conduit Bridge [2485..2820]
        { 2885.0f, 245.0f, 275.0f, 245.0f }  // Rooftop 8: Finish Extraction Platform [2885..3160]
    };

    // ---------------------------------------------------------
    // 2. Solid Static Barriers, Low Obstacles, and Overhead Slide Barriers
    // ---------------------------------------------------------
    m_obstacles = {
        // Rooftop 1: Overhead Slide Barrier (clearance 28px: blocks standing 50px, allows sliding 24px)
        { AABB{  210.0f, 238.0f, 70.0f, 34.0f }, ObstacleType::SlideBarrier },
        // Rooftop 2: Low AC duct obstacle
        { AABB{  560.0f, 165.0f, 36.0f, 26.0f }, ObstacleType::LowObstacle },
        // Rooftop 3: Static security bulkhead barrier
        { AABB{  960.0f, 235.0f, 30.0f, 46.0f }, ObstacleType::StaticBarrier },
        // Rooftop 5: Overhead Slide Barrier before the wall-jump shaft
        { AABB{ 1765.0f, 213.0f, 75.0f, 34.0f }, ObstacleType::SlideBarrier },
        // Rooftop 7: Static barrier on approach to final rooftop
        { AABB{ 2640.0f, 220.0f, 32.0f, 48.0f }, ObstacleType::StaticBarrier }
    };

    // ---------------------------------------------------------
    // 3. Rooftop Hazards (distinct from platforms and solid obstacles)
    // ---------------------------------------------------------
    m_hazards = {
        // Rooftop 4: Electrified plasma shock emitter after Checkpoint 1
        { AABB{ 1465.0f, 195.0f, 40.0f, 14.0f } },
        // Rooftop 6: High-voltage laser grid strip after Checkpoint 2
        { AABB{ 2260.0f, 310.0f, 42.0f, 14.0f } }
    };

    // ---------------------------------------------------------
    // 4. Designated Wall-Jump Surfaces (Chute supporting both Left & Right wall jumps)
    // ---------------------------------------------------------
    m_wallJumpSurfaces = {
        // Left Wall-Jump Surface (elevated above Rooftop 5 so player runs beneath it, then kicks right off its right face)
        { AABB{ 1915.0f, 240.0f, 22.0f, 200.0f } },
        // Right Wall-Jump Surface (bridging Rooftop 5 -> High Rooftop 6; player kicks left off its left face)
        { AABB{ 2025.0f, 180.0f, 24.0f, 130.0f } }
    };

    // ---------------------------------------------------------
    // 5. Checkpoints & Finish Point
    // ---------------------------------------------------------
    m_checkpoints = {
        // Checkpoint 1 on Rooftop 4 (safe respawn at 1366, 195 clear of hazards/gaps)
        { AABB{ 1350.0f, 195.0f, 32.0f, 75.0f }, 1366.0f, 195.0f, false },
        // Checkpoint 2 on Rooftop 6 (safe respawn at 2151, 310 clear of hazards/gaps)
        { AABB{ 2135.0f, 310.0f, 32.0f, 75.0f }, 2151.0f, 310.0f, false }
    };

    // Finish extraction portal on Rooftop 8
    m_finishPoint = FinishPoint{ AABB{ 3040.0f, 245.0f, 44.0f, 90.0f } };
}

inline void Level::reset() {
    m_respawnX              = m_startX;
    m_respawnY              = m_startY;
    m_activeCheckpointIndex = -1;
    m_lives                 = m_defaultLives;
    m_completed             = false;
    m_elapsedTime           = 0.0f;
    m_finalTime             = 0.0f;
    m_timerRunning          = false;
    m_newBestRecord         = false;
    m_lastFailureReason     = FailureReason::None;
    m_respawnNoticeTimer    = 0.0f;

    for (size_t i = 0; i < m_checkpoints.size(); ++i) {
        m_checkpoints[i].activated = false;
    }
    for (size_t i = 0; i < m_movingPlatforms.size(); ++i) {
        m_movingPlatforms[i].reset();
    }
    for (size_t i = 0; i < m_collapsingPlatforms.size(); ++i) {
        m_collapsingPlatforms[i].reset();
    }
    for (size_t i = 0; i < m_hazards.size(); ++i) {
        m_hazards[i].reset();
    }
}

inline void Level::updateDynamicElements(float dt) {
    if (dt <= 0.0f) {
        return;
    }
    for (size_t i = 0; i < m_movingPlatforms.size(); ++i) {
        m_movingPlatforms[i].update(dt);
    }
    for (size_t i = 0; i < m_collapsingPlatforms.size(); ++i) {
        m_collapsingPlatforms[i].update(dt);
    }
    for (size_t i = 0; i < m_hazards.size(); ++i) {
        m_hazards[i].update(dt);
    }
}

inline void Level::activateCheckpoint(int index) {
    if (index < 0 || index >= static_cast<int>(m_checkpoints.size())) {
        return;
    }
    m_checkpoints[index].activated = true;
    m_activeCheckpointIndex = index;
    m_respawnX = m_checkpoints[index].respawnX;
    m_respawnY = m_checkpoints[index].respawnY;
}

inline int Level::getActivatedCheckpointCount() const {
    int count = 0;
    for (size_t i = 0; i < m_checkpoints.size(); ++i) {
        if (m_checkpoints[i].activated) {
            count++;
        }
    }
    return count;
}

inline void Level::respawnPlayer(Player& player) const {
    player.reset(m_respawnX, m_respawnY);
}

inline bool Level::handlePlayerFailure(Player& player, FailureReason reason) {
    respawnPlayer(player);
    for (size_t i = 0; i < m_collapsingPlatforms.size(); ++i) {
        m_collapsingPlatforms[i].reset();
    }
    m_lastFailureReason  = reason;
    m_respawnNoticeTimer = RESPAWN_NOTICE_DURATION;
    if (m_lives > 0) {
        m_lives--;
    }
    if (m_lives <= 0) {
        m_timerRunning = false;
    }
    return (m_lives <= 0);
}

inline void Level::startTimer() {
    m_elapsedTime   = 0.0f;
    m_finalTime     = 0.0f;
    m_newBestRecord = false;
    m_timerRunning  = true;
}

inline void Level::pauseTimer() {
    m_timerRunning = false;
}

inline void Level::resumeTimer() {
    if (!m_completed) {
        m_timerRunning = true;
    }
}

inline void Level::stopTimer() {
    m_timerRunning = false;
}

inline void Level::updateTimer(float dt) {
    if (dt <= 0.0f) {
        return;
    }
    if (m_respawnNoticeTimer > 0.0f) {
        m_respawnNoticeTimer = std::max(0.0f, m_respawnNoticeTimer - dt);
        if (m_respawnNoticeTimer <= 0.0f) {
            m_lastFailureReason = FailureReason::None;
        }
    }
    if (m_timerRunning && !m_completed) {
        m_elapsedTime += dt;
    }
}

inline void Level::formatTime(float timeSeconds, char* outBuf, std::size_t bufSize) {
    if (outBuf == nullptr || bufSize == 0) {
        return;
    }
    if (!std::isfinite(timeSeconds) || timeSeconds < 0.0f) {
        timeSeconds = 0.0f;
    }

    const int totalHundredths = static_cast<int>(timeSeconds * 100.0f + 0.5f);
    const int minutes         = totalHundredths / 6000;
    const int seconds         = (totalHundredths / 100) % 60;
    const int hundredths      = totalHundredths % 100;

    std::snprintf(outBuf, bufSize, "%02d:%02d.%02d", minutes, seconds, hundredths);
}

inline void Level::loadBestTime(const char* filepath) {
    m_bestTime = -1.0f;
    if (filepath == nullptr) {
        return;
    }
    std::ifstream inFile(filepath);
    if (!inFile.is_open()) {
        return;
    }
    float savedTime = -1.0f;
    if ((inFile >> savedTime) && std::isfinite(savedTime) && savedTime > 0.05f && savedTime < 36000.0f) {
        m_bestTime = savedTime;
    }
}

inline void Level::saveBestTime(float timeSeconds, const char* filepath) {
    if (!std::isfinite(timeSeconds) || timeSeconds <= 0.05f || timeSeconds >= 36000.0f) {
        return;
    }
    if (m_bestTime <= 0.0f || timeSeconds < m_bestTime) {
        m_bestTime      = timeSeconds;
        m_newBestRecord = true;
        if (filepath != nullptr) {
            std::ofstream outFile(filepath, std::ios::trunc);
            if (outFile.is_open()) {
                outFile << m_bestTime << "\n";
            }
        }
    }
}

inline bool Level::completeLevel() {
    if (m_completed) {
        return false; // Already completed; ensures transition happens exactly once
    }
    m_completed    = true;
    m_timerRunning = false;
    m_finalTime    = m_elapsedTime;
    if (m_finalTime > 0.0f) {
        saveBestTime(m_finalTime, m_bestTimeFile.c_str());
    }
    return true;
}

inline void Level::setCompleted(bool completed) {
    if (completed) {
        completeLevel();
    } else {
        m_completed = false;
    }
}

inline float Level::getProgressFraction(float playerX) const {
    if (m_completed) {
        return 1.0f;
    }
    const float finishX = m_finishPoint.bounds.centerX();
    const float span    = finishX - m_startX;
    if (span <= 1.0f) {
        return 0.0f;
    }
    const float frac = (playerX - m_startX) / span;
    return std::max(0.0f, std::min(1.0f, frac));
}

inline int Level::getProgressPercent(float playerX) const {
    return static_cast<int>(getProgressFraction(playerX) * 100.0f + 0.5f);
}

} // namespace Rooftop

#endif // LEVEL_CPP_INCLUDED
