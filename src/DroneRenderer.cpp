#ifndef DRONE_RENDERER_CPP_INCLUDED
#define DRONE_RENDERER_CPP_INCLUDED

#include "DroneRenderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Rooftop {

namespace {
    constexpr float DRONE_PI_F = 3.14159265f;

    float clampDR(float v, float lo, float hi) {
        return std::max(lo, std::min(hi, v));
    }

    void drawHexDiamond2D(float cx, float cy, float rx, float ry, float z, const Color& color) {
        glColor4f(color.r, color.g, color.b, color.a);
        glBegin(GL_POLYGON);
            glVertex3f(cx - rx, cy, z);
            glVertex3f(cx - rx * 0.5f, cy + ry, z);
            glVertex3f(cx + rx * 0.5f, cy + ry, z);
            glVertex3f(cx + rx, cy, z);
            glVertex3f(cx + rx * 0.5f, cy - ry, z);
            glVertex3f(cx - rx * 0.5f, cy - ry, z);
        glEnd();
    }
}

inline void DroneRenderer::drawQuadLocal(float x1, float y1, float x2, float y2,
                                         float x3, float y3, float x4, float y4,
                                         float z, const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
        glVertex3f(x1, y1, z);
        glVertex3f(x2, y2, z);
        glVertex3f(x3, y3, z);
        glVertex3f(x4, y4, z);
    glEnd();
}

inline void DroneRenderer::drawRectLocal(float x, float y, float w, float h, float z, const Color& color) {
    drawQuadLocal(x, y, x + w, y, x + w, y + h, x, y + h, z, color);
}

inline void DroneRenderer::drawSearchlight(const SecurityDrone& drone) {
    const DroneState st = drone.getState();
    const bool lockMode = (st == DroneState::LockOn || st == DroneState::Attack);

    const float sweepRad = drone.getSearchlightAngleDeg() * (DRONE_PI_F / 180.0f);
    const float beamLen  = 118.0f;
    const float halfSpread = 28.0f;
    const float dirX = std::sin(sweepRad);

    const Color topCol = lockMode
                             ? Color(1.00f, 0.14f, 0.24f, 0.30f)
                             : Color(0.05f, 0.90f, 1.00f, 0.22f);
    const Color botCol = Color(topCol.r, topCol.g, topCol.b, 0.0f);

    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
        glColor4f(topCol.r, topCol.g, topCol.b, topCol.a);
        glVertex3f(-4.0f, -8.0f, -0.30f);
        glVertex3f( 8.0f, -8.0f, -0.30f);
        glColor4f(botCol.r, botCol.g, botCol.b, botCol.a);
        glVertex3f(dirX * beamLen + halfSpread + 12.0f, -beamLen, -0.30f);
        glVertex3f(dirX * beamLen - halfSpread,         -beamLen, -0.30f);
    glEnd();
    glDepthMask(GL_TRUE);
}

inline void DroneRenderer::drawRotorUnit(float offsetX, float offsetY, float z,
                                         float scale, float propAngleDeg,
                                         float hoverTime, bool alertMode) {
    glPushMatrix();
    glTranslatef(offsetX, offsetY, z);
    glScalef(scale, scale, 1.0f);

    // Connecting rotor strut arm
    drawQuadLocal(-offsetX * 0.32f, -3.5f, 0.0f, -1.5f, 0.0f, 2.5f, -offsetX * 0.32f, 0.5f, -0.05f,
                  Color(0.22f, 0.26f, 0.36f, 1.0f));

    // Armored turbine duct housing
    drawHexDiamond2D(0.0f, 0.0f, 9.5f, 4.8f, 0.0f, Color(0.14f, 0.18f, 0.28f, 1.0f));
    drawRectLocal(-8.0f, -1.2f, 16.0f, 2.4f, 0.04f, Color(0.68f, 0.74f, 0.86f, 1.0f));

    // Rotating horizontal turbine blades (foreshortened cleanly by cosine)
    const float bladeSpan = 10.5f * std::cos(propAngleDeg * (DRONE_PI_F / 180.0f));
    drawRectLocal(-std::fabs(bladeSpan) - 1.5f, 3.2f, std::fabs(bladeSpan) * 2.0f + 3.0f, 1.5f,
                  0.06f, Color(0.88f, 0.94f, 1.00f, 0.92f));

    // Cyan wing-pod LED indicator (pulses amber-red during lock-on)
    const Color ledCol = alertMode
                             ? Color(1.00f, 0.22f, 0.24f, 0.96f)
                             : Color(0.05f, 0.96f, 1.00f, 0.96f);
    drawRectLocal(-2.2f, -0.8f, 4.4f, 1.6f, 0.08f, ledCol);

    // Thruster exhaust cone underneath turbine pod
    glDepthMask(GL_FALSE);
    const float flicker = 0.75f + 0.25f * std::sin(hoverTime * 28.0f + offsetX);
    const float plumeH  = (alertMode ? 12.0f : 8.5f) * flicker;
    glBegin(GL_TRIANGLES);
        glColor4f(0.08f, 0.96f, 1.00f, 0.65f * flicker);
        glVertex3f(-4.5f, -4.2f, -0.04f);
        glVertex3f( 4.5f, -4.2f, -0.04f);
        glColor4f(0.05f, 0.55f, 1.00f, 0.0f);
        glVertex3f( 0.0f, -4.2f - plumeH, -0.04f);
    glEnd();
    glDepthMask(GL_TRUE);

    glPopMatrix();
}

