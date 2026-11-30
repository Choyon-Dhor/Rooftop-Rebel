#ifndef CAMERA_CPP_INCLUDED
#define CAMERA_CPP_INCLUDED

#include "Camera.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>

namespace Rooftop {

inline Camera::Camera(float viewportWidth, float viewportHeight)
    : m_x(0.0f),
      m_y(0.0f),
      m_viewportWidth(viewportWidth),
      m_viewportHeight(viewportHeight),
      m_followThresholdX(DEFAULT_FOLLOW_THRESHOLD_X),
      m_followSpeed(DEFAULT_FOLLOW_SPEED),
      m_config() {
}

inline void Camera::reset() {
    m_x = 0.0f;
    m_y = m_config.minY;
}

inline void Camera::configure(const CameraConfig& config) {
    m_config           = config;
    m_followThresholdX = config.followThresholdX;
    m_followSpeed      = config.followSpeedX;
    m_y                = config.minY;
}

inline float Camera::computeClampedTargetX(float playerX, float levelMinX, float levelMaxX) const {
    float desiredX = levelMinX;
    if (playerX > m_followThresholdX) {
        desiredX = playerX - m_followThresholdX;
    }

    const float maxCameraX = std::max(levelMinX, levelMaxX - m_viewportWidth);
    return std::max(levelMinX, std::min(desiredX, maxCameraX));
}

inline float Camera::computeClampedTargetY(float playerY) const {
    if (!m_config.followVertical) {
        return m_config.minY;
    }
    const float desiredY   = playerY - m_config.followAnchorY;
    const float maxCameraY = std::max(m_config.minY, m_config.maxY);
    return std::max(m_config.minY, std::min(desiredY, maxCameraY));
}

inline void Camera::update(float playerX, float dt, float levelMinX, float levelMaxX) {
    const float targetX = computeClampedTargetX(playerX, levelMinX, levelMaxX);

    if (dt <= 0.0f) {
        return;
    }

    // Smooth horizontal follow without excessive lag
    const float alpha = std::min(1.0f, m_followSpeed * dt);
    m_x += (targetX - m_x) * alpha;

    // Snap when sub-pixel close to avoid micro-jitter
    if (std::fabs(targetX - m_x) < 0.05f) {
        m_x = targetX;
    }

    const float maxCameraX = std::max(levelMinX, levelMaxX - m_viewportWidth);
    m_x = std::max(levelMinX, std::min(m_x, maxCameraX));
}

inline void Camera::update(float playerX, float playerY, float dt, float levelMinX, float levelMaxX) {
    update(playerX, dt, levelMinX, levelMaxX);
    if (dt <= 0.0f) {
        return;
    }

    if (!m_config.followVertical) {
        m_y = m_config.minY;
        return;
    }

    const float targetY = computeClampedTargetY(playerY);
    const float alphaY  = std::min(1.0f, m_config.followSpeedY * dt);
    m_y += (targetY - m_y) * alphaY;
    if (std::fabs(targetY - m_y) < 0.05f) {
        m_y = targetY;
    }
    const float maxCameraY = std::max(m_config.minY, m_config.maxY);
    m_y = std::max(m_config.minY, std::min(m_y, maxCameraY));
}

inline void Camera::snapTo(float playerX, float levelMinX, float levelMaxX) {
    m_x = computeClampedTargetX(playerX, levelMinX, levelMaxX);
}

inline void Camera::snapTo(float playerX, float playerY, float levelMinX, float levelMaxX) {
    snapTo(playerX, levelMinX, levelMaxX);
    m_y = computeClampedTargetY(playerY);
}

inline void Camera::applyWorldTransform() const {
    glTranslatef(-m_x, -m_y, 0.0f);
}

} // namespace Rooftop

#endif // CAMERA_CPP_INCLUDED
