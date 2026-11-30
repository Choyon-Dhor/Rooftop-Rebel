// 1:1 2.5D Cyberpunk Cityscape Renderer (Neon District, Industrial Wasteland, NEXUS Spire)

import { VIRTUAL_WIDTH, VIRTUAL_HEIGHT, MapTheme, GameState } from './constants.js';

const SKYLINE_TILE_SPAN = 1200.0;

function positiveFmod(val, span) {
    let r = val % span;
    return r < 0 ? r + span : r;
}

export function rgba(r, g, b, a = 1) {
    return `rgba(${Math.round(r * 255)},${Math.round(g * 255)},${Math.round(b * 255)},${a})`;
}

// Upward-positive world Y -> Canvas Y helper
export function cy(y) {
    return VIRTUAL_HEIGHT - y;
}

export function drawBox25D(ctx, x, y, w, h, extX, extY, frontCol, sideCol, topCol) {
    // Side extruded face (right)
    ctx.fillStyle = sideCol;
    ctx.beginPath();
    ctx.moveTo(x + w, cy(y));
    ctx.lineTo(x + w + extX, cy(y + extY));
    ctx.lineTo(x + w + extX, cy(y + h + extY));
    ctx.lineTo(x + w, cy(y + h));
    ctx.closePath();
    ctx.fill();

    // Top extruded surface
    ctx.fillStyle = topCol;
    ctx.beginPath();
    ctx.moveTo(x, cy(y + h));
    ctx.lineTo(x + w, cy(y + h));
    ctx.lineTo(x + w + extX, cy(y + h + extY));
    ctx.lineTo(x + extX, cy(y + h + extY));
    ctx.closePath();
    ctx.fill();

    // Front face
    ctx.fillStyle = frontCol;
    ctx.fillRect(x, cy(y + h), w, h);
}

export function drawGlowLine(ctx, x1, y1, x2, y2, color, width = 2) {
    ctx.save();
    ctx.strokeStyle = color;
    ctx.lineWidth = width + 3;
    ctx.globalAlpha = 0.25;
    ctx.beginPath();
    ctx.moveTo(x1, cy(y1));
    ctx.lineTo(x2, cy(y2));
    ctx.stroke();

    ctx.lineWidth = width;
    ctx.globalAlpha = 1.0;
    ctx.beginPath();
    ctx.moveTo(x1, cy(y1));
    ctx.lineTo(x2, cy(y2));
    ctx.stroke();
    ctx.restore();
}

export class CityRenderer {
    constructor() {
        this.envTime = 0;
        this.theme = MapTheme.NeonDistrict;
        this.rngSeed = 2077;
        this.rain = [];
        this.traffic = [];
        this.sparks = [];
        this.init();
    }

    nextRand() {
        this.rngSeed = (Math.imul(this.rngSeed, 1664525) + 1013904223) >>> 0;
        return ((this.rngSeed >>> 8) & 0xFFFF) / 65535.0;
    }

    init() {
        this.rain = Array.from({ length: 120 }, (_, i) => ({
            x: this.nextRand() * VIRTUAL_WIDTH,
            y: this.nextRand() * VIRTUAL_HEIGHT,
            speedY: 280 + this.nextRand() * 240,
            speedX: -45 - this.nextRand() * 30,
            length: 10 + this.nextRand() * 14,
            alpha: 0.14 + this.nextRand() * 0.20,
            nearLayer: i >= 70
        }));
        this.traffic = Array.from({ length: 14 }, (_, i) => ({
            worldX: this.nextRand() * SKYLINE_TILE_SPAN,
            y: 230 + this.nextRand() * 260,
            speedX: (i % 2 === 0 ? 1 : -1) * (55 + this.nextRand() * 85),
            length: 16 + this.nextRand() * 18,
            laneIndex: i % 2,
            cyanLead: i % 3 !== 0
        }));
        this.sparks = Array.from({ length: 32 }, () => ({
            x: this.nextRand() * VIRTUAL_WIDTH,
            y: this.nextRand() * 440,
            vy: 14 + this.nextRand() * 24,
            phase: this.nextRand() * 6.28,
            size: 1.5 + this.nextRand() * 2.0,
            magenta: this.nextRand() > 0.55
        }));
    }

