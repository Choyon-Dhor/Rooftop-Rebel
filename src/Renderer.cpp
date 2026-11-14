#include "Renderer.h"
#include <cmath>

namespace Rooftop {

int Renderer::s_windowWidth = 1000;
int Renderer::s_windowHeight = 600;
int Renderer::s_viewportX = 0;
int Renderer::s_viewportY = 0;
int Renderer::s_viewportWidth = 1000;
int Renderer::s_viewportHeight = 600;

void Renderer::init() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glClearColor(0.02f, 0.01f, 0.05f, 1.0f);
}

void Renderer::handleReshape(int width, int height) {
    if (height <= 0) height = 1;
    s_windowWidth = width;
    s_windowHeight = height;

    // Aspect-ratio preservation (letterboxing / pillarboxing)
    // Ensures all objects stay completely visible and non-distorted upon any window resize
    const float targetAspect = (float)VIRTUAL_WIDTH / (float)VIRTUAL_HEIGHT;
    const float windowAspect = (float)width / (float)height;

    if (windowAspect > targetAspect) {
        // Window is wider than target: pillarbox (black bars on left/right)
        s_viewportHeight = height;
        s_viewportWidth = (int)(height * targetAspect);
        s_viewportX = (width - s_viewportWidth) / 2;
        s_viewportY = 0;
    } else {
        // Window is taller than target: letterbox (black bars on top/bottom)
        s_viewportWidth = width;
        s_viewportHeight = (int)(width / targetAspect);
        s_viewportX = 0;
        s_viewportY = (height - s_viewportHeight) / 2;
    }
}

