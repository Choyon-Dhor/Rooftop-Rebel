// 1:1 2.5D Renderer for Level Objects, Articulated Cyberpunk Runner, NEXUS Drone & Collectibles

import {
    VIRTUAL_WIDTH, MapTheme, HazardKind, CollectibleType, CollapsingState,
    ObstacleType, FacingDirection, AnimState, DroneState, clamp
} from './constants.js';
import { cy, drawBox25D, drawGlowLine } from './cityRenderer.js';

export class EntityRenderer {
    constructor() {
        this.trail = [];
        this.particles = [];
        this.scarf = Array.from({ length: 6 }, () => ({ x: 0, y: 0 }));
        this.scarfInit = false;
        this.prevGrounded = true;
        this.trailTimer = 0;
    }

    clearEffects() {
        this.trail = [];
        this.particles = [];
        this.scarfInit = false;
    }

    spawnParticles(x, y, count, color, upward = false) {
        for (let i = 0; i < count; ++i) {
            this.particles.push({
                x: x + (Math.random() - 0.5) * 8,
                y: y + (Math.random() - 0.5) * 4,
                vx: (Math.random() - 0.5) * 140,
                vy: upward ? (40 + Math.random() * 140) : (20 + Math.random() * 80),
                size: 2 + Math.random() * 2.4,
                life: 0.25 + Math.random() * 0.22,
                maxLife: 0.45,
                color
            });
            if (this.particles.length > 72) this.particles.shift();
        }
    }

    updateEffects(player, dt, isPlaying) {
        if (!isPlaying || dt <= 0) return;

        // Landing burst
        if (!this.prevGrounded && player.grounded) {
            this.spawnParticles(player.x, player.y, 8, '#00f2ff', false);
        }
        this.prevGrounded = player.grounded;

        // Motion trail when sprinting/jumping/sliding
        this.trailTimer += dt;
        const speed = Math.hypot(player.vx, player.vy);
        if (speed > 175 && this.trailTimer >= 0.035) {
            this.trailTimer = 0;
            this.trail.push({
                x: player.x, y: player.y, h: player.height,
                sliding: player.sliding, facing: player.facing, alpha: 0.42
            });
            if (this.trail.length > 10) this.trail.shift();
        }
        for (const t of this.trail) t.alpha -= dt * 2.2;
        this.trail = this.trail.filter(t => t.alpha > 0.02);

        // Scarf verlet-like follow
        const neckX = player.x - player.facing * 4;
        const neckY = player.y + (player.sliding ? 18 : 37);
        if (!this.scarfInit) {
            for (const s of this.scarf) { s.x = neckX; s.y = neckY; }
            this.scarfInit = true;
        }
        this.scarf[0].x = neckX;
        this.scarf[0].y = neckY;
        const windX = -player.facing * (18 + Math.abs(player.vx) * 0.12);
        for (let i = 1; i < this.scarf.length; ++i) {
            const prev = this.scarf[i - 1];
            const cur = this.scarf[i];
            const targetX = prev.x + windX * 0.28;
            const targetY = prev.y + Math.sin(player.animTime * 11 + i * 0.9) * 2.4 - 1.2;
            const k = Math.min(1, dt * 18);
            cur.x += (targetX - cur.x) * k;
            cur.y += (targetY - cur.y) * k;
        }

        // Particles
        for (const p of this.particles) {
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vy -= 420 * dt;
            p.life -= dt;
        }
        this.particles = this.particles.filter(p => p.life > 0);
    }

