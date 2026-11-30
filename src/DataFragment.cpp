#ifndef DATA_FRAGMENT_CPP_INCLUDED
#define DATA_FRAGMENT_CPP_INCLUDED

#include "DataFragment.h"
#include "Physics.h"
#include <algorithm>
#include <cmath>

namespace Rooftop {

namespace {
    constexpr float FRAG_TWO_PI = 6.2831853f;
}

inline DataFragmentManager::DataFragmentManager()
    : m_totalCount(TOTAL_FRAGMENTS),
      m_collectedCount(0),
      m_score(0),
      m_justCollected(false),
      m_lastCollectedType(CollectibleType::DataShard),
      m_animTime(0.0f),
      m_noticeTimer(0.0f),
      m_particleHead(0),
      m_rngSeed(4242u) {
    m_configs[0] = DataFragmentConfig{ 975.0f,  322.0f, 20.0f, CollectibleType::DataShard };
    m_configs[1] = DataFragmentConfig{ 1981.0f, 355.0f, 22.0f, CollectibleType::DataShard };
    m_configs[2] = DataFragmentConfig{ 2852.5f, 324.0f, 22.0f, CollectibleType::DataShard };
    reset();
}

inline void DataFragmentManager::configure(const DataFragmentConfig configs[TOTAL_FRAGMENTS]) {
    if (configs == nullptr) {
        return;
    }
    m_totalCount = TOTAL_FRAGMENTS;
    for (int i = 0; i < TOTAL_FRAGMENTS; ++i) {
        m_configs[i] = configs[i];
    }
    reset();
}

inline void DataFragmentManager::configure(const std::vector<DataFragmentConfig>& configs) {
    if (configs.empty()) {
        return;
    }
    const int maxAllowed = MAX_FRAGMENTS;
    m_totalCount = std::min(static_cast<int>(configs.size()), maxAllowed);
    for (int i = 0; i < m_totalCount; ++i) {
        m_configs[i] = configs[static_cast<size_t>(i)];
    }
    reset();
}

inline void DataFragmentManager::reset() {
    for (int i = 0; i < m_totalCount; ++i) {
        m_fragments[i] = DataFragment(m_configs[i].x, m_configs[i].y, m_configs[i].radius, m_configs[i].type);
    }
    for (int i = m_totalCount; i < MAX_FRAGMENTS; ++i) {
        m_fragments[i] = DataFragment();
        m_fragments[i].collected = true;
    }

    m_collectedCount    = 0;
    m_score             = 0;
    m_justCollected     = false;
    m_lastCollectedType = CollectibleType::DataShard;
    m_animTime          = 0.0f;
    m_rngSeed           = 4242u;
    clearTransientEffects();
}

inline void DataFragmentManager::clearTransientEffects() {
    m_noticeTimer      = 0.0f;
    m_justCollected    = false;
    m_burstWave.active = false;
    m_burstWave.age    = 0.0f;
    m_particleHead     = 0;

    for (int i = 0; i < MAX_FRAGMENT_PARTICLES; ++i) {
        m_particles[i].active = false;
        m_particles[i].life   = 0.0f;
    }
}

inline bool DataFragmentManager::isCollected(int index) const {
    if (index < 0 || index >= m_totalCount) {
        return false;
    }
    return m_fragments[index].collected;
}

inline int DataFragmentManager::getCollectedCount(CollectibleType type) const {
    int count = 0;
    for (int i = 0; i < m_totalCount; ++i) {
        if (m_fragments[i].collected && m_fragments[i].type == type) {
            ++count;
        }
    }
    return count;
}

inline int DataFragmentManager::getTotalCount(CollectibleType type) const {
    int count = 0;
    for (int i = 0; i < m_totalCount; ++i) {
        if (m_fragments[i].type == type) {
            ++count;
        }
    }
    return count;
}

inline bool DataFragmentManager::consumeJustCollected(CollectibleType& outType) {
    if (!m_justCollected) {
        return false;
    }
    outType = m_lastCollectedType;
    m_justCollected = false;
    return true;
}

inline const char* DataFragmentManager::getNoticeText() const {
    switch (m_lastCollectedType) {
        case CollectibleType::EnergyCore: return "ENERGY CORE // +1 LIFE & BOOST";
        case CollectibleType::AccessKey:  return "NEXUS ACCESS KEY // DRONE JAMMED";
        case CollectibleType::DataShard:
        default:                          return "DATA FRAGMENT SECURED";
    }
}

inline float DataFragmentManager::nextRand01() {
    m_rngSeed = m_rngSeed * 1664525u + 1013904223u;
    return static_cast<float>((m_rngSeed >> 8) & 0xFFFFu) / 65535.0f;
}

inline void DataFragmentManager::spawnCollectionBurst(float x, float y, CollectibleType type) {
    m_burstWave.x        = x;
    m_burstWave.y        = y;
    m_burstWave.age      = 0.0f;
    m_burstWave.duration = 0.45f;
    m_burstWave.active   = true;

    constexpr int BURST_COUNT = 18;
    for (int i = 0; i < BURST_COUNT; ++i) {
        FragmentParticle& p = m_particles[m_particleHead];
        m_particleHead = (m_particleHead + 1) % MAX_FRAGMENT_PARTICLES;

        const float baseAngle = (FRAG_TWO_PI * static_cast<float>(i)) / static_cast<float>(BURST_COUNT);
        const float angle     = baseAngle + (nextRand01() - 0.5f) * 0.25f;
        const float speed     = 85.0f + nextRand01() * 145.0f;

        p.active    = true;
        p.isMagenta = (type == CollectibleType::AccessKey) ? (i % 2 == 0) : (i % 3 == 0);
        p.x         = x + std::cos(angle) * 4.0f;
        p.y         = y + std::sin(angle) * 4.0f;
        p.vx        = std::cos(angle) * speed;
        p.vy        = std::sin(angle) * speed + 24.0f;
        p.size      = 2.6f + nextRand01() * 2.4f;
        p.maxLife   = 0.34f + nextRand01() * 0.24f;
        p.life      = p.maxLife;
    }
}

inline void DataFragmentManager::updateEffects(float dt) {
    if (m_noticeTimer > 0.0f) {
        m_noticeTimer = std::max(0.0f, m_noticeTimer - dt);
    }

    if (m_burstWave.active) {
        m_burstWave.age += dt;
        if (m_burstWave.age >= m_burstWave.duration) {
            m_burstWave.active = false;
        }
    }

    for (int i = 0; i < MAX_FRAGMENT_PARTICLES; ++i) {
        FragmentParticle& p = m_particles[i];
        if (!p.active) {
            continue;
        }
        p.x    += p.vx * dt;
        p.y    += p.vy * dt;
        p.vx   *= std::max(0.0f, 1.0f - 2.2f * dt);
        p.vy   -= 180.0f * dt;
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.active = false;
        }
    }
}

