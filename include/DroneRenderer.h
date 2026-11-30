#ifndef DRONE_RENDERER_H
#define DRONE_RENDERER_H

#include "CityRenderer.h"
#include "Drone.h"

namespace Rooftop {

class DroneRenderer {
public:
    static void draw(const SecurityDrone& drone);
    static void drawHUD(const SecurityDrone& drone,
                        const Player& player,
                        float cameraX,
                        GameState state);

private:
    static void drawQuadLocal(float x1, float y1, float x2, float y2,
                              float x3, float y3, float x4, float y4,
                              float z, const Color& color);
    static void drawRectLocal(float x, float y, float w, float h, float z, const Color& color);
    static void drawSearchlight(const SecurityDrone& drone);
    static void drawRotorUnit(float offsetX, float offsetY, float z,
                              float scale, float propAngleDeg,
                              float hoverTime, bool alertMode);
    static void drawChassisAndSensor(const SecurityDrone& drone);
    static void drawTargetingLaser(const SecurityDrone& drone);
    static void drawProjectile(const DroneProjectile& proj, float time);
    static void drawParticles(const SecurityDrone& drone);
};

} // namespace Rooftop

#include "../src/DroneRenderer.cpp"

#endif // DRONE_RENDERER_H