inline void DroneRenderer::drawChassisAndSensor(const SecurityDrone& drone) {
    const DroneState st    = drone.getState();
    const float t          = drone.getHoverTime();
    const bool isLocking   = (st == DroneState::LockOn);
    const bool isAttacking = (st == DroneState::Attack);
    const bool alertMode   = isLocking || isAttacking;

    // Dorsal telemetry antenna mast & pulsing warning beacon
    drawRectLocal(-6.0f, 8.0f, 2.0f, 9.0f, 0.02f, Color(0.55f, 0.62f, 0.76f, 1.0f));
    const float beaconPulse = 0.55f + 0.45f * std::sin(t * (alertMode ? 18.0f : 6.0f));
    drawRectLocal(-6.5f, 16.5f, 3.0f, 2.5f, 0.05f,
                  alertMode ? Color(1.0f, 0.14f, 0.22f, beaconPulse) : Color(0.05f, 0.96f, 1.0f, beaconPulse));

    // Main stealth gunmetal hull & beveled titanium forward armor plating
    drawHexDiamond2D(0.0f, 0.0f, 22.0f, 9.5f, 0.05f, Color(0.14f, 0.17f, 0.26f, 1.0f));
    drawQuadLocal(-17.0f, 3.0f, -4.0f, 8.5f, 16.0f, 7.0f, 19.0f, 1.0f, 0.09f, Color(0.24f, 0.29f, 0.42f, 1.0f));
    drawQuadLocal(  2.0f, 1.5f, 18.0f, 2.5f, 15.0f, 7.2f,  0.0f, 8.0f, 0.13f, Color(0.76f, 0.82f, 0.92f, 1.0f));

    // Lateral cyan circuitry trim lines
    const Color trimCol = alertMode
                              ? Color(1.00f, 0.25f, 0.28f, 0.92f)
                              : Color(0.05f, 0.96f, 1.00f, 0.90f);
    CityRenderer::drawLine3D(-14.0f, -2.5f, 0.14f, 6.0f, -2.5f, 0.14f, trimCol, 1.5f);
    CityRenderer::drawLine3D(-10.0f,  4.2f, 0.14f, 3.0f,  4.2f, 0.14f, trimCol, 1.2f);

    // Central recessed optical sensor eye (crimson during LockOn/Attack, bright magenta in Patrol/Recovery)
    drawHexDiamond2D(9.5f, -0.5f, 6.2f, 5.2f, 0.15f, Color(0.06f, 0.08f, 0.14f, 1.0f));
    Color eyeCore = alertMode
                        ? Color(1.00f, 0.12f, 0.18f, 1.0f)
                        : Color(1.00f, 0.16f, 0.68f, 0.98f);
    if (isLocking) {
        const float flash = 0.78f + 0.22f * std::sin(t * 22.0f);
        eyeCore = Color(1.00f, 0.12f * flash, 0.16f, 1.0f);
    }
    drawHexDiamond2D(10.0f, -0.5f, 4.0f, 3.3f, 0.18f, eyeCore);
    drawRectLocal(10.6f, 0.4f, 1.8f, 1.1f, 0.22f, Color(1.00f, 0.96f, 0.96f, 0.95f));

    // Soft additive bloom around optical sensor
    glDepthMask(GL_FALSE);
    drawHexDiamond2D(10.0f, -0.5f, 8.0f, 6.8f, 0.24f, Color(eyeCore.r, eyeCore.g, eyeCore.b, alertMode ? 0.38f : 0.24f));
    glDepthMask(GL_TRUE);

    // Underslung weapon barrel & targeting emitter assembly
    drawRectLocal(2.0f, -9.5f, 14.0f, 4.2f, 0.14f, Color(0.20f, 0.24f, 0.35f, 1.0f));
    drawRectLocal(13.0f, -9.0f, 4.5f, 3.2f, 0.18f, alertMode ? Color(1.0f, 0.18f, 0.22f, 1.0f) : Color(0.05f, 0.96f, 1.0f, 0.9f));

    // Lock-On / Attack charging energy corona at the weapon muzzle
    if (isLocking || isAttacking) {
        glDepthMask(GL_FALSE);
        const float progress = isAttacking ? 1.0f : drone.getLockOnProgress();
        const float ringR    = isAttacking ? 12.0f : (14.0f - 8.5f * progress);
        const Color chargeCol(1.00f, isAttacking ? 0.35f : 0.15f, 0.22f, 0.55f + 0.35f * progress);
        drawHexDiamond2D(16.0f, -7.2f, ringR, ringR * 0.8f, 0.26f, chargeCol);
        glDepthMask(GL_TRUE);
    }
}

