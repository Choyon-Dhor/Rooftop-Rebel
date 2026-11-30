#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace Rooftop {

namespace {
    // Fixed-size motion trail ring buffer (zero per-frame heap allocations)
    struct TrailNode {
        float x;
        float y;
        float torsoLeanDeg;
        float dirSign;
        bool sliding;
        bool wallJumping;
        bool jumpBoost;
        float alpha;
        float decayRate;
        bool active;
    };

    // Fixed-size particle pool (zero per-frame heap allocations)
    struct Particle {
        float x;
        float y;
        float vx;
        float vy;
        float size;
        float life;
        float maxLife;
        Color color;
        bool active;
    };

    constexpr int MAX_TRAIL_NODES = 12;
    constexpr int MAX_PARTICLES   = 64;

    TrailNode s_trailNodes[MAX_TRAIL_NODES];
    int s_trailHead = 0;
    float s_trailSampleTimer = 0.0f;

    Particle s_particles[MAX_PARTICLES];
    int s_particleHead = 0;
    unsigned int s_fxSeed = 1337u;

    // Visual-only state tracking for triggering particles and transitions
    bool s_fxInitialized     = false;
    float s_prevPlayerX      = 0.0f;
    float s_prevPlayerY      = 0.0f;
    float s_prevAnimTime     = 0.0f;
    GameState s_prevState    = GameState::MainMenu;
    float s_transitionAlpha  = 0.0f;
    Color s_transitionColor(0.0f, 0.95f, 1.0f, 1.0f);
    float s_globalVisualTime = 0.0f;

    bool s_audioMuted    = false;
    int  s_audioMaster   = 80;
    int  s_audioMusic    = 70;
    int  s_audioSfx      = 85;

    // UI layout bounds shared with hitTest* helpers
    constexpr float MS_SEL_X       = 44.0f;
    constexpr float MS_SEL_Y       = 38.0f;
    constexpr float MS_SEL_W       = 912.0f;
    constexpr float MS_SEL_H       = 424.0f;
    constexpr float MS_CARD_W      = 278.0f;
    constexpr float MS_CARD_H      = 318.0f;
    constexpr float MS_CARD_GAP    = 19.0f;
    constexpr float MS_CARDS_X     = MS_SEL_X + 20.0f;
    constexpr float MS_CARD_Y      = MS_SEL_Y + 52.0f;
    constexpr float MS_DEPLOY_X    = MS_SEL_X + 185.0f;
    constexpr float MS_DEPLOY_Y    = MS_SEL_Y + 10.0f;
    constexpr float MS_DEPLOY_W    = 360.0f;
    constexpr float MS_DEPLOY_H    = 28.0f;
    constexpr float MS_BACK_X      = MS_SEL_X + 565.0f;
    constexpr float MS_BACK_Y      = MS_SEL_Y + 10.0f;
    constexpr float MS_BACK_W      = 165.0f;
    constexpr float MS_BACK_H      = 28.0f;

    constexpr float MM_BOX_X       = 200.0f;
    constexpr float MM_BOX_Y       = 155.0f;
    constexpr float MM_SEL_BTN_X   = MM_BOX_X + 45.0f;
    constexpr float MM_SEL_BTN_Y   = MM_BOX_Y + 20.0f;
    constexpr float MM_SEL_BTN_W   = 245.0f;
    constexpr float MM_SEL_BTN_H   = 32.0f;
    constexpr float MM_PLAY_BTN_X  = MM_BOX_X + 310.0f;
    constexpr float MM_PLAY_BTN_Y  = MM_BOX_Y + 20.0f;
    constexpr float MM_PLAY_BTN_W  = 245.0f;
    constexpr float MM_PLAY_BTN_H  = 32.0f;

    // Simple deterministic pseudo-random generator in [0, 1] for particle velocities
    float nextRand01() {
        s_fxSeed = s_fxSeed * 1664525u + 1013904223u;
        return static_cast<float>((s_fxSeed >> 8) & 0xFFFFu) / 65535.0f;
    }

    bool pointInRect(float px, float py, float rx, float ry, float rw, float rh) {
        return px >= rx && px <= (rx + rw) && py >= ry && py <= (ry + rh);
    }

    void drawMapPreviewGraphic(int mapIndex, float x, float y, float w, float h, float pulseTime) {
        if (mapIndex == 0) {
            Renderer::drawGradientRect(x, y, w, h, Color(0.03f, 0.04f, 0.14f, 0.98f), Color(0.10f, 0.04f, 0.22f, 0.98f));
            // Glowing moon & horizon city
            Renderer::drawRect(x + w - 44.0f, y + h - 22.0f, 14.0f, 14.0f, Color(1.00f, 0.25f, 0.72f, 0.72f));
            const float bw[6] = { 34.0f, 38.0f, 44.0f, 36.0f, 42.0f, 38.0f };
            const float bh[6] = { 26.0f, 19.0f, 33.0f, 23.0f, 39.0f, 28.0f };
            float bx = x + 6.0f;
            for (int b = 0; b < 6; ++b) {
                const Color bCol = (b % 2 == 0) ? Color(0.06f, 0.14f, 0.28f, 0.96f) : Color(0.11f, 0.08f, 0.24f, 0.96f);
                const Color tCol = (b % 2 == 0) ? Color(0.00f, 0.95f, 1.00f, 0.95f) : Color(1.00f, 0.18f, 0.68f, 0.95f);
                Renderer::drawRect(bx, y + 2.0f, bw[b], bh[b], bCol);
                Renderer::drawLine(bx, y + 2.0f + bh[b], bx + bw[b], y + 2.0f + bh[b], tCol, 2.0f);
                bx += bw[b] + 5.0f;
            }
            // Runner parkour arc hint
            const float arcPhase = 0.6f + 0.4f * std::sin(pulseTime * 3.5f);
            Renderer::drawLine(x + 62.0f, y + 25.0f, x + 98.0f, y + 46.0f, Color(0.15f, 1.00f, 0.58f, 0.85f * arcPhase), 1.6f);
            Renderer::drawLine(x + 98.0f, y + 46.0f, x + 132.0f, y + 36.0f, Color(0.15f, 1.00f, 0.58f, 0.85f * arcPhase), 1.6f);
        } else if (mapIndex == 1) {
            Renderer::drawGradientRect(x, y, w, h, Color(0.10f, 0.05f, 0.04f, 0.98f), Color(0.20f, 0.09f, 0.05f, 0.98f));
            // Smokestacks + rising steam plumes + gantry crane + steam vent
            for (int s = 0; s < 3; ++s) {
                const float sx = x + 18.0f + static_cast<float>(s) * 86.0f;
                Renderer::drawRect(sx, y + 2.0f, 14.0f, 38.0f + static_cast<float>(s % 2) * 8.0f, Color(0.18f, 0.11f, 0.09f, 0.96f));
                const float puff = std::sin(pulseTime * 3.0f + static_cast<float>(s)) * 2.5f;
                Renderer::drawRect(sx - 2.0f + puff, y + 45.0f, 18.0f, 7.0f, Color(0.95f, 0.70f, 0.45f, 0.35f));
            }
            // Industrial platforms + hanging crane beam
            Renderer::drawRect(x + 6.0f, y + 2.0f, 72.0f, 20.0f, Color(0.22f, 0.14f, 0.10f, 0.98f));
            Renderer::drawLine(x + 6.0f, y + 22.0f, x + 78.0f, y + 22.0f, Color(1.00f, 0.58f, 0.14f, 0.96f), 2.0f);
            const float moveX = x + 98.0f + 16.0f * (0.5f + 0.5f * std::sin(pulseTime * 2.2f));
            Renderer::drawRect(moveX, y + 24.0f, 44.0f, 7.0f, Color(0.14f, 0.28f, 0.36f, 0.98f));
            Renderer::drawLine(moveX, y + 31.0f, moveX + 44.0f, y + 31.0f, Color(0.00f, 0.95f, 1.00f, 0.95f), 2.0f);
            Renderer::drawRect(x + 174.0f, y + 2.0f, 76.0f, 24.0f, Color(0.22f, 0.14f, 0.10f, 0.98f));
            Renderer::drawLine(x + 174.0f, y + 26.0f, x + 250.0f, y + 26.0f, Color(1.00f, 0.58f, 0.14f, 0.96f), 2.0f);
            // Boost vent arrow
            Renderer::drawLine(x + 210.0f, y + 28.0f, x + 210.0f, y + 52.0f, Color(0.25f, 0.98f, 0.85f, 0.85f), 2.0f);
        } else {
            Renderer::drawGradientRect(x, y, w, h, Color(0.04f, 0.03f, 0.13f, 0.98f), Color(0.12f, 0.05f, 0.26f, 0.98f));
            // Towering obsidian NEXUS monolith + twin wall-jump shaft + crimson timed laser gates
            Renderer::drawRect(x + 12.0f, y + 2.0f, 68.0f, 16.0f, Color(0.10f, 0.15f, 0.28f, 0.98f));
            Renderer::drawRect(x + 88.0f, y + 2.0f, 10.0f, 46.0f, Color(0.08f, 0.20f, 0.30f, 0.98f));
            Renderer::drawRect(x + 120.0f, y + 10.0f, 10.0f, 46.0f, Color(0.08f, 0.20f, 0.30f, 0.98f));
            Renderer::drawLine(x + 98.0f, y + 6.0f, x + 98.0f, y + 48.0f, Color(0.15f, 1.00f, 0.55f, 0.92f), 1.5f);
            Renderer::drawLine(x + 120.0f, y + 10.0f, x + 120.0f, y + 56.0f, Color(0.15f, 1.00f, 0.55f, 0.92f), 1.5f);
            // Upper skybridge + Spire monolith + pulsing red laser
            Renderer::drawRect(x + 130.0f, y + 42.0f, 114.0f, 10.0f, Color(0.14f, 0.18f, 0.34f, 0.98f));
            Renderer::drawLine(x + 130.0f, y + 52.0f, x + 244.0f, y + 52.0f, Color(0.68f, 0.38f, 1.00f, 0.96f), 2.0f);
            Renderer::drawLine(x + 188.0f, y + 2.0f, x + 188.0f, y + 60.0f,
                               Color(1.00f, 0.20f, 0.35f, 0.65f + 0.35f * std::sin(pulseTime * 6.0f)), 2.0f);
        }
        Renderer::drawRectOutline(x, y, w, h, Color(0.35f, 0.55f, 0.85f, 0.65f), 1.0f);
    }

    void drawWrappedCardDescription(float x, float yTop, const char* text, const Color& col) {
        if (text == nullptr) {
            return;
        }
        char line1[64] = {};
        char line2[64] = {};
        const std::size_t maxChars = 41;
        const std::size_t len = std::strlen(text);
        if (len <= maxChars) {
            std::snprintf(line1, sizeof(line1), "%s", text);
        } else {
            std::size_t split = maxChars;
            while (split > 15 && text[split] != ' ') {
                --split;
            }
            if (text[split] != ' ') {
                split = maxChars;
            }
            std::snprintf(line1, sizeof(line1), "%.*s", static_cast<int>(split), text);
            const char* rest = text + split;
            while (*rest == ' ') {
                ++rest;
            }
            std::snprintf(line2, sizeof(line2), "%.41s", rest);
        }
        Renderer::drawText(x, yTop, line1, GLUT_BITMAP_HELVETICA_10, col);
        if (line2[0] != '\0') {
            Renderer::drawText(x, yTop - 13.0f, line2, GLUT_BITMAP_HELVETICA_10, col);
        }
    }
}

int Renderer::s_windowWidth = 1000;
int Renderer::s_windowHeight = 600;
int Renderer::s_viewportX = 0;
int Renderer::s_viewportY = 0;
int Renderer::s_viewportWidth = 1000;
int Renderer::s_viewportHeight = 600;

void Renderer::init() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_SMOOTH);
    glClearColor(0.012f, 0.018f, 0.055f, 1.0f);
    CityRenderer::init();
    clearVisualEffects();
}

void Renderer::clearVisualEffects() {
    for (int i = 0; i < MAX_TRAIL_NODES; ++i) {
        s_trailNodes[i].active = false;
        s_trailNodes[i].alpha  = 0.0f;
    }
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        s_particles[i].active = false;
        s_particles[i].life   = 0.0f;
    }
    s_trailHead = 0;
    s_particleHead = 0;
    s_trailSampleTimer = 0.0f;
    PlayerRenderer::reset();
}