    drawLevel(ctx, level, cameraX, envTime, cityRenderer) {
        const cullMinX = cameraX - 320;
        const cullMaxX = cameraX + VIRTUAL_WIDTH + 320;
        const vis = (l, r) => r >= cullMinX && l <= cullMaxX;

        let sideDark = '#0e1328', deckCol = '#2a3458', trimPri = '#00e6ff', trimSec = '#f229a6';
        if (level.theme === MapTheme.IndustrialWasteland) {
            sideDark = '#1d130f'; deckCol = '#3e2a20'; trimPri = '#ff8f1f'; trimSec = '#2ee0b8';
        } else if (level.theme === MapTheme.NexusSpire) {
            sideDark = '#0b1023'; deckCol = '#222f52'; trimPri = '#47f5ff'; trimSec = '#a35cff';
        }

        // 1. Rooftop Platforms
        for (let i = 0; i < level.platforms.length; ++i) {
            const p = level.platforms[i];
            if (!vis(p.left(), p.right())) continue;
            const trim = (i % 2 === 0) ? trimPri : trimSec;
            cityRenderer.drawRooftopProps(ctx, p, i, trim);
            drawBox25D(ctx, p.x, p.y - p.height, p.width, p.height, 14, 8, sideDark, '#070a18', deckCol);
            // Architectural lit accents
            ctx.fillStyle = 'rgba(0,220,255,0.16)';
            for (let rx = p.x + 28; rx < p.right() - 24; rx += 46) {
                if (p.height > 60) ctx.fillRect(rx, cy(p.y - 36), 14, 4);
                if (p.height > 110) ctx.fillRect(rx + 4, cy(p.y - 78), 10, 3);
            }
            drawGlowLine(ctx, p.x, p.y, p.right(), p.y, trim, 2.2);
        }

        // 2. Moving Platforms & Guide Rails
        for (const mp of level.movingPlatforms) {
            const minX = Math.min(mp.startX, mp.endX);
            const maxX = Math.max(mp.startX, mp.endX) + mp.width;
            if (!vis(minX, maxX)) continue;
            ctx.strokeStyle = 'rgba(0,200,245,0.38)';
            ctx.lineWidth = 2;
            ctx.beginPath();
            ctx.moveTo(mp.startX + mp.width * 0.5, cy(mp.startY - mp.height * 0.5));
            ctx.lineTo(mp.endX + mp.width * 0.5, cy(mp.endY - mp.height * 0.5));
            ctx.stroke();

            drawBox25D(ctx, mp.x, mp.y - mp.height, mp.width, mp.height, 10, 6, '#243857', '#142138', '#3d577a');
            drawGlowLine(ctx, mp.x, mp.y, mp.right(), mp.y, '#00f2ff', 2.2);
            drawGlowLine(ctx, mp.x, mp.y - mp.height, mp.right(), mp.y - mp.height, '#ff8f1f', 1.4);
        }

        // 3. Collapsing Platforms
        for (const cp of level.collapsingPlatforms) {
            if (!vis(cp.left(), cp.right())) continue;
            if (!cp.isSolid()) {
                const frac = clamp(cp.stateTimer / Math.max(0.01, cp.respawnDelay), 0, 1);
                ctx.fillStyle = `rgba(245,115,38,${0.10 + 0.16 * frac})`;
                ctx.fillRect(cp.x, cy(cp.y), cp.width, cp.height);
                ctx.strokeStyle = `rgba(255,140,50,${0.4 + 0.4 * frac})`;
                ctx.strokeRect(cp.x, cy(cp.y), cp.width, cp.height);
                continue;
            }
            let sx = 0, sy = 0, edge = '#ff8f1f';
            if (cp.state === CollapsingState.Shaking) {
                sx = Math.sin(cp.stateTimer * 68) * 2.4;
                sy = Math.cos(cp.stateTimer * 92) * 1.4;
                edge = '#ff3338';
            }
            drawBox25D(ctx, cp.x + sx, cp.y + sy - cp.height, cp.width, cp.height, 9, 5, '#38211e', '#241414', '#52332e');
            drawGlowLine(ctx, cp.x + sx, cp.y + sy, cp.right() + sx, cp.y + sy, edge, 2.0);
        }

        // 4. Start Pad
        if (vis(level.startX - 30, level.startX + 30)) {
            drawBox25D(ctx, level.startX - 18, level.startY, 36, 4, 6, 4, '#00e6ff', '#008cb2', '#e5f5ff');
            ctx.fillStyle = '#bffaff';
            ctx.font = 'bold 10px monospace';
            ctx.fillText('START', level.startX - 16, cy(level.startY + 10));
        }

        // 5. Obstacles
        for (const obs of level.obstacles) {
            const b = obs.bounds;
            if (!vis(b.left(), b.right())) continue;
            if (obs.type === ObstacleType.LowObstacle) {
                drawBox25D(ctx, b.x, b.y, b.width, b.height, 9, 5, '#1c2947', '#0f172e', '#334770');
                drawGlowLine(ctx, b.x, b.top(), b.right(), b.top(), '#00e6ff', 1.8);
            } else if (obs.type === ObstacleType.SlideBarrier) {
                ctx.strokeStyle = '#2e3d61';
                ctx.lineWidth = 2.4;
                ctx.beginPath();
                ctx.moveTo(b.x + 3, cy(b.y - 28)); ctx.lineTo(b.x + 3, cy(b.y));
                ctx.moveTo(b.right() - 3, cy(b.y - 28)); ctx.lineTo(b.right() - 3, cy(b.y));
                ctx.stroke();
                drawBox25D(ctx, b.x, b.y, b.width, b.height, 9, 5, '#1f173d', '#120d26', '#33245c');
                drawGlowLine(ctx, b.x, b.y, b.right(), b.y, '#00e6ff', 2.0);
                drawGlowLine(ctx, b.x, b.top(), b.right(), b.top(), '#f229a6', 1.4);
                ctx.fillStyle = '#00f2ff';
                ctx.font = 'bold 10px monospace';
                ctx.fillText('SLIDE [S]', b.x + 8, cy(b.top() + 8));
            } else {
                drawBox25D(ctx, b.x, b.y, b.width, b.height, 9, 5, '#261c38', '#170f24', '#422e57');
                ctx.strokeStyle = '#ff731f';
                ctx.lineWidth = 1.6;
                ctx.beginPath();
                ctx.moveTo(b.x + 2, cy(b.y + 2)); ctx.lineTo(b.right() - 2, cy(b.top() - 2));
                ctx.moveTo(b.x + 2, cy(b.top() - 2)); ctx.lineTo(b.right() - 2, cy(b.y + 2));
                ctx.stroke();
                drawGlowLine(ctx, b.x, b.top(), b.right(), b.top(), '#ff8f1f', 1.8);
            }
        }

        // 6. Hazards & SteamBoost
        const pulse = 0.65 + 0.35 * (0.5 + 0.5 * Math.sin(envTime * 7.5));
        for (const haz of level.hazards) {
            const h = haz.bounds;
            if (!vis(h.left(), h.right())) continue;

            if (haz.kind === HazardKind.SteamBoost) {
                drawBox25D(ctx, h.x - 3, h.y, h.width + 6, 9, 7, 4, '#143d47', '#0d242e', '#26ff8c');
                if (haz.isBoostActiveNow()) {
                    ctx.fillStyle = `rgba(38,245,200,${0.22 * pulse})`;
                    ctx.fillRect(h.x, cy(h.top()), h.width, h.height - 9);
                    ctx.strokeStyle = '#26ff8c';
                    ctx.lineWidth = 2;
                    const scroll = (envTime * 95) % 22;
                    for (let y = h.y + 14 + scroll; y < h.top() - 6; y += 22) {
                        ctx.beginPath();
                        ctx.moveTo(h.centerX() - 8, cy(y));
                        ctx.lineTo(h.centerX(), cy(y + 7));
                        ctx.lineTo(h.centerX() + 8, cy(y));
                        ctx.stroke();
                    }
                } else if (haz.isWarningNow()) {
                    drawGlowLine(ctx, h.x, h.y + 9, h.right(), h.y + 9, '#33f5d9', 2);
                }
                ctx.fillStyle = '#26ff8c';
                ctx.font = 'bold 9px monospace';
                ctx.fillText('UPDRAFT', h.x - 2, cy(h.y + 14));
            } else if (haz.kind === HazardKind.SteamVent) {
                drawBox25D(ctx, h.x - 2, h.y, h.width + 4, 8, 7, 4, '#3d291f', '#241712', '#5c3d2e');
                if (haz.isHazardousNow()) {
                    ctx.fillStyle = `rgba(255,165,80,${0.28 * pulse})`;
                    ctx.fillRect(h.x, cy(h.top()), h.width, h.height - 8);
                    ctx.fillStyle = `rgba(245,245,250,${0.56 * pulse})`;
                    ctx.fillRect(h.x + 4, cy(h.top()), h.width - 8, h.height - 8);
                    drawGlowLine(ctx, h.x, h.y + 8, h.right(), h.y + 8, '#ff8f1f', 2.2);
                } else if (haz.isWarningNow()) {
                    drawGlowLine(ctx, h.x, h.y + 8, h.right(), h.y + 8, '#ffae26', 2.0);
                }
            } else if (haz.kind === HazardKind.TimedLaser) {
                drawBox25D(ctx, h.x - 3, h.y, h.width + 6, 7, 6, 3, '#2e3857', '#1a1f33', '#00e6ff');
                drawBox25D(ctx, h.x - 3, h.top() - 7, h.width + 6, 7, 6, 3, '#2e3857', '#1a1f33', '#00e6ff');
                if (haz.isHazardousNow()) {
                    ctx.fillStyle = `rgba(255,30,80,${0.35 * pulse})`;
                    ctx.fillRect(h.x - 1, cy(h.top()), h.width + 2, h.height);
                    drawGlowLine(ctx, h.centerX(), h.y + 6, h.centerX(), h.top() - 6, '#ff2e5c', 3.4);
                    drawGlowLine(ctx, h.centerX(), h.y + 6, h.centerX(), h.top() - 6, '#ffebf0', 1.2);
                } else if (haz.isWarningNow()) {
                    ctx.strokeStyle = `rgba(255,175,38,${0.8 * pulse})`;
                    ctx.lineWidth = 1.5;
                    ctx.setLineDash([5, 5]);
                    ctx.beginPath();
                    ctx.moveTo(h.centerX(), cy(h.y + 6));
                    ctx.lineTo(h.centerX(), cy(h.top() - 6));
                    ctx.stroke();
                    ctx.setLineDash([]);
                }
            } else {
                // StaticElectric
                drawBox25D(ctx, h.x, h.y, h.width, 4, 6, 3, '#ff3338', '#8c141a', '#ff8f1f');
                ctx.fillStyle = `rgba(255,65,25,${0.28 * pulse})`;
                ctx.fillRect(h.x - 3, cy(h.top() + 5), h.width + 6, h.height + 5);
                ctx.fillStyle = '#ff5229';
                ctx.beginPath();
                for (let sx = h.x; sx + 8 <= h.right() + 0.5; sx += 8) {
                    ctx.moveTo(sx, cy(h.y + 4));
                    ctx.lineTo(sx + 8, cy(h.y + 4));
                    ctx.lineTo(sx + 4, cy(h.top()));
                }
                ctx.fill();
            }
        }

        // 7. Wall-Jump Surfaces
        for (const ws of level.wallJumpSurfaces) {
            const w = ws.bounds;
            if (!vis(w.left(), w.right())) continue;
            drawBox25D(ctx, w.x, w.y, w.width, w.height, 9, 5, '#142942', '#0d1a2b', '#24476b');
            drawGlowLine(ctx, w.x, w.y, w.x, w.top(), '#26ff8c', 1.8);
            drawGlowLine(ctx, w.right(), w.y, w.right(), w.top(), '#26ff8c', 1.8);
            ctx.strokeStyle = '#26ff8c';
            ctx.lineWidth = 1.8;
            for (let wy = w.y + 14; wy < w.top() - 10; wy += 18) {
                ctx.beginPath();
                ctx.moveTo(w.x + 3, cy(wy));
                ctx.lineTo(w.centerX(), cy(wy + 7));
                ctx.lineTo(w.right() - 3, cy(wy));
                ctx.stroke();
            }
            ctx.fillStyle = '#26ff8c';
            ctx.font = 'bold 10px monospace';
            ctx.fillText('WALL [W]', w.x - 14, cy(w.top() + 9));
        }

        // 8. Checkpoints
        for (const cp of level.checkpoints) {
            const b = cp.bounds;
            if (!vis(b.left(), b.right())) continue;
            const col = cp.activated ? '#26ff8c' : '#f229a6';
            drawBox25D(ctx, b.x, b.y, b.width, 4, 5, 3, col, '#1a2640', '#e6f5ff');
            drawGlowLine(ctx, b.centerX(), b.y, b.centerX(), b.top(), col, 2.2);
            ctx.fillStyle = cp.activated ? 'rgba(38,255,140,0.72)' : 'rgba(242,41,166,0.72)';
            ctx.fillRect(b.centerX(), cy(b.top() - 4), 18, 14);
            ctx.fillStyle = col;
            ctx.font = 'bold 10px monospace';
            ctx.fillText(cp.activated ? 'CP [OK]' : 'CHECKPOINT', b.x - 8, cy(b.top() + 8));
        }

        // 9. Finish Extraction Portal
        const fin = level.finishPoint.bounds;
        if (vis(fin.left() - 20, fin.right() + 20)) {
            const fCol = level.completed ? '#26ff8c' : '#00f2ff';
            drawBox25D(ctx, fin.x - 4, fin.top(), fin.width + 8, 6, 12, 7, '#24335c', '#141f38', '#e6f5ff');
            ctx.fillStyle = 'rgba(12,64,89,0.58)';
            ctx.fillRect(fin.x, cy(fin.top()), fin.width, fin.height);
            drawGlowLine(ctx, fin.x, fin.y, fin.x, fin.top(), fCol, 2.4);
            drawGlowLine(ctx, fin.right(), fin.y, fin.right(), fin.top(), fCol, 2.4);
            ctx.fillStyle = fCol;
            ctx.font = 'bold 12px monospace';
            ctx.fillText('EXTRACT', fin.x - 2, cy(fin.top() + 12));
        }
    }