    update(dt, state) {
        if (dt <= 0) return;
        const clamped = Math.min(dt, 0.05);
        const speed = (state === GameState.Paused) ? 0.18 : 1.0;
        this.envTime += clamped * speed;

        for (const r of this.rain) {
            r.x += r.speedX * clamped * speed;
            r.y -= r.speedY * clamped * speed;
            if (r.y < -20) { r.y = VIRTUAL_HEIGHT + 20; r.x = this.nextRand() * VIRTUAL_WIDTH; }
            if (r.x < -20) r.x += VIRTUAL_WIDTH + 40;
        }
        for (const v of this.traffic) {
            v.worldX = positiveFmod(v.worldX + v.speedX * clamped * speed, SKYLINE_TILE_SPAN);
        }
        for (const s of this.sparks) {
            s.y += s.vy * clamped * speed;
            if (s.y > VIRTUAL_HEIGHT + 10) { s.y = -10; s.x = this.nextRand() * VIRTUAL_WIDTH; }
        }
    }

    drawSkyAndMoon(ctx) {
        const grad = ctx.createLinearGradient(0, 0, 0, VIRTUAL_HEIGHT);
        if (this.theme === MapTheme.IndustrialWasteland) {
            grad.addColorStop(0, '#140b09');
            grad.addColorStop(0.55, '#2b140d');
            grad.addColorStop(1, '#3d1c0f');
        } else if (this.theme === MapTheme.NexusSpire) {
            grad.addColorStop(0, '#040512');
            grad.addColorStop(0.5, '#0d0924');
            grad.addColorStop(1, '#190f36');
        } else {
            grad.addColorStop(0, '#040718');
            grad.addColorStop(0.55, '#0a102b');
            grad.addColorStop(1, '#1b1138');
        }
        ctx.fillStyle = grad;
        ctx.fillRect(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);

        // Synthwave Moon / Smog Sun
        const mx = 790, my = 465, r = 54;
        const glow = ctx.createRadialGradient(mx, cy(my), 8, mx, cy(my), r * 2.1);
        if (this.theme === MapTheme.IndustrialWasteland) {
            glow.addColorStop(0, 'rgba(255,140,45,0.65)');
            glow.addColorStop(0.5, 'rgba(255,85,20,0.22)');
            glow.addColorStop(1, 'rgba(255,85,20,0)');
        } else if (this.theme === MapTheme.NexusSpire) {
            glow.addColorStop(0, 'rgba(130,220,255,0.58)');
            glow.addColorStop(0.5, 'rgba(140,70,255,0.22)');
            glow.addColorStop(1, 'rgba(140,70,255,0)');
        } else {
            glow.addColorStop(0, 'rgba(255,70,180,0.62)');
            glow.addColorStop(0.5, 'rgba(0,225,255,0.18)');
            glow.addColorStop(1, 'rgba(0,225,255,0)');
        }
        ctx.fillStyle = glow;
        ctx.beginPath();
        ctx.arc(mx, cy(my), r * 2.1, 0, Math.PI * 2);
        ctx.fill();

        ctx.fillStyle = this.theme === MapTheme.IndustrialWasteland
            ? 'rgba(255,165,75,0.86)'
            : (this.theme === MapTheme.NexusSpire ? 'rgba(185,240,255,0.84)' : 'rgba(255,110,195,0.82)');
        ctx.beginPath();
        ctx.arc(mx, cy(my), r, 0, Math.PI * 2);
        ctx.fill();

        // Retro scanline slices on moon
        ctx.fillStyle = this.theme === MapTheme.IndustrialWasteland ? '#26120c' : '#0b1029';
        ctx.fillRect(mx - r, cy(my - 4), r * 2, 3);
        ctx.fillRect(mx - r, cy(my - 18), r * 2, 4);
        ctx.fillRect(mx - r, cy(my - 32), r * 2, 5);
    }

