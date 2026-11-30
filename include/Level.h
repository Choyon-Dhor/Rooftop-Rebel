#ifndef LEVEL_H
#define LEVEL_H

#include "Player.h"
#include "MapDefinition.h"
#include <cstddef>
#include <string>
#include <vector>

namespace Rooftop {

enum class GameState {
    MainMenu,
    MapSelect,
    Playing,
    Paused,
    Victory,
    GameOver
};

enum class FailureReason {
    None,
    FellOffLevel,
    HitHazard,
    HitDroneAttack
};

class Level {
public:
    static constexpr float DEFAULT_MIN_X           = 0.0f;
    static constexpr float DEFAULT_MAX_X           = 3200.0f;
    static constexpr float DEFAULT_FALL_LIMIT_Y    = -80.0f;
    static constexpr int   DEFAULT_LIVES           = 3;
    static constexpr float RESPAWN_NOTICE_DURATION = 2.2f;
    static constexpr const char* BEST_TIME_FILE    = "best_time.txt";

    Level();

    void initDefaultLevel();
    void loadFromDefinition(const MapDefinition& def);
    void reset();
    void updateDynamicElements(float dt);
    void respawnPlayer(Player& player) const;

    // Checkpoint management
    void activateCheckpoint(int index);
    int getActiveCheckpointIndex() const { return m_activeCheckpointIndex; }
    int getActivatedCheckpointCount() const;

    // Failure & respawn handling with visual notification state
    bool handlePlayerFailure(Player& player, FailureReason reason = FailureReason::FellOffLevel);
    FailureReason getLastFailureReason() const { return m_lastFailureReason; }
    float getRespawnNoticeTimer() const { return m_respawnNoticeTimer; }

    // Time-trial timer controls
    void startTimer();
    void pauseTimer();
    void resumeTimer();
    void stopTimer();
    void updateTimer(float dt);
    bool isTimerRunning() const { return m_timerRunning; }
    float getElapsedTime() const { return m_elapsedTime; }
    float getFinalTime() const { return m_finalTime; }

    // Format time in seconds as "MM:SS.HH" (minutes, seconds, hundredths)
    static void formatTime(float timeSeconds, char* outBuf, std::size_t bufSize);

    // Local best-time persistence
    void loadBestTime(const char* filepath = BEST_TIME_FILE);
    void saveBestTime(float timeSeconds, const char* filepath = BEST_TIME_FILE);
    float getBestTime() const { return m_bestTime; }
    bool hasBestTime() const { return m_bestTime > 0.0f; }
    bool isNewBestTime() const { return m_newBestRecord; }

    // Level progress & completion (returns true on the exact transition to completed)
    bool completeLevel();
    bool isCompleted() const { return m_completed; }
    void setCompleted(bool completed);
    float getProgressFraction(float playerX) const;
    int getProgressPercent(float playerX) const;

    const std::vector<Platform>& getPlatforms() const { return m_platforms; }
    const std::vector<MovingPlatform>& getMovingPlatforms() const { return m_movingPlatforms; }
    std::vector<MovingPlatform>& getMovingPlatformsMutable() { return m_movingPlatforms; }
    const std::vector<CollapsingPlatform>& getCollapsingPlatforms() const { return m_collapsingPlatforms; }
    std::vector<CollapsingPlatform>& getCollapsingPlatformsMutable() { return m_collapsingPlatforms; }
    const std::vector<Obstacle>& getObstacles() const { return m_obstacles; }
    const std::vector<Hazard>& getHazards() const { return m_hazards; }
    std::vector<Hazard>& getHazardsMutable() { return m_hazards; }
    const std::vector<WallJumpSurface>& getWallJumpSurfaces() const { return m_wallJumpSurfaces; }
    const std::vector<Checkpoint>& getCheckpoints() const { return m_checkpoints; }
    std::vector<Checkpoint>& getCheckpointsMutable() { return m_checkpoints; }
    const FinishPoint& getFinishPoint() const { return m_finishPoint; }

    MapId getMapId() const { return m_mapId; }
    MapTheme getTheme() const { return m_theme; }
    const char* getMapTitle() const { return m_mapTitle.c_str(); }
    const char* getSectorSubtitle() const { return m_sectorSubtitle.c_str(); }
    const std::string& getBestTimeFile() const { return m_bestTimeFile; }
    const CameraConfig& getCameraConfig() const { return m_cameraConfig; }

    float getStartX() const { return m_startX; }
    float getStartY() const { return m_startY; }

    float getRespawnX() const { return m_respawnX; }
    float getRespawnY() const { return m_respawnY; }
    void setRespawnPosition(float x, float y) {
        m_respawnX = x;
        m_respawnY = y;
    }

    float getMinX() const { return m_minX; }
    float getMaxX() const { return m_maxX; }
    float getFallLimitY() const { return m_fallLimitY; }

    int getLives() const { return m_lives; }
    void setLives(int lives) { m_lives = lives; }

private:
    std::vector<Platform> m_platforms;
    std::vector<MovingPlatform> m_movingPlatforms;
    std::vector<CollapsingPlatform> m_collapsingPlatforms;
    std::vector<Obstacle> m_obstacles;
    std::vector<Hazard> m_hazards;
    std::vector<WallJumpSurface> m_wallJumpSurfaces;
    std::vector<Checkpoint> m_checkpoints;
    FinishPoint m_finishPoint;

    MapId m_mapId;
    MapTheme m_theme;
    std::string m_mapTitle;
    std::string m_sectorSubtitle;
    std::string m_bestTimeFile;
    CameraConfig m_cameraConfig;

    float m_startX;
    float m_startY;
    float m_respawnX;
    float m_respawnY;
    float m_minX;
    float m_maxX;
    float m_fallLimitY;
    int m_activeCheckpointIndex;
    int m_defaultLives;
    int m_lives;
    bool m_completed;

    // Time-trial & notification fields
    float m_elapsedTime;
    float m_finalTime;
    float m_bestTime;
    bool m_timerRunning;
    bool m_newBestRecord;
    FailureReason m_lastFailureReason;
    float m_respawnNoticeTimer;
};

} // namespace Rooftop

#include "../src/Level.cpp"

#endif // LEVEL_H
