#ifndef CITY_RENDERER_CPP_INCLUDED
#define CITY_RENDERER_CPP_INCLUDED

#include "CityRenderer.h"
#include <algorithm>
#include <cmath>

namespace Rooftop {

inline CityVisualState& CityRenderer::getState() {
    static CityVisualState s_state;
    return s_state;
}

inline float CityRenderer::nextRand01(CityVisualState& s) {
    s.rngSeed = s.rngSeed * 1664525u + 1013904223u;
    return static_cast<float>((s.rngSeed >> 8) & 0xFFFFu) / 65535.0f;
}

inline float CityRenderer::positiveFmod(float value, float span) {
    if (span <= 0.0f) {
        return 0.0f;
    }
    float modVal = std::fmod(value, span);
    if (modVal < 0.0f) {
        modVal += span;
    }
    return modVal;
}

inline void CityRenderer::setTheme(MapTheme theme) {
    getState().theme = theme;
}

inline MapTheme CityRenderer::getTheme() {
    return getState().theme;
}

inline void CityRenderer::init() {
    CityVisualState& s = getState();
    s.rngSeed = 2077u;
    s.envTime = 0.0f;
    s.lastFrameDt = 0.016f;
    s.envUpdatedThisFrame = false;

    for (int i = 0; i < CityVisualState::MAX_RAIN_DROPS; ++i) {
        RainDrop& d = s.rain[i];
        const bool isNear = (i % 3 == 0);
        d.x         = nextRand01(s) * 1120.0f;
        d.y         = nextRand01(s) * 640.0f;
        d.nearLayer = isNear;
        d.speedY    = isNear ? (500.0f + nextRand01(s) * 160.0f) : (320.0f + nextRand01(s) * 110.0f);
        d.speedX    = isNear ? -82.0f : -46.0f;
        d.length    = isNear ? (14.0f + nextRand01(s) * 10.0f) : (8.0f + nextRand01(s) * 6.0f);
        d.alpha     = isNear ? (0.18f + nextRand01(s) * 0.16f) : (0.09f + nextRand01(s) * 0.10f);
    }

    for (int i = 0; i < CityVisualState::MAX_TRAFFIC_UNITS; ++i) {
        FlyingVehicle& v = s.traffic[i];
        const int lane   = (i < 7) ? 0 : 1;
        const bool dirR  = ((i % 2) == 0);
        v.laneIndex      = lane;
        v.worldX         = nextRand01(s) * SKYLINE_TILE_SPAN;
        v.y              = (lane == 0) ? (335.0f + nextRand01(s) * 165.0f) : (265.0f + nextRand01(s) * 150.0f);
        const float spd  = (lane == 0) ? (36.0f + nextRand01(s) * 28.0f) : (64.0f + nextRand01(s) * 44.0f);
        v.speedX         = dirR ? spd : -spd;
        v.length         = (lane == 0) ? (10.0f + nextRand01(s) * 5.0f) : (15.0f + nextRand01(s) * 7.0f);
        v.cyanLead       = ((i % 3) != 0);
    }

    for (int i = 0; i < CityVisualState::MAX_AMBIENT_SPARKS; ++i) {
        AmbientSpark& sp = s.sparks[i];
        sp.x           = nextRand01(s) * 1100.0f;
        sp.y           = 35.0f + nextRand01(s) * 490.0f;
        sp.vy          = 14.0f + nextRand01(s) * 22.0f;
        sp.phase       = nextRand01(s) * 6.28318f;
        sp.size        = 1.8f + nextRand01(s) * 1.6f;
        sp.magentaTint = ((i % 3) == 0);
    }

    s.initialized = true;
}

inline void CityRenderer::reset() {
    init();
}

inline void CityRenderer::update(float dt, GameState state) {
    (void)state;
    CityVisualState& s = getState();
    if (!s.initialized) {
        init();
    }

    if (dt < 0.0f) {
        dt = 0.0f;
    } else if (dt > 0.05f) {
        dt = 0.05f;
    }

    s.envTime += dt;
    s.lastFrameDt = dt;
    s.envUpdatedThisFrame = true;

    for (int i = 0; i < CityVisualState::MAX_RAIN_DROPS; ++i) {
        RainDrop& d = s.rain[i];
        d.x += d.speedX * dt;
        d.y -= d.speedY * dt;
        if (d.y < -20.0f) {
            d.y += 640.0f;
            d.x = positiveFmod(d.x + 190.0f, 1120.0f);
        }
        if (d.x < 0.0f) {
            d.x += 1120.0f;
        }
    }

    for (int i = 0; i < CityVisualState::MAX_TRAFFIC_UNITS; ++i) {
        FlyingVehicle& v = s.traffic[i];
        v.worldX = positiveFmod(v.worldX + v.speedX * dt, SKYLINE_TILE_SPAN);
    }

    for (int i = 0; i < CityVisualState::MAX_AMBIENT_SPARKS; ++i) {
        AmbientSpark& sp = s.sparks[i];
        sp.y += sp.vy * dt;
        sp.x += std::sin(s.envTime * 1.3f + sp.phase) * 9.0f * dt;
        if (sp.y > 540.0f) {
            sp.y = 30.0f;
            sp.x = positiveFmod(sp.x + 137.0f, 1100.0f);
        }
    }
}

inline void CityRenderer::drawRect3D(float x, float y, float z, float w, float h, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
        glVertex3f(x, y, z);
        glVertex3f(x + w, y, z);
        glVertex3f(x + w, y + h, z);
        glVertex3f(x, y + h, z);
    glEnd();
}

inline void CityRenderer::drawGradientRect3D(float x, float y, float z, float w, float h,
                                             const Color& bottomColor, const Color& topColor) {
    glBegin(GL_QUADS);
        glColor4f(bottomColor.r, bottomColor.g, bottomColor.b, bottomColor.a);
        glVertex3f(x, y, z);
        glVertex3f(x + w, y, z);
        glColor4f(topColor.r, topColor.g, topColor.b, topColor.a);
        glVertex3f(x + w, y + h, z);
        glVertex3f(x, y + h, z);
    glEnd();
}

inline void CityRenderer::drawLine3D(float x1, float y1, float z1,
                                     float x2, float y2, float z2,
                                     const Color& color, float lineWidth) {
    glLineWidth(lineWidth);
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_LINES);
        glVertex3f(x1, y1, z1);
        glVertex3f(x2, y2, z2);
    glEnd();
}

inline void CityRenderer::drawGlowingLine3D(float x1, float y1, float z1,
                                            float x2, float y2, float z2,
                                            const Color& color, float coreWidth) {
    drawLine3D(x1, y1, z1, x2, y2, z2, Color(color.r, color.g, color.b, color.a * 0.22f), coreWidth + 4.0f);
    drawLine3D(x1, y1, z1, x2, y2, z2, Color(color.r, color.g, color.b, color.a * 0.58f), coreWidth + 1.4f);
    drawLine3D(x1, y1, z1 + 0.2f, x2, y2, z2 + 0.2f,
               Color(std::min(1.0f, color.r + 0.25f),
                     std::min(1.0f, color.g + 0.25f),
                     std::min(1.0f, color.b + 0.25f),
                     color.a),
               coreWidth);
}

inline void CityRenderer::drawQuad3D(float x1, float y1, float z1,
                                     float x2, float y2, float z2,
                                     float x3, float y3, float z3,
                                     float x4, float y4, float z4,
                                     const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
        glVertex3f(x1, y1, z1);
        glVertex3f(x2, y2, z2);
        glVertex3f(x3, y3, z3);
        glVertex3f(x4, y4, z4);
    glEnd();
}

inline void CityRenderer::drawBox25D(float x, float y, float w, float h,
                                     float zFront, float zBack,
                                     float extX, float extY,
                                     const Color& frontColor,
                                     const Color& sideColor,
                                     const Color& topColor) {
    // 1. Extruded Side Face (Right side if extX >= 0, Left side if extX < 0)
    if (extX >= 0.0f) {
        drawQuad3D(x + w, y, zFront,
                   x + w + extX, y + extY, zBack,
                   x + w + extX, y + h + extY, zBack,
                   x + w, y + h, zFront,
                   sideColor);
    } else {
        drawQuad3D(x + extX, y + extY, zBack,
                   x, y, zFront,
                   x, y + h, zFront,
                   x + extX, y + h + extY, zBack,
                   sideColor);
    }

    // 2. Extruded Top Roof Surface
    drawQuad3D(x, y + h, zFront,
               x + w, y + h, zFront,
               x + w + extX, y + h + extY, zBack,
               x + extX, y + h + extY, zBack,
               topColor);

    // 3. Front Facade
    drawRect3D(x, y, zFront, w, h, frontColor);
}