    drawSkylineLayer(ctx, cameraX, cameraY, parallax, layerIdx) {
        const offset = positiveFmod(cameraX * parallax, SKYLINE_TILE_SPAN);
        const yShift = -cameraY * parallax;
        const hScale = (this.theme === MapTheme.NexusSpire) ? 1.28 : 1.0;

        const layouts = [
            [
                { x: 10, w: 90, h: 375 }, { x: 118, w: 98, h: 455 }, { x: 235, w: 74, h: 340 },
                { x: 328, w: 108, h: 430 }, { x: 455, w: 86, h: 400 }, { x: 562, w: 118, h: 485 },
                { x: 700, w: 78, h: 360 }, { x: 798, w: 112, h: 445 }, { x: 932, w: 92, h: 385 },
                { x: 1044, w: 110, h: 420 }
            ],
            [
                { x: 25, w: 105, h: 270 }, { x: 160, w: 120, h: 335 }, { x: 315, w: 95, h: 250 },
                { x: 440, w: 130, h: 360 }, { x: 605, w: 110, h: 295 }, { x: 750, w: 125, h: 340 },
                { x: 910, w: 105, h: 265 }, { x: 1045, w: 120, h: 315 }
            ]
        ];
        const bldgs = layouts[layerIdx];
        const isFar = layerIdx === 0;

        let frontCol = isFar ? '#090e24' : '#0f1635';
        let sideCol  = isFar ? '#050816' : '#080c1f';
        let topCol   = isFar ? '#121d42' : '#1b2856';
        let winCol   = isFar ? 'rgba(60,120,190,0.32)' : 'rgba(0,225,255,0.45)';
        let altWin   = 'rgba(255,45,175,0.42)';
        if (this.theme === MapTheme.IndustrialWasteland) {
            frontCol = isFar ? '#1a0e0a' : '#26140e';
            sideCol  = isFar ? '#0e0705' : '#160b07';
            topCol   = isFar ? '#2d1a12' : '#3d2216';
            winCol   = isFar ? 'rgba(230,120,35,0.28)' : 'rgba(255,145,40,0.50)';
            altWin   = 'rgba(50,220,185,0.38)';
        } else if (this.theme === MapTheme.NexusSpire) {
            frontCol = isFar ? '#080c20' : '#0d1432';
            sideCol  = isFar ? '#040612' : '#060a1c';
            topCol   = isFar ? '#142048' : '#1f2e64';
            winCol   = isFar ? 'rgba(110,210,255,0.34)' : 'rgba(95,245,255,0.48)';
            altWin   = 'rgba(165,90,255,0.48)';
        }

        for (let tile = -1; tile <= 1; ++tile) {
            const tx = -offset + tile * SKYLINE_TILE_SPAN;
            for (let i = 0; i < bldgs.length; ++i) {
                const b = bldgs[i];
                const bx = tx + b.x;
                if (bx + b.w + 30 < 0 || bx - 30 > VIRTUAL_WIDTH) continue;
                const bh = b.h * hScale + yShift;
                if (bh < 20) continue;
                drawBox25D(ctx, bx, -20, b.w, bh + 20, isFar ? 14 : 18, isFar ? 8 : 11, frontCol, sideCol, topCol);

                // Sparse glowing floor window bands
                ctx.fillStyle = (i % 3 === 0) ? altWin : winCol;
                for (let wy = 95; wy < bh - 24; wy += (isFar ? 40 : 32)) {
                    if (((Math.floor(wy + b.x)) % 3) !== 0) {
                        ctx.fillRect(bx + 12, cy(wy), b.w - 24, isFar ? 3 : 4);
                    }
                }
                // Rooftop beacon / smokestack accent
                if (!isFar && i % 2 === 0) {
                    const pulse = 0.5 + 0.5 * Math.sin(this.envTime * 3.2 + i);
                    ctx.fillStyle = this.theme === MapTheme.IndustrialWasteland
                        ? `rgba(255,140,40,${pulse})`
                        : `rgba(255,40,120,${pulse})`;
                    ctx.fillRect(bx + b.w * 0.5 - 2, cy(bh + 24), 4, 4);
                    ctx.strokeStyle = 'rgba(140,180,220,0.45)';
                    ctx.lineWidth = 1.5;
                    ctx.beginPath();
                    ctx.moveTo(bx + b.w * 0.5, cy(bh));
                    ctx.lineTo(bx + b.w * 0.5, cy(bh + 22));
                    ctx.stroke();
                }
            }
        }
    }

