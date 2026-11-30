#ifndef RENDERER_H
#define RENDERER_H

#include <GL/freeglut.h>
#include "CityRenderer.h"
#include "PlayerRenderer.h"
#include "DroneRenderer.h"
#include "FragmentRenderer.h"
#include "Player.h"
#include "Level.h"
#include "Camera.h"
#include "MapManager.h"

namespace Rooftop {

class Renderer {
public:
    static const int VIRTUAL_WIDTH = 1000;
    static const int VIRTUAL_HEIGHT = 600;

    static void init();
    static void handleReshape(int width, int height);
    static void renderScene();
    static void renderScene(const Player& player);
    static void renderScene(const Player& player,
                            const Level& level,
                            const Camera& camera,
                            GameState state = GameState::Playing,
                            const SecurityDrone* drone = nullptr,
                            const DataFragmentManager* fragments = nullptr,
                            const MapManager* mapManager = nullptr);

    // Reusable Primitive Drawers
    static void drawRect(float x, float y, float w, float h, const Color& color);
    static void drawRectOutline(float x, float y, float w, float h, const Color& color, float lineWidth = 1.0f);
    static void drawGradientRect(float x, float y, float w, float h, const Color& bottomColor, const Color& topColor);
    static void drawLine(float x1, float y1, float x2, float y2, const Color& color, float lineWidth = 1.0f);
    static void drawGlowingLine(float x1, float y1, float x2, float y2, const Color& color, float coreWidth = 2.0f);
    static void drawPanelWithBrackets(float x, float y, float w, float h,
                                      const Color& bgColor,
                                      const Color& borderColor,
                                      const Color& bracketColor);
    static void drawText(float x, float y, const char* text, void* font, const Color& color);
    static void drawText3D(float x, float y, float z, const char* text, void* font, const Color& color);

    // Architectural & Scene Components
    static void drawSkylineLayer(int layerIndex);
    static void drawParallaxSkylineLayer(int layerIndex, float cameraX);
    static void drawBackground();
    static void drawGround(float startX = 0.0f, float endX = 1000.0f);
    static void drawRooftop(float x, float y, float w, float h, 
                            const Color& topSurfaceColor, 
                            const Color& sideFaceColor, 
                            const Color& neonTrimColor);
    static void drawRooftops();
    static void drawLevel(const Level& level);
    static void drawLevel(const Level& level, float cameraX);
    static void drawPlayer(float x, float y);
    static void drawPlayer(const Player& player);
    static void drawUI();
    static void drawUI(const Player& player);
    static void drawUI(const Player& player,
                       const Level& level,
                       const Camera& camera,
                       GameState state = GameState::Playing,
                       const SecurityDrone* drone = nullptr,
                       const DataFragmentManager* fragments = nullptr,
                       const MapManager* mapManager = nullptr);
    static void drawStateOverlay(GameState state,
                                 const Level& level,
                                 const DataFragmentManager* fragments = nullptr,
                                 const MapManager* mapManager = nullptr);

    // Visual-only effects (zero heap allocations, independent of gameplay state)
    static void updateEnvironment(float dt, GameState state);
    static void updateVisualEffects(const Player& player, GameState state);
    static void drawMotionTrail();
    static void drawParticles();
    static void clearVisualEffects();

    // Audio HUD status & UI hit-testing helpers (viewport-aware)
    static void setAudioHudStatus(bool muted, int masterPct, int musicPct, int sfxPct);
    static bool screenToVirtual(int windowX, int windowY, float& outVx, float& outVy);
    static bool hitTestMapSelect(int windowX, int windowY, int& outCardIndex,
                                 bool& outDeployClicked, bool& outBackClicked);
    static bool hitTestMainMenu(int windowX, int windowY,
                                bool& outMissionSelectClicked, bool& outQuickLaunchClicked);

    // Read-only viewport accessors for aspect-ratio & resize verification
    static int getWindowWidth()    { return s_windowWidth; }
    static int getWindowHeight()   { return s_windowHeight; }
    static int getViewportX()      { return s_viewportX; }
    static int getViewportY()      { return s_viewportY; }
    static int getViewportWidth()  { return s_viewportWidth; }
    static int getViewportHeight() { return s_viewportHeight; }

private:
    static void spawnParticleBurst(float x, float y, int count, const Color& primaryColor, bool isLanding,
                                   float directionalBiasX = 0.0f);

    static int s_windowWidth;
    static int s_windowHeight;
    static int s_viewportX;
    static int s_viewportY;
    static int s_viewportWidth;
    static int s_viewportHeight;
};

} // namespace Rooftop

#endif // RENDERER_H