inline void CityRenderer::drawSkyAndMoon(int virtualWidth, int virtualHeight) {
    const CityVisualState& s = getState();
    const float t = s.envTime;
    const MapTheme theme = getState().theme;
    const float w = static_cast<float>(virtualWidth);
    const float h = static_cast<float>(virtualHeight);

    glDepthMask(GL_FALSE);

    // Three-stop sky gradient customized per biome theme
    Color zenithColor(0.012f, 0.018f, 0.055f, 1.0f);
    Color midSkyColor(0.032f, 0.050f, 0.130f, 1.0f);
    Color horizonGlow(0.085f, 0.065f, 0.210f, 1.0f);
    if (theme == MapTheme::IndustrialWasteland) {
        zenithColor = Color(0.032f, 0.020f, 0.015f, 1.0f);
        midSkyColor = Color(0.082f, 0.045f, 0.024f, 1.0f);
        horizonGlow = Color(0.210f, 0.098f, 0.032f, 1.0f);
    } else if (theme == MapTheme::NexusSpire) {
        zenithColor = Color(0.008f, 0.014f, 0.042f, 1.0f);
        midSkyColor = Color(0.018f, 0.040f, 0.110f, 1.0f);
        horizonGlow = Color(0.048f, 0.098f, 0.225f, 1.0f);
    }
    drawGradientRect3D(0.0f, 0.0f, -920.0f, w, h * 0.45f, horizonGlow, midSkyColor);
    drawGradientRect3D(0.0f, h * 0.45f, -920.0f, w, h * 0.55f, midSkyColor, zenithColor);

    // Distant twilight stars (subtle in Neon/Spire, obscured by heavy smog in Industrial)
    static const float stars[][3] = {
        { 48.0f, 542.0f, 0.65f }, { 112.0f, 495.0f, 0.78f }, { 188.0f, 560.0f, 0.52f },
        { 264.0f, 512.0f, 0.72f }, { 338.0f, 552.0f, 0.85f }, { 422.0f, 568.0f, 0.55f },
        { 508.0f, 498.0f, 0.70f }, { 582.0f, 536.0f, 0.60f }, { 645.0f, 480.0f, 0.48f },
        { 735.0f, 528.0f, 0.75f }, { 895.0f, 546.0f, 0.65f }, { 958.0f, 488.0f, 0.82f }
    };
    if (theme != MapTheme::IndustrialWasteland) {
        for (std::size_t i = 0; i < sizeof(stars) / sizeof(stars[0]); ++i) {
            const float pulse = 0.70f + 0.30f * std::sin(t * 2.4f + static_cast<float>(i) * 1.4f);
            drawRect3D(stars[i][0], stars[i][1], -900.0f, 2.2f, 2.2f,
                       Color(0.68f, 0.88f, 1.00f, stars[i][2] * pulse));
        }
    }

    // Sweeping sky searchlights
    for (int b = 0; b < 3; ++b) {
        const float baseX  = 180.0f + static_cast<float>(b) * 310.0f;
        const float swing  = std::sin(t * (0.42f + 0.11f * b) + static_cast<float>(b) * 2.1f) * 95.0f;
        const float topX   = baseX + swing;
        Color beamCol = (b == 1)
                            ? Color(0.55f, 0.16f, 0.75f, 0.055f)
                            : Color(0.05f, 0.68f, 0.95f, 0.055f);
        if (theme == MapTheme::IndustrialWasteland) {
            beamCol = Color(0.95f, 0.54f, 0.16f, 0.055f);
        } else if (theme == MapTheme::NexusSpire) {
            beamCol = (b == 1)
                          ? Color(0.75f, 0.95f, 1.00f, 0.070f)
                          : Color(0.20f, 0.82f, 1.00f, 0.068f);
        }
        glBegin(GL_TRIANGLES);
            glColor4f(beamCol.r, beamCol.g, beamCol.b, beamCol.a * 1.6f);
            glVertex3f(baseX - 3.0f, 180.0f, -890.0f);
            glVertex3f(baseX + 3.0f, 180.0f, -890.0f);
            glColor4f(beamCol.r, beamCol.g, beamCol.b, 0.0f);
            glVertex3f(topX, h + 10.0f, -890.0f);
        glEnd();
    }

    // Moon / orbital centerpiece per biome
    const float moonX  = 820.0f;
    const float moonY  = 480.0f;
    const float moonZ  = -870.0f;
    const float radius = 38.0f;

    Color haloOuter(0.55f, 0.12f, 0.58f, 0.11f);
    Color haloInner(0.75f, 0.16f, 0.62f, 0.22f);
    Color rimCol(0.88f, 0.26f, 0.66f, 0.85f);
    Color coreCol(0.95f, 0.88f, 0.96f, 0.92f);
    Color scanCut(0.028f, 0.042f, 0.110f, 0.82f);

    if (theme == MapTheme::IndustrialWasteland) {
        haloOuter = Color(0.90f, 0.36f, 0.08f, 0.12f);
        haloInner = Color(0.98f, 0.48f, 0.12f, 0.22f);
        rimCol    = Color(0.96f, 0.48f, 0.14f, 0.78f);
        coreCol   = Color(1.00f, 0.82f, 0.52f, 0.86f);
        scanCut   = Color(0.075f, 0.042f, 0.022f, 0.86f);
    } else if (theme == MapTheme::NexusSpire) {
        haloOuter = Color(0.15f, 0.55f, 0.95f, 0.12f);
        haloInner = Color(0.32f, 0.78f, 1.00f, 0.22f);
        rimCol    = Color(0.28f, 0.85f, 1.00f, 0.88f);
        coreCol   = Color(0.92f, 0.98f, 1.00f, 0.94f);
        scanCut   = Color(0.016f, 0.036f, 0.095f, 0.82f);
    }

    glColor4f(haloOuter.r, haloOuter.g, haloOuter.b, haloOuter.a);
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(moonX, moonY, moonZ);
        for (int i = 0; i <= 32; ++i) {
            const float angle = static_cast<float>(i) * 2.0f * 3.14159f / 32.0f;
            glVertex3f(moonX + std::cos(angle) * (radius + 26.0f),
                       moonY + std::sin(angle) * (radius + 26.0f),
                       moonZ);
        }
    glEnd();

    glColor4f(haloInner.r, haloInner.g, haloInner.b, haloInner.a);
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(moonX, moonY, moonZ + 1.0f);
        for (int i = 0; i <= 32; ++i) {
            const float angle = static_cast<float>(i) * 2.0f * 3.14159f / 32.0f;
            glVertex3f(moonX + std::cos(angle) * (radius + 11.0f),
                       moonY + std::sin(angle) * (radius + 11.0f),
                       moonZ + 1.0f);
        }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
        glColor4f(coreCol.r, coreCol.g, coreCol.b, coreCol.a);
        glVertex3f(moonX, moonY, moonZ + 2.0f);
        glColor4f(rimCol.r, rimCol.g, rimCol.b, rimCol.a);
        for (int i = 0; i <= 32; ++i) {
            const float angle = static_cast<float>(i) * 2.0f * 3.14159f / 32.0f;
            glVertex3f(moonX + std::cos(angle) * radius,
                       moonY + std::sin(angle) * radius,
                       moonZ + 2.0f);
        }
    glEnd();

    drawLine3D(moonX - radius, moonY + 7.0f, moonZ + 3.0f, moonX + radius, moonY + 7.0f, moonZ + 3.0f, scanCut, 2.0f);
    drawLine3D(moonX - radius + 3.0f, moonY - 5.0f, moonZ + 3.0f, moonX + radius - 3.0f, moonY - 5.0f, moonZ + 3.0f, scanCut, 2.8f);
    drawLine3D(moonX - radius + 8.0f, moonY - 17.0f, moonZ + 3.0f, moonX + radius - 8.0f, moonY - 17.0f, moonZ + 3.0f, scanCut, 3.2f);

    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawAtmosphericHaze(int virtualWidth, float zDepth,
                                              float bottomY, float height,
                                              const Color& bottomColor, const Color& topColor) {
    glDepthMask(GL_FALSE);
    drawGradientRect3D(-40.0f, bottomY, zDepth, static_cast<float>(virtualWidth) + 80.0f, height,
                       bottomColor, topColor);
    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawDistantSkylineLayer(float cameraX, int virtualWidth, float cameraY) {
    (void)virtualWidth;
    const MapTheme theme = getState().theme;
    const float t = getState().envTime;
    const float parallax = 0.10f;
    const float offset = positiveFmod(cameraX * parallax, SKYLINE_TILE_SPAN);
    const float yShift = -cameraY * 0.10f;
    const float hScale = (theme == MapTheme::NexusSpire) ? 1.42f : 1.0f;

    struct FarBldg {
        float x, w, h;
        bool crownStep;
        bool spire;
    };
    static const FarBldg bldgs[] = {
        {   10.0f,  90.0f, 385.0f, true,  false },
        {  118.0f,  98.0f, 470.0f, true,  true  },
        {  235.0f,  74.0f, 350.0f, false, false },
        {  328.0f, 108.0f, 445.0f, true,  false },
        {  455.0f,  86.0f, 412.0f, false, true  },
        {  562.0f, 118.0f, 505.0f, true,  true  },
        {  700.0f,  78.0f, 368.0f, false, false },
        {  798.0f, 112.0f, 462.0f, true,  false },
        {  932.0f,  92.0f, 396.0f, false, true  },
        { 1044.0f,  84.0f, 434.0f, true,  false },
        { 1142.0f,  52.0f, 345.0f, false, false }
    };

    Color frontCol(0.035f, 0.052f, 0.135f, 1.0f);
    Color sideCol (0.020f, 0.030f, 0.085f, 1.0f);
    Color topCol  (0.058f, 0.088f, 0.210f, 1.0f);
    Color crownFront(0.045f, 0.068f, 0.165f, 1.0f);
    Color winFaint(0.24f, 0.44f, 0.70f, 0.34f);
    if (theme == MapTheme::IndustrialWasteland) {
        frontCol   = Color(0.085f, 0.052f, 0.038f, 1.0f);
        sideCol    = Color(0.048f, 0.030f, 0.022f, 1.0f);
        topCol     = Color(0.130f, 0.082f, 0.058f, 1.0f);
        crownFront = Color(0.105f, 0.065f, 0.045f, 1.0f);
        winFaint   = Color(0.90f, 0.50f, 0.16f, 0.26f);
    } else if (theme == MapTheme::NexusSpire) {
        frontCol   = Color(0.028f, 0.044f, 0.105f, 1.0f);
        sideCol    = Color(0.016f, 0.024f, 0.064f, 1.0f);
        topCol     = Color(0.065f, 0.102f, 0.215f, 1.0f);
        crownFront = Color(0.042f, 0.072f, 0.165f, 1.0f);
        winFaint   = Color(0.45f, 0.85f, 1.00f, 0.36f);
    }

    for (int tile = -1; tile <= 1; ++tile) {
        glPushMatrix();
        glTranslatef(-offset + static_cast<float>(tile) * SKYLINE_TILE_SPAN, yShift, 0.0f);

        // Opaque 2.5D towers
        for (std::size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const FarBldg& b = bldgs[i];
            const float bh = b.h * hScale;
            drawBox25D(b.x, -40.0f, b.w, bh + 40.0f, -640.0f, -710.0f, 16.0f, 10.0f,
                       frontCol, sideCol, topCol);

            if (b.crownStep) {
                drawBox25D(b.x + 12.0f, bh, b.w - 24.0f, 20.0f, -644.0f, -695.0f, 12.0f, 8.0f,
                           crownFront, sideCol, topCol);
            }
            if (b.spire) {
                const float sx = b.x + b.w * 0.5f;
                const float baseTop = bh + (b.crownStep ? 20.0f : 0.0f);
                drawLine3D(sx, baseTop, -642.0f, sx, baseTop + 48.0f, -642.0f,
                           Color(0.16f, 0.22f, 0.42f, 1.0f), 2.0f);
            }
        }

        // Elevated distant sky-bridges spanning pairs
        drawBox25D(196.0f, 305.0f * hScale, 140.0f, 8.0f, -650.0f, -675.0f, 8.0f, 5.0f,
                   crownFront, sideCol, topCol);
        drawBox25D(665.0f, 342.0f * hScale, 140.0f, 9.0f, -650.0f, -675.0f, 8.0f, 5.0f,
                   crownFront, sideCol, topCol);

        // Selective faint lights & warning beacons
        glDepthMask(GL_FALSE);
        for (std::size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const FarBldg& b = bldgs[i];
            const float bh = b.h * hScale;
            if (b.spire) {
                const float sx = b.x + b.w * 0.5f;
                const float baseTop = bh + (b.crownStep ? 20.0f : 0.0f);
                const float pulse = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(t * 3.0f + static_cast<float>(i) * 1.7f));
                drawRect3D(sx - 2.0f, baseTop + 48.0f, -641.0f, 4.0f, 4.0f,
                           Color(1.00f, 0.30f, 0.16f, pulse));
            }
            // Sparse horizontal floor bands rather than busy noisy windows
            for (float wy = 135.0f; wy < bh - 24.0f; wy += 42.0f) {
                if ((static_cast<int>(wy + b.x) % 3) != 0) {
                    drawRect3D(b.x + 12.0f, wy, -639.5f, b.w - 26.0f, 3.0f, winFaint);
                }
            }
        }
        glDepthMask(GL_TRUE);

        glPopMatrix();
    }
}

inline void CityRenderer::drawHoloBillboard(float x, float y, float z, float w, float h, int variant, float time) {
    const float flicker = 0.84f + 0.16f * std::sin(time * 9.0f + x * 0.05f);
    const Color holoBg   = (variant == 1)
                               ? Color(0.28f, 0.06f, 0.42f, 0.34f * flicker)
                               : Color(0.45f, 0.05f, 0.34f, 0.34f * flicker);
    const Color holoEdge = (variant == 1)
                               ? Color(0.05f, 0.90f, 1.00f, 0.85f * flicker)
                               : Color(0.95f, 0.18f, 0.68f, 0.88f * flicker);
    const Color holoCyan(0.15f, 0.96f, 1.00f, 0.85f * flicker);
    const Color holoMag (1.00f, 0.25f, 0.72f, 0.85f * flicker);

    // Subtle emitter beams from rooftop base
    glBegin(GL_TRIANGLES);
        glColor4f(holoEdge.r, holoEdge.g, holoEdge.b, 0.35f * flicker);
        glVertex3f(x + w * 0.25f, y - 8.0f, z);
        glVertex3f(x + w * 0.75f, y - 8.0f, z);
        glColor4f(holoEdge.r, holoEdge.g, holoEdge.b, 0.04f);
        glVertex3f(x + w * 0.50f, y + h, z);
    glEnd();

    // Holographic projection panel & neon outline
    drawRect3D(x, y, z, w, h, holoBg);
    drawLine3D(x, y, z + 0.3f, x + w, y, z + 0.3f, holoEdge, 1.6f);
    drawLine3D(x, y + h, z + 0.3f, x + w, y + h, z + 0.3f, holoEdge, 1.6f);
    drawLine3D(x, y, z + 0.3f, x, y + h, z + 0.3f, holoEdge, 1.2f);
    drawLine3D(x + w, y, z + 0.3f, x + w, y + h, z + 0.3f, holoEdge, 1.2f);

    // Animated horizontal scanline sweeping upward
    const float scanY = y + positiveFmod(time * 22.0f + x * 0.1f, std::max(4.0f, h - 4.0f));
    drawLine3D(x + 2.0f, scanY, z + 0.4f, x + w - 2.0f, scanY, z + 0.4f,
               Color(1.00f, 1.00f, 1.00f, 0.45f * flicker), 1.4f);

    // Geometric vector icon artwork per billboard variant
    if (variant == 0) {
        // Animated directional cyber chevrons
        const float shift = positiveFmod(time * 18.0f, 16.0f);
        for (int c = 0; c < 3; ++c) {
            const float cx = x + 12.0f + static_cast<float>(c) * 14.0f + shift * 0.35f;
            if (cx + 8.0f < x + w - 4.0f) {
                drawLine3D(cx, y + 6.0f, z + 0.5f, cx + 6.0f, y + h * 0.5f, z + 0.5f, holoCyan, 1.8f);
                drawLine3D(cx + 6.0f, y + h * 0.5f, z + 0.5f, cx, y + h - 6.0f, z + 0.5f, holoCyan, 1.8f);
            }
        }
    } else if (variant == 1) {
        // Rotating orbital diamond / corporate crest + data lines
        const float cx = x + w * 0.28f;
        const float cy = y + h * 0.50f;
        const float rad = std::min(w, h) * 0.28f;
        const float pulseRad = rad * (0.85f + 0.15f * std::sin(time * 4.5f));
        drawLine3D(cx, cy - pulseRad, z + 0.5f, cx + pulseRad, cy, z + 0.5f, holoCyan, 1.5f);
        drawLine3D(cx + pulseRad, cy, z + 0.5f, cx, cy + pulseRad, z + 0.5f, holoCyan, 1.5f);
        drawLine3D(cx, cy + pulseRad, z + 0.5f, cx - pulseRad, cy, z + 0.5f, holoCyan, 1.5f);
        drawLine3D(cx - pulseRad, cy, z + 0.5f, cx, cy - pulseRad, z + 0.5f, holoCyan, 1.5f);
        drawRect3D(x + w * 0.50f, y + h * 0.62f, z + 0.5f, w * 0.38f, 3.0f, holoMag);
        drawRect3D(x + w * 0.50f, y + h * 0.36f, z + 0.5f, w * 0.26f, 3.0f, holoCyan);
    } else {
        // Twin cyber spectrum bars
        for (int b = 0; b < 5; ++b) {
            const float bh = (h * 0.25f) + (h * 0.50f) * (0.5f + 0.5f * std::sin(time * 5.0f + static_cast<float>(b) * 1.1f));
            drawRect3D(x + 8.0f + static_cast<float>(b) * ((w - 16.0f) / 5.0f), y + 4.0f, z + 0.5f,
                       6.0f, bh, (b % 2 == 0) ? holoMag : holoCyan);
        }
    }
}

inline void CityRenderer::drawMidgroundSkylineLayer(float cameraX, int virtualWidth, float cameraY) {
    (void)virtualWidth;
    const MapTheme theme = getState().theme;
    const float t = getState().envTime;
    const float parallax = 0.26f;
    const float offset = positiveFmod(cameraX * parallax, SKYLINE_TILE_SPAN);
    const float yShift = -cameraY * 0.22f;
    const float hScale = (theme == MapTheme::NexusSpire) ? 1.48f : 1.0f;

    struct MidBldg {
        float x, w, h;
        int roofStyle; // 0: stepped deck, 1: sloped parapet, 2: twin radar towers
        int holoVariant; // -1: none, 0..2: holo sign
    };
    static const MidBldg bldgs[] = {
        {   18.0f, 128.0f, 322.0f, 0,  0 },
        {  162.0f, 102.0f, 378.0f, 1, -1 },
        {  282.0f, 134.0f, 294.0f, 0,  1 },
        {  434.0f, 118.0f, 366.0f, 2, -1 },
        {  572.0f, 144.0f, 314.0f, 0,  2 },
        {  734.0f, 108.0f, 392.0f, 1,  0 },
        {  860.0f, 132.0f, 298.0f, 2, -1 },
        { 1010.0f, 148.0f, 348.0f, 0,  1 }
    };

    Color frontCol(0.055f, 0.085f, 0.195f, 1.0f);
    Color sideCol (0.032f, 0.050f, 0.125f, 1.0f);
    Color topCol  (0.088f, 0.140f, 0.300f, 1.0f);
    Color ribCol  (0.038f, 0.060f, 0.145f, 1.0f);
    if (theme == MapTheme::IndustrialWasteland) {
        frontCol = Color(0.115f, 0.074f, 0.054f, 1.0f);
        sideCol  = Color(0.068f, 0.044f, 0.032f, 1.0f);
        topCol   = Color(0.175f, 0.115f, 0.082f, 1.0f);
        ribCol   = Color(0.082f, 0.052f, 0.038f, 1.0f);
    } else if (theme == MapTheme::NexusSpire) {
        frontCol = Color(0.042f, 0.064f, 0.145f, 1.0f);
        sideCol  = Color(0.024f, 0.036f, 0.088f, 1.0f);
        topCol   = Color(0.088f, 0.135f, 0.265f, 1.0f);
        ribCol   = Color(0.030f, 0.048f, 0.110f, 1.0f);
    }

    for (int tile = -1; tile <= 1; ++tile) {
        glPushMatrix();
        glTranslatef(-offset + static_cast<float>(tile) * SKYLINE_TILE_SPAN, yShift, 0.0f);

        // Opaque 2.5D towers & rooftop silhouettes
        for (std::size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const MidBldg& b = bldgs[i];
            const float bh = b.h * hScale;
            drawBox25D(b.x, -60.0f, b.w, bh + 60.0f, -350.0f, -430.0f, 20.0f, 12.0f,
                       frontCol, sideCol, topCol);

            // Architectural facade column recesses
            drawRect3D(b.x + 10.0f, -60.0f, -349.4f, 6.0f, bh + 50.0f, ribCol);
            drawRect3D(b.x + b.w - 16.0f, -60.0f, -349.4f, 6.0f, bh + 50.0f, ribCol);

            if (theme == MapTheme::IndustrialWasteland && (i % 2 == 0)) {
                drawChimneyProp(b.x + b.w * 0.35f, bh, -365.0f, 48.0f, t);
            } else if (b.roofStyle == 0) {
                drawBox25D(b.x + 18.0f, bh, b.w - 36.0f, 18.0f, -356.0f, -405.0f, 14.0f, 8.0f,
                           frontCol, sideCol, topCol);
            } else if (b.roofStyle == 1) {
                drawBox25D(b.x + 22.0f, bh, 34.0f, 26.0f, -355.0f, -400.0f, 12.0f, 7.0f,
                           frontCol, sideCol, topCol);
                drawLine3D(b.x + b.w * 0.72f, bh, -365.0f, b.x + b.w * 0.72f, bh + 44.0f, -365.0f,
                           Color(0.24f, 0.36f, 0.56f, 1.0f), 1.8f);
            } else {
                drawLine3D(b.x + 32.0f, bh, -360.0f, b.x + 32.0f, bh + 42.0f, -360.0f,
                           Color(0.24f, 0.36f, 0.56f, 1.0f), 1.8f);
                drawLine3D(b.x + b.w - 32.0f, bh, -360.0f, b.x + b.w - 32.0f, bh + 36.0f, -360.0f,
                           Color(0.24f, 0.36f, 0.56f, 1.0f), 1.5f);
            }
        }

        // Translucent selective window accents, neon trims & holo-billboards
        glDepthMask(GL_FALSE);
        for (std::size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const MidBldg& b = bldgs[i];
            const float bh = b.h * hScale;
            Color trimCol = (i % 2 == 0)
                                ? Color(0.75f, 0.16f, 0.62f, 0.65f)
                                : Color(0.08f, 0.68f, 0.92f, 0.60f);
            if (theme == MapTheme::IndustrialWasteland) {
                trimCol = (i % 2 == 0)
                              ? Color(0.95f, 0.48f, 0.12f, 0.58f)
                              : Color(0.72f, 0.38f, 0.16f, 0.45f);
            } else if (theme == MapTheme::NexusSpire) {
                trimCol = (i % 2 == 0)
                              ? Color(0.32f, 0.92f, 1.00f, 0.70f)
                              : Color(0.62f, 0.36f, 1.00f, 0.65f);
            }
            drawLine3D(b.x, bh, -349.0f, b.x + b.w, bh, -349.0f, trimCol, 1.6f);

            if (b.roofStyle >= 1) {
                const float ax = (b.roofStyle == 1) ? (b.x + b.w * 0.72f) : (b.x + 32.0f);
                const float ay = (b.roofStyle == 1) ? (bh + 44.0f) : (bh + 42.0f);
                const float bp = 0.4f + 0.6f * (0.5f + 0.5f * std::sin(t * 3.8f + static_cast<float>(i)));
                drawRect3D(ax - 2.0f, ay, -358.0f, 4.0f, 4.0f, Color(1.0f, 0.25f, 0.14f, bp));
            }

            // Selective window cluster illumination (keeping ~65% dark for silhouette contrast)
            int cell = 0;
            for (float wx = b.x + 20.0f; wx < b.x + b.w - 22.0f; wx += 18.0f) {
                for (float wy = 88.0f; wy < bh - 18.0f; wy += 24.0f) {
                    const int hash = (cell * 17 + static_cast<int>(i) * 13) % 11;
                    cell++;
                    if (hash < 3) {
                        Color wc = (hash == 0)
                                       ? Color(0.85f, 0.94f, 1.00f, 0.42f)
                                       : Color(0.10f, 0.62f, 0.86f, 0.48f);
                        if (theme == MapTheme::IndustrialWasteland) {
                            wc = (hash == 0)
                                     ? Color(1.00f, 0.72f, 0.28f, 0.44f)
                                     : Color(0.85f, 0.42f, 0.12f, 0.40f);
                        }
                        drawRect3D(wx, wy, -349.0f, 7.0f, 10.0f, wc);
                    } else if (hash == 4 && theme != MapTheme::IndustrialWasteland) {
                        drawRect3D(wx, wy, -349.0f, 7.0f, 10.0f,
                                   (theme == MapTheme::NexusSpire)
                                       ? Color(0.55f, 0.35f, 0.96f, 0.34f)
                                       : Color(0.75f, 0.20f, 0.58f, 0.30f));
                    }
                }
            }

            if (b.holoVariant >= 0 && theme != MapTheme::IndustrialWasteland) {
                drawHoloBillboard(b.x + 18.0f, bh + 24.0f, -346.0f, 68.0f, 26.0f, b.holoVariant, t);
            }
        }
        glDepthMask(GL_TRUE);

        glPopMatrix();
    }
}

inline void CityRenderer::drawNearBackgroundLayer(float cameraX, int virtualWidth, float cameraY) {
    (void)virtualWidth;
    const MapTheme theme = getState().theme;
    const float t = getState().envTime;
    const float parallax = 0.50f;
    const float offset = positiveFmod(cameraX * parallax, SKYLINE_TILE_SPAN);
    const float yShift = -cameraY * 0.38f;
    const float hScale = (theme == MapTheme::NexusSpire) ? 1.50f : 1.0f;

    struct NearBldg {
        float x, w, h;
        bool waterTank;
        bool hvacUnit;
        int holoVariant;
    };
    static const NearBldg bldgs[] = {
        {   10.0f, 118.0f, 224.0f, true,  false, -1 },
        {  146.0f, 146.0f, 272.0f, false, true,   0 },
        {  312.0f, 108.0f, 206.0f, false, false, -1 },
        {  440.0f, 164.0f, 256.0f, true,  true,   1 },
        {  624.0f, 122.0f, 234.0f, false, true,  -1 },
        {  766.0f, 152.0f, 268.0f, false, false,  2 },
        {  938.0f, 116.0f, 218.0f, true,  false, -1 },
        { 1072.0f, 114.0f, 246.0f, false, true,   0 }
    };

    Color frontCol(0.072f, 0.108f, 0.238f, 1.0f);
    Color sideCol (0.042f, 0.064f, 0.155f, 1.0f);
    Color topCol  (0.125f, 0.185f, 0.355f, 1.0f);
    Color strutCol(0.050f, 0.075f, 0.180f, 1.0f);
    if (theme == MapTheme::IndustrialWasteland) {
        frontCol = Color(0.145f, 0.095f, 0.072f, 1.0f);
        sideCol  = Color(0.088f, 0.058f, 0.042f, 1.0f);
        topCol   = Color(0.220f, 0.145f, 0.102f, 1.0f);
        strutCol = Color(0.100f, 0.064f, 0.048f, 1.0f);
    } else if (theme == MapTheme::NexusSpire) {
        frontCol = Color(0.056f, 0.086f, 0.188f, 1.0f);
        sideCol  = Color(0.032f, 0.050f, 0.118f, 1.0f);
        topCol   = Color(0.112f, 0.168f, 0.315f, 1.0f);
        strutCol = Color(0.040f, 0.064f, 0.145f, 1.0f);
    }

    for (int tile = -1; tile <= 1; ++tile) {
        glPushMatrix();
        glTranslatef(-offset + static_cast<float>(tile) * SKYLINE_TILE_SPAN, yShift, 0.0f);

        // Opaque 2.5D near-background buildings & rooftop structures
        for (std::size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const NearBldg& b = bldgs[i];
            const float bh = b.h * hScale;
            drawBox25D(b.x, -80.0f, b.w, bh + 80.0f, -125.0f, -195.0f, 22.0f, 13.0f,
                       frontCol, sideCol, topCol);

            // External structural frame ribs
            drawRect3D(b.x + 8.0f, -80.0f, -124.2f, 4.0f, bh + 76.0f, strutCol);
            drawRect3D(b.x + b.w - 12.0f, -80.0f, -124.2f, 4.0f, bh + 76.0f, strutCol);

            // Roof edge parapet lip
            drawBox25D(b.x - 2.0f, bh - 6.0f, b.w + 4.0f, 6.0f, -123.0f, -195.0f, 22.0f, 13.0f,
                       frontCol, sideCol, topCol);

            if (theme == MapTheme::IndustrialWasteland) {
                if (b.waterTank) {
                    drawChimneyProp(b.x + 28.0f, bh + 6.0f, -155.0f, 52.0f, t);
                }
                if (b.hvacUnit) {
                    drawPipeRackProp(b.x + 22.0f, bh + 5.0f, -152.0f, b.w - 44.0f);
                }
            } else {
                if (b.waterTank) {
                    drawWaterTankProp(b.x + 28.0f, bh + 6.0f, -155.0f);
                }
                if (b.hvacUnit) {
                    drawHvacProp(b.x + b.w - 48.0f, bh + 5.0f, -152.0f, t);
                }
            }
        }

        // Translucent trims, window bays & holo-billboards
        glDepthMask(GL_FALSE);
        for (std::size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const NearBldg& b = bldgs[i];
            const float bh = b.h * hScale;
            const Color roofTrimCol = (theme == MapTheme::IndustrialWasteland)
                                          ? Color(0.98f, 0.56f, 0.14f, 0.65f)
                                          : Color(0.05f, 0.78f, 0.96f, 0.65f);
            drawLine3D(b.x, bh, -122.0f, b.x + b.w, bh, -122.0f, roofTrimCol, 1.5f);
            drawLine3D(b.x, bh + 1.0f, -121.8f, b.x + b.w * 0.45f, bh + 1.0f, -121.8f,
                       Color(0.90f, 0.96f, 1.00f, 0.25f), 1.0f);

            int idx = 0;
            for (float wx = b.x + 20.0f; wx < b.x + b.w - 22.0f; wx += 24.0f) {
                for (float wy = 65.0f; wy < bh - 18.0f; wy += 24.0f) {
                    const int pick = (idx * 7 + static_cast<int>(i) * 5) % 9;
                    idx++;
                    if (pick < 3) {
                        Color winC = (pick == 0)
                                         ? Color(0.92f, 0.96f, 1.00f, 0.38f)
                                         : Color(0.12f, 0.68f, 0.92f, 0.48f);
                        if (theme == MapTheme::IndustrialWasteland) {
                            winC = (pick == 0)
                                       ? Color(1.00f, 0.72f, 0.26f, 0.42f)
                                       : Color(0.88f, 0.44f, 0.14f, 0.42f);
                        }
                        drawRect3D(wx, wy, -124.0f, 11.0f, 7.0f, winC);
                    }
                }
            }

            if (b.holoVariant >= 0 && theme != MapTheme::IndustrialWasteland) {
                drawHoloBillboard(b.x + 18.0f, bh + 12.0f, -120.0f, 66.0f, 24.0f, b.holoVariant, t);
            }
        }
        glDepthMask(GL_TRUE);

        glPopMatrix();
    }
}

inline void CityRenderer::drawFlyingTraffic(float cameraX, int virtualWidth, int laneIndex) {
    (void)virtualWidth;
    const CityVisualState& s = getState();
    const float parallax = (laneIndex == 0) ? 0.16f : 0.38f;
    const float zDepth   = (laneIndex == 0) ? -510.0f : -245.0f;

    glDepthMask(GL_FALSE);
    for (int i = 0; i < CityVisualState::MAX_TRAFFIC_UNITS; ++i) {
        const FlyingVehicle& v = s.traffic[i];
        if (v.laneIndex != laneIndex) {
            continue;
        }
        const float screenX = positiveFmod(v.worldX - cameraX * parallax, SKYLINE_TILE_SPAN) - 100.0f;
        const float bodyH   = (laneIndex == 0) ? 3.0f : 4.2f;
        const float dirSign = (v.speedX >= 0.0f) ? 1.0f : -1.0f;

        // Silhouette vehicle hull
        drawRect3D(screenX, v.y, zDepth, v.length, bodyH, Color(0.05f, 0.08f, 0.18f, 0.90f));

        // Front headlight & opposing tail-light streak
        const float headX = (dirSign > 0.0f) ? (screenX + v.length) : screenX;
        const float tailX = (dirSign > 0.0f) ? screenX : (screenX + v.length);
        const Color headCol = v.cyanLead ? Color(0.35f, 0.98f, 1.00f, 0.92f) : Color(0.95f, 0.98f, 1.00f, 0.92f);
        const Color tailCol(1.00f, 0.30f, 0.14f, 0.80f);

        drawRect3D(headX - 1.5f, v.y + 0.5f, zDepth + 0.5f, 3.0f, bodyH - 1.0f, headCol);
        drawLine3D(tailX, v.y + bodyH * 0.5f, zDepth + 0.5f,
                   tailX - dirSign * (v.length * 1.4f), v.y + bodyH * 0.5f, zDepth + 0.5f,
                   tailCol, (laneIndex == 0) ? 1.2f : 1.6f);
    }
    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawRainLayer(float cameraX, int virtualWidth, int virtualHeight, bool nearPlane) {
    (void)virtualHeight;
    const CityVisualState& s = getState();
    const float spanX = static_cast<float>(virtualWidth) + 120.0f;
    const float parallax = nearPlane ? 1.04f : 0.34f;
    const float zDepth   = nearPlane ? 18.0f : -280.0f;

    glDepthMask(GL_FALSE);
    glLineWidth(nearPlane ? 1.3f : 1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < CityVisualState::MAX_RAIN_DROPS; ++i) {
        const RainDrop& d = s.rain[i];
        if (d.nearLayer != nearPlane) {
            continue;
        }
        const float sx = positiveFmod(d.x - cameraX * parallax, spanX) - 60.0f;
        const float dx = d.speedX * (d.length / d.speedY);
        if (nearPlane) {
            glColor4f(0.70f, 0.90f, 1.00f, d.alpha);
        } else {
            glColor4f(0.35f, 0.60f, 0.90f, d.alpha);
        }
        glVertex3f(sx, d.y, zDepth);
        glVertex3f(sx + dx, d.y + d.length, zDepth);
    }
    glEnd();
    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawAmbientSparks(float cameraX, int virtualWidth) {
    const CityVisualState& s = getState();
    const float spanX = static_cast<float>(virtualWidth) + 100.0f;

    glDepthMask(GL_FALSE);
    for (int i = 0; i < CityVisualState::MAX_AMBIENT_SPARKS; ++i) {
        const AmbientSpark& sp = s.sparks[i];
        const float sx = positiveFmod(sp.x - cameraX * 0.78f, spanX) - 50.0f;
        const float pulse = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(s.envTime * 3.0f + sp.phase));
        const Color c = sp.magentaTint
                            ? Color(0.90f, 0.25f, 0.72f, 0.32f * pulse)
                            : Color(0.20f, 0.92f, 1.00f, 0.36f * pulse);
        drawRect3D(sx, sp.y, 14.0f, sp.size, sp.size, c);
    }
    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawWaterTankProp(float x, float y, float z) {
    const Color steelDark(0.06f, 0.09f, 0.19f, 1.0f);
    const Color tankFront(0.11f, 0.16f, 0.30f, 1.0f);
    const Color tankSide (0.07f, 0.10f, 0.20f, 1.0f);
    const Color tankTop  (0.18f, 0.25f, 0.42f, 1.0f);

    // Support stilts with cross-bracing
    drawLine3D(x + 2.0f, y, z, x + 4.0f, y + 12.0f, z, steelDark, 2.0f);
    drawLine3D(x + 22.0f, y, z, x + 20.0f, y + 12.0f, z, steelDark, 2.0f);
    drawLine3D(x + 3.0f, y + 2.0f, z, x + 21.0f, y + 11.0f, z, steelDark, 1.2f);
    drawLine3D(x + 21.0f, y + 2.0f, z, x + 3.0f, y + 11.0f, z, steelDark, 1.2f);

    // Cylindrical tank body & conical cap
    drawBox25D(x, y + 12.0f, 24.0f, 20.0f, z, z - 10.0f, 6.0f, 4.0f, tankFront, tankSide, tankTop);
    drawLine3D(x, y + 18.0f, z + 0.3f, x + 24.0f, y + 18.0f, z + 0.3f, Color(0.65f, 0.78f, 0.95f, 0.40f), 1.2f);
    drawLine3D(x, y + 26.0f, z + 0.3f, x + 24.0f, y + 26.0f, z + 0.3f, Color(0.65f, 0.78f, 0.95f, 0.40f), 1.2f);

    glColor4f(tankTop.r, tankTop.g, tankTop.b, 1.0f);
    glBegin(GL_TRIANGLES);
        glVertex3f(x - 1.0f, y + 32.0f, z);
        glVertex3f(x + 25.0f, y + 32.0f, z);
        glVertex3f(x + 12.0f, y + 39.0f, z - 4.0f);
    glEnd();
}

inline void CityRenderer::drawHvacProp(float x, float y, float z, float time) {
    const Color unitFront(0.12f, 0.17f, 0.30f, 1.0f);
    const Color unitSide (0.07f, 0.10f, 0.20f, 1.0f);
    const Color unitTop  (0.22f, 0.29f, 0.46f, 1.0f);

    drawBox25D(x, y, 28.0f, 16.0f, z, z - 10.0f, 6.0f, 4.0f, unitFront, unitSide, unitTop);
    // Crisp metallic white top highlight
    drawLine3D(x, y + 16.0f, z + 0.3f, x + 28.0f, y + 16.0f, z + 0.3f, Color(0.85f, 0.94f, 1.00f, 0.55f), 1.2f);

    // Circular fan grille + rotating fan blades
    const float fx = x + 9.0f;
    const float fy = y + 8.0f;
    drawRect3D(fx - 5.0f, fy - 5.0f, z + 0.3f, 10.0f, 10.0f, Color(0.03f, 0.05f, 0.11f, 1.0f));
    const float ang = time * 8.0f;
    const float c = std::cos(ang) * 4.0f;
    const float s = std::sin(ang) * 4.0f;
    drawLine3D(fx - c, fy - s, z + 0.5f, fx + c, fy + s, z + 0.5f, Color(0.45f, 0.85f, 1.00f, 0.85f), 1.4f);
    drawLine3D(fx + s, fy - c, z + 0.5f, fx - s, fy + c, z + 0.5f, Color(0.45f, 0.85f, 1.00f, 0.85f), 1.4f);

    // Louver slats + duct pipe
    for (float ly = y + 4.0f; ly <= y + 12.0f; ly += 3.5f) {
        drawLine3D(x + 17.0f, ly, z + 0.3f, x + 25.0f, ly, z + 0.3f, Color(0.04f, 0.06f, 0.12f, 1.0f), 1.5f);
    }
    drawBox25D(x + 28.0f, y + 4.0f, 12.0f, 6.0f, z - 2.0f, z - 8.0f, 4.0f, 2.5f, unitSide, unitSide, unitTop);
}

inline void CityRenderer::drawSatelliteDishProp(float x, float y, float z) {
    // Tripod pedestal
    drawBox25D(x, y, 10.0f, 7.0f, z, z - 6.0f, 4.0f, 2.5f,
               Color(0.09f, 0.13f, 0.24f, 1.0f),
               Color(0.05f, 0.08f, 0.16f, 1.0f),
               Color(0.16f, 0.22f, 0.38f, 1.0f));
    drawLine3D(x + 5.0f, y + 7.0f, z - 2.0f, x + 12.0f, y + 17.0f, z - 2.0f, Color(0.24f, 0.34f, 0.52f, 1.0f), 2.2f);

    // Concave parabolic reflector dish tilted right & upward
    const float cx = x + 13.0f;
    const float cy = y + 20.0f;
    glColor4f(0.18f, 0.26f, 0.42f, 1.0f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(cx, cy, z - 2.0f);
        for (int i = 0; i <= 10; ++i) {
            const float a = -0.35f + (static_cast<float>(i) / 10.0f) * 2.15f;
            glVertex3f(cx + std::cos(a) * 14.0f, cy + std::sin(a) * 14.0f, z + 1.0f);
        }
    glEnd();

    // Subtle white rim & glowing cyan receiver tip
    drawLine3D(cx - 2.0f, cy + 12.0f, z + 1.2f, cx + 12.0f, cy - 4.0f, z + 1.2f, Color(0.85f, 0.92f, 1.00f, 0.65f), 1.4f);
    drawLine3D(cx + 2.0f, cy + 2.0f, z, cx + 11.0f, cy + 11.0f, z + 1.5f, Color(0.30f, 0.42f, 0.60f, 1.0f), 1.5f);
    drawRect3D(cx + 10.0f, cy + 10.0f, z + 1.8f, 3.0f, 3.0f, Color(0.10f, 0.95f, 1.00f, 0.95f));
}

inline void CityRenderer::drawAntennaTowerProp(float x, float y, float z, float height, int phaseOffset, float time) {
    const Color mastCol(0.20f, 0.28f, 0.44f, 1.0f);
    drawLine3D(x - 6.0f, y, z, x, y + height, z, mastCol, 1.8f);
    drawLine3D(x + 6.0f, y, z, x, y + height, z, mastCol, 1.8f);
    drawLine3D(x - 4.0f, y + height * 0.35f, z, x + 3.0f, y + height * 0.55f, z, mastCol, 1.2f);
    drawLine3D(x + 4.0f, y + height * 0.35f, z, x - 3.0f, y + height * 0.55f, z, mastCol, 1.2f);
    // Horizontal cross-bars
    drawLine3D(x - 7.0f, y + height * 0.72f, z + 0.5f, x + 7.0f, y + height * 0.72f, z + 0.5f, mastCol, 1.6f);

    // Blinking orange/red aviation warning beacon
    const float blink = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(time * 4.2f + static_cast<float>(phaseOffset) * 1.9f));
    drawRect3D(x - 2.0f, y + height, z + 0.5f, 4.0f, 4.0f, Color(1.00f, 0.28f, 0.12f, blink));
}

inline void CityRenderer::drawChimneyProp(float x, float y, float z, float height, float time) {
    drawBox25D(x, y, 16.0f, height, z, z - 12.0f, 6.0f, 4.0f,
               Color(0.18f, 0.12f, 0.10f, 1.0f),
               Color(0.11f, 0.07f, 0.06f, 1.0f),
               Color(0.26f, 0.18f, 0.14f, 1.0f));
    drawRect3D(x - 1.0f, y + height - 8.0f, z + 0.3f, 18.0f, 4.0f, Color(0.95f, 0.45f, 0.12f, 0.85f));

    // Drifting smoke/steam plumes
    glDepthMask(GL_FALSE);
    for (int p = 0; p < 3; ++p) {
        const float phase = positiveFmod(time * 0.45f + static_cast<float>(p) * 0.33f, 1.0f);
        const float px = x + 6.0f + phase * 18.0f;
        const float py = y + height + 6.0f + phase * 32.0f;
        const float sz = 7.0f + phase * 10.0f;
        const float alpha = (1.0f - phase) * 0.24f;
        drawRect3D(px, py, z - 2.0f, sz, sz * 0.65f, Color(0.75f, 0.64f, 0.56f, alpha));
    }
    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawPipeRackProp(float x, float y, float z, float width) {
    const Color steelDark(0.11f, 0.08f, 0.07f, 1.0f);
    const Color pipeCol  (0.24f, 0.16f, 0.12f, 1.0f);
    const Color pipeHi   (0.85f, 0.52f, 0.22f, 0.55f);
    for (float sx = x + 10.0f; sx < x + width - 6.0f; sx += 38.0f) {
        drawLine3D(sx, y, z, sx, y + 16.0f, z, steelDark, 2.0f);
    }
    drawBox25D(x, y + 10.0f, width, 5.0f, z, z - 8.0f, 4.0f, 2.5f,
               pipeCol, steelDark, Color(0.32f, 0.22f, 0.16f, 1.0f));
    drawBox25D(x + 4.0f, y + 17.0f, std::max(14.0f, width - 8.0f), 4.0f, z - 2.0f, z - 8.0f, 3.5f, 2.0f,
               pipeCol, steelDark, Color(0.32f, 0.22f, 0.16f, 1.0f));
    drawLine3D(x, y + 15.0f, z + 0.3f, x + width, y + 15.0f, z + 0.3f, pipeHi, 1.2f);
}

inline void CityRenderer::drawCraneProp(float x, float y, float z, float time) {
    const Color rustSteel(0.22f, 0.13f, 0.08f, 1.0f);
    const Color warnCol  (1.00f, 0.55f, 0.12f, 0.90f);
    // Lattice mast
    drawLine3D(x - 6.0f, y, z, x - 4.0f, y + 72.0f, z, rustSteel, 2.2f);
    drawLine3D(x + 6.0f, y, z, x + 4.0f, y + 72.0f, z, rustSteel, 2.2f);
    for (float cy = y + 10.0f; cy < y + 66.0f; cy += 14.0f) {
        drawLine3D(x - 5.0f, cy, z, x + 5.0f, cy + 12.0f, z, rustSteel, 1.3f);
        drawLine3D(x + 5.0f, cy, z, x - 5.0f, cy + 12.0f, z, rustSteel, 1.3f);
    }
    // Jib boom
    drawLine3D(x - 22.0f, y + 68.0f, z, x + 56.0f, y + 78.0f, z, rustSteel, 2.6f);
    drawLine3D(x, y + 84.0f, z, x + 52.0f, y + 78.0f, z, warnCol, 1.2f);
    drawLine3D(x, y + 84.0f, z, x - 20.0f, y + 68.0f, z, warnCol, 1.2f);
    // Hanging hoist cable
    const float sway = std::sin(time * 1.4f + x * 0.01f) * 3.0f;
    drawLine3D(x + 42.0f, y + 76.0f, z, x + 42.0f + sway, y + 48.0f, z, Color(0.65f, 0.72f, 0.80f, 0.85f), 1.4f);
    drawRect3D(x + 39.0f + sway, y + 44.0f, z, 6.0f, 5.0f, warnCol);
}

inline void CityRenderer::drawSpireFinProp(float x, float y, float z, float height, const Color& accent) {
    drawBox25D(x, y, 10.0f, height, z, z - 10.0f, 5.0f, 3.5f,
               Color(0.08f, 0.13f, 0.25f, 1.0f),
               Color(0.05f, 0.08f, 0.16f, 1.0f),
               Color(0.16f, 0.24f, 0.42f, 1.0f));
    glDepthMask(GL_FALSE);
    drawGlowingLine3D(x + 2.0f, y + 2.0f, z + 0.4f, x + 2.0f, y + height, z + 0.4f, accent, 1.8f);
    glDepthMask(GL_TRUE);
}

inline void CityRenderer::drawRooftopProps(const Platform& platform, std::size_t platformIndex, const Color& accentColor) {
    const MapTheme theme = getState().theme;
    const float t = getState().envTime;
    // Place architectural equipment on the back strip of the extruded 2.5D roof deck
    // DrawRooftop extrudes (0 -> +24, 0 -> +15, z: 0 -> -40). At u = 0.70 -> dx = +16.8, dy = +10.5, z = -28.0.
    const float deckZ  = -28.0f;
    const float deckDx = 16.8f;
    const float deckY  = platform.y + 10.5f;

    // Back parapet safety rail along far edge of 2.5D roof deck
    const float backRailZ = -37.5f;
    const float backRailX = platform.x + 22.5f;
    const float backRailY = platform.y + 14.0f;
    drawLine3D(backRailX, backRailY + 6.0f, backRailZ,
               backRailX + platform.width, backRailY + 6.0f, backRailZ,
               Color(0.22f, 0.30f, 0.48f, 0.85f), 1.4f);
    for (float px = backRailX + 10.0f; px <= backRailX + platform.width - 10.0f; px += 46.0f) {
        drawLine3D(px, backRailY, backRailZ, px, backRailY + 6.0f, backRailZ,
                   Color(0.18f, 0.24f, 0.40f, 0.85f), 1.4f);
    }

    // Subtle roof-deck neon accent pipe on the rear cornice
    drawLine3D(backRailX + 4.0f, backRailY + 1.0f, backRailZ + 0.5f,
               backRailX + 44.0f, backRailY + 1.0f, backRailZ + 0.5f,
               Color(accentColor.r, accentColor.g, accentColor.b, 0.45f), 1.5f);

    if (platform.width < 220.0f) {
        return;
    }

    if (theme == MapTheme::IndustrialWasteland) {
        if ((platformIndex % 3) == 0) {
            drawChimneyProp(platform.x + 28.0f + deckDx, deckY, deckZ, 50.0f, t);
            drawPipeRackProp(platform.x + 70.0f + deckDx, deckY, deckZ, platform.width * 0.48f);
        } else if ((platformIndex % 3) == 1) {
            drawCraneProp(platform.x + platform.width * 0.45f + deckDx, deckY, deckZ, t);
            drawChimneyProp(platform.x + platform.width - 42.0f + deckDx, deckY, deckZ, 44.0f, t);
        } else {
            drawPipeRackProp(platform.x + 24.0f + deckDx, deckY, deckZ, platform.width * 0.62f);
            drawChimneyProp(platform.x + platform.width - 44.0f + deckDx, deckY, deckZ, 56.0f, t);
        }
        return;
    }

    if (theme == MapTheme::NexusSpire) {
        if ((platformIndex % 2) == 0) {
            drawSpireFinProp(platform.x + 24.0f + deckDx, deckY, deckZ, 44.0f, accentColor);
            drawSatelliteDishProp(platform.x + platform.width * 0.50f + deckDx, deckY, deckZ);
            drawAntennaTowerProp(platform.x + platform.width - 34.0f + deckDx, deckY, deckZ, 52.0f, static_cast<int>(platformIndex), t);
        } else {
            drawAntennaTowerProp(platform.x + 30.0f + deckDx, deckY, deckZ, 46.0f, static_cast<int>(platformIndex), t);
            drawSpireFinProp(platform.x + platform.width - 44.0f + deckDx, deckY, deckZ, 48.0f, accentColor);
        }
        return;
    }

    // Default Neon District props (preserved unchanged)
    if (platform.width >= 260.0f) {
        if ((platformIndex % 3) == 0) {
            drawAntennaTowerProp(platform.x + 26.0f + deckDx, deckY, deckZ, 44.0f, static_cast<int>(platformIndex), t);
            drawHvacProp(platform.x + platform.width * 0.35f + deckDx, deckY, deckZ, t);
            drawWaterTankProp(platform.x + platform.width - 52.0f + deckDx, deckY, deckZ);
        } else if ((platformIndex % 3) == 1) {
            drawWaterTankProp(platform.x + 28.0f + deckDx, deckY, deckZ);
            drawSatelliteDishProp(platform.x + platform.width * 0.48f + deckDx, deckY, deckZ);
            drawAntennaTowerProp(platform.x + platform.width - 28.0f + deckDx, deckY, deckZ, 38.0f, static_cast<int>(platformIndex), t);
        } else {
            drawHvacProp(platform.x + 26.0f + deckDx, deckY, deckZ, t);
            drawAntennaTowerProp(platform.x + platform.width * 0.55f + deckDx, deckY, deckZ, 48.0f, static_cast<int>(platformIndex), t);
            drawSatelliteDishProp(platform.x + platform.width - 44.0f + deckDx, deckY, deckZ);
        }
    }
}

inline void CityRenderer::drawForegroundLayer(float cameraX, int virtualWidth, float cameraY) {
    (void)virtualWidth;
    const MapTheme theme = getState().theme;
    const float t = getState().envTime;
    const float fgSpan   = 1100.0f;
    const float parallax = 1.32f;
    const float offset   = positiveFmod(cameraX * parallax, fgSpan);
    const float yShift   = -cameraY * 0.55f;
    const float zFg      = 75.0f;

    Color girderDark(0.025f, 0.036f, 0.088f, 0.96f);
    Color trussEdge (0.045f, 0.068f, 0.145f, 0.96f);
    Color mastEdge  (0.06f, 0.45f, 0.68f, 0.22f);
    if (theme == MapTheme::IndustrialWasteland) {
        girderDark = Color(0.052f, 0.032f, 0.024f, 0.96f);
        trussEdge  = Color(0.115f, 0.068f, 0.042f, 0.96f);
        mastEdge   = Color(0.85f, 0.45f, 0.14f, 0.24f);
    } else if (theme == MapTheme::NexusSpire) {
        girderDark = Color(0.018f, 0.028f, 0.072f, 0.96f);
        trussEdge  = Color(0.045f, 0.085f, 0.195f, 0.96f);
        mastEdge   = Color(0.32f, 0.82f, 1.00f, 0.26f);
    }

    for (int tile = -1; tile <= 1; ++tile) {
        glPushMatrix();
        glTranslatef(-offset + static_cast<float>(tile) * fgSpan, yShift, 0.0f);

        // Lower abyss monorail girder structure (safely below all rooftops y >= 165 & behind HUD Pass 2)
        drawRect3D(0.0f, -20.0f, zFg, fgSpan, 54.0f, girderDark);
        drawLine3D(0.0f, 34.0f, zFg + 0.5f, fgSpan, 34.0f, zFg + 0.5f, trussEdge, 2.0f);
        for (float gx = 16.0f; gx < fgSpan; gx += 68.0f) {
            drawLine3D(gx, 0.0f, zFg + 0.4f, gx + 34.0f, 34.0f, zFg + 0.4f, trussEdge, 2.2f);
            drawLine3D(gx + 34.0f, 34.0f, zFg + 0.4f, gx + 68.0f, 0.0f, zFg + 0.4f, trussEdge, 2.2f);
        }

        // Passing lower monorail warning light pulses
        glDepthMask(GL_FALSE);
        for (float lx = 50.0f; lx < fgSpan; lx += 220.0f) {
            const float pulse = 0.45f + 0.45f * std::sin(t * 3.5f + lx * 0.02f);
            drawRect3D(lx, 28.0f, zFg + 0.6f, 8.0f, 3.0f, Color(1.00f, 0.52f, 0.14f, pulse));
        }

        // Translucent slim vertical foreground pylon silhouettes spaced widely (zero gameplay occlusion)
        static const float mastX[] = { 340.0f, 880.0f };
        for (int m = 0; m < 2; ++m) {
            const float mx = mastX[m];
            drawRect3D(mx, 34.0f, zFg, 7.0f, 900.0f, Color(0.02f, 0.03f, 0.08f, 0.36f));
            drawLine3D(mx + 7.0f, 34.0f, zFg + 0.2f, mx + 7.0f, 934.0f, zFg + 0.2f, mastEdge, 1.0f);
            // Upper overhead beam below top HUD (y = 490..502 vs HUD y = 510..588)
            if (cameraY < 20.0f) {
                drawRect3D(mx - 45.0f, 488.0f, zFg, 98.0f, 12.0f, Color(0.02f, 0.03f, 0.08f, 0.42f));
            }
        }
        glDepthMask(GL_TRUE);

        glPopMatrix();
    }
}

} // namespace Rooftop

#endif // CITY_RENDERER_CPP_INCLUDED