    drawHaze(ctx, bottomY, height, colorTop, colorBot) {
        const g = ctx.createLinearGradient(0, cy(bottomY + height), 0, cy(bottomY));
        g.addColorStop(0, colorTop);
        g.addColorStop(1, colorBot);
        ctx.fillStyle = g;
        ctx.fillRect(0, cy(bottomY + height), VIRTUAL_WIDTH, height);
    }

    drawFlyingTraffic(ctx, cameraX, laneIndex) {
        const parallax = laneIndex === 0 ? 0.16 : 0.30;
        for (const v of this.traffic) {
            if (v.laneIndex !== laneIndex) continue;
            const sx = positiveFmod(v.worldX - cameraX * parallax, SKYLINE_TILE_SPAN) - 100;
            if (sx < -40 || sx > VIRTUAL_WIDTH + 40) continue;
            const col = v.cyanLead ? 'rgba(0,240,255,0.85)' : 'rgba(255,60,150,0.85)';
            ctx.fillStyle = col;
            ctx.fillRect(sx, cy(v.y), v.length, 2.5);
            ctx.fillStyle = 'rgba(255,255,255,0.9)';
            ctx.fillRect(v.speedX > 0 ? sx + v.length - 3 : sx, cy(v.y), 3, 2.5);
        }
    }

    drawRain(ctx, nearPlane) {
        ctx.lineWidth = nearPlane ? 1.3 : 0.9;
        for (const r of this.rain) {
            if (r.nearLayer !== nearPlane) continue;
            ctx.strokeStyle = this.theme === MapTheme.IndustrialWasteland
                ? `rgba(255,190,130,${r.alpha * 0.75})`
                : `rgba(140,225,255,${r.alpha})`;
            ctx.beginPath();
            ctx.moveTo(r.x, cy(r.y));
            ctx.lineTo(r.x - r.speedX * 0.04, cy(r.y + r.length));
            ctx.stroke();
        }
    }

    drawAmbientSparks(ctx) {
        for (const s of this.sparks) {
            const p = 0.4 + 0.6 * Math.sin(this.envTime * 4.5 + s.phase);
            ctx.fillStyle = this.theme === MapTheme.IndustrialWasteland
                ? `rgba(255,145,45,${0.55 * p})`
                : (s.magenta ? `rgba(255,50,175,${0.5 * p})` : `rgba(0,245,255,${0.5 * p})`);
            ctx.fillRect(s.x, cy(s.y), s.size, s.size);
        }
    }

    drawRooftopProps(ctx, plat, index, trimColor) {
        if (plat.width < 160) return;
        const y = plat.y;
        if (this.theme === MapTheme.IndustrialWasteland) {
            // Chimney / industrial pipe prop behind walkable edge
            const px = plat.x + 28 + ((index * 53) % Math.max(40, Math.floor(plat.width - 90)));
            ctx.fillStyle = '#2d1c15';
            ctx.fillRect(px, cy(y + 52), 16, 52);
            ctx.fillStyle = 'rgba(255,145,50,0.45)';
            ctx.fillRect(px + 2, cy(y + 46), 12, 4);
            const drift = Math.sin(this.envTime * 2.5 + index) * 6;
            ctx.fillStyle = 'rgba(220,170,130,0.16)';
            ctx.beginPath();
            ctx.arc(px + 8 + drift, cy(y + 66), 12, 0, Math.PI * 2);
            ctx.fill();
        } else if (this.theme === MapTheme.NexusSpire) {
            // Sleek corporate spire fin
            const px = plat.x + plat.width - 42;
            ctx.fillStyle = '#141d3c';
            ctx.fillRect(px, cy(y + 62), 10, 62);
            drawGlowLine(ctx, px + 5, y, px + 5, y + 62, trimColor, 1.5);
        } else {
            // Cyberpunk antenna / HVAC unit
            const px = plat.x + 26 + ((index * 67) % Math.max(40, Math.floor(plat.width - 80)));
            ctx.fillStyle = '#121b36';
            ctx.fillRect(px, cy(y + 22), 28, 22);
            ctx.strokeStyle = trimColor;
            ctx.lineWidth = 1.2;
            ctx.strokeRect(px, cy(y + 22), 28, 22);
            ctx.beginPath();
            ctx.moveTo(px + 22, cy(y + 22));
            ctx.lineTo(px + 22, cy(y + 56));
            ctx.stroke();
        }
    }
}