inline void DroneRenderer::drawTargetingLaser(const SecurityDrone& drone) {
    if (drone.getState() != DroneState::LockOn) {
        return;
    }

    const float muzzleX = drone.getX() + 15.0f;
    const float muzzleY = drone.getY() - 6.0f;
    const float aimX    = drone.getAimX();
    const float aimY    = drone.getAimY();
    const float progress = drone.getLockOnProgress();
    const bool locked    = drone.isAimLocked();

    const float blink = locked
                            ? (0.65f + 0.35f * std::sin(drone.getHoverTime() * 44.0f))
                            : (0.45f + 0.35f * progress);

    const Color laserCol(1.00f, locked ? 0.22f : 0.08f, locked ? 0.18f : 0.28f, blink);

    glDepthMask(GL_FALSE);
    CityRenderer::drawGlowingLine3D(muzzleX, muzzleY, 5.4f, aimX, aimY, 5.4f,
                                    laserCol, locked ? 2.1f : 1.2f);

    // Compact crosshair target bracket at aim coordinates so player sees height to jump/slide
    const float r = locked ? 10.0f : (16.0f - 5.0f * progress);
    CityRenderer::drawLine3D(aimX - r, aimY - 4.0f, 5.5f, aimX - r, aimY + 4.0f, 5.5f, laserCol, 1.6f);
    CityRenderer::drawLine3D(aimX + r, aimY - 4.0f, 5.5f, aimX + r, aimY + 4.0f, 5.5f, laserCol, 1.6f);
    CityRenderer::drawLine3D(aimX - 4.0f, aimY - r, 5.5f, aimX + 4.0f, aimY - r, 5.5f, laserCol, 1.6f);
    CityRenderer::drawLine3D(aimX - 4.0f, aimY + r, 5.5f, aimX + 4.0f, aimY + r, 5.5f, laserCol, 1.6f);
    glDepthMask(GL_TRUE);
}

inline void DroneRenderer::drawProjectile(const DroneProjectile& proj, float time) {
    if (!proj.active) {
        return;
    }

    const float angleDeg = std::atan2(proj.vy, proj.vx) * (180.0f / DRONE_PI_F);
    const float pulse    = 0.85f + 0.15f * std::sin(time * 36.0f);

    glPushMatrix();
    glTranslatef(proj.x, proj.y, 5.6f);
    glRotatef(angleDeg, 0.0f, 0.0f, 1.0f);

    // Outer translucent energy wake
    glDepthMask(GL_FALSE);
    drawQuadLocal(-18.0f, -7.0f, 14.0f, -5.0f, 14.0f, 5.0f, -18.0f, 7.0f, 0.0f,
                  Color(1.00f, 0.14f, 0.34f, 0.36f * pulse));
    glDepthMask(GL_TRUE);

    // High-contrast crimson plasma lance & blazing white core
    drawHexDiamond2D(0.0f, 0.0f, 14.0f, 4.4f, 0.04f, Color(1.00f, 0.18f, 0.32f, 0.98f));
    drawHexDiamond2D(2.0f, 0.0f, 9.0f,  2.1f, 0.08f, Color(1.00f, 0.94f, 0.92f, 1.00f));

    glPopMatrix();
}