void Renderer::handleReshape(int width, int height) {
    if (width <= 0) width = 1;
    if (height <= 0) height = 1;
    s_windowWidth = width;
    s_windowHeight = height;

    const float targetAspect = (float)VIRTUAL_WIDTH / (float)VIRTUAL_HEIGHT;
    const float windowAspect = (float)width / (float)height;

    if (windowAspect > targetAspect) {
        s_viewportHeight = height;
        s_viewportWidth = std::max(1, (int)(height * targetAspect));
        s_viewportX = (width - s_viewportWidth) / 2;
        s_viewportY = 0;
    } else {
        s_viewportWidth = width;
        s_viewportHeight = std::max(1, (int)(width / targetAspect));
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

void Renderer::drawGlowingLine(float x1, float y1, float x2, float y2, const Color& color, float coreWidth) {
    // Outer soft bloom halo
    drawLine(x1, y1, x2, y2, Color(color.r, color.g, color.b, color.a * 0.25f), coreWidth + 4.0f);
    // Inner neon glow
    drawLine(x1, y1, x2, y2, Color(color.r, color.g, color.b, color.a * 0.65f), coreWidth + 1.5f);
    // Bright core
    drawLine(x1, y1, x2, y2, Color(std::min(1.0f, color.r + 0.25f),
                                   std::min(1.0f, color.g + 0.25f),
                                   std::min(1.0f, color.b + 0.25f),
                                   color.a), coreWidth);
}

void Renderer::drawPanelWithBrackets(float x, float y, float w, float h,
                                     const Color& bgColor,
                                     const Color& borderColor,
                                     const Color& bracketColor) {
    drawRect(x, y, w, h, bgColor);
    drawRectOutline(x, y, w, h, borderColor, 1.2f);

    const float cLen = std::min(12.0f, std::min(w, h) * 0.25f);
    // Bottom-left bracket
    drawLine(x, y, x + cLen, y, bracketColor, 2.5f);
    drawLine(x, y, x, y + cLen, bracketColor, 2.5f);
    // Bottom-right bracket
    drawLine(x + w - cLen, y, x + w, y, bracketColor, 2.5f);
    drawLine(x + w, y, x + w, y + cLen, bracketColor, 2.5f);
    // Top-left bracket
    drawLine(x, y + h, x + cLen, y + h, bracketColor, 2.5f);
    drawLine(x, y + h - cLen, x, y + h, bracketColor, 2.5f);
    // Top-right bracket
    drawLine(x + w - cLen, y + h, x + w, y + h, bracketColor, 2.5f);
    drawLine(x + w, y + h - cLen, x + w, y + h, bracketColor, 2.5f);
}

void Renderer::drawText(float x, float y, const char* text, void* font, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}

void Renderer::drawText3D(float x, float y, float z, const char* text, void* font, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glRasterPos3f(x, y, z);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}

void Renderer::spawnParticleBurst(float x, float y, int count, const Color& primaryColor,
                                  bool isLanding, float directionalBiasX) {
    for (int i = 0; i < count; ++i) {
        Particle& p = s_particles[s_particleHead];
        s_particleHead = (s_particleHead + 1) % MAX_PARTICLES;

        p.active = true;
        p.x      = x + (nextRand01() - 0.5f) * 14.0f;
        p.y      = y + nextRand01() * 4.0f;
        if (std::fabs(directionalBiasX) > 0.1f) {
            // Directional spark spray (wall kicks, high-speed friction slides)
            p.vx = directionalBiasX * (55.0f + nextRand01() * 145.0f);
            p.vy = 20.0f + nextRand01() * 125.0f;
        } else if (isLanding) {
            // Horizontal splash along the rooftop surface
            const float dir = (i % 2 == 0) ? 1.0f : -1.0f;
            p.vx = dir * (45.0f + nextRand01() * 125.0f);
            p.vy = 28.0f + nextRand01() * 95.0f;
        } else {
            // Jump propulsion burst
            p.vx = (nextRand01() - 0.5f) * 145.0f;
            p.vy = 45.0f + nextRand01() * 135.0f;
        }
        p.size    = 2.2f + nextRand01() * 2.6f;
        p.maxLife = 0.20f + nextRand01() * 0.20f;
        p.life    = p.maxLife;
        if (i % 4 == 0) {
            p.color = Color(1.00f, 0.20f, 0.70f, 1.0f);
        } else if (isLanding && i % 3 == 0) {
            p.color = Color(1.00f, 0.80f, 0.20f, 1.0f);
        } else {
            p.color = primaryColor;
        }
    }
}

void Renderer::updateEnvironment(float dt, GameState state) {
    float clampedDt = dt;
    if (clampedDt < 0.0f) {
        clampedDt = 0.0f;
    } else if (clampedDt > 0.05f) {
        clampedDt = 0.05f;
    }

    CityRenderer::update(clampedDt, state);
    s_globalVisualTime += clampedDt;
    if (s_transitionAlpha > 0.0f) {
        s_transitionAlpha = std::max(0.0f, s_transitionAlpha - clampedDt * 1.4f);
    }
}

void Renderer::updateVisualEffects(const Player& player, GameState state) {
    CityVisualState& cityState = CityRenderer::getState();
    float dt = 0.016f;
    if (cityState.envUpdatedThisFrame) {
        dt = cityState.lastFrameDt;
        cityState.envUpdatedThisFrame = false;
    } else {
        dt = player.getAnimTime() - s_prevAnimTime;
        if (dt < 0.0f || dt > 0.1f) {
            dt = 0.016f;
        }
        CityRenderer::update(dt, state);
        s_globalVisualTime += dt;
        if (s_transitionAlpha > 0.0f) {
            s_transitionAlpha = std::max(0.0f, s_transitionAlpha - dt * 1.4f);
        }
    }
    s_prevAnimTime = player.getAnimTime();

    if (!s_fxInitialized) {
        s_fxInitialized = true;
        s_prevPlayerX   = player.getX();
        s_prevPlayerY   = player.getY();
        s_prevState     = state;
        PlayerRenderer::update(player, 0.0f, state);
        return;
    }

    // Detect state transitions for subtle screen flash
    if (state != s_prevState) {
        if (state == GameState::Victory) {
            s_transitionColor = Color(0.15f, 1.00f, 0.55f, 1.0f);
            s_transitionAlpha = 0.28f;
        } else if (state == GameState::GameOver) {
            s_transitionColor = Color(1.00f, 0.15f, 0.30f, 1.0f);
            s_transitionAlpha = 0.30f;
        } else if (state == GameState::Playing && s_prevState == GameState::MainMenu) {
            s_transitionColor = Color(0.00f, 0.95f, 1.00f, 1.0f);
            s_transitionAlpha = 0.22f;
        }
        s_prevState = state;
    }

    // If player teleported (respawned or restarted), reset trail & pose cleanly
    const float jumpDist = std::fabs(player.getX() - s_prevPlayerX) + std::fabs(player.getY() - s_prevPlayerY);
    if (jumpDist > 120.0f) {
        clearVisualEffects();
        s_transitionColor = Color(1.00f, 0.20f, 0.55f, 1.0f);
        s_transitionAlpha = 0.22f;
    }

    // Advance articulated player animation state machine, scarf physics, and landing/wall-kick impact waves
    const PlayerFrameEvents events = PlayerRenderer::update(player, dt, state);
    const PlayerVisualState& pvs = PlayerRenderer::getState();

    if (state == GameState::Playing) {
        // 1. Landing sparks + impact wave, jump takeoff burst, and wall-kick spark fountain
        if (events.landedThisStep) {
            const int sparkCount = 12 + static_cast<int>(events.impactSeverity * 8.0f);
            spawnParticleBurst(player.getX(), player.getY(), sparkCount, Color(0.05f, 0.96f, 1.00f, 1.0f), true);
        } else if (events.jumpedThisStep) {
            spawnParticleBurst(player.getX(), player.getY(), 12, Color(0.05f, 0.96f, 1.00f, 1.0f), false);
        } else if (events.wallJumpedThisStep) {
            spawnParticleBurst(events.wallContactX, player.getY() + 22.0f, 16,
                               Color(0.18f, 1.00f, 0.62f, 1.0f), false, events.wallKickDirX);
        }

        // Slide friction sparks
        const float dirSign = (player.getFacing() == FacingDirection::Left) ? -1.0f : 1.0f;
        if (player.isGrounded() && player.isSliding() && std::fabs(player.getVx()) > 75.0f) {
            if (nextRand01() > 0.30f) {
                const float slideTailBias = (player.getVx() > 0.0f) ? -1.0f : 1.0f;
                spawnParticleBurst(player.getX() - dirSign * 6.0f, player.getY(), 2,
                                   Color(1.00f, 0.78f, 0.18f, 1.0f), true, slideTailBias);
            }
        }

        // 2. Speed trail while fast running & stronger glowing motion trail during jumps/wall-jumps
        const float absVx       = std::fabs(player.getVx());
        const bool isFastRun    = player.isGrounded() && !player.isSliding() && absVx >= 148.0f;
        const bool isJumpTrail  = !player.isGrounded() && (player.getVy() > 110.0f || pvs.wallJumpTimer > 0.0f);
        const bool isSlideTrail = player.isSliding() && absVx >= 85.0f;
        const bool isFastDrop   = !player.isGrounded() && player.getVy() < -360.0f;

        s_trailSampleTimer += dt;
        const float sampleInterval = (isJumpTrail || pvs.wallJumpTimer > 0.0f) ? 0.018f : 0.024f;
        if ((isFastRun || isJumpTrail || isSlideTrail || isFastDrop) && s_trailSampleTimer >= sampleInterval) {
            s_trailSampleTimer = 0.0f;
            TrailNode& node = s_trailNodes[s_trailHead];
            s_trailHead = (s_trailHead + 1) % MAX_TRAIL_NODES;

            node.x            = player.getX();
            node.y            = player.getY();
            node.torsoLeanDeg = pvs.currentPose.torsoLeanDeg;
            node.dirSign      = dirSign;
            node.sliding      = player.isSliding();
            node.wallJumping  = (pvs.wallJumpTimer > 0.0f);
            node.jumpBoost    = isJumpTrail;
            node.alpha        = isJumpTrail ? 0.50f : (isSlideTrail ? 0.38f : 0.32f);
            node.decayRate    = isJumpTrail ? 2.25f : 3.45f;
            node.active       = true;
        }

        // 3. Decay trail nodes & advance particles
        for (int i = 0; i < MAX_TRAIL_NODES; ++i) {
            if (s_trailNodes[i].active) {
                s_trailNodes[i].alpha -= dt * s_trailNodes[i].decayRate;
                if (s_trailNodes[i].alpha <= 0.01f) {
                    s_trailNodes[i].active = false;
                }
            }
        }

        for (int i = 0; i < MAX_PARTICLES; ++i) {
            Particle& p = s_particles[i];
            if (p.active) {
                p.x    += p.vx * dt;
                p.y    += p.vy * dt;
                p.vy   -= 380.0f * dt;
                p.life -= dt;
                if (p.life <= 0.0f) {
                    p.active = false;
                }
            }
        }
    }

    s_prevPlayerX = player.getX();
    s_prevPlayerY = player.getY();
}

void Renderer::drawMotionTrail() {
    for (int i = 0; i < MAX_TRAIL_NODES; ++i) {
        const TrailNode& n = s_trailNodes[i];
        if (!n.active || n.alpha <= 0.01f) {
            continue;
        }
        const float a = n.alpha;
        const float z = 3.5f;

        Color primary = n.jumpBoost ? Color(0.05f, 0.96f, 1.00f, a * 0.72f)
                                    : Color(0.98f, 0.78f, 0.18f, a * 0.56f);
        Color accent  = n.wallJumping ? Color(0.18f, 1.00f, 0.62f, a * 0.68f)
                                      : Color(1.00f, 0.18f, 0.68f, a * 0.54f);
        if (n.sliding) {
            primary = Color(1.00f, 0.22f, 0.70f, a * 0.62f);
            accent  = Color(0.05f, 0.96f, 1.00f, a * 0.52f);
        }

        PlayerRenderer::drawGhostSilhouette(n.x, n.y, z, n.torsoLeanDeg, n.dirSign,
                                            n.sliding, n.wallJumping, primary, accent);

        // Sleek horizontal speed/jump wake ribbons behind each active trail node
        CityRenderer::drawLine3D(n.x - n.dirSign * 2.0f, n.y + (n.sliding ? 10.0f : 32.0f), z - 0.1f,
                                 n.x - n.dirSign * (n.jumpBoost ? 22.0f : 14.0f),
                                 n.y + (n.sliding ? 10.0f : 30.0f), z - 0.1f,
                                 Color(primary.r, primary.g, primary.b, a * 0.55f), n.jumpBoost ? 2.0f : 1.4f);
    }
}

void Renderer::drawParticles() {
    PlayerRenderer::drawImpactWaves();
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        const Particle& p = s_particles[i];
        if (!p.active || p.life <= 0.0f) {
            continue;
        }
        const float ratio = std::max(0.0f, std::min(1.0f, p.life / p.maxLife));
        const float s = p.size * (0.5f + 0.5f * ratio);
        CityRenderer::drawRect3D(p.x - s * 0.5f, p.y - s * 0.5f, 7.5f, s, s,
                                 Color(p.color.r, p.color.g, p.color.b, ratio * 0.9f));
    }
}

void Renderer::drawBackground() {
    CityRenderer::drawSkyAndMoon(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
}

void Renderer::drawSkylineLayer(int layerIndex) {
    if (layerIndex == 1) {
        CityRenderer::drawDistantSkylineLayer(0.0f, VIRTUAL_WIDTH);
    } else if (layerIndex == 2) {
        CityRenderer::drawMidgroundSkylineLayer(0.0f, VIRTUAL_WIDTH);
    } else if (layerIndex == 3) {
        CityRenderer::drawNearBackgroundLayer(0.0f, VIRTUAL_WIDTH);
    }
}

void Renderer::drawParallaxSkylineLayer(int layerIndex, float cameraX) {
    if (layerIndex == 1) {
        CityRenderer::drawDistantSkylineLayer(cameraX, VIRTUAL_WIDTH);
    } else if (layerIndex == 2) {
        CityRenderer::drawMidgroundSkylineLayer(cameraX, VIRTUAL_WIDTH);
    } else if (layerIndex == 3) {
        CityRenderer::drawNearBackgroundLayer(cameraX, VIRTUAL_WIDTH);
    }
}

void Renderer::drawGround(float startX, float endX) {
    const float width = (endX - startX) + 400.0f;
    const float sx = startX - 200.0f;
    const float zAbyss = -85.0f;

    glDepthMask(GL_FALSE);
    // Deep urban canyon night haze below rooftop gaps
    CityRenderer::drawGradientRect3D(sx, 0.0f, zAbyss, width, 110.0f,
                                     Color(0.025f, 0.032f, 0.095f, 0.92f),
                                     Color(0.065f, 0.045f, 0.180f, 0.0f));
    CityRenderer::drawGradientRect3D(sx, 0.0f, zAbyss + 2.0f, width, 46.0f,
                                     Color(0.090f, 0.045f, 0.220f, 0.72f),
                                     Color(0.020f, 0.140f, 0.240f, 0.0f));

    // Subtle canyon horizon glow lines & light shafts
    CityRenderer::drawLine3D(sx, 28.0f, zAbyss + 3.0f, sx + width, 28.0f, zAbyss + 3.0f,
                             Color(0.65f, 0.14f, 0.52f, 0.42f), 1.4f);
    CityRenderer::drawLine3D(sx, 24.0f, zAbyss + 3.0f, sx + width, 24.0f, zAbyss + 3.0f,
                             Color(0.00f, 0.72f, 0.90f, 0.30f), 1.0f);
    for (float gx = sx + 45.0f; gx < sx + width; gx += 110.0f) {
        CityRenderer::drawGradientRect3D(gx, 0.0f, zAbyss + 1.0f, 18.0f, 88.0f,
                                         Color(0.04f, 0.22f, 0.36f, 0.16f),
                                         Color(0.04f, 0.22f, 0.36f, 0.0f));
    }
    glDepthMask(GL_TRUE);
}

void Renderer::drawRooftop(float x, float y, float w, float h, 
                           const Color& topSurfaceColor, 
                           const Color& sideFaceColor, 
                           const Color& neonTrimColor) {
    const float zFront = 0.0f;
    const float zBack  = -40.0f;
    const float extX   = 24.0f;
    const float extY   = 15.0f;
    const float bottomY = y - h;
    const float surfaceSlabH = 12.0f;

    // 1. 2.5D Extruded Right Side Face (Deep shadowed blue-navy with structural slab seams)
    const Color extrudedSideColor(sideFaceColor.r * 0.55f, sideFaceColor.g * 0.55f, sideFaceColor.b * 0.65f, 1.0f);
    CityRenderer::drawQuad3D(x + w, bottomY, zFront,
                             x + w + extX, bottomY + extY, zBack,
                             x + w + extX, y + extY, zBack,
                             x + w, y, zFront,
                             extrudedSideColor);

    const Color sideRib(sideFaceColor.r * 0.35f, sideFaceColor.g * 0.38f, sideFaceColor.b * 0.50f, 1.0f);
    for (float fy = bottomY + 38.0f; fy < y - surfaceSlabH; fy += 42.0f) {
        CityRenderer::drawLine3D(x + w, fy, zFront + 0.1f,
                                 x + w + extX, fy + extY, zBack + 0.1f,
                                 sideRib, 1.5f);
    }

    // 2. 2.5D Extruded Top Walkable Rooftop Deck (Receding into -Z)
    const Color deckBackCol(topSurfaceColor.r * 0.62f, topSurfaceColor.g * 0.65f, topSurfaceColor.b * 0.72f, 1.0f);
    glBegin(GL_QUADS);
        glColor4f(topSurfaceColor.r, topSurfaceColor.g, topSurfaceColor.b, 1.0f);
        glVertex3f(x, y, zFront);
        glVertex3f(x + w, y, zFront);
        glColor4f(deckBackCol.r, deckBackCol.g, deckBackCol.b, 1.0f);
        glVertex3f(x + w + extX, y + extY, zBack);
        glVertex3f(x + extX, y + extY, zBack);
    glEnd();

    // Concrete deck walkway joints across 2.5D roof depth
    const Color seamCol(topSurfaceColor.r * 0.72f, topSurfaceColor.g * 0.74f, topSurfaceColor.b * 0.80f, 0.90f);
    for (float jx = x + 44.0f; jx < x + w - 20.0f; jx += 56.0f) {
        CityRenderer::drawLine3D(jx, y, zFront + 0.15f, jx + extX, y + extY, zBack + 0.15f, seamCol, 1.2f);
    }

    // 3. Front Concrete Building Facade (z = 0) with structural pilasters & subtle recessed bays
    CityRenderer::drawRect3D(x, bottomY, zFront, w, h - surfaceSlabH, sideFaceColor);
    const Color pilasterCol(sideFaceColor.r * 0.72f, sideFaceColor.g * 0.72f, sideFaceColor.b * 0.80f, 1.0f);
    for (float rx = x + 28.0f; rx < x + w - 20.0f; rx += 46.0f) {
        CityRenderer::drawRect3D(rx - 2.0f, bottomY, zFront + 0.15f, 4.0f, h - surfaceSlabH, pilasterCol);
    }
    for (float fy = bottomY + 38.0f; fy < y - surfaceSlabH; fy += 42.0f) {
        CityRenderer::drawLine3D(x, fy, zFront + 0.2f, x + w, fy, zFront + 0.2f, pilasterCol, 1.6f);
    }

    // Front Top Cornice Lip
    CityRenderer::drawRect3D(x, y - surfaceSlabH, zFront, w, surfaceSlabH, topSurfaceColor);
    const Color bevelColor(std::min(1.0f, topSurfaceColor.r * 1.45f),
                           std::min(1.0f, topSurfaceColor.g * 1.45f),
                           std::min(1.0f, topSurfaceColor.b * 1.45f), 1.0f);
    CityRenderer::drawLine3D(x, y - surfaceSlabH, zFront + 0.2f, x + w, y - surfaceSlabH, zFront + 0.2f, bevelColor, 1.4f);

    // 4. Selective Illumination: Dim facade utility slits & glowing walkable edge runner
    glDepthMask(GL_FALSE);
    for (float rx = x + 36.0f; rx < x + w - 28.0f; rx += 46.0f) {
        if (y - surfaceSlabH > 72.0f) {
            CityRenderer::drawRect3D(rx, y - 40.0f, zFront + 0.25f, 14.0f, 4.0f,
                                     Color(neonTrimColor.r, neonTrimColor.g, neonTrimColor.b, 0.18f));
        }
        if (y - surfaceSlabH > 120.0f) {
            CityRenderer::drawRect3D(rx + 2.0f, y - 82.0f, zFront + 0.25f, 10.0f, 3.0f,
                                     Color(0.25f, 0.55f, 0.85f, 0.14f));
        }
    }
    for (float tx = x + 14.0f; tx < x + w - 14.0f; tx += 24.0f) {
        CityRenderer::drawRect3D(tx, y - 6.0f, zFront + 0.25f, 7.0f, 2.0f,
                                 Color(neonTrimColor.r, neonTrimColor.g, neonTrimColor.b, 0.28f));
    }

    // Subtle crisp white rim highlight + glowing neon trim along the walkable front edge
    CityRenderer::drawGlowingLine3D(x, y, zFront + 0.3f, x + w, y, zFront + 0.3f, neonTrimColor, 2.0f);
    CityRenderer::drawLine3D(x, y + 0.6f, zFront + 0.6f, x + w, y + 0.6f, zFront + 0.6f,
                             Color(0.92f, 0.97f, 1.00f, 0.42f), 1.0f);
    CityRenderer::drawGlowingLine3D(x, y - surfaceSlabH, zFront + 0.3f, x, y, zFront + 0.3f, neonTrimColor, 1.6f);
    CityRenderer::drawGlowingLine3D(x + w, y - surfaceSlabH, zFront + 0.3f, x + w, y, zFront + 0.3f, neonTrimColor, 1.6f);
    CityRenderer::drawLine3D(x + w, y, zFront + 0.3f, x + w + extX, y + extY, zBack + 0.3f,
                             Color(neonTrimColor.r, neonTrimColor.g, neonTrimColor.b, 0.45f), 1.4f);
    glDepthMask(GL_TRUE);
}

void Renderer::drawRooftops() {
    Level defaultLevel;
    drawLevel(defaultLevel);
}

void Renderer::drawLevel(const Level& level) {
    drawLevel(level, -100000.0f);
}

void Renderer::drawLevel(const Level& level, float cameraX) {
    const float t = CityRenderer::getState().envTime;
    const MapTheme theme = level.getTheme();
    const bool useCulling = (cameraX > -50000.0f);
    const float cullMinX = cameraX - 320.0f;
    const float cullMaxX = cameraX + static_cast<float>(VIRTUAL_WIDTH) + 320.0f;
    auto isVisibleX = [&](float xLeft, float xRight) {
        return !useCulling || (xRight >= cullMinX && xLeft <= cullMaxX);
    };

    Color sideDark(0.055f, 0.075f, 0.155f, 1.0f);
    Color surfaceDeck(0.165f, 0.205f, 0.345f, 1.0f);
    Color trimPrimary(0.00f, 0.90f, 1.00f, 1.0f);
    Color trimSecondary(0.95f, 0.16f, 0.65f, 1.0f);
    if (theme == MapTheme::IndustrialWasteland) {
        sideDark      = Color(0.115f, 0.075f, 0.058f, 1.0f);
        surfaceDeck   = Color(0.245f, 0.165f, 0.125f, 1.0f);
        trimPrimary   = Color(1.00f, 0.56f, 0.12f, 1.0f);
        trimSecondary = Color(0.18f, 0.88f, 0.72f, 1.0f);
    } else if (theme == MapTheme::NexusSpire) {
        sideDark      = Color(0.042f, 0.064f, 0.138f, 1.0f);
        surfaceDeck   = Color(0.135f, 0.185f, 0.320f, 1.0f);
        trimPrimary   = Color(0.28f, 0.96f, 1.00f, 1.0f);
        trimSecondary = Color(0.64f, 0.36f, 1.00f, 1.0f);
    }

    const Color neonCyan(0.00f, 0.90f, 1.00f, 1.0f);
    const Color neonMagenta(0.95f, 0.16f, 0.65f, 1.0f);
    const Color warnOrange(1.00f, 0.56f, 0.12f, 1.0f);
    const Color techGreen(0.15f, 1.00f, 0.55f, 1.0f);
    const Color dangerRed(1.00f, 0.20f, 0.22f, 1.0f);
    const Color softWhite(0.90f, 0.96f, 1.00f, 0.72f);

    // 1. 2.5D Playable Rooftop Platforms & Non-Colliding Architectural Props
    const std::vector<Platform>& platforms = level.getPlatforms();
    for (size_t i = 0; i < platforms.size(); ++i) {
        const Platform& p = platforms[i];
        if (!isVisibleX(p.left(), p.right())) {
            continue;
        }
        const Color& trim = (i % 2 == 0) ? trimPrimary : trimSecondary;
        drawRooftop(p.x, p.y, p.width, p.height, surfaceDeck, sideDark, trim);
        CityRenderer::drawRooftopProps(p, i, trim);
    }

    // 1B. Moving Crane / Elevator Platforms
    const std::vector<MovingPlatform>& movingPlatforms = level.getMovingPlatforms();
    for (size_t i = 0; i < movingPlatforms.size(); ++i) {
        const MovingPlatform& mp = movingPlatforms[i];
        const float minSpanX = std::min(mp.startX, mp.endX);
        const float maxSpanX = std::max(mp.startX, mp.endX) + mp.width;
        if (!isVisibleX(minSpanX, maxSpanX)) {
            continue;
        }
        const float halfW = mp.width * 0.5f;
        const float halfH = mp.height * 0.5f;

        // Guide rail track between endpoints
        glDepthMask(GL_FALSE);
        CityRenderer::drawLine3D(mp.startX + halfW, mp.startY - halfH, -18.0f,
                                 mp.endX + halfW,   mp.endY - halfH,   -18.0f,
                                 Color(0.00f, 0.78f, 0.95f, 0.40f), 2.0f);
        CityRenderer::drawRect3D(mp.startX + halfW - 4.0f, mp.startY - halfH - 4.0f, -17.5f,
                                 8.0f, 8.0f, Color(0.00f, 0.85f, 1.00f, 0.45f));
        CityRenderer::drawRect3D(mp.endX + halfW - 4.0f, mp.endY - halfH - 4.0f, -17.5f,
                                 8.0f, 8.0f, Color(0.00f, 0.85f, 1.00f, 0.45f));
        glDepthMask(GL_TRUE);

        CityRenderer::drawBox25D(mp.x, mp.y - mp.height, mp.width, mp.height,
                                 2.0f, -20.0f, 12.0f, 7.0f,
                                 Color(0.14f, 0.22f, 0.34f, 1.0f),
                                 Color(0.08f, 0.13f, 0.22f, 1.0f),
                                 Color(0.24f, 0.34f, 0.48f, 1.0f));
        glDepthMask(GL_FALSE);
        CityRenderer::drawGlowingLine3D(mp.x, mp.y, 2.2f, mp.x + mp.width, mp.y, 2.2f, neonCyan, 2.0f);
        CityRenderer::drawGlowingLine3D(mp.x, mp.y - mp.height, 2.2f, mp.x + mp.width, mp.y - mp.height, 2.2f, warnOrange, 1.4f);
        for (float sx = mp.x + 12.0f; sx < mp.x + mp.width - 10.0f; sx += 22.0f) {
            CityRenderer::drawLine3D(sx, mp.y - mp.height + 3.0f, 2.3f, sx + 8.0f, mp.y - 3.0f, 2.3f,
                                     Color(1.00f, 0.65f, 0.15f, 0.72f), 1.8f);
        }
        glDepthMask(GL_TRUE);
    }

    // 1C. Collapsing Platforms (Solid -> Shaking crack telegraph -> Vanished ghost outline)
    const std::vector<CollapsingPlatform>& collapsingPlatforms = level.getCollapsingPlatforms();
    for (size_t i = 0; i < collapsingPlatforms.size(); ++i) {
        const CollapsingPlatform& cp = collapsingPlatforms[i];
        if (!cp.isSolid()) {
            const float recoveryFrac = (cp.respawnDelay > 0.01f)
                                           ? std::min(1.0f, cp.stateTimer / cp.respawnDelay)
                                           : 0.0f;
            glDepthMask(GL_FALSE);
            CityRenderer::drawRect3D(cp.x, cp.y - cp.height, 1.0f, cp.width, cp.height,
                                     Color(0.95f, 0.45f, 0.15f, 0.08f + 0.14f * recoveryFrac));
            CityRenderer::drawLine3D(cp.x, cp.y, 1.5f, cp.x + cp.width, cp.y, 1.5f,
                                     Color(1.00f, 0.55f, 0.20f, 0.35f + 0.35f * recoveryFrac), 1.4f);
            CityRenderer::drawLine3D(cp.x, cp.y - cp.height, 1.5f, cp.x + cp.width, cp.y - cp.height, 1.5f,
                                     Color(1.00f, 0.45f, 0.15f, 0.25f), 1.0f);
            glDepthMask(GL_TRUE);
            continue;
        }

        float shakeX = 0.0f;
        float shakeY = 0.0f;
        Color edgeCol = warnOrange;
        if (cp.state == CollapsingState::Shaking) {
            shakeX = std::sin(cp.stateTimer * 68.0f) * 2.4f;
            shakeY = std::cos(cp.stateTimer * 92.0f) * 1.4f;
            edgeCol = dangerRed;
        }

        const float drawX = cp.x + shakeX;
        const float drawY = cp.y + shakeY;
        CityRenderer::drawBox25D(drawX, drawY - cp.height, cp.width, cp.height,
                                 1.5f, -18.0f, 10.0f, 6.0f,
                                 Color(0.22f, 0.13f, 0.12f, 1.0f),
                                 Color(0.14f, 0.08f, 0.08f, 1.0f),
                                 Color(0.32f, 0.20f, 0.18f, 1.0f));
        glDepthMask(GL_FALSE);
        CityRenderer::drawGlowingLine3D(drawX, drawY, 1.9f, drawX + cp.width, drawY, 1.9f, edgeCol, 2.0f);
        // Jagged stress fractures
        CityRenderer::drawLine3D(drawX + cp.width * 0.25f, drawY - 1.0f, 2.0f,
                                 drawX + cp.width * 0.33f, drawY - cp.height + 2.0f, 2.0f,
                                 edgeCol, 1.5f);
        CityRenderer::drawLine3D(drawX + cp.width * 0.65f, drawY - 1.0f, 2.0f,
                                 drawX + cp.width * 0.56f, drawY - cp.height + 2.0f, 2.0f,
                                 edgeCol, 1.5f);
        glDepthMask(GL_TRUE);
    }

    // 2. Start Point Pad
    const float startX = level.getStartX();
    const float startY = level.getStartY();
    CityRenderer::drawBox25D(startX - 18.0f, startY, 36.0f, 4.0f, 1.0f, -12.0f, 7.0f, 4.5f,
                             neonCyan, Color(0.0f, 0.55f, 0.70f, 1.0f), softWhite);
    drawText3D(startX - 16.0f, startY + 10.0f, 6.0f, "START", GLUT_BITMAP_HELVETICA_10,
               Color(0.75f, 0.98f, 1.00f, 0.95f));

    // 3. 2.5D Solid Obstacles (Low Obstacles, Static Barriers, Overhead Slide Barriers)
    const std::vector<Obstacle>& obstacles = level.getObstacles();
    for (size_t i = 0; i < obstacles.size(); ++i) {
        const Obstacle& obs = obstacles[i];
        const AABB& b = obs.bounds;

        if (obs.type == ObstacleType::LowObstacle) {
            CityRenderer::drawBox25D(b.x, b.y, b.width, b.height, 1.5f, -18.0f, 10.0f, 6.0f,
                                     Color(0.11f, 0.16f, 0.28f, 1.0f),
                                     Color(0.06f, 0.09f, 0.18f, 1.0f),
                                     Color(0.20f, 0.28f, 0.44f, 1.0f));
            for (float vx = b.x + 6.0f; vx < b.right() - 4.0f; vx += 7.0f) {
                CityRenderer::drawLine3D(vx, b.y + 5.0f, 1.8f, vx, b.top() - 5.0f, 1.8f,
                                         Color(0.05f, 0.08f, 0.16f, 1.0f), 1.6f);
            }
            glDepthMask(GL_FALSE);
            CityRenderer::drawGlowingLine3D(b.x, b.top(), 1.9f, b.right(), b.top(), 1.9f, neonCyan, 1.6f);
            CityRenderer::drawLine3D(b.x, b.top() + 0.5f, 2.1f, b.right(), b.top() + 0.5f, 2.1f, softWhite, 1.0f);
            glDepthMask(GL_TRUE);
        } else if (obs.type == ObstacleType::SlideBarrier) {
            // Twin structural support struts anchored behind the clearance lane
            CityRenderer::drawLine3D(b.x + 3.0f, b.y - 28.0f, -6.0f, b.x + 3.0f, b.y, -6.0f,
                                     Color(0.18f, 0.24f, 0.38f, 1.0f), 2.4f);
            CityRenderer::drawLine3D(b.right() - 3.0f, b.y - 28.0f, -6.0f, b.right() - 3.0f, b.y, -6.0f,
                                     Color(0.18f, 0.24f, 0.38f, 1.0f), 2.4f);
            CityRenderer::drawBox25D(b.x, b.y, b.width, b.height, 2.0f, -20.0f, 10.0f, 6.0f,
                                     Color(0.12f, 0.09f, 0.24f, 1.0f),
                                     Color(0.07f, 0.05f, 0.15f, 1.0f),
                                     Color(0.20f, 0.14f, 0.36f, 1.0f));
            glDepthMask(GL_FALSE);
            CityRenderer::drawGlowingLine3D(b.x, b.y, 2.3f, b.right(), b.y, 2.3f, neonCyan, 2.0f);
            CityRenderer::drawGlowingLine3D(b.x, b.top(), 2.3f, b.right(), b.top(), 2.3f, neonMagenta, 1.4f);
            glDepthMask(GL_TRUE);
            drawText3D(b.x + 8.0f, b.top() + 7.0f, 6.0f, "SLIDE [S]", GLUT_BITMAP_HELVETICA_10, neonCyan);
        } else {
            CityRenderer::drawBox25D(b.x, b.y, b.width, b.height, 1.5f, -18.0f, 10.0f, 6.0f,
                                     Color(0.15f, 0.11f, 0.22f, 1.0f),
                                     Color(0.09f, 0.06f, 0.14f, 1.0f),
                                     Color(0.26f, 0.18f, 0.34f, 1.0f));
            CityRenderer::drawLine3D(b.x + 2.0f, b.y + 2.0f, 1.8f, b.right() - 2.0f, b.top() - 2.0f, 1.8f,
                                     Color(1.00f, 0.45f, 0.12f, 0.80f), 1.6f);
            CityRenderer::drawLine3D(b.x + 2.0f, b.top() - 2.0f, 1.8f, b.right() - 2.0f, b.y + 2.0f, 1.8f,
                                     Color(1.00f, 0.45f, 0.12f, 0.80f), 1.6f);
            glDepthMask(GL_FALSE);
            CityRenderer::drawGlowingLine3D(b.x, b.top(), 1.9f, b.right(), b.top(), 1.9f, warnOrange, 1.8f);
            glDepthMask(GL_TRUE);
        }
    }

    // 4. Rooftop Hazards (Static Electric Strips, Periodic Steam Vents, Timed Laser Gates)
    const std::vector<Hazard>& hazards = level.getHazards();
    const float hazPulse = 0.65f + 0.35f * (0.5f + 0.5f * std::sin(t * 7.5f));
    for (size_t i = 0; i < hazards.size(); ++i) {
        const Hazard& haz = hazards[i];
        const AABB& h = haz.bounds;
        if (!isVisibleX(h.left(), h.right())) {
            continue;
        }

        if (haz.kind == HazardKind::SteamBoost) {
            // Pressurized cool cyan-emerald vertical launch vent
            CityRenderer::drawBox25D(h.x - 3.0f, h.y, h.width + 6.0f, 9.0f, 1.5f, -14.0f, 8.0f, 5.0f,
                                     Color(0.08f, 0.24f, 0.28f, 1.0f),
                                     Color(0.05f, 0.14f, 0.18f, 1.0f),
                                     techGreen);
            const bool boostActive = haz.isBoostActiveNow();
            const bool boostWarn   = haz.isWarningNow();
            glDepthMask(GL_FALSE);
            if (boostActive) {
                CityRenderer::drawRect3D(h.x, h.y + 9.0f, 1.8f, h.width, std::max(6.0f, h.height - 9.0f),
                                         Color(0.15f, 0.96f, 0.78f, 0.22f * hazPulse));
                CityRenderer::drawRect3D(h.x + 5.0f, h.y + 9.0f, 2.0f, std::max(4.0f, h.width - 10.0f),
                                         std::max(6.0f, h.height - 9.0f),
                                         Color(0.85f, 1.00f, 0.96f, 0.44f * hazPulse));
                const float scroll = std::fmod(t * 95.0f, 22.0f);
                for (float cy = h.y + 14.0f + scroll; cy < h.top() - 6.0f; cy += 22.0f) {
                    const float midX = h.centerX();
                    CityRenderer::drawLine3D(midX - 8.0f, cy, 2.2f, midX, cy + 7.0f, 2.2f, techGreen, 2.0f);
                    CityRenderer::drawLine3D(midX, cy + 7.0f, 2.2f, midX + 8.0f, cy, 2.2f, techGreen, 2.0f);
                }
                CityRenderer::drawGlowingLine3D(h.x, h.y + 9.0f, 2.3f, h.right(), h.y + 9.0f, 2.3f, neonCyan, 2.0f);
            } else if (boostWarn) {
                CityRenderer::drawGlowingLine3D(h.x, h.y + 9.0f, 2.2f, h.right(), h.y + 9.0f, 2.2f,
                                                Color(0.20f, 0.96f, 0.85f, hazPulse), 1.8f);
            } else {
                CityRenderer::drawLine3D(h.x + 2.0f, h.y + 9.0f, 2.0f, h.right() - 2.0f, h.y + 9.0f, 2.0f,
                                         Color(0.20f, 0.60f, 0.68f, 0.55f), 1.4f);
            }
            glDepthMask(GL_TRUE);
            drawText3D(h.x - 2.0f, h.y + 14.0f, 6.0f, "UPDRAFT", GLUT_BITMAP_HELVETICA_10, techGreen);
            continue;
        }

        if (haz.kind == HazardKind::SteamVent) {
            // Industrial floor steam nozzle
            CityRenderer::drawBox25D(h.x - 2.0f, h.y, h.width + 4.0f, 8.0f, 1.5f, -14.0f, 8.0f, 5.0f,
                                     Color(0.24f, 0.16f, 0.12f, 1.0f),
                                     Color(0.14f, 0.09f, 0.07f, 1.0f),
                                     Color(0.36f, 0.24f, 0.18f, 1.0f));
            const bool active = haz.isHazardousNow();
            const bool warn   = haz.isWarningNow();
            glDepthMask(GL_FALSE);
            if (active) {
                CityRenderer::drawRect3D(h.x, h.y + 8.0f, 1.8f, h.width, std::max(4.0f, h.height - 8.0f),
                                         Color(1.00f, 0.66f, 0.32f, 0.24f));
                CityRenderer::drawRect3D(h.x + 3.0f, h.y + 8.0f, 2.0f, std::max(4.0f, h.width - 6.0f),
                                         std::max(4.0f, h.height - 8.0f),
                                         Color(0.95f, 0.96f, 0.98f, 0.56f * hazPulse));
                for (float vx = h.x + 5.0f; vx < h.right() - 3.0f; vx += 7.0f) {
                    const float sway = std::sin(t * 19.0f + vx) * 2.5f;
                    CityRenderer::drawLine3D(vx, h.y + 8.0f, 2.2f, vx + sway, h.top(), 2.2f,
                                             Color(1.00f, 0.92f, 0.80f, 0.72f), 1.8f);
                }
                CityRenderer::drawGlowingLine3D(h.x, h.y + 8.0f, 2.3f, h.right(), h.y + 8.0f, 2.3f, warnOrange, 2.0f);
            } else if (warn) {
                CityRenderer::drawGlowingLine3D(h.x, h.y + 8.0f, 2.2f, h.right(), h.y + 8.0f, 2.2f,
                                                Color(1.00f, 0.68f, 0.15f, hazPulse), 2.0f);
                for (float vx = h.x + 6.0f; vx < h.right() - 4.0f; vx += 9.0f) {
                    CityRenderer::drawLine3D(vx, h.y + 8.0f, 2.1f, vx + 2.0f, h.y + h.height * 0.42f, 2.1f,
                                             Color(1.00f, 0.80f, 0.50f, 0.42f * hazPulse), 1.2f);
                }
            } else {
                CityRenderer::drawLine3D(h.x + 2.0f, h.y + 8.0f, 2.0f, h.right() - 2.0f, h.y + 8.0f, 2.0f,
                                         Color(0.35f, 0.55f, 0.65f, 0.55f), 1.4f);
            }
            glDepthMask(GL_TRUE);
            continue;
        }

        if (haz.kind == HazardKind::TimedLaser) {
            const bool verticalBeam = (h.height >= h.width);
            const bool active = haz.isHazardousNow();
            const bool warn   = haz.isWarningNow();

            // Emitter pylons at ends
            if (verticalBeam) {
                CityRenderer::drawBox25D(h.x - 3.0f, h.y, h.width + 6.0f, 7.0f, 1.8f, -12.0f, 7.0f, 4.0f,
                                         Color(0.18f, 0.22f, 0.34f, 1.0f),
                                         Color(0.10f, 0.12f, 0.20f, 1.0f), neonCyan);
                CityRenderer::drawBox25D(h.x - 3.0f, h.top() - 7.0f, h.width + 6.0f, 7.0f, 1.8f, -12.0f, 7.0f, 4.0f,
                                         Color(0.18f, 0.22f, 0.34f, 1.0f),
                                         Color(0.10f, 0.12f, 0.20f, 1.0f), neonCyan);
            } else {
                CityRenderer::drawBox25D(h.x, h.y - 3.0f, 7.0f, h.height + 6.0f, 1.8f, -12.0f, 7.0f, 4.0f,
                                         Color(0.18f, 0.22f, 0.34f, 1.0f),
                                         Color(0.10f, 0.12f, 0.20f, 1.0f), neonCyan);
                CityRenderer::drawBox25D(h.right() - 7.0f, h.y - 3.0f, 7.0f, h.height + 6.0f, 1.8f, -12.0f, 7.0f, 4.0f,
                                         Color(0.18f, 0.22f, 0.34f, 1.0f),
                                         Color(0.10f, 0.12f, 0.20f, 1.0f), neonCyan);
            }

            glDepthMask(GL_FALSE);
            if (active) {
                CityRenderer::drawRect3D(h.x - 1.0f, h.y, 2.0f, h.width + 2.0f, h.height,
                                         Color(1.00f, 0.12f, 0.32f, 0.38f * hazPulse));
                if (verticalBeam) {
                    CityRenderer::drawGlowingLine3D(h.centerX(), h.y + 6.0f, 2.3f,
                                                    h.centerX(), h.top() - 6.0f, 2.3f,
                                                    Color(1.00f, 0.18f, 0.36f, 0.98f), 3.2f);
                    CityRenderer::drawLine3D(h.centerX(), h.y + 6.0f, 2.4f,
                                             h.centerX(), h.top() - 6.0f, 2.4f,
                                             Color(1.00f, 0.92f, 0.95f, 0.95f), 1.4f);
                } else {
                    CityRenderer::drawGlowingLine3D(h.x + 6.0f, h.centerY(), 2.3f,
                                                    h.right() - 6.0f, h.centerY(), 2.3f,
                                                    Color(1.00f, 0.18f, 0.36f, 0.98f), 3.2f);
                    CityRenderer::drawLine3D(h.x + 6.0f, h.centerY(), 2.4f,
                                             h.right() - 6.0f, h.centerY(), 2.4f,
                                             Color(1.00f, 0.92f, 0.95f, 0.95f), 1.4f);
                }
            } else if (warn) {
                if (verticalBeam) {
                    CityRenderer::drawLine3D(h.centerX(), h.y + 6.0f, 2.2f,
                                             h.centerX(), h.top() - 6.0f, 2.2f,
                                             Color(1.00f, 0.68f, 0.15f, 0.72f * hazPulse), 1.3f);
                } else {
                    CityRenderer::drawLine3D(h.x + 6.0f, h.centerY(), 2.2f,
                                             h.right() - 6.0f, h.centerY(), 2.2f,
                                             Color(1.00f, 0.68f, 0.15f, 0.72f * hazPulse), 1.3f);
                }
            }
            glDepthMask(GL_TRUE);
            continue;
        }

        // Default HazardKind::StaticElectric strip
        CityRenderer::drawBox25D(h.x, h.y, h.width, 4.0f, 1.5f, -12.0f, 7.0f, 4.0f,
                                 dangerRed, Color(0.55f, 0.08f, 0.10f, 1.0f), warnOrange);

        glDepthMask(GL_FALSE);
        CityRenderer::drawRect3D(h.x - 3.0f, h.y, 1.8f, h.width + 6.0f, h.height + 5.0f,
                                 Color(1.00f, 0.25f, 0.10f, 0.26f * hazPulse));

        glColor4f(1.00f, 0.32f, 0.16f, 0.96f);
        glBegin(GL_TRIANGLES);
        const float spikeW = 8.0f;
        for (float sx = h.x; sx + spikeW <= h.right() + 0.5f; sx += spikeW) {
            glVertex3f(sx, h.y + 4.0f, 1.8f);
            glVertex3f(sx + spikeW, h.y + 4.0f, 1.8f);
            glVertex3f(sx + spikeW * 0.5f, h.top(), 1.8f);
        }
        glEnd();
        glDepthMask(GL_TRUE);
    }

    // 5. 2.5D Designated Wall-Jump Surfaces
    const std::vector<WallJumpSurface>& walls = level.getWallJumpSurfaces();
    for (size_t i = 0; i < walls.size(); ++i) {
        const AABB& w = walls[i].bounds;
        CityRenderer::drawBox25D(w.x, w.y, w.width, w.height, 1.5f, -20.0f, 10.0f, 6.0f,
                                 Color(0.08f, 0.16f, 0.26f, 1.0f),
                                 Color(0.05f, 0.10f, 0.17f, 1.0f),
                                 Color(0.14f, 0.28f, 0.42f, 1.0f));
        glDepthMask(GL_FALSE);
        CityRenderer::drawGlowingLine3D(w.x, w.y, 1.8f, w.x, w.top(), 1.8f, techGreen, 1.7f);
        CityRenderer::drawGlowingLine3D(w.right(), w.y, 1.8f, w.right(), w.top(), 1.8f, techGreen, 1.7f);
        for (float wy = w.y + 14.0f; wy < w.top() - 10.0f; wy += 18.0f) {
            CityRenderer::drawLine3D(w.x + 3.0f, wy, 1.9f, w.centerX(), wy + 7.0f, 1.9f, techGreen, 2.0f);
            CityRenderer::drawLine3D(w.centerX(), wy + 7.0f, 1.9f, w.right() - 3.0f, wy, 1.9f, techGreen, 2.0f);
        }
        glDepthMask(GL_TRUE);
        drawText3D(w.x - 14.0f, w.top() + 9.0f, 6.0f, "WALL [W]", GLUT_BITMAP_HELVETICA_10, techGreen);
    }

    // 6. Checkpoints (2.5D Relay Pylons)
    const std::vector<Checkpoint>& checkpoints = level.getCheckpoints();
    for (size_t i = 0; i < checkpoints.size(); ++i) {
        const Checkpoint& cp = checkpoints[i];
        const AABB& b = cp.bounds;
        const Color beaconColor = cp.activated ? techGreen : neonMagenta;

        CityRenderer::drawBox25D(b.x, b.y, b.width, 4.0f, 1.0f, -12.0f, 6.0f, 4.0f,
                                 beaconColor, Color(0.10f, 0.15f, 0.25f, 1.0f), softWhite);
        glDepthMask(GL_FALSE);
        CityRenderer::drawGlowingLine3D(b.centerX(), b.y, 1.5f, b.centerX(), b.top(), 1.5f, beaconColor, 2.0f);
        CityRenderer::drawRect3D(b.centerX(), b.top() - 18.0f, 1.6f, 18.0f, 14.0f,
                                 Color(beaconColor.r, beaconColor.g, beaconColor.b, 0.72f));
        glDepthMask(GL_TRUE);
        drawText3D(b.x - 6.0f, b.top() + 8.0f, 6.0f, cp.activated ? "CP [OK]" : "CHECKPOINT",
                   GLUT_BITMAP_HELVETICA_10, beaconColor);
    }

    // 7. 2.5D Finish Extraction Portal
    const AABB& fin = level.getFinishPoint().bounds;
    const Color finishColor = level.isCompleted() ? techGreen : neonCyan;
    CityRenderer::drawBox25D(fin.x - 4.0f, fin.top(), fin.width + 8.0f, 6.0f, 2.0f, -24.0f, 14.0f, 8.0f,
                             Color(0.14f, 0.20f, 0.36f, 1.0f),
                             Color(0.08f, 0.12f, 0.22f, 1.0f),
                             softWhite);

    glDepthMask(GL_FALSE);
    CityRenderer::drawRect3D(fin.x - 4.0f, fin.y, 1.6f, fin.width + 8.0f, fin.height + 4.0f,
                             Color(finishColor.r, finishColor.g, finishColor.b, 0.18f));
    CityRenderer::drawRect3D(fin.x, fin.y, 1.7f, fin.width, fin.height, Color(0.05f, 0.25f, 0.35f, 0.58f));
    CityRenderer::drawGlowingLine3D(fin.x, fin.y, 2.0f, fin.x, fin.top(), 2.0f, finishColor, 2.2f);
    CityRenderer::drawGlowingLine3D(fin.right(), fin.y, 2.0f, fin.right(), fin.top(), 2.0f, finishColor, 2.2f);
    CityRenderer::drawGlowingLine3D(fin.x + 6.0f, fin.y + 6.0f, 2.1f, fin.right() - 6.0f, fin.top() - 6.0f, 2.1f,
                                    Color(neonMagenta.r, neonMagenta.g, neonMagenta.b, 0.45f), 1.4f);
    glDepthMask(GL_TRUE);
    drawText3D(fin.x + 2.0f, fin.top() + 12.0f, 6.0f, "FINISH", GLUT_BITMAP_HELVETICA_12, finishColor);
}

void Renderer::drawPlayer(float x, float y) {
    Player defaultPlayer(x, y);
    drawPlayer(defaultPlayer);
}

void Renderer::drawPlayer(const Player& player) {
    PlayerRenderer::draw(player);
}

void Renderer::drawStateOverlay(GameState state, const Level& level,
                                const DataFragmentManager* fragments,
                                const MapManager* mapManager) {
    // Render subtle non-blocking transition flash if active
    if (s_transitionAlpha > 0.005f) {
        drawRect(0.0f, 0.0f, (float)VIRTUAL_WIDTH, (float)VIRTUAL_HEIGHT,
                 Color(s_transitionColor.r, s_transitionColor.g, s_transitionColor.b, s_transitionAlpha));
    }

    if (state == GameState::Playing) {
        return;
    }

    // Dim screen backdrop
    drawRect(0.0f, 0.0f, (float)VIRTUAL_WIDTH, (float)VIRTUAL_HEIGHT, Color(0.02f, 0.01f, 0.06f, 0.76f));

    const Color neonCyan(0.00f, 0.95f, 1.00f, 1.0f);
    const Color neonMagenta(1.00f, 0.15f, 0.65f, 1.0f);
    const Color neonGreen(0.15f, 1.00f, 0.55f, 1.0f);
    const float pulse = 0.70f + 0.30f * std::sin(s_globalVisualTime * 5.0f);

    if (state == GameState::MapSelect) {
        const float selX = MS_SEL_X;
        const float selY = MS_SEL_Y;
        const float selW = MS_SEL_W;
        const float selH = MS_SEL_H;

        drawPanelWithBrackets(selX, selY, selW, selH,
                              Color(0.05f, 0.04f, 0.13f, 0.97f),
                              Color(0.00f, 0.85f, 1.00f, 0.82f),
                              neonCyan);
        drawGradientRect(selX + 4.0f, selY + selH - 46.0f, selW - 8.0f, 42.0f,
                         Color(0.12f, 0.06f, 0.25f, 0.92f),
                         Color(0.06f, 0.03f, 0.16f, 0.92f));
        drawGlowingLine(selX + 12.0f, selY + selH - 46.0f, selX + selW - 12.0f, selY + selH - 46.0f, neonMagenta, 1.5f);

        drawText(selX + 292.0f, selY + selH - 30.0f, "MISSION SECTOR SELECT", GLUT_BITMAP_TIMES_ROMAN_24, Color(0.95f, 0.99f, 1.00f, 1.0f));

        const int mapCount = (mapManager != nullptr) ? mapManager->getMapCount() : 3;
        const int selected = (mapManager != nullptr) ? mapManager->getSelectedIndex() : 0;

        for (int i = 0; i < mapCount && i < 3; ++i) {
            const float cx = MS_CARDS_X + static_cast<float>(i) * (MS_CARD_W + MS_CARD_GAP);
            const float cardY = MS_CARD_Y;
            const float cardW = MS_CARD_W;
            const float cardH = MS_CARD_H;
            const bool isSelected = (i == selected);
            const bool completed  = (mapManager != nullptr) ? mapManager->isCompleted(i) : false;

            const MapDefinition* def = (mapManager != nullptr) ? &mapManager->getMapDefinition(i) : nullptr;
            const MapProgress* prog  = (mapManager != nullptr) ? &mapManager->getProgress(i) : nullptr;

            Color cardBg     = isSelected ? Color(0.08f, 0.11f, 0.24f, 0.97f) : Color(0.04f, 0.06f, 0.14f, 0.93f);
            Color cardBorder = isSelected ? Color(0.15f, 1.00f, 0.65f, 0.98f) : Color(0.00f, 0.68f, 0.85f, 0.62f);
            Color bracketCol = isSelected ? neonGreen : neonCyan;

            drawPanelWithBrackets(cx, cardY, cardW, cardH, cardBg, cardBorder, bracketCol);

            // Top card stripe
            const Color stripeCol = (i == 0) ? Color(0.00f, 0.88f, 1.00f, 0.90f)
                                  : ((i == 1) ? Color(1.00f, 0.58f, 0.14f, 0.90f)
                                              : Color(0.75f, 0.35f, 1.00f, 0.90f));
            drawRect(cx + 8.0f, cardY + cardH - 28.0f, cardW - 16.0f, 20.0f,
                     Color(stripeCol.r * 0.22f, stripeCol.g * 0.22f, stripeCol.b * 0.25f, 0.95f));
            drawRectOutline(cx + 8.0f, cardY + cardH - 28.0f, cardW - 16.0f, 20.0f, stripeCol, 1.0f);

            char headerBuf[32];
            std::snprintf(headerBuf, sizeof(headerBuf), "MISSION 0%d", i + 1);
            drawText(cx + 16.0f, cardY + cardH - 22.0f, headerBuf, GLUT_BITMAP_HELVETICA_12, stripeCol);

            const char* badgeText = completed ? "CLEARED" : "OPEN // READY";
            const Color badgeCol  = completed ? neonGreen : neonCyan;
            drawText(cx + cardW - (completed ? 66.0f : 88.0f), cardY + cardH - 22.0f, badgeText, GLUT_BITMAP_HELVETICA_10, badgeCol);

            const char* mapNames[3] = { "NEON DISTRICT", "INDUSTRIAL WASTELAND", "NEXUS CORPORATE SPIRE" };
            const char* subNames[3] = { "SECTOR 07 // HORIZON RUN", "SECTOR 12 // SMELTER FOUNDRY", "SECTOR 00 // ORBITAL ASCENT" };
            drawText(cx + 12.0f, cardY + cardH - 48.0f, mapNames[i], GLUT_BITMAP_HELVETICA_18,
                     Color(0.96f, 0.99f, 1.00f, 1.0f));
            drawText(cx + 12.0f, cardY + cardH - 64.0f, (def != nullptr && !def->sectorSubtitle.empty()) ? def->sectorSubtitle.c_str() : subNames[i],
                     GLUT_BITMAP_HELVETICA_10, stripeCol);

            // Distinctive thematic visual preview card inset
            drawMapPreviewGraphic(i, cx + 10.0f, cardY + cardH - 138.0f, cardW - 20.0f, 66.0f, s_globalVisualTime);

            const char* diffLabel = (def != nullptr && !def->difficultyLabel.empty()) ? def->difficultyLabel.c_str() : "STANDARD";
            const char* estLabel  = (def != nullptr && !def->estimatedTimeLabel.empty()) ? def->estimatedTimeLabel.c_str() : "3-4 MIN";
            char metaLine1[64];
            std::snprintf(metaLine1, sizeof(metaLine1), "DIFF: %-11s | EST: %s", diffLabel, estLabel);
            drawText(cx + 12.0f, cardY + cardH - 156.0f, metaLine1, GLUT_BITMAP_HELVETICA_10,
                     Color(0.88f, 0.92f, 0.99f, 0.96f));

            const int totalCollectibles = (def != nullptr && !def->collectibles.empty())
                                              ? static_cast<int>(def->collectibles.size())
                                              : DataFragmentManager::TOTAL_FRAGMENTS;
            const int bestFrags = (prog != nullptr) ? prog->bestFragments : 0;
            char metaLine2[64];
            std::snprintf(metaLine2, sizeof(metaLine2), "COLLECTIBLES: %d / %d ITEMS", bestFrags, totalCollectibles);
            drawText(cx + 12.0f, cardY + cardH - 174.0f, metaLine2, GLUT_BITMAP_HELVETICA_10,
                     (bestFrags >= totalCollectibles) ? neonGreen : neonCyan);

            char bestTimeStr[32];
            if (prog != nullptr && prog->bestTime > 0.0f) {
                Level::formatTime(prog->bestTime, bestTimeStr, sizeof(bestTimeStr));
            } else {
                std::snprintf(bestTimeStr, sizeof(bestTimeStr), "--:--.--");
            }
            const int bestScore = (prog != nullptr) ? prog->bestScore : 0;
            char metaLine3[64];
            std::snprintf(metaLine3, sizeof(metaLine3), "BEST: %s  |  TOP PTS: %d", bestTimeStr, bestScore);
            drawText(cx + 12.0f, cardY + cardH - 192.0f, metaLine3, GLUT_BITMAP_HELVETICA_10,
                     (prog != nullptr && prog->bestTime > 0.0f) ? neonGreen : Color(0.75f, 0.84f, 0.96f, 0.94f));

            // Short mission description wrapped cleanly inside the card
            if (def != nullptr) {
                drawWrappedCardDescription(cx + 12.0f, cardY + cardH - 216.0f,
                                           def->description.c_str(),
                                           Color(0.80f, 0.88f, 0.98f, 0.94f));
            }

            if (isSelected) {
                drawRect(cx + 12.0f, cardY + 12.0f, cardW - 24.0f, 28.0f, Color(0.05f, 0.28f, 0.22f, 0.94f));
                drawRectOutline(cx + 12.0f, cardY + 12.0f, cardW - 24.0f, 28.0f, Color(0.15f, 1.00f, 0.55f, pulse), 1.5f);
                drawText(cx + 38.0f, cardY + 22.0f, "SELECTED // CLICK TO DEPLOY", GLUT_BITMAP_HELVETICA_12, neonGreen);
            } else {
                drawRect(cx + 12.0f, cardY + 12.0f, cardW - 24.0f, 28.0f, Color(0.04f, 0.08f, 0.18f, 0.88f));
                drawRectOutline(cx + 12.0f, cardY + 12.0f, cardW - 24.0f, 28.0f, Color(0.00f, 0.72f, 0.90f, 0.65f), 1.0f);
                drawText(cx + 42.0f, cardY + 22.0f, "CLICK OR PRESS [1/2/3]", GLUT_BITMAP_HELVETICA_10, neonCyan);
            }
        }

        // Bottom Deploy & Back buttons matching MS_DEPLOY_* & MS_BACK_*
        drawRect(MS_DEPLOY_X, MS_DEPLOY_Y, MS_DEPLOY_W, MS_DEPLOY_H, Color(0.05f, 0.25f, 0.20f, 0.92f));
        drawRectOutline(MS_DEPLOY_X, MS_DEPLOY_Y, MS_DEPLOY_W, MS_DEPLOY_H, Color(0.15f, 1.00f, 0.55f, pulse), 1.5f);
        drawText(MS_DEPLOY_X + 36.0f, MS_DEPLOY_Y + 9.0f, "[ENTER / SPACE] LAUNCH SELECTED MISSION", GLUT_BITMAP_HELVETICA_12, neonGreen);

        drawRect(MS_BACK_X, MS_BACK_Y, MS_BACK_W, MS_BACK_H, Color(0.08f, 0.06f, 0.20f, 0.92f));
        drawRectOutline(MS_BACK_X, MS_BACK_Y, MS_BACK_W, MS_BACK_H, neonCyan, 1.2f);
        drawText(MS_BACK_X + 24.0f, MS_BACK_Y + 9.0f, "[M / B] MAIN MENU", GLUT_BITMAP_HELVETICA_12, neonCyan);
        return;
    }

    const float boxX = 200.0f;
    const float boxY = 155.0f;
    const float boxW = 600.0f;
    const float boxH = 295.0f;

    drawPanelWithBrackets(boxX, boxY, boxW, boxH,
                          Color(0.07f, 0.04f, 0.16f, 0.96f),
                          Color(0.00f, 0.85f, 1.00f, 0.75f),
                          neonCyan);

    // Header accent bar inside modal
    drawGradientRect(boxX + 4.0f, boxY + boxH - 52.0f, boxW - 8.0f, 48.0f,
                     Color(0.14f, 0.06f, 0.28f, 0.90f),
                     Color(0.08f, 0.04f, 0.18f, 0.90f));
    drawGlowingLine(boxX + 12.0f, boxY + boxH - 52.0f, boxX + boxW - 12.0f, boxY + boxH - 52.0f, neonMagenta, 1.5f);

    char timeBuf[32];
    char bestBuf[32];
    Level::formatTime(level.getElapsedTime(), timeBuf, sizeof(timeBuf));
    if (level.hasBestTime()) {
        Level::formatTime(level.getBestTime(), bestBuf, sizeof(bestBuf));
    } else {
        std::snprintf(bestBuf, sizeof(bestBuf), "--:--.--");
    }

    if (state == GameState::MainMenu) {
        drawText(boxX + 168.0f, boxY + 258.0f, "ROOFTOP REBELS", GLUT_BITMAP_TIMES_ROMAN_24, Color(0.92f, 0.98f, 1.00f, 1.0f));
        drawText(boxX + 148.0f, boxY + 222.0f, level.getMapTitle(), GLUT_BITMAP_HELVETICA_12, neonCyan);

        char recordLine[80];
        std::snprintf(recordLine, sizeof(recordLine), "ACTIVE SECTOR BEST    : %s", bestBuf);
        drawText(boxX + 168.0f, boxY + 190.0f, recordLine, GLUT_BITMAP_HELVETICA_12, neonGreen);

        drawText(boxX + 85.0f, boxY + 150.0f, "[A / D] or [LEFT / RIGHT] : Sprint Left & Right", GLUT_BITMAP_HELVETICA_12, Color(0.85f, 0.92f, 1.00f, 1.0f));
        drawText(boxX + 85.0f, boxY + 126.0f, "[SPACE] : Jump   |   [S / DOWN] : Slide   |   [W / UP] : Wall Jump", GLUT_BITMAP_HELVETICA_12, Color(0.85f, 0.92f, 1.00f, 1.0f));
        drawText(boxX + 85.0f, boxY + 102.0f, "[M] : Mission Select (3 Maps Unlocked)  |  [P] : Pause  |  [R] : Restart", GLUT_BITMAP_HELVETICA_12, Color(0.85f, 0.92f, 1.00f, 1.0f));
        drawText(boxX + 85.0f, boxY + 78.0f,  "[V] : Mute Audio  |  [- / =] : Music Vol  |  [[ / ]] : SFX Vol", GLUT_BITMAP_HELVETICA_12, neonCyan);

        drawRect(MM_SEL_BTN_X, MM_SEL_BTN_Y, MM_SEL_BTN_W, MM_SEL_BTN_H, Color(0.05f, 0.25f, 0.20f, 0.88f));
        drawRectOutline(MM_SEL_BTN_X, MM_SEL_BTN_Y, MM_SEL_BTN_W, MM_SEL_BTN_H, Color(0.15f, 1.00f, 0.55f, pulse), 1.5f);
        drawText(MM_SEL_BTN_X + 24.0f, MM_SEL_BTN_Y + 10.0f, "[ENTER / M] MISSION SELECT", GLUT_BITMAP_HELVETICA_12, neonGreen);

        drawRect(MM_PLAY_BTN_X, MM_PLAY_BTN_Y, MM_PLAY_BTN_W, MM_PLAY_BTN_H, Color(0.06f, 0.14f, 0.28f, 0.88f));
        drawRectOutline(MM_PLAY_BTN_X, MM_PLAY_BTN_Y, MM_PLAY_BTN_W, MM_PLAY_BTN_H, neonCyan, 1.4f);
        drawText(MM_PLAY_BTN_X + 26.0f, MM_PLAY_BTN_Y + 10.0f, "[SPACE / R] QUICK LAUNCH", GLUT_BITMAP_HELVETICA_12, neonCyan);
    } else if (state == GameState::Paused) {
        char pauseTimeLine[80];
        std::snprintf(pauseTimeLine, sizeof(pauseTimeLine), "STOPWATCH PAUSED AT : %s", timeBuf);

        drawText(boxX + 195.0f, boxY + 258.0f, "TIME TRIAL PAUSED", GLUT_BITMAP_TIMES_ROMAN_24, neonCyan);
        drawText(boxX + 175.0f, boxY + 188.0f, pauseTimeLine, GLUT_BITMAP_HELVETICA_18, Color(0.98f, 0.88f, 0.35f, 1.0f));
        drawText(boxX + 175.0f, boxY + 142.0f, "Press [P] to Resume Time Trial", GLUT_BITMAP_HELVETICA_18, Color(0.92f, 0.96f, 1.00f, 1.0f));
        drawText(boxX + 175.0f, boxY + 102.0f, "Press [R] to Restart Run (00:00.00)", GLUT_BITMAP_HELVETICA_12, Color(0.75f, 0.85f, 0.98f, 1.0f));
        drawText(boxX + 175.0f, boxY + 74.0f,  "Press [M] for Mission Select", GLUT_BITMAP_HELVETICA_12, neonCyan);
        drawText(boxX + 175.0f, boxY + 46.0f,  "Press [V] Mute  |  [- / =] Music  |  [[ / ]] SFX  |  [ESC] Exit", GLUT_BITMAP_HELVETICA_10, Color(0.75f, 0.85f, 0.98f, 1.0f));
    } else if (state == GameState::Victory) {
        char finalBuf[32];
        Level::formatTime(level.getFinalTime(), finalBuf, sizeof(finalBuf));

        char finalLine[96];
        std::snprintf(finalLine, sizeof(finalLine), "FINAL COMPLETION TIME : %s", finalBuf);

        char bestLine[96];
        std::snprintf(bestLine, sizeof(bestLine), "FASTEST SAVED RECORD  : %s", bestBuf);

        drawText(boxX + 155.0f, boxY + 258.0f, "VICTORY // EXTRACTED", GLUT_BITMAP_TIMES_ROMAN_24, neonGreen);
        drawText(boxX + 145.0f, boxY + 216.0f, finalLine, GLUT_BITMAP_HELVETICA_18, Color(0.95f, 0.98f, 1.00f, 1.0f));
        drawText(boxX + 175.0f, boxY + 190.0f, bestLine, GLUT_BITMAP_HELVETICA_12, neonCyan);

        if (level.isNewBestTime()) {
            drawRect(boxX + 205.0f, boxY + 162.0f, 190.0f, 20.0f, Color(0.08f, 0.35f, 0.22f, 0.95f));
            drawRectOutline(boxX + 205.0f, boxY + 162.0f, 190.0f, 20.0f, neonGreen, 1.5f);
            drawText(boxX + 225.0f, boxY + 168.0f, "NEW BEST TIME SAVED!", GLUT_BITMAP_HELVETICA_12, neonGreen);
        }

        const int fragCollected = (fragments != nullptr) ? fragments->getCollectedCount() : 0;
        const int fragTotal     = (fragments != nullptr)
                                      ? fragments->getTotalCount()
                                      : DataFragmentManager::TOTAL_FRAGMENTS;
        const int scorePts      = (fragments != nullptr) ? fragments->getTotalScore() : 0;
        const int shardsGot     = (fragments != nullptr) ? fragments->getCollectedCount(CollectibleType::DataShard) : 0;
        const int shardsTot     = (fragments != nullptr) ? fragments->getTotalCount(CollectibleType::DataShard) : fragTotal;
        const int coresGot      = (fragments != nullptr) ? fragments->getCollectedCount(CollectibleType::EnergyCore) : 0;
        const int coresTot      = (fragments != nullptr) ? fragments->getTotalCount(CollectibleType::EnergyCore) : 0;
        const int keysGot       = (fragments != nullptr) ? fragments->getCollectedCount(CollectibleType::AccessKey) : 0;
        const int keysTot       = (fragments != nullptr) ? fragments->getTotalCount(CollectibleType::AccessKey) : 0;
        const bool allRecovered = (fragCollected >= fragTotal);

        char fragResultLine[96];
        std::snprintf(fragResultLine, sizeof(fragResultLine),
                      "COLLECTIBLES RECOVERED: %d / %d   |   SCORE: %d PTS",
                      fragCollected, fragTotal, scorePts);
        drawText(boxX + 115.0f, boxY + 140.0f, fragResultLine, GLUT_BITMAP_HELVETICA_12,
                 allRecovered ? neonGreen : Color(0.92f, 0.96f, 1.00f, 1.0f));

        char breakdownLine[96];
        std::snprintf(breakdownLine, sizeof(breakdownLine),
                      "SHARDS: %d/%d   |   ENERGY CORES: %d/%d   |   ACCESS KEYS: %d/%d",
                      shardsGot, shardsTot, coresGot, coresTot, keysGot, keysTot);
        drawText(boxX + 108.0f, boxY + 120.0f, breakdownLine, GLUT_BITMAP_HELVETICA_10, neonCyan);

        const char* bonusText = allRecovered ? "ALL SECTOR ASSETS RECOVERED" : "PARTIAL EXTRACTION LOGGED";
        const Color bonusCol  = allRecovered ? neonGreen : Color(1.00f, 0.68f, 0.22f, 1.0f);
        const Color bonusBg   = allRecovered ? Color(0.06f, 0.28f, 0.22f, 0.92f)
                                             : Color(0.24f, 0.14f, 0.05f, 0.92f);
        drawRect(boxX + 165.0f, boxY + 86.0f, 270.0f, 22.0f, bonusBg);
        drawRectOutline(boxX + 165.0f, boxY + 86.0f, 270.0f, 22.0f, bonusCol, 1.5f);
        drawText(boxX + (allRecovered ? 202.0f : 210.0f), boxY + 93.0f, bonusText,
                 GLUT_BITMAP_HELVETICA_12, bonusCol);

        const bool hasNextMission = (mapManager != nullptr) && mapManager->hasNextUnlockedMap();
        if (hasNextMission) {
            drawText(boxX + 95.0f, boxY + 58.0f, "Press [N] Next Mission  |  [R / SPACE] Replay Course", GLUT_BITMAP_HELVETICA_12, Color(0.15f, 1.00f, 0.55f, pulse));
        } else {
            drawText(boxX + 140.0f, boxY + 58.0f, "Press [R], [ENTER], or [SPACE] to Replay Course", GLUT_BITMAP_HELVETICA_12, Color(0.15f, 1.00f, 0.55f, pulse));
        }
        drawText(boxX + 165.0f, boxY + 32.0f, "Press [M] Mission Select   |   [ESC] Exit", GLUT_BITMAP_HELVETICA_12, Color(0.75f, 0.82f, 0.95f, 1.0f));
    } else if (state == GameState::GameOver) {
        const char* reasonText = "FAILURE: FELL OUT OF LEVEL";
        if (level.getLastFailureReason() == FailureReason::HitHazard) {
            reasonText = "FAILURE: ELECTRO-HAZARD IMPACT";
        } else if (level.getLastFailureReason() == FailureReason::HitDroneAttack) {
            reasonText = "FAILURE: NEXUS DRONE STRIKE";
        }
        char cpMsg[96];
        std::snprintf(cpMsg, sizeof(cpMsg), "Checkpoints Cleared: %d / %d  |  Elapsed: %s",
                      level.getActivatedCheckpointCount(),
                      static_cast<int>(level.getCheckpoints().size()),
                      timeBuf);

        drawText(boxX + 210.0f, boxY + 258.0f, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24, Color(1.00f, 0.22f, 0.36f, 1.0f));
        drawText(boxX + 175.0f, boxY + 190.0f, reasonText, GLUT_BITMAP_HELVETICA_12, Color(1.00f, 0.60f, 0.25f, 1.0f));
        drawText(boxX + 150.0f, boxY + 152.0f, cpMsg, GLUT_BITMAP_HELVETICA_12, Color(0.90f, 0.85f, 0.95f, 1.0f));
        drawText(boxX + 125.0f, boxY + 98.0f,  "Press [ENTER] or [SPACE] to Recover at Checkpoint", GLUT_BITMAP_HELVETICA_12, neonGreen);
        drawText(boxX + 95.0f,  boxY + 62.0f,  "[R] Restart Run   |   [M] Mission Select   |   [ESC] Exit", GLUT_BITMAP_HELVETICA_12, neonCyan);
    }
}

void Renderer::drawUI() {
    Player defaultPlayer;
    Level defaultLevel;
    Camera defaultCamera;
    drawUI(defaultPlayer, defaultLevel, defaultCamera, GameState::Playing);
}

void Renderer::drawUI(const Player& player) {
    Level defaultLevel;
    Camera defaultCamera;
    drawUI(player, defaultLevel, defaultCamera, GameState::Playing);
}

void Renderer::drawUI(const Player& player, const Level& level, const Camera& camera,
                      GameState state, const SecurityDrone* drone,
                      const DataFragmentManager* fragments, const MapManager* mapManager) {
    const Color neonCyan(0.00f, 0.95f, 1.00f, 1.0f);
    const Color neonMagenta(1.00f, 0.15f, 0.65f, 1.0f);
    const Color neonGreen(0.15f, 1.00f, 0.55f, 1.0f);

    // =========================================================
    // 1. Top-Left Panel: Title, Subtitle, & Progress Bar
    // =========================================================
    drawPanelWithBrackets(24.0f, 510.0f, 320.0f, 78.0f,
                          Color(0.03f, 0.05f, 0.12f, 0.93f),
                          Color(0.18f, 0.28f, 0.52f, 0.85f),
                          neonCyan);

    drawText(40.0f, 560.0f, "ROOFTOP REBELS", GLUT_BITMAP_TIMES_ROMAN_24, Color(0.75f, 0.08f, 0.48f, 0.85f));
    drawText(38.0f, 562.0f, "ROOFTOP REBELS", GLUT_BITMAP_TIMES_ROMAN_24, Color(0.92f, 0.98f, 1.00f, 1.00f));
    drawText(40.0f, 542.0f, level.getSectorSubtitle(), GLUT_BITMAP_HELVETICA_10, neonCyan);

    const float progressFrac = level.getProgressFraction(player.getX());
    const int progressPct    = level.getProgressPercent(player.getX());
    drawRect(40.0f, 520.0f, 195.0f, 12.0f, Color(0.02f, 0.03f, 0.08f, 0.96f));
    drawGradientRect(40.0f, 520.0f, 195.0f * progressFrac, 12.0f, neonCyan, neonGreen);
    drawRectOutline(40.0f, 520.0f, 195.0f, 12.0f, Color(0.00f, 0.95f, 1.00f, 0.85f), 1.0f);

    char progText[48];
    std::snprintf(progText, sizeof(progText), "COURSE: %3d%%", progressPct);
    drawText(243.0f, 522.0f, progText, GLUT_BITMAP_HELVETICA_10, Color(0.90f, 0.96f, 1.00f, 0.95f));

    // =========================================================
    // 2. Top-Center Panel: Digital Time-Trial Stopwatch
    // =========================================================
    char elapsedStr[32];
    char bestStr[32];
    const float displayedTime = level.isCompleted() ? level.getFinalTime() : level.getElapsedTime();
    Level::formatTime(displayedTime, elapsedStr, sizeof(elapsedStr));
    if (level.hasBestTime()) {
        Level::formatTime(level.getBestTime(), bestStr, sizeof(bestStr));
    } else {
        std::snprintf(bestStr, sizeof(bestStr), "--:--.--");
    }

    drawPanelWithBrackets(368.0f, 516.0f, 264.0f, 72.0f,
                          Color(0.03f, 0.05f, 0.13f, 0.94f),
                          Color(0.00f, 0.85f, 1.00f, 0.82f),
                          neonMagenta);

    char timerLine[64];
    std::snprintf(timerLine, sizeof(timerLine), "TIME  %s", elapsedStr);
    drawText(418.0f, 558.0f, timerLine, GLUT_BITMAP_HELVETICA_18, Color(0.96f, 1.00f, 1.00f, 1.00f));

    char bestLine[64];
    std::snprintf(bestLine, sizeof(bestLine), "BEST  %s", bestStr);
    drawText(435.0f, 530.0f, bestLine, GLUT_BITMAP_HELVETICA_12, neonGreen);

    // Clear Failure / Respawn Indication Banner
    if (state == GameState::Playing && level.getRespawnNoticeTimer() > 0.0f) {
        const char* failLabel = "FELL BELOW LEVEL";
        if (level.getLastFailureReason() == FailureReason::HitHazard) {
            failLabel = "HAZARD HIT";
        } else if (level.getLastFailureReason() == FailureReason::HitDroneAttack) {
            failLabel = "DRONE STRIKE";
        }
        char respawnBanner[112];
        if (level.getActiveCheckpointIndex() >= 0) {
            std::snprintf(respawnBanner, sizeof(respawnBanner),
                          "%s // RESPAWNED AT CHECKPOINT %d",
                          failLabel, level.getActiveCheckpointIndex() + 1);
        } else {
            std::snprintf(respawnBanner, sizeof(respawnBanner),
                          "%s // RESPAWNED AT START", failLabel);
        }

        drawRect(310.0f, 482.0f, 380.0f, 24.0f, Color(0.34f, 0.05f, 0.15f, 0.94f));
        drawRectOutline(310.0f, 482.0f, 380.0f, 24.0f, Color(1.00f, 0.25f, 0.42f, 0.95f), 1.5f);
        drawText(330.0f, 490.0f, respawnBanner, GLUT_BITMAP_HELVETICA_12, Color(1.00f, 0.88f, 0.92f, 1.00f));
    }

    // =========================================================
    // 3. Top-Right Panel: State, Checkpoints, & Pose Telemetry
    // =========================================================
    drawPanelWithBrackets(656.0f, 510.0f, 320.0f, 78.0f,
                          Color(0.03f, 0.05f, 0.12f, 0.93f),
                          Color(0.18f, 0.28f, 0.52f, 0.85f),
                          neonCyan);

    const char* gameStateLabel = "PLAYING";
    switch (state) {
        case GameState::MainMenu:  gameStateLabel = "MAIN MENU"; break;
        case GameState::MapSelect: gameStateLabel = "SELECT";    break;
        case GameState::Playing:   gameStateLabel = "PLAYING";   break;
        case GameState::Paused:    gameStateLabel = "PAUSED";    break;
        case GameState::Victory:   gameStateLabel = "VICTORY";   break;
        case GameState::GameOver:  gameStateLabel = "GAME OVER"; break;
    }

    const char* animLabel = "IDLE";
    switch (player.getAnimState()) {
        case AnimState::Idle:  animLabel = "IDLE";  break;
        case AnimState::Run:   animLabel = "RUN";   break;
        case AnimState::Jump:  animLabel = "JUMP";  break;
        case AnimState::Fall:  animLabel = "FALL";  break;
        case AnimState::Slide: animLabel = "SLIDE"; break;
    }

    char stateLine[96];
    std::snprintf(stateLine, sizeof(stateLine), "STATE: %-9s | LIVES: %d",
                  gameStateLabel, level.getLives());

    char cpLine[96];
    if (level.getActiveCheckpointIndex() >= 0) {
        std::snprintf(cpLine, sizeof(cpLine), "CHECKPOINT: %d / %d (CP %d ACTIVE)",
                      level.getActivatedCheckpointCount(),
                      static_cast<int>(level.getCheckpoints().size()),
                      level.getActiveCheckpointIndex() + 1);
    } else {
        std::snprintf(cpLine, sizeof(cpLine), "CHECKPOINT: 0 / %d (START SPAWN)",
                      static_cast<int>(level.getCheckpoints().size()));
    }

    char poseLine[96];
    std::snprintf(poseLine, sizeof(poseLine), "POSE: %-5s | POS: (%.0f, %.0f)",
                  animLabel, player.getX(), player.getY());

    drawText(672.0f, 564.0f, stateLine, GLUT_BITMAP_HELVETICA_12, Color(0.95f, 0.30f, 0.72f, 0.98f));
    drawText(672.0f, 543.0f, cpLine, GLUT_BITMAP_HELVETICA_10, neonCyan);
    drawText(672.0f, 524.0f, poseLine, GLUT_BITMAP_HELVETICA_10, Color(0.68f, 0.78f, 0.95f, 0.95f));

    // =========================================================
    // 4. Bottom Bar: Context-Appropriate Control Hints
    // =========================================================
    drawRect(20.0f, 10.0f, 960.0f, 20.0f, Color(0.02f, 0.04f, 0.11f, 0.94f));
    drawRectOutline(20.0f, 10.0f, 960.0f, 20.0f, Color(0.00f, 0.85f, 1.00f, 0.72f), 1.0f);

    const char* hintText = "[A/D / LEFT/RIGHT] MOVE  |  [SPACE] JUMP  |  [S/DOWN] SLIDE  |  [W/UP] WALL JUMP  |  [P] PAUSE  |  [R] RESTART  |  [ESC] EXIT";
    if (state == GameState::MainMenu) {
        hintText = "MAIN MENU:  [ENTER / M] MISSION SELECT   |   [SPACE / R] QUICK LAUNCH ACTIVE MAP   |   [ESC] EXIT";
    } else if (state == GameState::MapSelect) {
        hintText = "MISSION SELECT:  [1/2/3] or [A/D / LEFT/RIGHT] CHOOSE   |   [ENTER / SPACE] LAUNCH   |   [M / B] BACK   |   [ESC] EXIT";
    } else if (state == GameState::Paused) {
        hintText = "PAUSED:  [P] RESUME   |   [R] RESTART RUN   |   [M] MISSION SELECT   |   [ESC] EXIT";
    } else if (state == GameState::Victory) {
        if (mapManager != nullptr && mapManager->hasNextUnlockedMap()) {
            hintText = "VICTORY:  [N] NEXT MISSION   |   [R / SPACE] REPLAY   |   [M] MISSION SELECT   |   [ESC] EXIT";
        } else {
            hintText = "VICTORY:  [R / ENTER / SPACE] REPLAY   |   [M] MISSION SELECT   |   [ESC] EXIT";
        }
    } else if (state == GameState::GameOver) {
        hintText = "GAME OVER:  [ENTER / SPACE] RECOVER AT CHECKPOINT   |   [R] RESTART   |   [M] MISSION SELECT   |   [ESC] EXIT";
    }

    drawText(32.0f, 16.0f, hintText, GLUT_BITMAP_HELVETICA_10, Color(0.80f, 0.90f, 1.00f, 0.95f));

    char audioHud[64];
    if (s_audioMuted) {
        std::snprintf(audioHud, sizeof(audioHud), "AUDIO: MUTED [V]");
    } else {
        std::snprintf(audioHud, sizeof(audioHud), "VOL M:%d%% SFX:%d%% [V]", s_audioMusic, s_audioSfx);
    }
    drawText(832.0f, 16.0f, audioHud, GLUT_BITMAP_HELVETICA_10, s_audioMuted ? Color(1.00f, 0.42f, 0.42f, 0.95f) : neonCyan);

    if (drone != nullptr) {
        DroneRenderer::drawHUD(*drone, player, camera.getX(), state);
    }
    if (fragments != nullptr) {
        FragmentRenderer::drawHUD(*fragments, state);
    }

    drawStateOverlay(state, level, fragments, mapManager);
}

void Renderer::setAudioHudStatus(bool muted, int masterPct, int musicPct, int sfxPct) {
    s_audioMuted  = muted;
    s_audioMaster = std::max(0, std::min(100, masterPct));
    s_audioMusic  = std::max(0, std::min(100, musicPct));
    s_audioSfx    = std::max(0, std::min(100, sfxPct));
}

bool Renderer::screenToVirtual(int windowX, int windowY, float& outVx, float& outVy) {
    if (s_viewportWidth <= 0 || s_viewportHeight <= 0) {
        return false;
    }
    const int invertedY = s_windowHeight - windowY;
    outVx = (static_cast<float>(windowX - s_viewportX) / static_cast<float>(s_viewportWidth)) * static_cast<float>(VIRTUAL_WIDTH);
    outVy = (static_cast<float>(invertedY - s_viewportY) / static_cast<float>(s_viewportHeight)) * static_cast<float>(VIRTUAL_HEIGHT);
    return (outVx >= 0.0f && outVx <= static_cast<float>(VIRTUAL_WIDTH) &&
            outVy >= 0.0f && outVy <= static_cast<float>(VIRTUAL_HEIGHT));
}

bool Renderer::hitTestMapSelect(int windowX, int windowY, int& outCardIndex,
                                bool& outDeployClicked, bool& outBackClicked) {
    outCardIndex = -1;
    outDeployClicked = false;
    outBackClicked = false;
    float vx = 0.0f;
    float vy = 0.0f;
    if (!screenToVirtual(windowX, windowY, vx, vy)) {
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        const float cx = MS_CARDS_X + static_cast<float>(i) * (MS_CARD_W + MS_CARD_GAP);
        if (pointInRect(vx, vy, cx, MS_CARD_Y, MS_CARD_W, MS_CARD_H)) {
            outCardIndex = i;
            return true;
        }
    }
    if (pointInRect(vx, vy, MS_DEPLOY_X, MS_DEPLOY_Y, MS_DEPLOY_W, MS_DEPLOY_H)) {
        outDeployClicked = true;
        return true;
    }
    if (pointInRect(vx, vy, MS_BACK_X, MS_BACK_Y, MS_BACK_W, MS_BACK_H)) {
        outBackClicked = true;
        return true;
    }
    return false;
}

bool Renderer::hitTestMainMenu(int windowX, int windowY,
                               bool& outMissionSelectClicked, bool& outQuickLaunchClicked) {
    outMissionSelectClicked = false;
    outQuickLaunchClicked = false;
    float vx = 0.0f;
    float vy = 0.0f;
    if (!screenToVirtual(windowX, windowY, vx, vy)) {
        return false;
    }
    if (pointInRect(vx, vy, MM_SEL_BTN_X, MM_SEL_BTN_Y, MM_SEL_BTN_W, MM_SEL_BTN_H)) {
        outMissionSelectClicked = true;
        return true;
    }
    if (pointInRect(vx, vy, MM_PLAY_BTN_X, MM_PLAY_BTN_Y, MM_PLAY_BTN_W, MM_PLAY_BTN_H)) {
        outQuickLaunchClicked = true;
        return true;
    }
    return false;
}

void Renderer::renderScene() {
    Player defaultPlayer;
    Level defaultLevel;
    Camera defaultCamera;
    renderScene(defaultPlayer, defaultLevel, defaultCamera, GameState::Playing);
}

void Renderer::renderScene(const Player& player) {
    Level defaultLevel;
    Camera defaultCamera;
    renderScene(player, defaultLevel, defaultCamera, GameState::Playing);
}

void Renderer::renderScene(const Player& player, const Level& level, const Camera& camera,
                           GameState state, const SecurityDrone* drone,
                           const DataFragmentManager* fragments, const MapManager* mapManager) {
    // Update purely visual trail, particle, and transition effects (zero heap allocations)
    updateVisualEffects(player, state);

    glViewport(0, 0, s_windowWidth, s_windowHeight);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(s_viewportX, s_viewportY, s_viewportWidth, s_viewportHeight);

    // =========================================================
    // PASS 1: 2.5D World Space (Depth-Tested Layered Architecture)
    // =========================================================
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)VIRTUAL_WIDTH, 0.0, (double)VIRTUAL_HEIGHT, -1000.0, 1000.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    CityRenderer::setTheme(level.getTheme());

    // 1. Night Sky, Moon, Distant City, Atmospheric Haze, Flying Traffic & Far Rain
    CityRenderer::drawSkyAndMoon(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    CityRenderer::drawDistantSkylineLayer(camera.getX(), VIRTUAL_WIDTH, camera.getY());
    CityRenderer::drawAtmosphericHaze(VIRTUAL_WIDTH, -560.0f, 0.0f, 290.0f,
                                      (level.getTheme() == MapTheme::IndustrialWasteland)
                                          ? Color(0.165f, 0.085f, 0.035f, 0.44f)
                                          : Color(0.045f, 0.065f, 0.165f, 0.42f),
                                      Color(0.045f, 0.065f, 0.165f, 0.00f));
    CityRenderer::drawFlyingTraffic(camera.getX(), VIRTUAL_WIDTH, 0);
    CityRenderer::drawMidgroundSkylineLayer(camera.getX(), VIRTUAL_WIDTH, camera.getY());
    CityRenderer::drawAtmosphericHaze(VIRTUAL_WIDTH, -300.0f, 0.0f, 240.0f,
                                      (level.getTheme() == MapTheme::IndustrialWasteland)
                                          ? Color(0.135f, 0.072f, 0.030f, 0.36f)
                                          : Color(0.030f, 0.085f, 0.180f, 0.34f),
                                      Color(0.030f, 0.085f, 0.180f, 0.00f));
    CityRenderer::drawRainLayer(camera.getX(), VIRTUAL_WIDTH, VIRTUAL_HEIGHT, false);
    CityRenderer::drawFlyingTraffic(camera.getX(), VIRTUAL_WIDTH, 1);
    CityRenderer::drawNearBackgroundLayer(camera.getX(), VIRTUAL_WIDTH, camera.getY());

    // 2. Camera-Space 2.5D Playable Rooftops, Props, Obstacles, Trail, Player & Particles
    glPushMatrix();
    camera.applyWorldTransform();
    const float groundMinX = std::max(level.getMinX(), camera.getX() - 120.0f);
    const float groundMaxX = std::min(level.getMaxX(), camera.getX() + static_cast<float>(VIRTUAL_WIDTH) + 120.0f);
    drawGround(groundMinX, groundMaxX);
    drawLevel(level, camera.getX());
    glDepthMask(GL_FALSE);
    drawMotionTrail();
    glDepthMask(GL_TRUE);
    drawPlayer(player);
    if (drone != nullptr) {
        DroneRenderer::draw(*drone);
    }
    if (fragments != nullptr) {
        FragmentRenderer::draw(*fragments);
    }
    glDepthMask(GL_FALSE);
    drawParticles();
    glDepthMask(GL_TRUE);
    glPopMatrix();

    // 3. Near-Plane Rain, Ambient Floating Sparks & Fast Foreground Silhouettes
    CityRenderer::drawRainLayer(camera.getX(), VIRTUAL_WIDTH, VIRTUAL_HEIGHT, true);
    CityRenderer::drawAmbientSparks(camera.getX(), VIRTUAL_WIDTH);
    CityRenderer::drawForegroundLayer(camera.getX(), VIRTUAL_WIDTH, camera.getY());

    // =========================================================
    // PASS 2: Fixed Screen-Space HUD & State Overlays (2D Ortho)
    // =========================================================
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)VIRTUAL_WIDTH, 0.0, (double)VIRTUAL_HEIGHT, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    drawUI(player, level, camera, state, drone, fragments, mapManager);

    glutSwapBuffers();
}

} // namespace Rooftop
