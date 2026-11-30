#ifndef DATA_FRAGMENT_H
#define DATA_FRAGMENT_H

#include "Player.h"
#include "MapDefinition.h"

namespace Rooftop {

struct DataFragment {
    float x;
    float y;
    float radius;
    CollectibleType type;
    bool collected;

    DataFragment()
        : x(0.0f), y(0.0f), radius(22.0f), type(CollectibleType::DataShard), collected(false) {}

    DataFragment(float fx, float fy, float fradius = 22.0f, CollectibleType ftype = CollectibleType::DataShard)
        : x(fx), y(fy), radius(fradius), type(ftype), collected(false) {}

    AABB getPickupBounds() const {
        return AABB{ x - radius, y - radius, radius * 2.0f, radius * 2.0f };
    }
};

struct FragmentParticle {
    float x;
    float y;
    float vx;
    float vy;
    float size;
    float life;
    float maxLife;
    bool isMagenta;
    bool active;

    FragmentParticle()
        : x(0.0f),
          y(0.0f),
          vx(0.0f),
          vy(0.0f),
          size(2.5f),
          life(0.0f),
          maxLife(0.4f),
          isMagenta(false),
          active(false) {}
};

struct FragmentBurstWave {
    float x;
    float y;
    float age;
    float duration;
    bool active;

    FragmentBurstWave()
        : x(0.0f), y(0.0f), age(0.0f), duration(0.45f), active(false) {}
};

class DataFragmentManager {
public:
    static constexpr int   TOTAL_FRAGMENTS        = 3;
    static constexpr int   MAX_FRAGMENTS          = 16;
    static constexpr int   MAX_FRAGMENT_PARTICLES = 48;
    static constexpr float NOTICE_DURATION        = 2.2f;

    DataFragmentManager();

    // Configure per-map data fragment locations & reset collected state
    void configure(const DataFragmentConfig configs[TOTAL_FRAGMENTS]);
    void configure(const std::vector<DataFragmentConfig>& configs);

    // Resets all fragments to uncollected (called on game start / full run restart)
    void reset();

    // Clears burst particles, shockwaves, and notification banners without resetting collected progress
    void clearTransientEffects();

    // Advances fragment animation, collection proximity checks, and burst effects (call only during Playing)
    void update(const Player& player, float deltaTime);

    int getCollectedCount() const { return m_collectedCount; }
    int getTotalCount() const { return m_totalCount; }
    int getCollectedCount(CollectibleType type) const;
    int getTotalCount(CollectibleType type) const;
    int getTotalScore() const { return m_score; }
    bool areAllCollected() const { return m_totalCount > 0 && m_collectedCount >= m_totalCount; }

    bool consumeJustCollected(CollectibleType& outType);
    const char* getNoticeText() const;
    CollectibleType getLastCollectedType() const { return m_lastCollectedType; }

    bool isCollected(int index) const;
    const DataFragment* getFragments() const { return m_fragments; }
    float getAnimTime() const { return m_animTime; }
    float getNoticeTimer() const { return m_noticeTimer; }
    const FragmentParticle* getParticles() const { return m_particles; }
    const FragmentBurstWave& getBurstWave() const { return m_burstWave; }

private:
    float nextRand01();
    void spawnCollectionBurst(float x, float y, CollectibleType type);
    void updateEffects(float dt);

    DataFragmentConfig m_configs[MAX_FRAGMENTS];
    DataFragment m_fragments[MAX_FRAGMENTS];
    int m_totalCount;
    int m_collectedCount;
    int m_score;
    bool m_justCollected;
    CollectibleType m_lastCollectedType;
    float m_animTime;
    float m_noticeTimer;

    FragmentBurstWave m_burstWave;
    FragmentParticle m_particles[MAX_FRAGMENT_PARTICLES];
    int m_particleHead;
    unsigned int m_rngSeed;
};

} // namespace Rooftop

#include "../src/DataFragment.cpp"

#endif // DATA_FRAGMENT_H
