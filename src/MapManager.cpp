#ifndef MAP_MANAGER_CPP_INCLUDED
#define MAP_MANAGER_CPP_INCLUDED

#include "MapManager.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>

namespace Rooftop {

inline MapManager::MapManager()
    : m_selectedIndex(0),
      m_activeIndex(0) {
    initDefinitions();
    resetAllProgress();
}

inline void MapManager::initDefinitions() {
    m_definitions[0] = buildNeonDistrictMap();
    m_definitions[1] = buildIndustrialWastelandMap();
    m_definitions[2] = buildNexusSpireMap();
}

inline void MapManager::resetAllProgress() {
    for (int i = 0; i < TOTAL_PLAYABLE_MAPS; ++i) {
        m_progress[i].unlocked      = true;
        m_progress[i].completed     = false;
        m_progress[i].bestTime      = -1.0f;
        m_progress[i].bestFragments = 0;
        m_progress[i].bestScore     = 0;
        syncBestTimeFromFile(i);
    }
    m_selectedIndex = 0;
    m_activeIndex   = 0;
}

inline void MapManager::syncBestTimeFromFile(int index) {
    if (!isValidIndex(index) || m_definitions[index].bestTimeFile.empty()) {
        return;
    }
    std::ifstream inFile(m_definitions[index].bestTimeFile.c_str());
    if (!inFile.is_open()) {
        return;
    }
    float savedTime = -1.0f;
    if ((inFile >> savedTime) && std::isfinite(savedTime) && savedTime > 0.05f && savedTime < 36000.0f) {
        if (m_progress[index].bestTime <= 0.0f || savedTime < m_progress[index].bestTime) {
            m_progress[index].bestTime = savedTime;
        }
    }
}

inline void MapManager::loadProgress(const char* filepath) {
    resetAllProgress();
    if (filepath == nullptr) {
        return;
    }

    std::ifstream inFile(filepath);
    if (!inFile.is_open()) {
        return;
    }

    std::string line;
    for (int i = 0; i < TOTAL_PLAYABLE_MAPS && std::getline(inFile, line); ++i) {
        std::istringstream iss(line);
        int unlockedInt = 1;
        int completedInt = 0;
        float savedBest = -1.0f;
        int savedFrags = 0;
        int savedScore = 0;
        if (!(iss >> unlockedInt >> completedInt >> savedBest >> savedFrags)) {
            continue;
        }
        if (!(iss >> savedScore)) {
            savedScore = 0;
        }
        (void)unlockedInt;
        // All 3 mission maps are always unlocked & selectable from the start
        m_progress[i].unlocked = true;
        m_progress[i].completed = (completedInt != 0);
        if (std::isfinite(savedBest) && savedBest > 0.05f && savedBest < 36000.0f) {
            if (m_progress[i].bestTime <= 0.0f || savedBest < m_progress[i].bestTime) {
                m_progress[i].bestTime = savedBest;
            }
        }
        const int cap = DataFragmentManager::MAX_FRAGMENTS;
        m_progress[i].bestFragments = std::max(0, std::min(cap, savedFrags));
        m_progress[i].bestScore = std::max(0, savedScore);
    }
}

inline void MapManager::saveProgress(const char* filepath) const {
    if (filepath == nullptr) {
        return;
    }
    std::ofstream outFile(filepath, std::ios::trunc);
    if (!outFile.is_open()) {
        return;
    }
    for (int i = 0; i < TOTAL_PLAYABLE_MAPS; ++i) {
        outFile << 1 << " "
                << (m_progress[i].completed ? 1 : 0) << " "
                << m_progress[i].bestTime << " "
                << m_progress[i].bestFragments << " "
                << m_progress[i].bestScore << "\n";
    }
}

inline bool MapManager::isUnlocked(int index) const {
    return isValidIndex(index) && m_progress[index].unlocked;
}

inline bool MapManager::isCompleted(int index) const {
    return isValidIndex(index) && m_progress[index].completed;
}

inline const MapDefinition& MapManager::getMapDefinition(int index) const {
    if (!isValidIndex(index)) {
        return m_definitions[0];
    }
    return m_definitions[index];
}

inline const MapDefinition& MapManager::getActiveMapDefinition() const {
    return getMapDefinition(m_activeIndex);
}

inline const MapProgress& MapManager::getProgress(int index) const {
    if (!isValidIndex(index)) {
        return m_progress[0];
    }
    return m_progress[index];
}

inline bool MapManager::selectMap(int index) {
    if (!isValidIndex(index)) {
        return false;
    }
    m_selectedIndex = index;
    return m_progress[index].unlocked;
}

inline void MapManager::cycleSelection(int delta) {
    int next = (m_selectedIndex + delta) % TOTAL_PLAYABLE_MAPS;
    if (next < 0) {
        next += TOTAL_PLAYABLE_MAPS;
    }
    m_selectedIndex = next;
}

inline bool MapManager::hasNextUnlockedMap() const {
    const int nextIndex = m_activeIndex + 1;
    return isValidIndex(nextIndex) && m_progress[nextIndex].unlocked;
}

inline bool MapManager::loadMission(int index,
                                    Level& level,
                                    Player& player,
                                    Camera& camera,
                                    SecurityDrone& drone,
                                    DataFragmentManager& fragments) {
    if (!isUnlocked(index)) {
        return false;
    }

    const MapDefinition& def = m_definitions[index];
    m_activeIndex   = index;
    m_selectedIndex = index;

    level.loadFromDefinition(def);
    level.reset();
    level.respawnPlayer(player);

    camera.configure(def.camera);
    camera.snapTo(player.getX(), player.getY(), level.getMinX(), level.getMaxX());

    drone.configure(def.drone);
    drone.resetBehindPlayer(player);

    if (!def.collectibles.empty()) {
        fragments.configure(def.collectibles);
    } else {
        fragments.configure(def.fragments);
    }
    return true;
}

inline void MapManager::reloadCurrentMission(Level& level,
                                             Player& player,
                                             Camera& camera,
                                             SecurityDrone& drone,
                                             DataFragmentManager& fragments) {
    loadMission(m_activeIndex, level, player, camera, drone, fragments);
}

inline bool MapManager::loadNextMission(Level& level,
                                        Player& player,
                                        Camera& camera,
                                        SecurityDrone& drone,
                                        DataFragmentManager& fragments) {
    const int nextIndex = m_activeIndex + 1;
    if (!isUnlocked(nextIndex)) {
        return false;
    }
    return loadMission(nextIndex, level, player, camera, drone, fragments);
}

inline bool MapManager::recordMissionCompletion(int index,
                                                float clearTimeSeconds,
                                                int collectedFragments,
                                                const char* progressFile,
                                                int collectedScore) {
    if (!isValidIndex(index)) {
        return false;
    }

    m_progress[index].unlocked  = true;
    m_progress[index].completed = true;
    if (std::isfinite(clearTimeSeconds) && clearTimeSeconds > 0.05f && clearTimeSeconds < 36000.0f) {
        if (m_progress[index].bestTime <= 0.0f || clearTimeSeconds < m_progress[index].bestTime) {
            m_progress[index].bestTime = clearTimeSeconds;
        }
    }
    const int mapMaxFrags = (!m_definitions[index].collectibles.empty())
                                ? static_cast<int>(m_definitions[index].collectibles.size())
                                : DataFragmentManager::TOTAL_FRAGMENTS;
    const int clampedFrags = std::max(0, std::min(mapMaxFrags, collectedFragments));
    if (clampedFrags > m_progress[index].bestFragments) {
        m_progress[index].bestFragments = clampedFrags;
    }
    if (collectedScore > m_progress[index].bestScore) {
        m_progress[index].bestScore = collectedScore;
    }

    if (progressFile != nullptr) {
        saveProgress(progressFile);
    }
    return (index + 1 < TOTAL_PLAYABLE_MAPS);
}

namespace {

float appendWallShaft(MapDefinition& def, float approachEndX, float lowY, float highY) {
    // 88 px internal chute clearance matching proven vertical climb mechanics
    const float liftHeight = std::max(90.0f, highY - lowY);
    def.wallJumpSurfaces.push_back({ AABB{ approachEndX - 85.0f, lowY + 56.0f, 22.0f, liftHeight + 76.0f } });
    def.wallJumpSurfaces.push_back({ AABB{ approachEndX + 25.0f, lowY - 5.0f,  22.0f, liftHeight + 5.0f } });
    return approachEndX + 47.0f;
}

void appendCollapsingBridge(MapDefinition& def, float startX, float startY, int count,
                            float plateWidth, float gap, float dyPerStep,
                            float collapseDelay = 0.62f) {
    for (int i = 0; i < count; ++i) {
        const float px = startX + static_cast<float>(i) * (plateWidth + gap);
        const float py = startY + static_cast<float>(i) * dyPerStep;
        def.collapsingPlatforms.push_back(CollapsingPlatform{
            px, py, plateWidth, 16.0f, collapseDelay, 2.35f, CollapsingState::Solid, 0.0f
        });
    }
}

void appendCheckpoint(MapDefinition& def, float x, float y) {
    def.checkpoints.push_back(Checkpoint{ AABB{ x, y, 32.0f, 75.0f }, x + 16.0f, y, false });
}

} // namespace

inline MapDefinition MapManager::buildNeonDistrictMap() {
    MapDefinition def;
    def.id                 = MapId::NeonDistrict;
    def.theme              = MapTheme::NeonDistrict;
    def.title              = "MAP 01: NEON DISTRICT";
    def.sectorSubtitle     = "SECTOR 07 // NEON HORIZON RUN";
    def.description        = "High-rise cyberpunk skyline with dual skyways, trams, wall-jump shafts, and extraction run.";
    def.difficultyLabel    = "STANDARD";
    def.estimatedTimeLabel = "3-4 MIN";
    def.bestTimeFile       = Level::BEST_TIME_FILE;

    def.minX         = 0.0f;
    def.maxX         = 24500.0f;
    def.fallLimitY   = -90.0f;
    def.startX       = Player::DEFAULT_SPAWN_X;
    def.startY       = Player::DEFAULT_SPAWN_Y;
    def.defaultLives = Level::DEFAULT_LIVES;

    // -------------------------------------------------------------------------
    // SECTOR 1 (40..3250): Preserved Classic Opening Rooftops & 3 Original Shards
    // -------------------------------------------------------------------------
    def.platforms = {
        {   40.0f, 210.0f, 320.0f, 210.0f }, // Rooftop 1 [40..360]
        {  420.0f, 165.0f, 330.0f, 165.0f }, // Rooftop 2 [420..750]
        {  815.0f, 235.0f, 370.0f, 235.0f }, // Rooftop 3 [815..1185]
        { 1250.0f, 195.0f, 360.0f, 195.0f }, // Rooftop 4 & CP1 [1250..1610]
        { 1675.0f, 185.0f, 315.0f, 185.0f }, // Rooftop 5 & Shaft 1 [1675..1990]
        { 2049.0f, 310.0f, 371.0f, 310.0f }, // Rooftop 6 & CP2 [2049..2420]
        { 2485.0f, 220.0f, 335.0f, 220.0f }, // Rooftop 7 [2485..2820]
        { 2885.0f, 245.0f, 520.0f, 245.0f }  // Rooftop 8: Sector 2 Plaza Continuation [2885..3405]
    };

    def.obstacles = {
        { AABB{  210.0f, 238.0f, 70.0f, 34.0f }, ObstacleType::SlideBarrier },
        { AABB{  560.0f, 165.0f, 36.0f, 26.0f }, ObstacleType::LowObstacle },
        { AABB{  960.0f, 235.0f, 30.0f, 46.0f }, ObstacleType::StaticBarrier },
        { AABB{ 1765.0f, 213.0f, 75.0f, 34.0f }, ObstacleType::SlideBarrier },
        { AABB{ 2640.0f, 220.0f, 32.0f, 48.0f }, ObstacleType::StaticBarrier },
        { AABB{ 3120.0f, 245.0f, 32.0f, 44.0f }, ObstacleType::StaticBarrier }
    };

    def.hazards = {
        { AABB{ 1465.0f, 195.0f, 40.0f, 14.0f } },
        { AABB{ 2260.0f, 310.0f, 42.0f, 14.0f } }
    };

    def.wallJumpSurfaces = {
        { AABB{ 1915.0f, 240.0f, 22.0f, 200.0f } },
        { AABB{ 2025.0f, 180.0f, 24.0f, 130.0f } }
    };

    appendCheckpoint(def, 1350.0f, 195.0f);
    appendCheckpoint(def, 2135.0f, 310.0f);

    def.collectibles = {
        { 975.0f,  322.0f, 20.0f, CollectibleType::DataShard },
        { 1981.0f, 355.0f, 22.0f, CollectibleType::DataShard },
        { 2852.5f, 324.0f, 22.0f, CollectibleType::DataShard }
    };

    // -------------------------------------------------------------------------
    // SECTOR 2 (3480..7250): Neon Market, Split Skyway & Moving Hover-Tram
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 3480.0f, 270.0f, 650.0f, 270.0f }); // [3480..4130]
    appendCheckpoint(def, 3540.0f, 270.0f);
    def.obstacles.push_back({ AABB{ 3760.0f, 298.0f, 74.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.hazards.push_back({ AABB{ 3970.0f, 270.0f, 42.0f, 14.0f } });

    // Dual Route Split: Lower Conduit Decks vs Elevated Neon Skyway (+Energy Core +Access Key)
    def.platforms.push_back({ 4205.0f, 245.0f, 560.0f, 245.0f }); // Lower 1 [4205..4765]
    def.obstacles.push_back({ AABB{ 4395.0f, 245.0f, 36.0f, 26.0f }, ObstacleType::LowObstacle });
    def.hazards.push_back({ AABB{ 4610.0f, 245.0f, 18.0f, 90.0f }, HazardKind::TimedLaser, 2.8f, 0.4f, 0.45f, 0.95f, 0.0f, 0.0f });
    def.platforms.push_back({ 4840.0f, 255.0f, 540.0f, 255.0f }); // Lower 2 [4840..5380]
    def.obstacles.push_back({ AABB{ 5020.0f, 283.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.obstacles.push_back({ AABB{ 5225.0f, 255.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // Optional High Route above Sector 2
    def.platforms.push_back({ 4305.0f, 340.0f, 155.0f, 24.0f }); // Hop up (+95u from 245)
    def.platforms.push_back({ 4535.0f, 385.0f, 350.0f, 24.0f }); // High Skyway [4535..4885]
    def.collectibles.push_back({ 4710.0f, 442.0f, 22.0f, CollectibleType::EnergyCore });
    def.platforms.push_back({ 4960.0f, 355.0f, 370.0f, 24.0f }); // High Key Walk [4960..5330]
    def.collectibles.push_back({ 5145.0f, 415.0f, 22.0f, CollectibleType::AccessKey });

    // Merge -> Moving Hover-Tram 0 -> Tower Landing
    def.platforms.push_back({ 5455.0f, 265.0f, 460.0f, 265.0f }); // [5455..5915]
    def.obstacles.push_back({ AABB{ 5640.0f, 265.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.movingPlatforms.push_back({ 5960.0f, 265.0f, 6220.0f, 315.0f, 125.0f, 18.0f, 4.6f, 0.0f, 5960.0f, 265.0f, 0.0f, 0.0f, 0.0f });
    def.collectibles.push_back({ 6370.0f, 392.0f, 22.0f, CollectibleType::DataShard });
    def.platforms.push_back({ 6395.0f, 315.0f, 750.0f, 315.0f }); // [6395..7145]
    def.obstacles.push_back({ AABB{ 6620.0f, 343.0f, 78.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.obstacles.push_back({ AABB{ 6880.0f, 315.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // -------------------------------------------------------------------------
    // SECTOR 3 (7220..12100): Cyber-Plaza, Tall Wall-Jump Tower & Glass Run
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 7220.0f, 290.0f, 760.0f, 290.0f }); // [7220..7980]
    appendCheckpoint(def, 7285.0f, 290.0f);
    def.hazards.push_back({ AABB{ 7510.0f, 290.0f, 40.0f, 14.0f } });
    def.obstacles.push_back({ AABB{ 7725.0f, 318.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });

    // Vertical Neon Shaft 2 (290 -> 490)
    const float neonPostShaft2 = appendWallShaft(def, 7980.0f, 290.0f, 490.0f); // 8027
    def.platforms.push_back({ neonPostShaft2, 490.0f, 580.0f, 38.0f }); // [8027..8607]
    def.collectibles.push_back({ 7985.0f, 415.0f, 22.0f, CollectibleType::EnergyCore });
    def.obstacles.push_back({ AABB{ 8270.0f, 490.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });

    // Stepped Skyline Descent + Glass Panels + Moving Tram 1
    def.platforms.push_back({ 8685.0f, 405.0f, 480.0f, 405.0f }); // [8685..9165]
    def.obstacles.push_back({ AABB{ 8895.0f, 405.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });
    def.platforms.push_back({ 9245.0f, 320.0f, 520.0f, 320.0f }); // [9245..9765]
    def.obstacles.push_back({ AABB{ 9430.0f, 348.0f, 78.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.hazards.push_back({ AABB{ 9625.0f, 320.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.6f, 0.2f, 0.42f, 0.90f, 0.0f, 0.0f });

    def.movingPlatforms.push_back({ 9810.0f, 320.0f, 10075.0f, 275.0f, 125.0f, 18.0f, 4.6f, 0.0f, 9810.0f, 320.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 10245.0f, 275.0f, 640.0f, 275.0f }); // [10245..10885]
    appendCheckpoint(def, 10310.0f, 275.0f);
    def.hazards.push_back({ AABB{ 10540.0f, 275.0f, 42.0f, 14.0f } });

    // Dual Upper Glass Bridge vs Lower Conduit
    def.platforms.push_back({ 10960.0f, 250.0f, 850.0f, 250.0f }); // Lower [10960..11810]
    def.obstacles.push_back({ AABB{ 11185.0f, 278.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.obstacles.push_back({ AABB{ 11475.0f, 250.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.platforms.push_back({ 11020.0f, 340.0f, 185.0f, 24.0f }); // Optional upper step 1
    def.platforms.push_back({ 11280.0f, 395.0f, 440.0f, 24.0f }); // Optional upper glass beam [11280..11720]
    def.collectibles.push_back({ 11500.0f, 455.0f, 22.0f, CollectibleType::DataShard });
    def.platforms.push_back({ 11885.0f, 280.0f, 520.0f, 280.0f }); // [11885..12405]

    // -------------------------------------------------------------------------
    // SECTOR 4 (12480..17600): Synth Rail Chase & Collapsing Maintenance Span
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 12480.0f, 290.0f, 620.0f, 290.0f }); // [12480..13100]
    appendCheckpoint(def, 12545.0f, 290.0f);
    def.obstacles.push_back({ AABB{ 12770.0f, 290.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });
    def.hazards.push_back({ AABB{ 12960.0f, 290.0f, 40.0f, 14.0f } });

    def.platforms.push_back({ 13175.0f, 245.0f, 680.0f, 245.0f }); // [13175..13855]
    def.obstacles.push_back({ AABB{ 13370.0f, 273.0f, 78.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.obstacles.push_back({ AABB{ 13615.0f, 245.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });

    // Collapsing Maintenance Span (3 plates) -> Key Pickup
    appendCollapsingBridge(def, 13920.0f, 260.0f, 3, 98.0f, 56.0f, 12.0f, 0.65f); // [13920..14326]
    def.collectibles.push_back({ 14175.0f, 355.0f, 22.0f, CollectibleType::AccessKey });

    def.platforms.push_back({ 14395.0f, 285.0f, 720.0f, 285.0f }); // [14395..15115]
    def.hazards.push_back({ AABB{ 14635.0f, 285.0f, 18.0f, 90.0f }, HazardKind::TimedLaser, 2.7f, 0.0f, 0.44f, 0.90f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 14850.0f, 285.0f, 32.0f, 48.0f }, ObstacleType::StaticBarrier });

    def.movingPlatforms.push_back({ 15165.0f, 285.0f, 15455.0f, 340.0f, 125.0f, 18.0f, 4.6f, 0.0f, 15165.0f, 285.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 15625.0f, 340.0f, 640.0f, 340.0f }); // [15625..16265]
    appendCheckpoint(def, 15695.0f, 340.0f);
    def.obstacles.push_back({ AABB{ 15910.0f, 368.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });

    def.platforms.push_back({ 16340.0f, 275.0f, 620.0f, 275.0f }); // [16340..16960]
    def.collectibles.push_back({ 16655.0f, 365.0f, 22.0f, CollectibleType::EnergyCore });
    def.obstacles.push_back({ AABB{ 16640.0f, 275.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });
    def.platforms.push_back({ 17035.0f, 260.0f, 540.0f, 260.0f }); // [17035..17575]
    def.hazards.push_back({ AABB{ 17325.0f, 260.0f, 42.0f, 14.0f } });

    // -------------------------------------------------------------------------
    // SECTOR 5 (17650..24420): Blackout Substation & Neon Horizon Extraction
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 17650.0f, 290.0f, 660.0f, 290.0f }); // [17650..18310]
    def.obstacles.push_back({ AABB{ 17875.0f, 290.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.obstacles.push_back({ AABB{ 18065.0f, 318.0f, 75.0f, 34.0f }, ObstacleType::SlideBarrier });

    // Vertical Substation Wall-Jump Shaft 3 (290 -> 485)
    const float neonPostShaft3 = appendWallShaft(def, 18310.0f, 290.0f, 485.0f); // 18357
    def.platforms.push_back({ neonPostShaft3, 485.0f, 660.0f, 38.0f }); // [18357..19017]
    appendCheckpoint(def, 18425.0f, 485.0f);
    def.hazards.push_back({ AABB{ 18695.0f, 485.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.5f, 0.3f, 0.42f, 0.88f, 0.0f, 0.0f });

    // Elevated Stealth Overpass + Lower Deck
    def.platforms.push_back({ 19095.0f, 390.0f, 820.0f, 390.0f }); // Lower [19095..19915]
    def.obstacles.push_back({ AABB{ 19330.0f, 418.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.hazards.push_back({ AABB{ 19640.0f, 390.0f, 42.0f, 14.0f } });
    def.platforms.push_back({ 19155.0f, 480.0f, 210.0f, 24.0f }); // Optional beam 1
    def.platforms.push_back({ 19440.0f, 530.0f, 370.0f, 24.0f }); // Optional beam 2
    def.collectibles.push_back({ 19625.0f, 588.0f, 22.0f, CollectibleType::DataShard });

    // Final High-Speed Skyline Run to Extraction
    def.movingPlatforms.push_back({ 19965.0f, 390.0f, 20245.0f, 305.0f, 125.0f, 18.0f, 4.5f, 0.0f, 19965.0f, 390.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 20415.0f, 305.0f, 740.0f, 305.0f }); // [20415..21155]
    appendCheckpoint(def, 20480.0f, 305.0f);
    def.obstacles.push_back({ AABB{ 20755.0f, 305.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });
    def.obstacles.push_back({ AABB{ 20960.0f, 305.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });

    def.platforms.push_back({ 21230.0f, 260.0f, 650.0f, 260.0f }); // [21230..21880]
    def.obstacles.push_back({ AABB{ 21435.0f, 288.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.hazards.push_back({ AABB{ 21670.0f, 260.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.6f, 0.0f, 0.42f, 0.90f, 0.0f, 0.0f });

    appendCollapsingBridge(def, 21950.0f, 275.0f, 3, 98.0f, 54.0f, 10.0f, 0.62f); // [21950..22352]
    def.platforms.push_back({ 22425.0f, 295.0f, 680.0f, 295.0f }); // [22425..23105]
    def.obstacles.push_back({ AABB{ 22660.0f, 295.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.hazards.push_back({ AABB{ 22890.0f, 295.0f, 40.0f, 14.0f } });

    def.platforms.push_back({ 23180.0f, 265.0f, 620.0f, 265.0f }); // [23180..23800]
    def.obstacles.push_back({ AABB{ 23380.0f, 293.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.collectibles.push_back({ 23835.0f, 365.0f, 22.0f, CollectibleType::DataShard });
    def.platforms.push_back({ 23875.0f, 300.0f, 520.0f, 300.0f }); // Final Neon Extraction Tower [23875..24395]
    def.finishPoint = FinishPoint{ AABB{ 24235.0f, 300.0f, 50.0f, 96.0f } };

    def.camera.followVertical   = true;
    def.camera.followAnchorY    = 255.0f;
    def.camera.followSpeedY     = 8.0f;
    def.camera.minY             = 0.0f;
    def.camera.maxY             = 460.0f;

    def.drone = DroneConfig{};
    def.drone.maxAltitudeY = 920.0f;

    def.fragments[0] = def.collectibles[0];
    def.fragments[1] = def.collectibles[1];
    def.fragments[2] = def.collectibles[2];
    return def;
}

inline MapDefinition MapManager::buildIndustrialWastelandMap() {
    MapDefinition def;
    def.id                 = MapId::IndustrialWasteland;
    def.theme              = MapTheme::IndustrialWasteland;
    def.title              = "MAP 02: INDUSTRIAL WASTELAND";
    def.sectorSubtitle     = "SECTOR 12 // SMELTER MEGASTRUCTURE";
    def.description        = "Heavy crane lifts, collapsing slag catwalks, pressurized updraft vents, and upper girder routes.";
    def.difficultyLabel    = "ELEVATED";
    def.estimatedTimeLabel = "4-5 MIN";
    def.bestTimeFile       = "best_time_map2.txt";

    def.minX         = 0.0f;
    def.maxX         = 24900.0f;
    def.fallLimitY   = -90.0f;
    def.startX       = 95.0f;
    def.startY       = 200.0f;
    def.defaultLives = Level::DEFAULT_LIVES;

    // -------------------------------------------------------------------------
    // SECTOR 1 (40..3680): Intake Deck, Cranes, Collapsing Bridge & Foundry Lift
    // -------------------------------------------------------------------------
    def.platforms = {
        {   40.0f, 200.0f, 380.0f, 200.0f }, // Intake Deck [40..420]
        {  820.0f, 225.0f, 310.0f, 225.0f }, // Smelter Walkway [820..1130]
        { 1610.0f, 215.0f, 420.0f, 215.0f }, // Steam Hub [1610..2030]
        { 2245.0f, 320.0f, 370.0f, 320.0f }, // Upper Foundry [2245..2615]
        { 3175.0f, 250.0f, 600.0f, 250.0f }  // Foundry Transit & CP2 [3175..3775]
    };

    def.movingPlatforms = {
        {  465.0f, 195.0f,  655.0f, 235.0f, 115.0f, 18.0f, 4.6f, 0.00f,  465.0f, 195.0f, 0.0f, 0.0f, 0.0f },
        { 2075.0f, 205.0f, 2075.0f, 325.0f, 115.0f, 18.0f, 4.2f, 0.25f, 2075.0f, 205.0f, 0.0f, 0.0f, 0.0f },
        { 2665.0f, 290.0f, 2835.0f, 250.0f, 115.0f, 18.0f, 4.4f, 0.50f, 2665.0f, 290.0f, 0.0f, 0.0f, 0.0f }
    };

    appendCollapsingBridge(def, 1180.0f, 230.0f, 3, 95.0f, 45.0f, 0.0f, 0.65f);
    def.collapsingPlatforms[1].y = 242.0f;
    def.collapsingPlatforms.push_back({ 2995.0f, 250.0f, 95.0f, 16.0f, 0.58f, 2.40f, CollapsingState::Solid, 0.0f });

    def.obstacles = {
        { AABB{  325.0f, 228.0f, 68.0f, 34.0f }, ObstacleType::SlideBarrier },
        { AABB{  965.0f, 225.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle },
        { AABB{ 2385.0f, 348.0f, 82.0f, 36.0f }, ObstacleType::SlideBarrier },
        { AABB{ 2520.0f, 320.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier }
    };

    def.hazards = {
        { AABB{  240.0f, 200.0f, 44.0f, 56.0f }, HazardKind::SteamVent, 3.0f, 0.9f, 0.45f, 1.00f, 0.0f, 0.0f },
        { AABB{ 1790.0f, 215.0f, 42.0f, 58.0f }, HazardKind::SteamVent, 2.8f, 0.0f, 0.45f, 0.95f, 0.0f, 0.0f },
        { AABB{ 1915.0f, 215.0f, 42.0f, 58.0f }, HazardKind::SteamVent, 2.8f, 1.4f, 0.45f, 0.95f, 0.0f, 0.0f },
        { AABB{ 3295.0f, 250.0f, 44.0f, 56.0f }, HazardKind::SteamVent, 2.8f, 0.5f, 0.45f, 0.90f, 0.0f, 0.0f }
    };

    appendCheckpoint(def, 1650.0f, 215.0f);
    appendCheckpoint(def, 2275.0f, 320.0f);
    appendCheckpoint(def, 3465.0f, 250.0f);

    def.collectibles = {
        {  618.0f, 305.0f, 22.0f, CollectibleType::DataShard },
        { 1875.0f, 318.0f, 22.0f, CollectibleType::DataShard },
        { 3132.0f, 325.0f, 22.0f, CollectibleType::DataShard }
    };

    // -------------------------------------------------------------------------
    // SECTOR 2 (3850..8250): SteamBoost Updraft Boilers & High Girder Split
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 3850.0f, 240.0f, 820.0f, 240.0f }); // [3850..4670]
    def.hazards.push_back({ AABB{ 4040.0f, 240.0f, 46.0f, 145.0f }, HazardKind::SteamBoost, 2.8f, 0.0f, 0.30f, 1.90f, 0.0f, 0.0f, 800.0f });
    def.hazards.push_back({ AABB{ 4325.0f, 240.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.9f, 0.3f, 0.45f, 0.92f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 4480.0f, 268.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });

    // Optional High Overhead Girder Route reachable via SteamBoost 0
    def.platforms.push_back({ 4150.0f, 385.0f, 480.0f, 22.0f }); // [4150..4630]
    def.collectibles.push_back({ 4390.0f, 445.0f, 22.0f, CollectibleType::AccessKey });
    def.platforms.push_back({ 4705.0f, 405.0f, 380.0f, 22.0f }); // [4705..5085]
    def.collectibles.push_back({ 4895.0f, 462.0f, 22.0f, CollectibleType::DataShard });

    // Lower Collapsing Foundry Catwalk parallel under the girder route
    appendCollapsingBridge(def, 4735.0f, 245.0f, 2, 95.0f, 55.0f, 5.0f, 0.65f); // [4735..4980]
    def.platforms.push_back({ 5045.0f, 250.0f, 700.0f, 250.0f }); // [5045..5745]
    appendCheckpoint(def, 5190.0f, 250.0f);
    def.obstacles.push_back({ AABB{ 5430.0f, 250.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });

    def.movingPlatforms.push_back({ 5790.0f, 250.0f, 6050.0f, 290.0f, 125.0f, 18.0f, 4.6f, 0.0f, 5790.0f, 250.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 6225.0f, 290.0f, 740.0f, 290.0f }); // [6225..6965]
    def.hazards.push_back({ AABB{ 6450.0f, 290.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.8f, 0.8f, 0.45f, 0.90f, 0.0f, 0.0f });
    def.hazards.push_back({ AABB{ 6620.0f, 290.0f, 46.0f, 145.0f }, HazardKind::SteamBoost, 2.8f, 0.0f, 0.30f, 1.90f, 0.0f, 0.0f, 795.0f });
    def.platforms.push_back({ 6700.0f, 430.0f, 360.0f, 22.0f }); // [6700..7060]
    def.collectibles.push_back({ 6880.0f, 488.0f, 22.0f, CollectibleType::EnergyCore });
    def.platforms.push_back({ 7035.0f, 290.0f, 650.0f, 290.0f }); // [7035..7685]
    def.obstacles.push_back({ AABB{ 7280.0f, 290.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // -------------------------------------------------------------------------
    // SECTOR 3 (7760..12850): Twin Slag Cranes & 4-Panel Collapsing Chasm
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 7760.0f, 280.0f, 560.0f, 280.0f }); // [7760..8320]
    appendCheckpoint(def, 7830.0f, 280.0f);
    def.movingPlatforms.push_back({ 8370.0f, 275.0f, 8620.0f, 315.0f, 125.0f, 18.0f, 4.6f, 0.0f, 8370.0f, 275.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 8795.0f, 315.0f, 420.0f, 315.0f }); // [8795..9215]
    def.movingPlatforms.push_back({ 9265.0f, 315.0f, 9515.0f, 265.0f, 125.0f, 18.0f, 4.6f, 0.3f, 9265.0f, 315.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 9690.0f, 265.0f, 520.0f, 265.0f }); // [9690..10210]
    def.obstacles.push_back({ AABB{ 9910.0f, 293.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });

    appendCollapsingBridge(def, 10280.0f, 270.0f, 4, 96.0f, 52.0f, 0.0f, 0.65f); // [10280..10820]
    def.collectibles.push_back({ 10545.0f, 342.0f, 22.0f, CollectibleType::EnergyCore });

    def.platforms.push_back({ 10890.0f, 270.0f, 760.0f, 270.0f }); // [10890..11650]
    def.hazards.push_back({ AABB{ 11170.0f, 270.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.7f, 0.2f, 0.44f, 0.90f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 11385.0f, 270.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.platforms.push_back({ 11725.0f, 255.0f, 680.0f, 255.0f }); // [11725..12405]
    appendCheckpoint(def, 11795.0f, 255.0f);
    def.obstacles.push_back({ AABB{ 12095.0f, 255.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // -------------------------------------------------------------------------
    // SECTOR 4 (12480..17700): Turbine Tower Wall-Jump Shaft & Pipe Manifold
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 12480.0f, 255.0f, 540.0f, 255.0f }); // [12480..13020]
    def.hazards.push_back({ AABB{ 12720.0f, 283.0f, 18.0f, 88.0f } }); // guard strip check -> replace with SteamVent below
    def.hazards.pop_back();
    def.obstacles.push_back({ AABB{ 12695.0f, 283.0f, 76.0f, 34.0f }, ObstacleType::SlideBarrier });

    const float indPostShaft = appendWallShaft(def, 13020.0f, 255.0f, 465.0f); // 13067
    def.platforms.push_back({ indPostShaft, 465.0f, 720.0f, 36.0f }); // [13067..13787]
    def.collectibles.push_back({ 13420.0f, 530.0f, 22.0f, CollectibleType::DataShard });
    def.hazards.push_back({ AABB{ 13395.0f, 465.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.8f, 0.5f, 0.44f, 0.90f, 0.0f, 0.0f });

    def.platforms.push_back({ 13865.0f, 370.0f, 640.0f, 370.0f }); // [13865..14505]
    def.obstacles.push_back({ AABB{ 14140.0f, 370.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });
    def.platforms.push_back({ 14585.0f, 285.0f, 720.0f, 285.0f }); // [14585..15305]
    def.hazards.push_back({ AABB{ 14840.0f, 285.0f, 46.0f, 145.0f }, HazardKind::SteamBoost, 2.8f, 0.0f, 0.30f, 1.90f, 0.0f, 0.0f, 795.0f });
    def.platforms.push_back({ 14925.0f, 425.0f, 360.0f, 22.0f }); // High pipe spur [14925..15285]
    def.collectibles.push_back({ 15105.0f, 482.0f, 22.0f, CollectibleType::AccessKey });

    def.movingPlatforms.push_back({ 15355.0f, 285.0f, 15645.0f, 285.0f, 125.0f, 18.0f, 4.5f, 0.0f, 15355.0f, 285.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 15815.0f, 285.0f, 740.0f, 285.0f }); // [15815..16555]
    appendCheckpoint(def, 15885.0f, 285.0f);
    def.obstacles.push_back({ AABB{ 16160.0f, 313.0f, 78.0f, 34.0f }, ObstacleType::SlideBarrier });
    def.hazards.push_back({ AABB{ 16380.0f, 285.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.7f, 0.8f, 0.44f, 0.88f, 0.0f, 0.0f });

    def.platforms.push_back({ 16630.0f, 260.0f, 780.0f, 260.0f }); // [16630..17410]
    def.obstacles.push_back({ AABB{ 16915.0f, 260.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.obstacles.push_back({ AABB{ 17165.0f, 260.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // -------------------------------------------------------------------------
    // SECTOR 5 (17485..24800): Blast Furnace & Refinery Silo Extraction
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 17485.0f, 250.0f, 780.0f, 250.0f }); // [17485..18265]
    def.hazards.push_back({ AABB{ 17755.0f, 250.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.8f, 0.0f, 0.44f, 0.90f, 0.0f, 0.0f });
    def.hazards.push_back({ AABB{ 17930.0f, 250.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.8f, 1.4f, 0.44f, 0.90f, 0.0f, 0.0f });
    def.movingPlatforms.push_back({ 18315.0f, 240.0f, 18315.0f, 365.0f, 120.0f, 18.0f, 4.2f, 0.0f, 18315.0f, 240.0f, 0.0f, 0.0f, 0.0f });

    def.platforms.push_back({ 18490.0f, 365.0f, 700.0f, 365.0f }); // [18490..19190]
    appendCheckpoint(def, 18560.0f, 365.0f);
    def.obstacles.push_back({ AABB{ 18825.0f, 393.0f, 78.0f, 34.0f }, ObstacleType::SlideBarrier });

    def.platforms.push_back({ 19265.0f, 300.0f, 680.0f, 300.0f }); // [19265..19945]
    def.hazards.push_back({ AABB{ 19515.0f, 300.0f, 46.0f, 145.0f }, HazardKind::SteamBoost, 2.8f, 0.0f, 0.30f, 1.90f, 0.0f, 0.0f, 795.0f });
    def.platforms.push_back({ 19595.0f, 440.0f, 340.0f, 22.0f }); // Optional high furnace bridge [19595..19935]
    def.collectibles.push_back({ 19765.0f, 498.0f, 22.0f, CollectibleType::EnergyCore });

    def.movingPlatforms.push_back({ 19995.0f, 300.0f, 20275.0f, 265.0f, 125.0f, 18.0f, 4.6f, 0.0f, 19995.0f, 300.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 20445.0f, 265.0f, 740.0f, 265.0f }); // [20445..21185]
    def.obstacles.push_back({ AABB{ 20740.0f, 265.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.hazards.push_back({ AABB{ 20960.0f, 265.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.6f, 0.4f, 0.44f, 0.88f, 0.0f, 0.0f });

    appendCollapsingBridge(def, 21255.0f, 270.0f, 3, 96.0f, 52.0f, 0.0f, 0.62f); // [21255..21651]
    def.platforms.push_back({ 21720.0f, 270.0f, 720.0f, 270.0f }); // [21720..22440]
    appendCheckpoint(def, 21790.0f, 270.0f);
    def.obstacles.push_back({ AABB{ 22050.0f, 298.0f, 78.0f, 34.0f }, ObstacleType::SlideBarrier });

    def.platforms.push_back({ 22515.0f, 255.0f, 680.0f, 255.0f }); // [22515..23195]
    def.obstacles.push_back({ AABB{ 22815.0f, 255.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });
    def.movingPlatforms.push_back({ 23245.0f, 255.0f, 23515.0f, 290.0f, 125.0f, 18.0f, 4.5f, 0.0f, 23245.0f, 255.0f, 0.0f, 0.0f, 0.0f });
    def.collectibles.push_back({ 23650.0f, 362.0f, 22.0f, CollectibleType::DataShard });
    def.platforms.push_back({ 23685.0f, 290.0f, 920.0f, 290.0f }); // Refinery Extraction Silo [23685..24605]
    def.hazards.push_back({ AABB{ 23940.0f, 290.0f, 42.0f, 56.0f }, HazardKind::SteamVent, 2.6f, 0.6f, 0.42f, 0.85f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 24155.0f, 290.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.finishPoint = FinishPoint{ AABB{ 24420.0f, 290.0f, 52.0f, 96.0f } };

    def.camera.followVertical   = true;
    def.camera.followAnchorY    = 255.0f;
    def.camera.followSpeedY     = 8.0f;
    def.camera.minY             = 0.0f;
    def.camera.maxY             = 460.0f;

    def.drone = DroneConfig{};
    def.drone.followDistClose   = 175.0f;
    def.drone.followDistDefault = 230.0f;
    def.drone.followDistFar     = 280.0f;
    def.drone.maxAltitudeY      = 920.0f;
    def.drone.lockOnDuration    = 1.15f;
    def.drone.cooldownMin       = 1.90f;
    def.drone.cooldownMax       = 2.60f;
    def.drone.projectileSpeed   = 545.0f;

    def.fragments[0] = def.collectibles[0];
    def.fragments[1] = def.collectibles[1];
    def.fragments[2] = def.collectibles[2];
    return def;
}

inline MapDefinition MapManager::buildNexusSpireMap() {
    MapDefinition def;
    def.id                 = MapId::NexusSpire;
    def.theme              = MapTheme::NexusSpire;
    def.title              = "MAP 03: NEXUS CORPORATE SPIRE";
    def.sectorSubtitle     = "SECTOR 00 // ORBITAL ASCENT";
    def.description        = "Vertical elevator shafts, orbital gondolas, laser security gates, and Data-Core extraction.";
    def.difficultyLabel    = "HIGH THREAT";
    def.estimatedTimeLabel = "4-5 MIN";
    def.bestTimeFile       = "best_time_map3.txt";

    def.minX         = 0.0f;
    def.maxX         = 23600.0f;
    def.fallLimitY   = -90.0f;
    def.startX       = 95.0f;
    def.startY       = 180.0f;
    def.defaultLives = Level::DEFAULT_LIVES;

    // -------------------------------------------------------------------------
    // TIER 1 & 2 (40..3400): Plaza, Shaft Alpha, Skybridge Alpha, Gondola, Shaft Bravo
    // -------------------------------------------------------------------------
    def.platforms = {
        {   40.0f, 180.0f, 695.0f, 180.0f }, // Tier 1 Plaza [40..735]
        {  782.0f, 440.0f, 578.0f,  32.0f }, // Skybridge Alpha [782..1360]
        { 1765.0f, 510.0f, 445.0f,  32.0f }, // Skybridge Bravo [1765..2210]
        { 2257.0f, 760.0f, 423.0f,  36.0f }, // Executive Skybridge [2257..2680]
        { 3025.0f, 760.0f, 650.0f,  36.0f }  // Tier 3 Transit Deck [3025..3675]
    };

    def.movingPlatforms = {
        { 1405.0f, 435.0f, 1595.0f, 515.0f, 120.0f, 18.0f, 4.5f, 0.0f, 1405.0f, 435.0f, 0.0f, 0.0f, 0.0f }
    };

    def.collapsingPlatforms = {
        { 2725.0f, 760.0f, 96.0f, 16.0f, 0.58f, 2.30f, CollapsingState::Solid, 0.0f },
        { 2875.0f, 760.0f, 96.0f, 16.0f, 0.58f, 2.30f, CollapsingState::Solid, 0.0f }
    };

    def.obstacles = {
        { AABB{  430.0f, 180.0f, 34.0f, 28.0f }, ObstacleType::LowObstacle },
        { AABB{ 1145.0f, 468.0f, 76.0f, 32.0f }, ObstacleType::SlideBarrier },
        { AABB{ 3410.0f, 760.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle }
    };

    def.hazards = {
        { AABB{  290.0f, 180.0f, 18.0f, 92.0f }, HazardKind::TimedLaser, 2.8f, 0.4f, 0.45f, 1.00f, 0.0f, 0.0f },
        { AABB{ 1010.0f, 440.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.6f, 0.0f, 0.45f, 0.95f, 0.0f, 0.0f },
        { AABB{ 1945.0f, 510.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.6f, 0.0f, 0.42f, 0.95f, 0.0f, 0.0f },
        { AABB{ 2045.0f, 510.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.6f, 1.3f, 0.42f, 0.95f, 0.0f, 0.0f },
        { AABB{ 3160.0f, 760.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.4f, 0.0f, 0.40f, 0.85f, 0.0f, 0.0f }
    };

    def.wallJumpSurfaces = {
        { AABB{  650.0f, 236.0f, 22.0f, 230.0f } },
        { AABB{  760.0f, 175.0f, 22.0f, 265.0f } },
        { AABB{ 2125.0f, 566.0f, 22.0f, 225.0f } },
        { AABB{ 2235.0f, 505.0f, 22.0f, 255.0f } }
    };

    appendCheckpoint(def,  835.0f, 440.0f);
    appendCheckpoint(def, 1810.0f, 510.0f);
    appendCheckpoint(def, 2300.0f, 760.0f);

    def.collectibles = {
        {  716.0f, 372.0f, 22.0f, CollectibleType::DataShard },
        { 2191.0f, 702.0f, 22.0f, CollectibleType::DataShard },
        { 2850.0f, 830.0f, 22.0f, CollectibleType::DataShard }
    };

    // -------------------------------------------------------------------------
    // TIER 3 (3750..7650, y=760->1040): Twin Atrium, Security Bridge & Shaft Gamma
    // -------------------------------------------------------------------------
    def.platforms.push_back({ 3750.0f, 760.0f, 840.0f, 36.0f }); // Lower Atrium [3750..4590]
    def.hazards.push_back({ AABB{ 4015.0f, 760.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.5f, 0.0f, 0.42f, 0.88f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 4255.0f, 788.0f, 76.0f, 32.0f }, ObstacleType::SlideBarrier });

    // High-Risk Upper Atrium Security Beam
    def.platforms.push_back({ 3830.0f, 855.0f, 210.0f, 22.0f });
    def.platforms.push_back({ 4110.0f, 900.0f, 390.0f, 22.0f });
    def.collectibles.push_back({ 4305.0f, 958.0f, 22.0f, CollectibleType::AccessKey });

    def.movingPlatforms.push_back({ 4640.0f, 760.0f, 4900.0f, 845.0f, 125.0f, 18.0f, 4.6f, 0.0f, 4640.0f, 760.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 5075.0f, 845.0f, 720.0f, 34.0f }); // [5075..5795]
    appendCheckpoint(def, 5145.0f, 845.0f);
    def.hazards.push_back({ AABB{ 5420.0f, 845.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.5f, 0.4f, 0.40f, 0.88f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 5595.0f, 845.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // Shaft Gamma ascending 845 -> 1040
    const float spirePostGamma = appendWallShaft(def, 5795.0f, 845.0f, 1040.0f); // 5842
    def.platforms.push_back({ spirePostGamma, 1040.0f, 720.0f, 34.0f }); // [5842..6562]
    def.collectibles.push_back({ 5798.0f, 965.0f, 22.0f, CollectibleType::EnergyCore });
    def.obstacles.push_back({ AABB{ 6170.0f, 1068.0f, 78.0f, 32.0f }, ObstacleType::SlideBarrier });

    def.platforms.push_back({ 6635.0f, 1020.0f, 760.0f, 34.0f }); // [6635..7395]
    def.hazards.push_back({ AABB{ 6920.0f, 1020.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.4f, 0.0f, 0.40f, 0.85f, 0.0f, 0.0f });
    def.hazards.push_back({ AABB{ 7110.0f, 1020.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.4f, 1.2f, 0.40f, 0.85f, 0.0f, 0.0f });

    // -------------------------------------------------------------------------
    // TIER 4 (7465..13100, y=1020->1220): Orbital Shuttle & Fragile Glass Chasm
    // -------------------------------------------------------------------------
    appendCollapsingBridge(def, 7465.0f, 1025.0f, 3, 98.0f, 52.0f, 0.0f, 0.62f); // [7465..7863]
    def.collectibles.push_back({ 7660.0f, 1102.0f, 22.0f, CollectibleType::DataShard });
    def.platforms.push_back({ 7935.0f, 1025.0f, 700.0f, 34.0f }); // [7935..8635]
    appendCheckpoint(def, 8005.0f, 1025.0f);
    def.obstacles.push_back({ AABB{ 8315.0f, 1025.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });

    def.movingPlatforms.push_back({ 8685.0f, 1025.0f, 8985.0f, 1095.0f, 125.0f, 18.0f, 4.5f, 0.0f, 8685.0f, 1025.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 9160.0f, 1095.0f, 760.0f, 34.0f }); // [9160..9920]
    def.hazards.push_back({ AABB{ 9475.0f, 1095.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.4f, 0.5f, 0.40f, 0.86f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 9670.0f, 1095.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    // Dual Security Corridor + Upper Spire Beam
    def.platforms.push_back({ 9995.0f, 1080.0f, 860.0f, 34.0f }); // [9995..10855]
    def.obstacles.push_back({ AABB{ 10310.0f, 1108.0f, 76.0f, 32.0f }, ObstacleType::SlideBarrier });
    def.hazards.push_back({ AABB{ 10610.0f, 1080.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.5f, 0.2f, 0.40f, 0.85f, 0.0f, 0.0f });
    def.platforms.push_back({ 10075.0f, 1170.0f, 220.0f, 22.0f });
    def.platforms.push_back({ 10370.0f, 1215.0f, 390.0f, 22.0f });
    def.collectibles.push_back({ 10565.0f, 1272.0f, 22.0f, CollectibleType::AccessKey });

    // Shaft Delta climbing 1080 -> 1260
    const float spirePostDelta = appendWallShaft(def, 10855.0f, 1080.0f, 1260.0f); // 10902
    def.platforms.push_back({ spirePostDelta, 1260.0f, 740.0f, 34.0f }); // [10902..11642]
    appendCheckpoint(def, 10970.0f, 1260.0f);
    def.collectibles.push_back({ 11340.0f, 1340.0f, 22.0f, CollectibleType::EnergyCore });
    def.obstacles.push_back({ AABB{ 11325.0f, 1260.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    def.platforms.push_back({ 11715.0f, 1215.0f, 760.0f, 34.0f }); // [11715..12475]
    def.hazards.push_back({ AABB{ 12055.0f, 1215.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.3f, 0.0f, 0.40f, 0.84f, 0.0f, 0.0f });

    // -------------------------------------------------------------------------
    // TIER 5 (12545..23450, y=1215->1440): Spire Penthouse & Data-Core Helipad
    // -------------------------------------------------------------------------
    def.movingPlatforms.push_back({ 12545.0f, 1215.0f, 12835.0f, 1265.0f, 125.0f, 18.0f, 4.5f, 0.0f, 12545.0f, 1215.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 13010.0f, 1265.0f, 720.0f, 34.0f }); // [13010..13730]
    def.obstacles.push_back({ AABB{ 13310.0f, 1293.0f, 78.0f, 32.0f }, ObstacleType::SlideBarrier });

    appendCollapsingBridge(def, 13800.0f, 1265.0f, 3, 98.0f, 52.0f, 12.0f, 0.62f); // [13800..14198]
    def.collectibles.push_back({ 14050.0f, 1362.0f, 22.0f, CollectibleType::DataShard });

    def.platforms.push_back({ 14270.0f, 1290.0f, 760.0f, 34.0f }); // [14270..15030]
    appendCheckpoint(def, 14340.0f, 1290.0f);
    def.hazards.push_back({ AABB{ 14635.0f, 1290.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.4f, 0.4f, 0.40f, 0.85f, 0.0f, 0.0f });

    def.platforms.push_back({ 15105.0f, 1245.0f, 820.0f, 34.0f }); // [15105..15925]
    def.obstacles.push_back({ AABB{ 15435.0f, 1245.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });
    def.hazards.push_back({ AABB{ 15685.0f, 1245.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.4f, 1.1f, 0.40f, 0.85f, 0.0f, 0.0f });

    // Optional Outer Ridge with Energy Core 3 & Access Key 3
    def.platforms.push_back({ 15175.0f, 1340.0f, 210.0f, 22.0f });
    def.platforms.push_back({ 15460.0f, 1385.0f, 410.0f, 22.0f });
    def.collectibles.push_back({ 15665.0f, 1442.0f, 22.0f, CollectibleType::AccessKey });

    // Moving Gondola -> Shaft Epsilon (1245 -> 1420)
    def.movingPlatforms.push_back({ 15975.0f, 1245.0f, 16265.0f, 1280.0f, 125.0f, 18.0f, 4.4f, 0.0f, 15975.0f, 1245.0f, 0.0f, 0.0f, 0.0f });
    def.platforms.push_back({ 16440.0f, 1280.0f, 700.0f, 34.0f }); // [16440..17140]
    def.obstacles.push_back({ AABB{ 16770.0f, 1280.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    const float spirePostEps = appendWallShaft(def, 17140.0f, 1280.0f, 1420.0f); // 17187
    def.platforms.push_back({ spirePostEps, 1420.0f, 760.0f, 36.0f }); // [17187..17947]
    appendCheckpoint(def, 17255.0f, 1420.0f);
    def.collectibles.push_back({ 17620.0f, 1495.0f, 22.0f, CollectibleType::EnergyCore });
    def.obstacles.push_back({ AABB{ 17600.0f, 1420.0f, 36.0f, 28.0f }, ObstacleType::LowObstacle });

    // Vault Corridor & Extraction Helipad
    def.platforms.push_back({ 18020.0f, 1390.0f, 840.0f, 34.0f }); // [18020..18860]
    def.hazards.push_back({ AABB{ 18290.0f, 1390.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.3f, 0.0f, 0.38f, 0.82f, 0.0f, 0.0f });
    def.hazards.push_back({ AABB{ 18480.0f, 1390.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.3f, 1.15f, 0.38f, 0.82f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 18655.0f, 1418.0f, 76.0f, 32.0f }, ObstacleType::SlideBarrier });

    def.platforms.push_back({ 18935.0f, 1390.0f, 720.0f, 34.0f }); // [18935..19655]
    def.movingPlatforms.push_back({ 19705.0f, 1390.0f, 19985.0f, 1440.0f, 125.0f, 18.0f, 4.4f, 0.0f, 19705.0f, 1390.0f, 0.0f, 0.0f, 0.0f });

    def.platforms.push_back({ 20160.0f, 1440.0f, 780.0f, 36.0f }); // [20160..20940]
    appendCheckpoint(def, 20230.0f, 1440.0f);
    def.obstacles.push_back({ AABB{ 20555.0f, 1440.0f, 32.0f, 46.0f }, ObstacleType::StaticBarrier });

    appendCollapsingBridge(def, 21010.0f, 1440.0f, 3, 98.0f, 52.0f, 0.0f, 0.62f); // [21010..21408]
    def.platforms.push_back({ 21480.0f, 1440.0f, 760.0f, 36.0f }); // [21480..22240]
    def.hazards.push_back({ AABB{ 21780.0f, 1440.0f, 18.0f, 88.0f }, HazardKind::TimedLaser, 2.2f, 0.0f, 0.38f, 0.82f, 0.0f, 0.0f });
    def.obstacles.push_back({ AABB{ 21985.0f, 1468.0f, 76.0f, 32.0f }, ObstacleType::SlideBarrier });

    def.platforms.push_back({ 22315.0f, 1440.0f, 540.0f, 36.0f }); // [22315..22855]
    def.collectibles.push_back({ 22890.0f, 1518.0f, 22.0f, CollectibleType::DataShard });
    def.platforms.push_back({ 22930.0f, 1440.0f, 520.0f, 38.0f }); // Data-Core Extraction Helipad [22930..23450]
    def.finishPoint = FinishPoint{ AABB{ 23245.0f, 1440.0f, 52.0f, 96.0f } };

    def.camera.followVertical   = true;
    def.camera.followAnchorY    = 230.0f;
    def.camera.followSpeedY     = 9.0f;
    def.camera.minY             = 0.0f;
    def.camera.maxY             = 1280.0f;

    def.drone.enabled             = true;
    def.drone.followDistClose     = 165.0f;
    def.drone.followDistDefault   = 215.0f;
    def.drone.followDistFar       = 265.0f;
    def.drone.hoverOffsetY        = 50.0f;
    def.drone.minAltitudeY        = 125.0f;
    def.drone.maxAltitudeY        = 1850.0f;
    def.drone.lockOnDuration      = 1.00f;
    def.drone.lockOnFreezeWindow  = 0.22f;
    def.drone.cooldownMin         = 1.65f;
    def.drone.cooldownMax         = 2.30f;
    def.drone.projectileSpeed     = 590.0f;
    def.drone.maxChaseSpeedX      = 320.0f;

    def.fragments[0] = def.collectibles[0];
    def.fragments[1] = def.collectibles[1];
    def.fragments[2] = def.collectibles[2];
    return def;
}

} // namespace Rooftop

#endif // MAP_MANAGER_CPP_INCLUDED
