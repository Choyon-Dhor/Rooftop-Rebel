#ifndef CITY_RENDERER_H
#define CITY_RENDERER_H

#include <GL/freeglut.h>
#include "Level.h"
#include <cstddef>

namespace Rooftop {

struct Color {
    float r, g, b, a;
    Color(float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f)
        : r(r), g(g), b(b), a(a) {}
};

struct RainDrop {
    float x;
    float y;
    float speedY;
    float speedX;
    float length;
    float alpha;
    bool nearLayer;
};

struct FlyingVehicle {
    float worldX;
    float y;
    float speedX;
    float length;
    int laneIndex;
    bool cyanLead;
};

struct AmbientSpark {
    float x;
    float y;
    float vy;
    float phase;
    float size;
    bool magentaTint;
};

struct CityVisualState {
    static constexpr int MAX_RAIN_DROPS     = 140;
    static constexpr int MAX_TRAFFIC_UNITS  = 14;
    static constexpr int MAX_AMBIENT_SPARKS = 36;

    RainDrop rain[MAX_RAIN_DROPS];
    FlyingVehicle traffic[MAX_TRAFFIC_UNITS];
    AmbientSpark sparks[MAX_AMBIENT_SPARKS];

    float envTime;
    float lastFrameDt;
    bool envUpdatedThisFrame;
    bool initialized;
    unsigned int rngSeed;
    MapTheme theme;

    CityVisualState()
        : envTime(0.0f),
          lastFrameDt(0.016f),
          envUpdatedThisFrame(false),
          initialized(false),
          rngSeed(2077u),
          theme(MapTheme::NeonDistrict) {}
};

class CityRenderer {
public:
    static constexpr float SKYLINE_TILE_SPAN = 1200.0f;

    static CityVisualState& getState();
    static void init();
    static void reset();
    static void update(float dt, GameState state);
    static void setTheme(MapTheme theme);
    static MapTheme getTheme();

    // 2.5D Depth-Separated Primitives
    static void drawRect3D(float x, float y, float z, float w, float h, const Color& color);
    static void drawGradientRect3D(float x, float y, float z, float w, float h,
                                   const Color& bottomColor, const Color& topColor);
    static void drawLine3D(float x1, float y1, float z1,
                           float x2, float y2, float z2,
                           const Color& color, float lineWidth = 1.0f);
    static void drawGlowingLine3D(float x1, float y1, float z1,
                                  float x2, float y2, float z2,
                                  const Color& color, float coreWidth = 2.0f);
    static void drawQuad3D(float x1, float y1, float z1,
                           float x2, float y2, float z2,
                           float x3, float y3, float z3,
                           float x4, float y4, float z4,
                           const Color& color);
    static void drawBox25D(float x, float y, float w, float h,
                           float zFront, float zBack,
                           float extX, float extY,
                           const Color& frontColor,
                           const Color& sideColor,
                           const Color& topColor);

    // Layered 2.5D Cyberpunk Cityscape & Atmospheric Passes
    static void drawSkyAndMoon(int virtualWidth, int virtualHeight);
    static void drawDistantSkylineLayer(float cameraX, int virtualWidth, float cameraY = 0.0f);
    static void drawMidgroundSkylineLayer(float cameraX, int virtualWidth, float cameraY = 0.0f);
    static void drawNearBackgroundLayer(float cameraX, int virtualWidth, float cameraY = 0.0f);
    static void drawAtmosphericHaze(int virtualWidth, float zDepth,
                                    float bottomY, float height,
                                    const Color& bottomColor, const Color& topColor);
    static void drawFlyingTraffic(float cameraX, int virtualWidth, int laneIndex);
    static void drawRainLayer(float cameraX, int virtualWidth, int virtualHeight, bool nearPlane);
    static void drawAmbientSparks(float cameraX, int virtualWidth);
    static void drawRooftopProps(const Platform& platform, std::size_t platformIndex, const Color& accentColor);
    static void drawForegroundLayer(float cameraX, int virtualWidth, float cameraY = 0.0f);

private:
    static float nextRand01(CityVisualState& s);
    static float positiveFmod(float value, float span);

    static void drawHoloBillboard(float x, float y, float z, float w, float h, int variant, float time);
    static void drawWaterTankProp(float x, float y, float z);
    static void drawHvacProp(float x, float y, float z, float time);
    static void drawSatelliteDishProp(float x, float y, float z);
    static void drawAntennaTowerProp(float x, float y, float z, float height, int phaseOffset, float time);
    static void drawChimneyProp(float x, float y, float z, float height, float time);
    static void drawPipeRackProp(float x, float y, float z, float width);
    static void drawCraneProp(float x, float y, float z, float time);
    static void drawSpireFinProp(float x, float y, float z, float height, const Color& accent);
};

} // namespace Rooftop

#include "../src/CityRenderer.cpp"

#endif // CITY_RENDERER_H
