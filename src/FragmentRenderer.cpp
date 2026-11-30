#ifndef FRAGMENT_RENDERER_CPP_INCLUDED
#define FRAGMENT_RENDERER_CPP_INCLUDED

#include "FragmentRenderer.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Rooftop {

namespace {
    constexpr float FRAG_REND_TWO_PI = 6.2831853f;
}

inline void FragmentRenderer::drawCrystal(const DataFragment& fragment, int index, float animTime) {
    const float phase   = static_cast<float>(index) * 1.65f;
    const float hoverY  = fragment.y + std::sin(animTime * 3.1f + phase) * 5.0f;
    const float pulse   = 0.65f + 0.35f * std::sin(animTime * 5.4f + phase);
    const float spinDeg = animTime * 95.0f + phase * 40.0f;
    const float ringDeg = -animTime * 130.0f + phase * 25.0f;
    const float zCenter = 3.5f;

    float priR = 0.00f, priG = 0.95f, priB = 1.00f;
    float secR = 1.00f, secG = 0.18f, secB = 0.68f;
    const char* label = "DATA";
    if (fragment.type == CollectibleType::EnergyCore) {
        priR = 0.15f; priG = 1.00f; priB = 0.58f;
        secR = 0.45f; secG = 0.95f; secB = 1.00f;
        label = "CORE";
    } else if (fragment.type == CollectibleType::AccessKey) {
        priR = 1.00f; priG = 0.78f; priB = 0.14f;
        secR = 1.00f; secG = 0.36f; secB = 0.12f;
        label = "KEY";
    }

    // 1. Halo aura, orbital rings, and holographic projector beam (depth-write disabled for clean blending)
    glDepthMask(GL_FALSE);

    // Subtle vertical holo-beam beneath & above the collectible
    glBegin(GL_QUADS);
        glColor4f(priR, priG, priB, 0.00f);
        glVertex3f(fragment.x - 10.0f, hoverY - 24.0f, zCenter - 1.5f);
        glVertex3f(fragment.x + 10.0f, hoverY - 24.0f, zCenter - 1.5f);
        glColor4f(secR, secG, secB, 0.18f * pulse);
        glVertex3f(fragment.x + 6.0f, hoverY, zCenter - 1.5f);
        glVertex3f(fragment.x - 6.0f, hoverY, zCenter - 1.5f);

        glColor4f(priR, priG, priB, 0.18f * pulse);
        glVertex3f(fragment.x - 6.0f, hoverY, zCenter - 1.5f);
        glVertex3f(fragment.x + 6.0f, hoverY, zCenter - 1.5f);
        glColor4f(priR, priG, priB, 0.00f);
        glVertex3f(fragment.x + 10.0f, hoverY + 26.0f, zCenter - 1.5f);
        glVertex3f(fragment.x - 10.0f, hoverY + 26.0f, zCenter - 1.5f);
    glEnd();

    // Soft additive-looking inner glow
    glColor4f(priR, priG, priB, 0.18f + 0.12f * pulse);
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(fragment.x, hoverY, zCenter - 0.8f);
        for (int s = 0; s <= 18; ++s) {
            const float a = FRAG_REND_TWO_PI * static_cast<float>(s) / 18.0f;
            glVertex3f(fragment.x + std::cos(a) * 20.0f, hoverY + std::sin(a) * 22.0f, zCenter - 0.8f);
        }
    glEnd();

    // Pulsing outer diamond frame
    const float outerR = 17.0f + 2.2f * pulse;
    glLineWidth(1.5f);
    glColor4f(secR, secG, secB, 0.68f * pulse);
    glBegin(GL_LINE_LOOP);
        glVertex3f(fragment.x,          hoverY + outerR, zCenter - 0.4f);
        glVertex3f(fragment.x + outerR, hoverY,          zCenter - 0.4f);
        glVertex3f(fragment.x,          hoverY - outerR, zCenter - 0.4f);
        glVertex3f(fragment.x - outerR, hoverY,          zCenter - 0.4f);
    glEnd();

    // Tilted orbiting energy ring in 3D space
    glPushMatrix();
    glTranslatef(fragment.x, hoverY, zCenter);
    glRotatef(26.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(ringDeg, 0.0f, 1.0f, 0.25f);
    glLineWidth(1.6f);
    glColor4f(priR, priG, priB, 0.86f);
    glBegin(GL_LINE_LOOP);
        for (int s = 0; s < 20; ++s) {
            const float a = FRAG_REND_TWO_PI * static_cast<float>(s) / 20.0f;
            glVertex3f(std::cos(a) * 15.5f, std::sin(a) * 15.5f, 0.0f);
        }
    glEnd();
    glPopMatrix();

    glDepthMask(GL_TRUE);

    // 2. Rotating 2.5D faceted collectible crystal / reactor core / access prism
    glPushMatrix();
    glTranslatef(fragment.x, hoverY, zCenter);
    glRotatef((fragment.type == CollectibleType::AccessKey) ? 32.0f : 18.0f, 1.0f, 0.0f, 0.2f);
    glRotatef(spinDeg, 0.0f, 1.0f, 0.0f);

    const float halfW = (fragment.type == CollectibleType::EnergyCore) ? 9.2f : 7.8f;
    const float halfD = (fragment.type == CollectibleType::AccessKey)  ? 4.2f : halfW;
    const float tipH  = (fragment.type == CollectibleType::AccessKey)  ? 15.5f : 13.5f;

    // Upper octahedron pyramid
    glBegin(GL_TRIANGLES);
        glColor4f(std::min(1.0f, priR + 0.12f), std::min(1.0f, priG + 0.08f), std::min(1.0f, priB + 0.08f), 0.96f);
        glVertex3f(0.0f, tipH, 0.0f);
        glColor4f(priR * 0.65f, priG * 0.68f, priB * 0.85f, 0.94f);
        glVertex3f(-halfW, 0.0f, halfD);
        glVertex3f( halfW, 0.0f, halfD);

        glColor4f(std::min(1.0f, priR + 0.28f), 1.00f, std::min(1.0f, priB + 0.18f), 0.96f);
        glVertex3f(0.0f, tipH, 0.0f);
        glColor4f(priR * 0.55f, priG * 0.58f, priB * 0.78f, 0.94f);
        glVertex3f( halfW, 0.0f,  halfD);
        glVertex3f( halfW, 0.0f, -halfD);

        glColor4f(priR * 0.85f, priG * 0.86f, priB * 0.96f, 0.94f);
        glVertex3f(0.0f, tipH, 0.0f);
        glColor4f(priR * 0.45f, priG * 0.48f, priB * 0.70f, 0.94f);
        glVertex3f( halfW, 0.0f, -halfD);
        glVertex3f(-halfW, 0.0f, -halfD);

        glColor4f(std::min(1.0f, priR + 0.15f), std::min(1.0f, priG + 0.10f), priB, 0.96f);
        glVertex3f(0.0f, tipH, 0.0f);
        glColor4f(priR * 0.60f, priG * 0.62f, priB * 0.82f, 0.94f);
        glVertex3f(-halfW, 0.0f, -halfD);
        glVertex3f(-halfW, 0.0f,  halfD);
    glEnd();

    // Lower octahedron pyramid
    glBegin(GL_TRIANGLES);
        glColor4f(secR * 0.96f, secG * 0.96f, secB * 0.96f, 0.96f);
        glVertex3f(0.0f, -tipH, 0.0f);
        glColor4f(secR * 0.60f, secG * 0.55f, secB * 0.70f, 0.94f);
        glVertex3f( halfW, 0.0f, halfD);
        glVertex3f(-halfW, 0.0f, halfD);

        glColor4f(std::min(1.0f, secR + 0.12f), std::min(1.0f, secG + 0.16f), std::min(1.0f, secB + 0.12f), 0.96f);
        glVertex3f(0.0f, -tipH, 0.0f);
        glColor4f(secR * 0.55f, secG * 0.50f, secB * 0.65f, 0.94f);
        glVertex3f( halfW, 0.0f, -halfD);
        glVertex3f( halfW, 0.0f,  halfD);

        glColor4f(secR * 0.84f, secG * 0.84f, secB * 0.88f, 0.94f);
        glVertex3f(0.0f, -tipH, 0.0f);
        glColor4f(secR * 0.45f, secG * 0.45f, secB * 0.58f, 0.94f);
        glVertex3f(-halfW, 0.0f, -halfD);
        glVertex3f( halfW, 0.0f, -halfD);

        glColor4f(secR * 0.92f, secG * 0.92f, secB * 0.94f, 0.96f);
        glVertex3f(0.0f, -tipH, 0.0f);
        glColor4f(secR * 0.52f, secG * 0.50f, secB * 0.64f, 0.94f);
        glVertex3f(-halfW, 0.0f,  halfD);
        glVertex3f(-halfW, 0.0f, -halfD);
    glEnd();

    // Crisp bright edge wireframe for futuristic readability
    glLineWidth(1.4f);
    glColor4f(0.92f, 0.99f, 1.00f, 0.92f);
    glBegin(GL_LINE_LOOP);
        glVertex3f(-halfW, 0.0f,  halfD);
        glVertex3f( halfW, 0.0f,  halfD);
        glVertex3f( halfW, 0.0f, -halfD);
        glVertex3f(-halfW, 0.0f, -halfD);
    glEnd();
    glBegin(GL_LINES);
        glVertex3f(0.0f,  tipH, 0.0f); glVertex3f(-halfW, 0.0f,  halfD);
        glVertex3f(0.0f,  tipH, 0.0f); glVertex3f( halfW, 0.0f,  halfD);
        glVertex3f(0.0f,  tipH, 0.0f); glVertex3f( halfW, 0.0f, -halfD);
        glVertex3f(0.0f,  tipH, 0.0f); glVertex3f(-halfW, 0.0f, -halfD);
        glVertex3f(0.0f, -tipH, 0.0f); glVertex3f(-halfW, 0.0f,  halfD);
        glVertex3f(0.0f, -tipH, 0.0f); glVertex3f( halfW, 0.0f,  halfD);
        glVertex3f(0.0f, -tipH, 0.0f); glVertex3f( halfW, 0.0f, -halfD);
        glVertex3f(0.0f, -tipH, 0.0f); glVertex3f(-halfW, 0.0f, -halfD);
    glEnd();

    glPopMatrix();

    // 3. Subtle floating tag above the item for instant course recognition
    glColor4f(priR, priG, priB, 0.92f);
    glRasterPos3f(fragment.x - 13.0f, hoverY + 23.0f, zCenter + 1.0f);
    for (const char* c = label; *c; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    }
}

inline void FragmentRenderer::drawEffects(const DataFragmentManager& manager) {
    glDepthMask(GL_FALSE);

    const FragmentBurstWave& wave = manager.getBurstWave();
    if (wave.active && wave.duration > 0.001f) {
        const float progress = std::max(0.0f, std::min(1.0f, wave.age / wave.duration));
        const float fade     = 1.0f - progress;
        const float radius1  = 10.0f + progress * 46.0f;
        const float radius2  = 6.0f  + progress * 32.0f;

        glLineWidth(2.2f);
        glColor4f(0.00f, 0.96f, 1.00f, 0.90f * fade);
        glBegin(GL_LINE_LOOP);
            for (int s = 0; s < 24; ++s) {
                const float a = FRAG_REND_TWO_PI * static_cast<float>(s) / 24.0f;
                glVertex3f(wave.x + std::cos(a) * radius1, wave.y + std::sin(a) * radius1, 4.2f);
            }
        glEnd();

        glLineWidth(1.8f);
        glColor4f(1.00f, 0.22f, 0.72f, 0.85f * fade);
        glBegin(GL_LINE_LOOP);
            for (int s = 0; s < 20; ++s) {
                const float a = FRAG_REND_TWO_PI * static_cast<float>(s) / 20.0f;
                glVertex3f(wave.x + std::cos(a) * radius2, wave.y + std::sin(a) * radius2, 4.3f);
            }
        glEnd();
    }

    const FragmentParticle* particles = manager.getParticles();
    for (int i = 0; i < DataFragmentManager::MAX_FRAGMENT_PARTICLES; ++i) {
        const FragmentParticle& p = particles[i];
        if (!p.active || p.maxLife <= 0.001f) {
            continue;
        }
        const float alpha = std::max(0.0f, std::min(1.0f, p.life / p.maxLife));
        const float hs    = p.size * (0.45f + 0.55f * alpha);

        if (p.isMagenta) {
            glColor4f(1.00f, 0.22f, 0.72f, alpha);
        } else {
            glColor4f(0.05f, 0.98f, 1.00f, alpha);
        }

        glBegin(GL_QUADS);
            glVertex3f(p.x - hs, p.y - hs, 4.4f);
            glVertex3f(p.x + hs, p.y - hs, 4.4f);
            glVertex3f(p.x + hs, p.y + hs, 4.4f);
            glVertex3f(p.x - hs, p.y + hs, 4.4f);
        glEnd();
    }

    glDepthMask(GL_TRUE);
}

inline void FragmentRenderer::draw(const DataFragmentManager& manager) {
    const DataFragment* fragments = manager.getFragments();
    const float animTime          = manager.getAnimTime();
    const int total               = manager.getTotalCount();

    for (int i = 0; i < total; ++i) {
        if (!fragments[i].collected) {
            drawCrystal(fragments[i], i, animTime);
        }
    }

    drawEffects(manager);
}

inline void FragmentRenderer::drawHUD(const DataFragmentManager& manager, GameState state) {
    const int collected   = manager.getCollectedCount();
    const int total       = std::max(1, manager.getTotalCount());
    const int score       = manager.getTotalScore();
    const bool complete   = (collected >= total);
    const float notice    = manager.getNoticeTimer();
    const float pulse     = (notice > 0.0f)
                                ? (0.70f + 0.30f * std::sin(manager.getAnimTime() * 14.0f))
                                : 1.0f;

    const Color neonCyan(0.00f, 0.95f, 1.00f, 1.0f);
    const Color neonMagenta(1.00f, 0.18f, 0.68f, 1.0f);
    const Color neonGreen(0.15f, 1.00f, 0.55f, 1.0f);
    const Color amberGold(1.00f, 0.78f, 0.14f, 1.0f);
    const Color accentCol = complete ? neonGreen : neonCyan;

    // 1. Compact Mission Objective Panel below Top-Right Panel (x=716..976, y=468..502)
    const float px = 716.0f;
    const float py = 468.0f;
    const float pw = 260.0f;
    const float ph = 34.0f;

    glColor4f(0.03f, 0.05f, 0.12f, 0.92f);
    glBegin(GL_QUADS);
        glVertex2f(px, py);
        glVertex2f(px + pw, py);
        glVertex2f(px + pw, py + ph);
        glVertex2f(px, py + ph);
    glEnd();

    glLineWidth(notice > 0.0f ? 1.8f : 1.2f);
    glColor4f(accentCol.r, accentCol.g, accentCol.b, 0.85f * pulse);
    glBegin(GL_LINE_LOOP);
        glVertex2f(px, py);
        glVertex2f(px + pw, py);
        glVertex2f(px + pw, py + ph);
        glVertex2f(px, py + ph);
    glEnd();

    char fragLine[64];
    std::snprintf(fragLine, sizeof(fragLine), "ITEMS: %d/%d   PTS: %d", collected, total, score);
    glColor4f(accentCol.r, accentCol.g, accentCol.b, 0.98f);
    glRasterPos2f(px + 12.0f, py + 19.0f);
    for (const char* c = fragLine; *c; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }

    // Dynamic slots across the panel width showing individual DataShard / EnergyCore / AccessKey states
    const float slotStartX = px + 12.0f;
    const float slotY      = py + 5.0f;
    const float availW     = pw - 24.0f;
    const float slotGap    = (total > 6) ? 4.0f : 10.0f;
    const float slotW      = std::max(6.0f, (availW - slotGap * static_cast<float>(total - 1)) / static_cast<float>(total));
    const float slotH      = 8.0f;
    const DataFragment* frags = manager.getFragments();

    for (int i = 0; i < total; ++i) {
        const float sx = slotStartX + static_cast<float>(i) * (slotW + slotGap);
        Color slotCol = neonCyan;
        if (frags[i].type == CollectibleType::EnergyCore) {
            slotCol = neonGreen;
        } else if (frags[i].type == CollectibleType::AccessKey) {
            slotCol = amberGold;
        }
        if (manager.isCollected(i)) {
            glBegin(GL_QUADS);
                glColor4f(slotCol.r, slotCol.g, slotCol.b, 0.95f);
                glVertex2f(sx, slotY);
                glVertex2f(sx, slotY + slotH);
                glColor4f(neonGreen.r, neonGreen.g, neonGreen.b, 0.98f);
                glVertex2f(sx + slotW, slotY + slotH);
                glVertex2f(sx + slotW, slotY);
            glEnd();
        } else {
            glColor4f(0.02f, 0.03f, 0.08f, 0.95f);
            glBegin(GL_QUADS);
                glVertex2f(sx, slotY);
                glVertex2f(sx + slotW, slotY);
                glVertex2f(sx + slotW, slotY + slotH);
                glVertex2f(sx, slotY + slotH);
            glEnd();
        }

        glLineWidth(1.0f);
        if (manager.isCollected(i)) {
            glColor4f(neonGreen.r, neonGreen.g, neonGreen.b, 0.90f);
        } else {
            glColor4f(slotCol.r, slotCol.g, slotCol.b, 0.58f);
        }
        glBegin(GL_LINE_LOOP);
            glVertex2f(sx, slotY);
            glVertex2f(sx + slotW, slotY);
            glVertex2f(sx + slotW, slotY + slotH);
            glVertex2f(sx, slotY + slotH);
        glEnd();
    }

    // 2. Short HUD Notification when any collectible is secured during Playing
    if (state == GameState::Playing && notice > 0.0f) {
        const float fade = std::min(1.0f, notice * 1.4f);
        const float bx   = 345.0f;
        const float by   = 422.0f;
        const float bw   = 310.0f;
        const float bh   = 24.0f;

        glColor4f(0.04f, 0.16f, 0.24f, 0.92f * fade);
        glBegin(GL_QUADS);
            glVertex2f(bx, by);
            glVertex2f(bx + bw, by);
            glVertex2f(bx + bw, by + bh);
            glVertex2f(bx, by + bh);
        glEnd();

        const Color borderCol = (manager.getLastCollectedType() == CollectibleType::AccessKey)
                                    ? amberGold
                                    : ((manager.getLastCollectedType() == CollectibleType::EnergyCore) ? neonGreen : neonCyan);
        glLineWidth(1.6f);
        glColor4f(borderCol.r, borderCol.g, borderCol.b, 0.96f * fade);
        glBegin(GL_LINE_LOOP);
            glVertex2f(bx, by);
            glVertex2f(bx + bw, by);
            glVertex2f(bx + bw, by + bh);
            glVertex2f(bx, by + bh);
        glEnd();

        glColor4f(0.92f, 1.00f, 0.96f, fade);
        glRasterPos2f(bx + 30.0f, by + 7.0f);
        const char* securedText = manager.getNoticeText();
        for (const char* c = securedText; *c; ++c) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    }
}

} // namespace Rooftop

#endif // FRAGMENT_RENDERER_CPP_INCLUDED