    drawPlayer(ctx, player) {
        // Motion trail ghosts
        for (const t of this.trail) {
            ctx.fillStyle = `rgba(0,242,255,${t.alpha * 0.45})`;
            ctx.fillRect(t.x - 9, cy(t.y + t.h), 18, t.h);
        }

        // Animated cyber-scarf behind runner
        if (this.scarfInit) {
            ctx.save();
            ctx.strokeStyle = '#ff2ea6';
            ctx.lineWidth = 4.2;
            ctx.lineCap = 'round';
            ctx.beginPath();
            ctx.moveTo(this.scarf[0].x, cy(this.scarf[0].y));
            for (let i = 1; i < this.scarf.length; ++i) {
                ctx.lineTo(this.scarf[i].x, cy(this.scarf[i].y));
            }
            ctx.stroke();
            ctx.strokeStyle = '#00f5ff';
            ctx.lineWidth = 1.6;
            ctx.stroke();
            ctx.restore();
        }

        // Respawn guard shield shimmer
        if (player.respawnGuardTimer > 0) {
            ctx.strokeStyle = `rgba(38,255,140,${0.55 + 0.35 * Math.sin(player.animTime * 22)})`;
            ctx.lineWidth = 2;
            ctx.beginPath();
            ctx.ellipse(player.x, cy(player.y + player.height * 0.5), 18, player.height * 0.62, 0, 0, Math.PI * 2);
            ctx.stroke();
        }

        const dir = player.facing === FacingDirection.Left ? -1 : 1;
        const px = player.x;
        const py = player.y;

        ctx.save();
        ctx.translate(px, cy(py));
        ctx.scale(dir, 1);

        if (player.sliding) {
            // Low tactical power-slide posture (fits cleanly inside 24px hitbox!)
            ctx.fillStyle = '#162542';
            ctx.fillRect(-14, -18, 22, 11);
            // Extended front leg
            ctx.strokeStyle = '#1e355e';
            ctx.lineWidth = 5;
            ctx.beginPath();
            ctx.moveTo(4, -10); ctx.lineTo(16, -4);
            ctx.stroke();
            // Neon cyan boot highlight
            ctx.fillStyle = '#00f2ff';
            ctx.fillRect(13, -6, 6, 4);
            // Head + glowing visor
            ctx.fillStyle = '#0f182e';
            ctx.beginPath();
            ctx.arc(-8, -19, 6.5, 0, Math.PI * 2);
            ctx.fill();
            ctx.fillStyle = '#00f7ff';
            ctx.fillRect(-5, -21, 6, 3);
        } else {
            const isRun = player.animState === AnimState.Run;
            const isAir = !player.grounded;
            const phase = player.animTime * 14.0;
            const legSwing = isRun ? Math.sin(phase) * 9 : (isAir ? 6 : 0);
            const armSwing = isRun ? -Math.sin(phase) * 8 : (isAir ? -7 : 0);
            const bob = isRun ? Math.abs(Math.sin(phase)) * 2.5 : Math.sin(player.animTime * 3) * 1.0;

            // Back leg & arm
            ctx.strokeStyle = '#101d38';
            ctx.lineWidth = 4.6;
            ctx.lineCap = 'round';
            ctx.beginPath();
            ctx.moveTo(0, -21 - bob); ctx.lineTo(-legSwing, -4);
            ctx.stroke();
            ctx.strokeStyle = '#182a4d';
            ctx.lineWidth = 3.8;
            ctx.beginPath();
            ctx.moveTo(1, -35 - bob); ctx.lineTo(-armSwing + 2, -23 - bob);
            ctx.stroke();

            // Torso tactical jacket
            ctx.fillStyle = '#1a2e54';
            ctx.fillRect(-6, -38 - bob, 12, 19);
            // Glowing cyan tech trim on jacket
            ctx.fillStyle = '#00f2ff';
            ctx.fillRect(-5, -36 - bob, 10, 2.5);
            ctx.fillStyle = '#ff2ea6';
            ctx.fillRect(3, -32 - bob, 3, 8);

            // Front leg & futuristic shoe
            ctx.strokeStyle = '#223c6b';
            ctx.lineWidth = 4.8;
            ctx.beginPath();
            ctx.moveTo(0, -21 - bob); ctx.lineTo(legSwing, -4);
            ctx.stroke();
            ctx.fillStyle = '#00f5ff';
            ctx.fillRect(legSwing - 2, -5, 7, 3.5);

            // Front arm & glowing glove
            ctx.strokeStyle = '#28477a';
            ctx.lineWidth = 4.0;
            ctx.beginPath();
            ctx.moveTo(1, -35 - bob); ctx.lineTo(armSwing + 4, -23 - bob);
            ctx.stroke();
            ctx.fillStyle = '#00f5ff';
            ctx.fillRect(armSwing + 2, -25 - bob, 4, 3.5);

            // Helmeted head + glowing cyan visor
            ctx.fillStyle = '#101930';
            ctx.beginPath();
            ctx.arc(1, -44 - bob, 6.8, 0, Math.PI * 2);
            ctx.fill();
            ctx.fillStyle = '#00f7ff';
            ctx.fillRect(2, -46 - bob, 6.5, 3.2);
        }
        ctx.restore();

        // Particles
        for (const p of this.particles) {
            ctx.globalAlpha = clamp(p.life / p.maxLife, 0, 1);
            ctx.fillStyle = p.color;
            ctx.fillRect(p.x - p.size * 0.5, cy(p.y + p.size * 0.5), p.size, p.size);
        }
        ctx.globalAlpha = 1;
    }