void Renderer::drawRect(float x, float y, float w, float h, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

void Renderer::drawRectOutline(float x, float y, float w, float h, const Color& color, float lineWidth) {
    glLineWidth(lineWidth);
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

void Renderer::drawGradientRect(float x, float y, float w, float h, const Color& bottomColor, const Color& topColor) {
    glBegin(GL_QUADS);
        glColor4f(bottomColor.r, bottomColor.g, bottomColor.b, bottomColor.a);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glColor4f(topColor.r, topColor.g, topColor.b, topColor.a);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

void Renderer::drawLine(float x1, float y1, float x2, float y2, const Color& color, float lineWidth) {
    glLineWidth(lineWidth);
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
    glEnd();
}

void Renderer::drawText(float x, float y, const char* text, void* font, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}

void Renderer::drawBackground() {
    // 1. Deep night sky gradient (dark purple at horizon to void indigo at top)
    Color skyBottom(0.09f, 0.05f, 0.18f, 1.0f);
    Color skyTop(0.02f, 0.01f, 0.06f, 1.0f);
    drawGradientRect(0, 0, (float)VIRTUAL_WIDTH, (float)VIRTUAL_HEIGHT, skyBottom, skyTop);

    // 2. Cyber moon / energy sphere in the upper right
    const float moonX = 820.0f;
    const float moonY = 490.0f;
    const float radius = 34.0f;

    // Soft outer ring aura
    glColor4f(0.85f, 0.15f, 0.55f, 0.20f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(moonX, moonY);
        for (int i = 0; i <= 32; ++i) {
            float angle = (float)i * 2.0f * 3.14159f / 32.0f;
            glVertex2f(moonX + std::cos(angle) * (radius + 10.0f), 
                       moonY + std::sin(angle) * (radius + 10.0f));
        }
    glEnd();

    // Solid moon core (pale magenta-cyan tint)
    glColor4f(0.92f, 0.25f, 0.65f, 0.85f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(moonX, moonY);
        for (int i = 0; i <= 32; ++i) {
            float angle = (float)i * 2.0f * 3.14159f / 32.0f;
            glVertex2f(moonX + std::cos(angle) * radius, 
                       moonY + std::sin(angle) * radius);
        }
    glEnd();

    // Digital scanline rings cutting across moon
    drawLine(moonX - radius, moonY + 6.0f, moonX + radius, moonY + 6.0f, Color(0.05f, 0.02f, 0.10f, 0.7f), 2.0f);
    drawLine(moonX - radius + 4.0f, moonY - 10.0f, moonX + radius - 4.0f, moonY - 10.0f, Color(0.05f, 0.02f, 0.10f, 0.7f), 2.0f);

    // 3. Faint digital stars / beacon nodes in the upper atmosphere
    static const float stars[][3] = {
        { 60.0f, 530.0f, 0.5f }, { 140.0f, 480.0f, 0.7f }, { 210.0f, 550.0f, 0.4f },
        { 320.0f, 510.0f, 0.8f }, { 430.0f, 560.0f, 0.5f }, { 510.0f, 490.0f, 0.6f },
        { 620.0f, 540.0f, 0.7f }, { 680.0f, 470.0f, 0.4f }, { 750.0f, 520.0f, 0.6f },
        { 940.0f, 550.0f, 0.8f }, { 970.0f, 460.0f, 0.5f }
    };
    for (size_t i = 0; i < sizeof(stars) / sizeof(stars[0]); ++i) {
        float brightness = stars[i][2];
        drawRect(stars[i][0], stars[i][1], 2.0f, 2.0f, Color(0.5f, 0.8f, 1.0f, brightness));
    }
}

void Renderer::drawSkylineLayer(int layerIndex) {
    if (layerIndex == 1) {
        // ==========================================
        // Layer 1: Distant Background Skyline
        // Deepest dark purple/indigo, tall silhouettes
        // ==========================================
        Color bldgColor(0.06f, 0.04f, 0.12f, 1.0f);
        Color windowFaint(0.20f, 0.28f, 0.45f, 0.40f);

        struct DistantBldg { float x, w, h; bool spire; };
        static const DistantBldg bldgs[] = {
            { 0.0f,   75.0f, 390.0f, false },
            { 85.0f,  90.0f, 470.0f, true  },
            { 185.0f, 65.0f, 360.0f, false },
            { 260.0f, 95.0f, 440.0f, false },
            { 365.0f, 80.0f, 410.0f, true  },
            { 455.0f, 110.0f, 490.0f, true  },
            { 575.0f, 70.0f, 370.0f, false },
            { 655.0f, 115.0f, 460.0f, false },
            { 780.0f, 85.0f, 390.0f, true  },
            { 875.0f, 65.0f, 430.0f, false },
            { 950.0f, 70.0f, 380.0f, false }
        };

        for (size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const DistantBldg& b = bldgs[i];
            drawRect(b.x, 0, b.w, b.h, bldgColor);

            if (b.spire) {
                // Communications spire with blinking beacon
                drawLine(b.x + b.w * 0.5f, b.h, b.x + b.w * 0.5f, b.h + 40.0f, Color(0.18f, 0.12f, 0.30f, 1.0f), 2.0f);
                drawRect(b.x + b.w * 0.5f - 2.0f, b.h + 40.0f, 4.0f, 4.0f, Color(1.0f, 0.15f, 0.5f, 0.85f));
            }

            // Distant window columns
            for (float wy = 120.0f; wy < b.h - 30.0f; wy += 35.0f) {
                drawRect(b.x + 12.0f, wy, 4.0f, 8.0f, windowFaint);
                if (b.w > 60.0f) {
                    drawRect(b.x + b.w - 18.0f, wy, 4.0f, 8.0f, windowFaint);
                }
            }
        }
    }
    else if (layerIndex == 2) {
        // ==========================================
        // Layer 2: Midground Skyline
        // Moderate depth, angled roofs, neon magenta trims
        // ==========================================
        Color bldgColor(0.09f, 0.06f, 0.19f, 1.0f);
        Color magentaTrim(0.65f, 0.10f, 0.45f, 0.85f);
        Color windowCool(0.15f, 0.45f, 0.65f, 0.50f);

        struct MidBldg { float x, w, h; int roofType; };
        static const MidBldg bldgs[] = {
            { 20.0f,  125.0f, 320.0f, 0 },
            { 160.0f, 95.0f,  370.0f, 1 }, // With water tank
            { 270.0f, 130.0f, 290.0f, 0 },
            { 415.0f, 115.0f, 360.0f, 2 }, // With antenna frame
            { 545.0f, 140.0f, 310.0f, 0 },
            { 700.0f, 105.0f, 380.0f, 1 },
            { 820.0f, 130.0f, 295.0f, 0 }
        };

        for (size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const MidBldg& b = bldgs[i];
            drawRect(b.x, 0, b.w, b.h, bldgColor);

            // Magenta roof edge trim
            drawLine(b.x, b.h, b.x + b.w, b.h, magentaTrim, 2.0f);

            // Rooftop structures
            if (b.roofType == 1) {
                // Water reservoir tank
                drawRect(b.x + 20.0f, b.h, 28.0f, 24.0f, Color(0.14f, 0.09f, 0.28f, 1.0f));
                drawLine(b.x + 20.0f, b.h, b.x + 48.0f, b.h + 24.0f, magentaTrim, 1.0f);
            } else if (b.roofType == 2) {
                // Antenna lattice
                drawLine(b.x + 30.0f, b.h, b.x + 30.0f, b.h + 35.0f, magentaTrim, 1.5f);
                drawLine(b.x + 20.0f, b.h + 20.0f, b.x + 40.0f, b.h + 20.0f, magentaTrim, 1.0f);
            }

            // Window arrays
            for (float wx = b.x + 15.0f; wx < b.x + b.w - 15.0f; wx += 25.0f) {
                for (float wy = 90.0f; wy < b.h - 20.0f; wy += 32.0f) {
                    drawRect(wx, wy, 8.0f, 12.0f, windowCool);
                }
            }
        }
    }
    else if (layerIndex == 3) {
        // ==========================================
        // Layer 3: Near-Background Skyline
        // Richer dark purple, cyan accents, billboards & AC
        // ==========================================
        Color bldgColor(0.13f, 0.09f, 0.26f, 1.0f);
        Color cyanTrim(0.0f, 0.70f, 0.85f, 0.85f);
        Color windowBright(0.20f, 0.60f, 0.80f, 0.65f);

        struct NearBldg { float x, w, h; };
        static const NearBldg bldgs[] = {
            { -10.0f, 80.0f,  240.0f },
            { 85.0f,  135.0f, 275.0f },
            { 235.0f, 80.0f,  215.0f },
            { 330.0f, 160.0f, 255.0f },
            { 510.0f, 105.0f, 235.0f },
            { 635.0f, 145.0f, 265.0f },
            { 795.0f, 110.0f, 225.0f },
            { 920.0f, 100.0f, 250.0f }
        };

        for (size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); ++i) {
            const NearBldg& b = bldgs[i];
            drawRect(b.x, 0, b.w, b.h, bldgColor);

            // Roof top neon highlight
            drawLine(b.x, b.h, b.x + b.w, b.h, cyanTrim, 2.0f);

            // Architectural facade struts
            drawLine(b.x + 8.0f, 0, b.x + 8.0f, b.h, Color(0.09f, 0.06f, 0.18f, 1.0f), 2.0f);
            drawLine(b.x + b.w - 8.0f, 0, b.x + b.w - 8.0f, b.h, Color(0.09f, 0.06f, 0.18f, 1.0f), 2.0f);

            // Windows
            for (float wx = b.x + 22.0f; wx < b.x + b.w - 20.0f; wx += 28.0f) {
                for (float wy = 70.0f; wy < b.h - 15.0f; wy += 26.0f) {
                    drawRect(wx, wy, 12.0f, 8.0f, windowBright);
                }
            }
        }
    }
}

void Renderer::drawGround() {
    // Ground / Abyss baseline at y = 35 with a neon fog horizon
    Color fogBottom(0.04f, 0.02f, 0.08f, 1.0f);
    Color fogTop(0.12f, 0.05f, 0.22f, 0.7f);
    drawGradientRect(0, 0, (float)VIRTUAL_WIDTH, 40.0f, fogBottom, fogTop);

    // Glowing cyan & magenta ground guide lines
    drawLine(0, 36.0f, (float)VIRTUAL_WIDTH, 36.0f, Color(0.95f, 0.10f, 0.60f, 0.70f), 2.0f);
    drawLine(0, 34.0f, (float)VIRTUAL_WIDTH, 34.0f, Color(0.00f, 0.85f, 1.00f, 0.50f), 1.0f);

    // Low street grid lines vanishing down
    for (float gx = 20.0f; gx < (float)VIRTUAL_WIDTH; gx += 60.0f) {
        drawLine(gx, 0.0f, gx, 34.0f, Color(0.18f, 0.08f, 0.32f, 0.40f), 1.0f);
    }
}

void Renderer::drawRooftop(float x, float y, float w, float h, 
                          const Color& topSurfaceColor, 
                          const Color& sideFaceColor, 
                          const Color& neonTrimColor) {
    const float surfaceDepth = 10.0f;
    const float bottomY = y - h;

    // 1. Darker Side Face (the main building body below the roof slab)
    drawRect(x, bottomY, w, h - surfaceDepth, sideFaceColor);

    // Architectural grooves / dark vertical panel ribs on the side face
    Color ribColor(sideFaceColor.r * 0.6f, sideFaceColor.g * 0.6f, sideFaceColor.b * 0.6f, 1.0f);
    for (float rx = x + 30.0f; rx < x + w - 20.0f; rx += 40.0f) {
        drawLine(rx, bottomY, rx, y - surfaceDepth, ribColor, 1.5f);
    }

    // 2. Visible Top Surface Slab (lighter distinct walkable roof deck)
    drawRect(x, y - surfaceDepth, w, surfaceDepth, topSurfaceColor);

    // Subtle edge bevel
    Color bevelColor(topSurfaceColor.r * 1.3f, topSurfaceColor.g * 1.3f, topSurfaceColor.b * 1.3f, 1.0f);
    drawLine(x, y - surfaceDepth, x + w, y - surfaceDepth, bevelColor, 1.0f);

    // 3. Crisp Neon Top Highlight / Trim
    // Primary neon line at exact walkable surface y
    drawLine(x, y, x + w, y, neonTrimColor, 2.5f);
    // Subtle glow line just above
    Color glowColor(neonTrimColor.r, neonTrimColor.g, neonTrimColor.b, 0.35f);
    drawLine(x, y + 1.5f, x + w, y + 1.5f, glowColor, 1.0f);

    // Left and right corner edge caps
    drawLine(x, y - surfaceDepth, x, y, neonTrimColor, 2.0f);
    drawLine(x + w, y - surfaceDepth, x + w, y, neonTrimColor, 2.0f);
}

void Renderer::drawRooftops() {
    // Palette definitions for playable rooftops
    Color sideDark(0.08f, 0.07f, 0.14f, 1.0f);
    Color surfaceDeck(0.22f, 0.18f, 0.33f, 1.0f);
    Color neonCyan(0.00f, 0.95f, 1.00f, 1.0f);
    Color neonMagenta(1.00f, 0.12f, 0.62f, 1.0f);

    // ==============================================================
    // Rooftop 1: Left Starting Platform (Player's current perch)
    // ==============================================================
    drawRooftop(40.0f, 210.0f, 250.0f, 210.0f, surfaceDeck, sideDark, neonCyan);
    // Rooftop fixtures: Relay antenna on left side
    drawLine(65.0f, 210.0f, 65.0f, 255.0f, Color(0.35f, 0.30f, 0.50f, 1.0f), 2.0f);
    drawLine(60.0f, 235.0f, 70.0f, 235.0f, neonCyan, 1.5f);
    drawRect(63.0f, 255.0f, 4.0f, 4.0f, neonMagenta);

    // ==============================================================
    // Rooftop 2: Center-Left Lower Gap Rooftop
    // ==============================================================
    drawRooftop(340.0f, 160.0f, 230.0f, 160.0f, surfaceDeck, sideDark, neonMagenta);
    // Rooftop fixtures: Industrial HVAC unit
    drawRect(450.0f, 160.0f, 45.0f, 24.0f, Color(0.14f, 0.12f, 0.24f, 1.0f));
    drawRectOutline(450.0f, 160.0f, 45.0f, 24.0f, neonMagenta, 1.0f);
    // Vent slits
    for (float vx = 456.0f; vx < 490.0f; vx += 7.0f) {
        drawLine(vx, 164.0f, vx, 178.0f, Color(0.25f, 0.20f, 0.40f, 1.0f), 1.5f);
    }

    // ==============================================================
    // Rooftop 3: Center-Right High Platform
    // ==============================================================
    drawRooftop(615.0f, 270.0f, 185.0f, 270.0f, surfaceDeck, sideDark, neonCyan);
    // Rooftop fixtures: Safety barrier railing on left edge
    for (float rx = 620.0f; rx < 670.0f; rx += 14.0f) {
        drawLine(rx, 270.0f, rx, 286.0f, Color(0.30f, 0.25f, 0.45f, 1.0f), 1.5f);
    }
    drawLine(620.0f, 286.0f, 670.0f, 286.0f, neonCyan, 1.5f);

    // ==============================================================
    // Rooftop 4: Right Exit Ledge
    // ==============================================================
    drawRooftop(840.0f, 195.0f, 130.0f, 195.0f, surfaceDeck, sideDark, neonMagenta);
    // Fixtures: Sensor beacon
    drawLine(870.0f, 195.0f, 870.0f, 225.0f, Color(0.35f, 0.30f, 0.50f, 1.0f), 1.5f);
    drawRect(868.0f, 225.0f, 4.0f, 4.0f, neonCyan);
}

void Renderer::drawPlayer(float x, float y) {
    // Player character standing on the first rooftop (x = 160, y = 210)
    // Geometric cyberpunk runner silhouette in cyan/magenta/dark-purple

    // 1. Contact shadow on roof surface
    drawRect(x - 10.0f, y - 2.0f, 22.0f, 3.0f, Color(0.04f, 0.03f, 0.08f, 0.8f));

    // 2. Cybernetic boots / feet
    drawRect(x - 5.0f, y, 7.0f, 9.0f, Color(0.11f, 0.09f, 0.20f, 1.0f));
    drawRect(x + 3.0f, y, 7.0f, 9.0f, Color(0.11f, 0.09f, 0.20f, 1.0f));
    // Boot sole cyan trim
    drawLine(x - 5.0f, y + 1.0f, x + 2.0f, y + 1.0f, Color(0.0f, 0.95f, 1.0f, 1.0f), 1.5f);
    drawLine(x + 3.0f, y + 1.0f, x + 10.0f, y + 1.0f, Color(0.0f, 0.95f, 1.0f, 1.0f), 1.5f);

    // 3. Legs
    drawRect(x - 4.0f, y + 9.0f, 5.0f, 13.0f, Color(0.14f, 0.12f, 0.26f, 1.0f));
    drawRect(x + 3.0f, y + 9.0f, 5.0f, 13.0f, Color(0.14f, 0.12f, 0.26f, 1.0f));

    // 4. Torso / Runner Jacket (dark slate with cyber-seams)
    drawRect(x - 7.0f, y + 22.0f, 17.0f, 18.0f, Color(0.18f, 0.15f, 0.32f, 1.0f));
    // Center neon cyan power conduit seam
    drawLine(x + 1.0f, y + 23.0f, x + 1.0f, y + 40.0f, Color(0.0f, 0.95f, 1.0f, 0.9f), 1.5f);

    // 5. Stylized fluttering tech-scarf in neon magenta
    glColor4f(1.00f, 0.15f, 0.65f, 0.95f);
    glBegin(GL_TRIANGLES);
        // Scarf knot to left trail
        glVertex2f(x - 3.0f, y + 38.0f);
        glVertex2f(x - 18.0f, y + 35.0f);
        glVertex2f(x - 5.0f, y + 34.0f);

        // Secondary tail
        glVertex2f(x - 5.0f, y + 34.0f);
        glVertex2f(x - 24.0f, y + 39.0f);
        glVertex2f(x - 12.0f, y + 37.0f);
    glEnd();

    // 6. Geometric Head & Cyber Helmet
    drawRect(x - 5.0f, y + 40.0f, 12.0f, 11.0f, Color(0.13f, 0.10f, 0.24f, 1.0f));

    // Glowing Cyan Visor (horizontal sleek slit)
    drawRect(x + 1.0f, y + 45.0f, 7.0f, 3.0f, Color(0.20f, 1.00f, 1.00f, 1.0f));
    // Visor glow halo
    drawRect(x, y + 44.0f, 9.0f, 5.0f, Color(0.0f, 0.95f, 1.0f, 0.3f));
}

void Renderer::drawUI() {
    // ==========================================
    // Top-Left: Game Title & Subtitle Badge
    // ==========================================
    // Title drop-shadow in magenta
    drawText(42.0f, 548.0f, "ROOFTOP REBELS", GLUT_BITMAP_TIMES_ROMAN_24, Color(0.70f, 0.05f, 0.45f, 0.85f));
    // Title main text in brilliant white-cyan
    drawText(40.0f, 550.0f, "ROOFTOP REBELS", GLUT_BITMAP_TIMES_ROMAN_24, Color(0.90f, 0.98f, 1.00f, 1.00f));

    // Subtitle badge
    drawRect(40.0f, 526.0f, 252.0f, 15.0f, Color(0.10f, 0.07f, 0.20f, 0.85f));
    drawRectOutline(40.0f, 526.0f, 252.0f, 15.0f, Color(0.00f, 0.85f, 1.00f, 0.70f), 1.0f);
    drawText(46.0f, 530.0f, "MILESTONE 1 // SCENE FOUNDATION", GLUT_BITMAP_HELVETICA_10, Color(0.00f, 0.95f, 1.00f, 1.00f));

    // ==========================================
    // Top-Right: Sector & Status Display
    // ==========================================
    drawText(770.0f, 560.0f, "SECTOR 07 : NIGHTFALL", GLUT_BITMAP_HELVETICA_12, Color(0.75f, 0.20f, 0.60f, 0.90f));
    drawText(770.0f, 542.0f, "COORDINATES: [0, 1000] x [0, 600]", GLUT_BITMAP_HELVETICA_10, Color(0.45f, 0.55f, 0.75f, 0.85f));
    drawText(770.0f, 526.0f, "RENDERER: OPENGL FIXED-FUNCTION", GLUT_BITMAP_HELVETICA_10, Color(0.45f, 0.55f, 0.75f, 0.85f));

    // ==========================================
    // Bottom Bar: Control Hint
    // ==========================================
    drawRect(30.0f, 10.0f, 940.0f, 18.0f, Color(0.06f, 0.04f, 0.12f, 0.85f));
    drawRectOutline(30.0f, 10.0f, 940.0f, 18.0f, Color(0.25f, 0.18f, 0.40f, 0.70f), 1.0f);

    drawText(45.0f, 14.0f, "CONTROLS: [ESC] / [Q] QUIT   |   RESIZING & FULLSCREEN PRESERVE 100% VISIBILITY & ASPECT RATIO", 
             GLUT_BITMAP_HELVETICA_10, Color(0.70f, 0.80f, 0.95f, 0.90f));
}

void Renderer::renderScene() {
    // 1. Clear the entire physical window frame to the dark void color
    glViewport(0, 0, s_windowWidth, s_windowHeight);
    glClear(GL_COLOR_BUFFER_BIT);

    // 2. Set the centered, aspect-ratio-locked viewport
    glViewport(s_viewportX, s_viewportY, s_viewportWidth, s_viewportHeight);

    // 3. Configure consistent orthographic projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)VIRTUAL_WIDTH, 0.0, (double)VIRTUAL_HEIGHT, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // 4. Draw scene layers back-to-front (Painter's Algorithm)
    drawBackground();          // Sky, moon, stars
    drawSkylineLayer(1);       // Distant skyscraper silhouettes & spires
    drawSkylineLayer(2);       // Midground buildings, water towers, antennas
    drawSkylineLayer(3);       // Near background buildings, billboard trims
    drawGround();              // Neon abyss baseline & horizon fog
    drawRooftops();           // Playable platforms with visible tops & darker faces
    drawPlayer(160.0f, 210.0f);// Geometric player character on Rooftop 1
    drawUI();                  // Title, subtitle badge, and control hints

    glutSwapBuffers();
}

} // namespace Rooftop