inline void DroneRenderer::drawParticles(const SecurityDrone& drone) {
    const DroneParticle* list = drone.getParticles();
    glDepthMask(GL_FALSE);
    for (int i = 0; i < SecurityDrone::MAX_DRONE_PARTICLES; ++i) {
        const DroneParticle& p = list[i];
        if (!p.active || p.life <= 0.0f) {
            continue;
        }
        const float ratio = clampDR(p.life / p.maxLife, 0.0f, 1.0f);
        const float s     = p.size * (0.45f + 0.55f * ratio);
        const Color col   = p.isImpactSpark
                                ? Color(1.00f, 0.40f + 0.45f * ratio, 0.18f, ratio * 0.95f)
                                : Color(0.05f, 0.92f, 1.00f, ratio * 0.72f);
        CityRenderer::drawRect3D(p.x - s * 0.5f, p.y - s * 0.5f, 5.3f, s, s, col);
    }
    glDepthMask(GL_TRUE);
}

inline void DroneRenderer::draw(const SecurityDrone& drone) {
    const DroneState st  = drone.getState();
    const bool alertMode = (st == DroneState::LockOn || st == DroneState::Attack);

    // 1. Targeting laser & projectile & particle trails in world space
    drawTargetingLaser(drone);
    drawParticles(drone);
    drawProjectile(drone.getProjectile(), drone.getHoverTime());

    // 2. Drone 2.5D body assembly at z = 5.2
    glPushMatrix();
    glTranslatef(drone.getX(), drone.getY(), 5.2f);
    glRotatef(-drone.getTiltDeg(), 0.0f, 0.0f, 1.0f);

    drawSearchlight(drone);

    // Quad propulsion layout: two upper rear stabilizers + two larger flanking main ducted rotors
    drawRotorUnit(-12.0f,  9.5f, -0.35f, 0.68f, drone.getPropellerAngleDeg() * 1.15f, drone.getHoverTime(), alertMode);
    drawRotorUnit( 12.0f,  9.5f, -0.35f, 0.68f, -drone.getPropellerAngleDeg() * 1.15f, drone.getHoverTime(), alertMode);

    drawChassisAndSensor(drone);

    drawRotorUnit(-21.0f,  2.5f, -0.22f, 1.00f, drone.getPropellerAngleDeg(), drone.getHoverTime(), alertMode);
    drawRotorUnit( 21.0f,  2.5f,  0.28f, 1.00f, -drone.getPropellerAngleDeg(), drone.getHoverTime(), alertMode);

    glPopMatrix();
}

