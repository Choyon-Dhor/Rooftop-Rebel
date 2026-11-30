#ifndef MAP_MANAGER_H
#define MAP_MANAGER_H

#include "MapDefinition.h"
#include "Level.h"
#include "Player.h"
#include "Camera.h"
#include "Drone.h"
#include "DataFragment.h"

namespace Rooftop {

struct MapProgress {
    bool  unlocked      = true;
    bool  completed     = false;
    float bestTime      = -1.0f;
    int   bestFragments = 0;
    int   bestScore     = 0;
};

class MapManager {
public:
    static constexpr const char* DEFAULT_PROGRESS_FILE = "campaign_progress.txt";

    MapManager();

    void resetAllProgress();
    void loadProgress(const char* filepath = DEFAULT_PROGRESS_FILE);
    void saveProgress(const char* filepath = DEFAULT_PROGRESS_FILE) const;

    int getMapCount() const { return TOTAL_PLAYABLE_MAPS; }
    int getSelectedIndex() const { return m_selectedIndex; }
    int getActiveIndex() const { return m_activeIndex; }

    bool isValidIndex(int index) const { return index >= 0 && index < TOTAL_PLAYABLE_MAPS; }
    bool isUnlocked(int index) const;
    bool isCompleted(int index) const;

    const MapDefinition& getMapDefinition(int index) const;
    const MapDefinition& getActiveMapDefinition() const;
    const MapProgress& getProgress(int index) const;

    bool selectMap(int index);
    void cycleSelection(int delta);
    bool hasNextUnlockedMap() const;

    bool loadMission(int index,
                     Level& level,
                     Player& player,
                     Camera& camera,
                     SecurityDrone& drone,
                     DataFragmentManager& fragments);

    void reloadCurrentMission(Level& level,
                              Player& player,
                              Camera& camera,
                              SecurityDrone& drone,
                              DataFragmentManager& fragments);

    bool loadNextMission(Level& level,
                         Player& player,
                         Camera& camera,
                         SecurityDrone& drone,
                         DataFragmentManager& fragments);

    // Records mission clear, updates best time / fragments / score.
    bool recordMissionCompletion(int index,
                                 float clearTimeSeconds,
                                 int collectedFragments,
                                 const char* progressFile = DEFAULT_PROGRESS_FILE,
                                 int collectedScore = 0);

private:
    void initDefinitions();
    void syncBestTimeFromFile(int index);
    static MapDefinition buildNeonDistrictMap();
    static MapDefinition buildIndustrialWastelandMap();
    static MapDefinition buildNexusSpireMap();

    MapDefinition m_definitions[TOTAL_PLAYABLE_MAPS];
    MapProgress   m_progress[TOTAL_PLAYABLE_MAPS];
    int m_selectedIndex;
    int m_activeIndex;
};

} // namespace Rooftop

#include "../src/MapManager.cpp"

#endif // MAP_MANAGER_H