    drawDrone(ctx, drone) {
        if (!drone.config.enabled) return;

        // Targeting laser during LockOn
        if (drone.state === DroneState.LockOn) {
            const locked = drone.isAimLocked();
            ctx.save();
            ctx.strokeStyle = locked ? 'rgba(255,35,65,0.95)' : 'rgba(255,140,40,0.72)';
            ctx.lineWidth = locked ? 2.2 : 1.4;
            if (!locked) ctx.setLineDash([6, 5]);
            ctx.beginPath();
            ctx.moveTo(drone.x + 15, cy(drone.y - 6));
            ctx.lineTo(drone.aimX, cy(drone.aimY));
            ctx.stroke();
            ctx.setLineDash([]);
            // Crosshair reticle
            ctx.beginPath();
            ctx.arc(drone.aimX, cy(drone.aimY), locked ? 10 : 14, 0, Math.PI * 2);
            ctx.stroke();
            ctx.restore();
        }

        // Particles
        for (const p of drone.particles) {
            if (!p.active) continue;
            ctx.globalAlpha = clamp(p.life / p.maxLife, 0, 1);
            ctx.fillStyle = p.isImpactSpark ? '#ff7828' : '#00e6ff';
            ctx.fillRect(p.x - p.size * 0.5, cy(p.y + p.size * 0.5), p.size, p.size);
        }
        ctx.globalAlpha = 1;

        // Energy Projectile
        if (drone.projectile.active) {
            const pr = drone.projectile;
            drawGlowLine(ctx, pr.x - pr.halfWidth, pr.y, pr.x + pr.halfWidth, pr.y, '#ff2652', 5);
            drawGlowLine(ctx, pr.x - pr.halfWidth + 2, pr.y, pr.x + pr.halfWidth - 2, pr.y, '#fff0f5', 2);
        }

        // Drone Body
        const alert = drone.state === DroneState.LockOn || drone.state === DroneState.Attack;
        ctx.save();
        ctx.translate(drone.x, cy(drone.y));
        ctx.rotate((drone.tiltDeg * Math.PI) / 180);

        // Searchlight cone beneath
        const coneGrad = ctx.createLinearGradient(0, 4, 24, 95);
        coneGrad.addColorStop(0, alert ? 'rgba(255,40,70,0.34)' : 'rgba(0,220,255,0.22)');
        coneGrad.addColorStop(1, 'rgba(0,0,0,0)');
        ctx.fillStyle = coneGrad;
        ctx.beginPath();
        ctx.moveTo(-4, 4);
        ctx.lineTo(10, 4);
        ctx.lineTo(42, 95);
        ctx.lineTo(-16, 95);
        ctx.closePath();
        ctx.fill();

        // Main mechanical chassis
        ctx.fillStyle = '#1c2640';
        ctx.beginPath();
        ctx.moveTo(-22, -4); ctx.lineTo(-10, -12); ctx.lineTo(14, -10);
        ctx.lineTo(22, -2); ctx.lineTo(14, 9); ctx.lineTo(-14, 9);
        ctx.closePath();
        ctx.fill();
        ctx.strokeStyle = alert ? '#ff3352' : '#00e6ff';
        ctx.lineWidth = 1.6;
        ctx.stroke();

        // Central glowing red/magenta sensor eye
        ctx.fillStyle = alert ? '#ff1e3c' : '#ff2ea6';
        ctx.beginPath();
        ctx.arc(4, 0, 5.5, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = '#fff';
        ctx.beginPath();
        ctx.arc(5.5, -1, 2, 0, Math.PI * 2);
        ctx.fill();

        // Spinning side propulsion rotors
        const bladeW = 9 * Math.abs(Math.cos((drone.propellerAngleDeg * Math.PI) / 180));
        ctx.strokeStyle = '#00f2ff';
        ctx.lineWidth = 2;
        for (const rx of [-21, 21]) {
            ctx.fillStyle = '#0e172a';
            ctx.fillRect(rx - 4, -5, 8, 7);
            ctx.beginPath();
            ctx.moveTo(rx - bladeW - 2, -6);
            ctx.lineTo(rx + bladeW + 2, -6);
            ctx.stroke();
        }
        ctx.restore();
    }

    drawCollectibles(ctx, manager, cameraX) {
        const t = manager.animTime;
        for (let i = 0; i < manager.fragments.length; ++i) {
            const f = manager.fragments[i];
            if (f.collected) continue;
            if (f.x < cameraX - 80 || f.x > cameraX + VIRTUAL_WIDTH + 80) continue;

            const phase = i * 1.65;
            const hoverY = f.y + Math.sin(t * 3.1 + phase) * 5.0;
            const pulse = 0.65 + 0.35 * Math.sin(t * 5.4 + phase);

            let pri = '#00f2ff', sec = '#ff2eb0', label = 'DATA';
            if (f.type === CollectibleType.EnergyCore) { pri = '#26ff94'; sec = '#73f2ff'; label = 'CORE'; }
            else if (f.type === CollectibleType.AccessKey) { pri = '#ffc724'; sec = '#ff5c1f'; label = 'KEY'; }

            // Soft aura
            ctx.fillStyle = pri;
            ctx.globalAlpha = 0.16 + 0.10 * pulse;
            ctx.beginPath();
            ctx.arc(f.x, cy(hoverY), 20, 0, Math.PI * 2);
            ctx.fill();
            ctx.globalAlpha = 1;

            // Rotating crystal diamond
            const spinW = 3.5 + 5.5 * Math.abs(Math.cos(t * 2.2 + phase));
            const tipH = f.type === CollectibleType.AccessKey ? 15.5 : 13.5;

            ctx.fillStyle = pri;
            ctx.beginPath();
            ctx.moveTo(f.x, cy(hoverY + tipH));
            ctx.lineTo(f.x + spinW, cy(hoverY));
            ctx.lineTo(f.x - spinW, cy(hoverY));
            ctx.closePath();
            ctx.fill();

            ctx.fillStyle = sec;
            ctx.beginPath();
            ctx.moveTo(f.x, cy(hoverY - tipH));
            ctx.lineTo(f.x + spinW, cy(hoverY));
            ctx.lineTo(f.x - spinW, cy(hoverY));
            ctx.closePath();
            ctx.fill();

            ctx.strokeStyle = '#ebfcff';
            ctx.lineWidth = 1.2;
            ctx.beginPath();
            ctx.moveTo(f.x, cy(hoverY + tipH));
            ctx.lineTo(f.x + spinW, cy(hoverY));
            ctx.lineTo(f.x, cy(hoverY - tipH));
            ctx.lineTo(f.x - spinW, cy(hoverY));
            ctx.closePath();
            ctx.stroke();

            ctx.fillStyle = pri;
            ctx.font = 'bold 10px monospace';
            ctx.fillText(label, f.x - 12, cy(hoverY + 21));
        }

        // Collection burst shockwave & particles
        const w = manager.burstWave;
        if (w.active && w.duration > 0) {
            const p = clamp(w.age / w.duration, 0, 1);
            ctx.strokeStyle = `rgba(0,245,255,${0.9 * (1 - p)})`;
            ctx.lineWidth = 2.2;
            ctx.beginPath();
            ctx.arc(w.x, cy(w.y), 10 + p * 46, 0, Math.PI * 2);
            ctx.stroke();
        }
        for (const p of manager.particles) {
            if (!p.active) continue;
            ctx.globalAlpha = clamp(p.life / p.maxLife, 0, 1);
            ctx.fillStyle = p.isMagenta ? '#ff38b8' : '#0dfaff';
            ctx.fillRect(p.x - p.size * 0.5, cy(p.y + p.size * 0.5), p.size, p.size);
        }
        ctx.globalAlpha = 1;
    }
}