inline void DroneRenderer::drawHUD(const SecurityDrone& drone,
                                   const Player& player,
                                   float cameraX,
                                   GameState state) {
    const DroneState st    = drone.getState();
    const bool isLocking   = (st == DroneState::LockOn);
    const bool isAttacking = (st == DroneState::Attack);

    const Color neonCyan(0.00f, 0.95f, 1.00f, 1.0f);
    const Color alertRed(1.00f, 0.18f, 0.28f, 1.0f);
    const Color warnAmber(1.00f, 0.72f, 0.16f, 1.0f);

    const float dist = drone.getDistanceToPlayer(player);
    const float threat = drone.getThreatNormalized(player);
    const Color statusCol = isAttacking ? alertRed : (isLocking ? alertRed : neonCyan);
    const float flash = isLocking ? (0.65f + 0.35f * std::sin(drone.getHoverTime() * 20.0f)) : 1.0f;

    // 1. Compact NEXUS Threat Panel tucked cleanly below Top-Left Panel (x=24..284, y=468..502)
    const float px = 24.0f;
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

    glLineWidth((isLocking || isAttacking) ? 1.8f : 1.2f);
    glColor4f(statusCol.r, statusCol.g, statusCol.b, 0.85f * flash);
    glBegin(GL_LINE_LOOP);
        glVertex2f(px, py);
        glVertex2f(px + pw, py);
        glVertex2f(px + pw, py + ph);
        glVertex2f(px, py + ph);
    glEnd();

    char statusText[64];
    std::snprintf(statusText, sizeof(statusText), "NEXUS: %-9s | %3.0fm", drone.getStateLabel(), dist);
    glColor4f(statusCol.r, statusCol.g, statusCol.b, 0.98f);
    glRasterPos2f(px + 10.0f, py + 20.0f);
    for (const char* c = statusText; *c; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    }

    // Threat Proximity Bar
    glColor4f(0.58f, 0.72f, 0.90f, 0.92f);
    glRasterPos2f(px + 10.0f, py + 7.0f);
    for (const char* c = "THREAT"; *c; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    }

    const float barX = px + 62.0f;
    const float barY = py + 6.0f;
    const float barW = 186.0f;
    const float barH = 8.0f;
    glColor4f(0.02f, 0.03f, 0.08f, 0.96f);
    glBegin(GL_QUADS);
        glVertex2f(barX, barY);
        glVertex2f(barX + barW, barY);
        glVertex2f(barX + barW, barY + barH);
        glVertex2f(barX, barY + barH);
    glEnd();

    const Color barFillCol = (threat > 0.72f || isLocking || isAttacking) ? alertRed : (threat > 0.45f ? warnAmber : neonCyan);
    glBegin(GL_QUADS);
        glColor4f(neonCyan.r, neonCyan.g, neonCyan.b, 0.92f);
        glVertex2f(barX, barY);
        glVertex2f(barX, barY + barH);
        glColor4f(barFillCol.r, barFillCol.g, barFillCol.b, 0.98f);
        glVertex2f(barX + barW * threat, barY + barH);
        glVertex2f(barX + barW * threat, barY);
    glEnd();

    glLineWidth(1.0f);
    glColor4f(statusCol.r, statusCol.g, statusCol.b, 0.72f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(barX, barY);
        glVertex2f(barX + barW, barY);
        glVertex2f(barX + barW, barY + barH);
        glVertex2f(barX, barY + barH);
    glEnd();

    // 2. Pulsing Lock-On / Attack Warning Alert below stopwatch (never crowds top panels)
    if (state == GameState::Playing && (isLocking || isAttacking)) {
        const float wx = 340.0f;
        const float wy = 452.0f;
        const float ww = 320.0f;
        const float wh = 22.0f;

        glColor4f(0.32f, 0.04f, 0.10f, 0.90f * flash);
        glBegin(GL_QUADS);
            glVertex2f(wx, wy);
            glVertex2f(wx + ww, wy);
            glVertex2f(wx + ww, wy + wh);
            glVertex2f(wx, wy + wh);
        glEnd();

        glLineWidth(1.5f);
        glColor4f(1.00f, 0.22f, 0.30f, 0.98f * flash);
        glBegin(GL_LINE_LOOP);
            glVertex2f(wx, wy);
            glVertex2f(wx + ww, wy);
            glVertex2f(wx + ww, wy + wh);
            glVertex2f(wx, wy + wh);
        glEnd();

        const char* warnMsg = isAttacking
                                  ? "! INCOMING NEXUS PULSE !"
                                  : (drone.isAimLocked()
                                         ? "! TARGET LOCKED - JUMP OR SLIDE !"
                                         : "! WARNING: DRONE LOCKING ON !");
        glColor4f(1.00f, 0.92f, 0.92f, 1.0f);
        glRasterPos2f(wx + 48.0f, wy + 7.0f);
        for (const char* c = warnMsg; *c; ++c) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    }

    // 3. Compact left-edge radar indicator whenever drone is momentarily left of viewport
    if (state == GameState::Playing && drone.getX() < cameraX + 16.0f) {
        const float markerY = clampDR(drone.getY(), 75.0f, 440.0f);
        glColor4f(statusCol.r, statusCol.g, statusCol.b, 0.95f * flash);
        glBegin(GL_TRIANGLES);
            glVertex2f(10.0f, markerY);
            glVertex2f(22.0f, markerY + 7.0f);
            glVertex2f(22.0f, markerY - 7.0f);
        glEnd();

        glRasterPos2f(26.0f, markerY - 4.0f);
        for (const char* c = "DRONE"; *c; ++c) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
        }
    }
}

} // namespace Rooftop

#endif // DRONE_RENDERER_CPP_INCLUDED
