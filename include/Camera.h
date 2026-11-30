#ifndef CAMERA_H
#define CAMERA_H

#include "MapDefinition.h"

namespace Rooftop {

class Camera {
public:
    static constexpr float DEFAULT_VIEWPORT_WIDTH  = 1000.0f;
    static constexpr float DEFAULT_VIEWPORT_HEIGHT = 600.0f;
    static constexpr float DEFAULT_FOLLOW_THRESHOLD_X = 380.0f;
    static constexpr float DEFAULT_FOLLOW_SPEED       = 12.0f;

    Camera(float viewportWidth = DEFAULT_VIEWPORT_WIDTH,
           float viewportHeight = DEFAULT_VIEWPORT_HEIGHT);

    void reset();
    void configure(const CameraConfig& config);

    // Smoothly follow the player horizontally after passing the initial threshold,
    // clamping camera bounds within [levelMinX, levelMaxX - viewportWidth].
    void update(float playerX, float dt, float levelMinX, float levelMaxX);

    // Full 2D smooth follow (horizontal + vertical when enabled by active map CameraConfig)
    void update(float playerX, float playerY, float dt, float levelMinX, float levelMaxX);

    // Immediately position camera for a given player X (clamped to level bounds)
    void snapTo(float playerX, float levelMinX, float levelMaxX);

    // Immediately position camera in both X and Y for a given player position
    void snapTo(float playerX, float playerY, float levelMinX, float levelMaxX);

    // Apply world-to-camera transformation to the current OpenGL ModelView matrix
    void applyWorldTransform() const;

    float getX() const { return m_x; }
    float getY() const { return m_y; }
    float getViewportWidth() const { return m_viewportWidth; }
    float getViewportHeight() const { return m_viewportHeight; }
    float getFollowThresholdX() const { return m_followThresholdX; }

private:
    float computeClampedTargetX(float playerX, float levelMinX, float levelMaxX) const;
    float computeClampedTargetY(float playerY) const;

    float m_x;
    float m_y;
    float m_viewportWidth;
    float m_viewportHeight;
    float m_followThresholdX;
    float m_followSpeed;
    CameraConfig m_config;
};

} // namespace Rooftop

#include "../src/Camera.cpp"

#endif // CAMERA_H