inline void DataFragmentManager::update(const Player& player, float deltaTime) {
    if (deltaTime <= 0.0f) {
        return;
    }

    const float dt = (deltaTime > Physics::MAX_DELTA_TIME)
                         ? Physics::MAX_DELTA_TIME
                         : deltaTime;

    m_animTime += dt;
    updateEffects(dt);

    // Reliable circle-vs-AABB overlap test against the active player collision hitbox
    const AABB box = player.getHitbox();
    for (int i = 0; i < m_totalCount; ++i) {
        DataFragment& frag = m_fragments[i];
        if (frag.collected) {
            continue;
        }

        const float closestX = std::max(box.left(), std::min(frag.x, box.right()));
        const float closestY = std::max(box.bottom(), std::min(frag.y, box.top()));
        const float dx       = frag.x - closestX;
        const float dy       = frag.y - closestY;
        const float distSq   = dx * dx + dy * dy;

        if (distSq <= frag.radius * frag.radius) {
            frag.collected = true;
            if (m_collectedCount < m_totalCount) {
                m_collectedCount++;
            }
            m_lastCollectedType = frag.type;
            m_justCollected     = true;
            if (frag.type == CollectibleType::AccessKey) {
                m_score += 400;
            } else if (frag.type == CollectibleType::EnergyCore) {
                m_score += 250;
            } else {
                m_score += 150;
            }
            m_noticeTimer = NOTICE_DURATION;
            spawnCollectionBurst(frag.x, frag.y, frag.type);
        }
    }
}

} // namespace Rooftop

#endif // DATA_FRAGMENT_CPP_INCLUDED
