// Exact 1:1 port of MapManager & all 3 extended playable maps from src/MapManager.cpp

import {
    MapId, MapTheme, HazardKind, CollectibleType, ObstacleType,
    PLAYER_CONST, LEVEL_CONST, TOTAL_PLAYABLE_MAPS
} from './constants.js';

function appendWallShaft(def, approachEndX, lowY, highY) {
    const liftHeight = Math.max(90.0, highY - lowY);
    def.wallJumpSurfaces.push({ x: approachEndX - 85.0, y: lowY + 56.0, w: 22.0, h: liftHeight + 76.0 });
    def.wallJumpSurfaces.push({ x: approachEndX + 25.0, y: lowY - 5.0,  w: 22.0, h: liftHeight + 5.0 });
    return approachEndX + 47.0;
}

function appendCollapsingBridge(def, startX, startY, count, plateWidth, gap, dyPerStep, collapseDelay = 0.62) {
    for (let i = 0; i < count; ++i) {
        def.collapsingPlatforms.push({
            x: startX + i * (plateWidth + gap),
            y: startY + i * dyPerStep,
            width: plateWidth, height: 16.0, collapseDelay, respawnDelay: 2.35
        });
    }
}

function appendCheckpoint(def, x, y) {
    def.checkpoints.push({ x, y, w: 32.0, h: 75.0, respawnX: x + 16.0, respawnY: y });
}

export function buildNeonDistrictMap() {
    const def = {
        id: MapId.NeonDistrict,
        theme: MapTheme.NeonDistrict,
        title: 'MAP 01: NEON DISTRICT',
        shortName: 'NEON DISTRICT',
        sectorSubtitle: 'SECTOR 07 // NEON HORIZON RUN',
        description: 'High-rise cyberpunk skyline with dual skyways, trams, wall-jump shafts, and extraction run.',
        difficultyLabel: 'STANDARD',
        estimatedTimeLabel: '3-4 MIN',
        minX: 0, maxX: 24500, fallLimitY: -90,
        startX: PLAYER_CONST.DEFAULT_SPAWN_X, startY: PLAYER_CONST.DEFAULT_SPAWN_Y,
        defaultLives: LEVEL_CONST.DEFAULT_LIVES,
        platforms: [
            { x:   40, y: 210, width: 320, height: 210 },
            { x:  420, y: 165, width: 330, height: 165 },
            { x:  815, y: 235, width: 370, height: 235 },
            { x: 1250, y: 195, width: 360, height: 195 },
            { x: 1675, y: 185, width: 315, height: 185 },
            { x: 2049, y: 310, width: 371, height: 310 },
            { x: 2485, y: 220, width: 335, height: 220 },
            { x: 2885, y: 245, width: 520, height: 245 }
        ],
        movingPlatforms: [],
        collapsingPlatforms: [],
        obstacles: [
            { x:  210, y: 238, w: 70, h: 34, type: ObstacleType.SlideBarrier },
            { x:  560, y: 165, w: 36, h: 26, type: ObstacleType.LowObstacle },
            { x:  960, y: 235, w: 30, h: 46, type: ObstacleType.StaticBarrier },
            { x: 1765, y: 213, w: 75, h: 34, type: ObstacleType.SlideBarrier },
            { x: 2640, y: 220, w: 32, h: 48, type: ObstacleType.StaticBarrier },
            { x: 3120, y: 245, w: 32, h: 44, type: ObstacleType.StaticBarrier }
        ],
        hazards: [
            { x: 1465, y: 195, w: 40, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 },
            { x: 2260, y: 310, w: 42, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 }
        ],
        wallJumpSurfaces: [
            { x: 1915, y: 240, w: 22, h: 200 },
            { x: 2025, y: 180, w: 24, h: 130 }
        ],
        checkpoints: [],
        collectibles: [
            { x: 975.0,  y: 322.0, radius: 20, type: CollectibleType.DataShard },
            { x: 1981.0, y: 355.0, radius: 22, type: CollectibleType.DataShard },
            { x: 2852.5, y: 324.0, radius: 22, type: CollectibleType.DataShard }
        ],
        finishPoint: { x: 24235, y: 300, w: 50, h: 96 },
        camera: { followVertical: true, followThresholdX: 380, followSpeedX: 12, followAnchorY: 255, followSpeedY: 8, minY: 0, maxY: 460 },
        drone: { enabled: true, followDistClose: 185, followDistDefault: 245, followDistFar: 295, hoverOffsetY: 50, minAltitudeY: 125, maxAltitudeY: 920, lockOnDuration: 1.25, lockOnFreezeWindow: 0.25, attackDuration: 0.32, recoveryDuration: 0.85, cooldownMin: 2.10, cooldownMax: 2.85, projectileSpeed: 520, maxChaseSpeedX: 275 }
    };

    appendCheckpoint(def, 1350, 195);
    appendCheckpoint(def, 2135, 310);

    // SECTOR 2
    def.platforms.push({ x: 3480, y: 270, width: 650, height: 270 });
    appendCheckpoint(def, 3540, 270);
    def.obstacles.push({ x: 3760, y: 298, w: 74, h: 34, type: ObstacleType.SlideBarrier });
    def.hazards.push({ x: 3970, y: 270, w: 42, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });

    def.platforms.push({ x: 4205, y: 245, width: 560, height: 245 });
    def.obstacles.push({ x: 4395, y: 245, w: 36, h: 26, type: ObstacleType.LowObstacle });
    def.hazards.push({ x: 4610, y: 245, w: 18, h: 90, kind: HazardKind.TimedLaser, cyclePeriod: 2.8, activeOffset: 0.4, warningDuration: 0.45, activeDuration: 0.95 });
    def.platforms.push({ x: 4840, y: 255, width: 540, height: 255 });
    def.obstacles.push({ x: 5020, y: 283, w: 76, h: 34, type: ObstacleType.SlideBarrier });
    def.obstacles.push({ x: 5225, y: 255, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    def.platforms.push({ x: 4305, y: 340, width: 155, height: 24 });
    def.platforms.push({ x: 4535, y: 385, width: 350, height: 24 });
    def.collectibles.push({ x: 4710, y: 442, radius: 22, type: CollectibleType.EnergyCore });
    def.platforms.push({ x: 4960, y: 355, width: 370, height: 24 });
    def.collectibles.push({ x: 5145, y: 415, radius: 22, type: CollectibleType.AccessKey });

    def.platforms.push({ x: 5455, y: 265, width: 460, height: 265 });
    def.obstacles.push({ x: 5640, y: 265, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.movingPlatforms.push({ startX: 5960, startY: 265, endX: 6220, endY: 315, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.collectibles.push({ x: 6370, y: 392, radius: 22, type: CollectibleType.DataShard });
    def.platforms.push({ x: 6395, y: 315, width: 750, height: 315 });
    def.obstacles.push({ x: 6620, y: 343, w: 78, h: 34, type: ObstacleType.SlideBarrier });
    def.obstacles.push({ x: 6880, y: 315, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    // SECTOR 3
    def.platforms.push({ x: 7220, y: 290, width: 760, height: 290 });
    appendCheckpoint(def, 7285, 290);
    def.hazards.push({ x: 7510, y: 290, w: 40, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });
    def.obstacles.push({ x: 7725, y: 318, w: 76, h: 34, type: ObstacleType.SlideBarrier });

    const neonPostShaft2 = appendWallShaft(def, 7980, 290, 490);
    def.platforms.push({ x: neonPostShaft2, y: 490, width: 580, height: 38 });
    def.collectibles.push({ x: 7985, y: 415, radius: 22, type: CollectibleType.EnergyCore });
    def.obstacles.push({ x: 8270, y: 490, w: 36, h: 28, type: ObstacleType.LowObstacle });

    def.platforms.push({ x: 8685, y: 405, width: 480, height: 405 });
    def.obstacles.push({ x: 8895, y: 405, w: 32, h: 46, type: ObstacleType.StaticBarrier });
    def.platforms.push({ x: 9245, y: 320, width: 520, height: 320 });
    def.obstacles.push({ x: 9430, y: 348, w: 78, h: 34, type: ObstacleType.SlideBarrier });
    def.hazards.push({ x: 9625, y: 320, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.6, activeOffset: 0.2, warningDuration: 0.42, activeDuration: 0.90 });

    def.movingPlatforms.push({ startX: 9810, startY: 320, endX: 10075, endY: 275, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.platforms.push({ x: 10245, y: 275, width: 640, height: 275 });
    appendCheckpoint(def, 10310, 275);
    def.hazards.push({ x: 10540, y: 275, w: 42, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });

    def.platforms.push({ x: 10960, y: 250, width: 850, height: 250 });
    def.obstacles.push({ x: 11185, y: 278, w: 76, h: 34, type: ObstacleType.SlideBarrier });
    def.obstacles.push({ x: 11475, y: 250, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.platforms.push({ x: 11020, y: 340, width: 185, height: 24 });
    def.platforms.push({ x: 11280, y: 395, width: 440, height: 24 });
    def.collectibles.push({ x: 11500, y: 455, radius: 22, type: CollectibleType.DataShard });
    def.platforms.push({ x: 11885, y: 280, width: 520, height: 280 });

    // SECTOR 4
    def.platforms.push({ x: 12480, y: 290, width: 620, height: 290 });
    appendCheckpoint(def, 12545, 290);
    def.obstacles.push({ x: 12770, y: 290, w: 32, h: 46, type: ObstacleType.StaticBarrier });
    def.hazards.push({ x: 12960, y: 290, w: 40, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });

    def.platforms.push({ x: 13175, y: 245, width: 680, height: 245 });
    def.obstacles.push({ x: 13370, y: 273, w: 78, h: 34, type: ObstacleType.SlideBarrier });
    def.obstacles.push({ x: 13615, y: 245, w: 36, h: 28, type: ObstacleType.LowObstacle });

    appendCollapsingBridge(def, 13920, 260, 3, 98, 56, 12, 0.65);
    def.collectibles.push({ x: 14175, y: 355, radius: 22, type: CollectibleType.AccessKey });

    def.platforms.push({ x: 14395, y: 285, width: 720, height: 285 });
    def.hazards.push({ x: 14635, y: 285, w: 18, h: 90, kind: HazardKind.TimedLaser, cyclePeriod: 2.7, activeOffset: 0.0, warningDuration: 0.44, activeDuration: 0.90 });
    def.obstacles.push({ x: 14850, y: 285, w: 32, h: 48, type: ObstacleType.StaticBarrier });

    def.movingPlatforms.push({ startX: 15165, startY: 285, endX: 15455, endY: 340, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.platforms.push({ x: 15625, y: 340, width: 640, height: 340 });
    appendCheckpoint(def, 15695, 340);
    def.obstacles.push({ x: 15910, y: 368, w: 76, h: 34, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 16340, y: 275, width: 620, height: 275 });
    def.collectibles.push({ x: 16655, y: 365, radius: 22, type: CollectibleType.EnergyCore });
    def.obstacles.push({ x: 16640, y: 275, w: 32, h: 46, type: ObstacleType.StaticBarrier });
    def.platforms.push({ x: 17035, y: 260, width: 540, height: 260 });
    def.hazards.push({ x: 17325, y: 260, w: 42, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });

    // SECTOR 5
    def.platforms.push({ x: 17650, y: 290, width: 660, height: 290 });
    def.obstacles.push({ x: 17875, y: 290, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.obstacles.push({ x: 18065, y: 318, w: 75, h: 34, type: ObstacleType.SlideBarrier });

    const neonPostShaft3 = appendWallShaft(def, 18310, 290, 485);
    def.platforms.push({ x: neonPostShaft3, y: 485, width: 660, height: 38 });
    appendCheckpoint(def, 18425, 485);
    def.hazards.push({ x: 18695, y: 485, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.5, activeOffset: 0.3, warningDuration: 0.42, activeDuration: 0.88 });

    def.platforms.push({ x: 19095, y: 390, width: 820, height: 390 });
    def.obstacles.push({ x: 19330, y: 418, w: 76, h: 34, type: ObstacleType.SlideBarrier });
    def.hazards.push({ x: 19640, y: 390, w: 42, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });
    def.platforms.push({ x: 19155, y: 480, width: 210, height: 24 });
    def.platforms.push({ x: 19440, y: 530, width: 370, height: 24 });
    def.collectibles.push({ x: 19625, y: 588, radius: 22, type: CollectibleType.DataShard });

    def.movingPlatforms.push({ startX: 19965, startY: 390, endX: 20245, endY: 305, width: 125, height: 18, cyclePeriod: 4.5, initialPhase: 0 });
    def.platforms.push({ x: 20415, y: 305, width: 740, height: 305 });
    appendCheckpoint(def, 20480, 305);
    def.obstacles.push({ x: 20755, y: 305, w: 32, h: 46, type: ObstacleType.StaticBarrier });
    def.obstacles.push({ x: 20960, y: 305, w: 36, h: 28, type: ObstacleType.LowObstacle });

    def.platforms.push({ x: 21230, y: 260, width: 650, height: 260 });
    def.obstacles.push({ x: 21435, y: 288, w: 76, h: 34, type: ObstacleType.SlideBarrier });
    def.hazards.push({ x: 21670, y: 260, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.6, activeOffset: 0.0, warningDuration: 0.42, activeDuration: 0.90 });

    appendCollapsingBridge(def, 21950, 275, 3, 98, 54, 10, 0.62);
    def.platforms.push({ x: 22425, y: 295, width: 680, height: 295 });
    def.obstacles.push({ x: 22660, y: 295, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.hazards.push({ x: 22890, y: 295, w: 40, h: 14, kind: HazardKind.StaticElectric, cyclePeriod: 0, activeOffset: 0, warningDuration: 0, activeDuration: 0 });

    def.platforms.push({ x: 23180, y: 265, width: 620, height: 265 });
    def.obstacles.push({ x: 23380, y: 293, w: 76, h: 34, type: ObstacleType.SlideBarrier });
    def.collectibles.push({ x: 23835, y: 365, radius: 22, type: CollectibleType.DataShard });
    def.platforms.push({ x: 23875, y: 300, width: 520, height: 300 });

    return def;
}

export function buildIndustrialWastelandMap() {
    const def = {
        id: MapId.IndustrialWasteland,
        theme: MapTheme.IndustrialWasteland,
        title: 'MAP 02: INDUSTRIAL WASTELAND',
        shortName: 'INDUSTRIAL WASTELAND',
        sectorSubtitle: 'SECTOR 12 // SMELTER MEGASTRUCTURE',
        description: 'Heavy crane lifts, collapsing slag catwalks, pressurized updraft vents, and upper girder routes.',
        difficultyLabel: 'ELEVATED',
        estimatedTimeLabel: '4-5 MIN',
        minX: 0, maxX: 24900, fallLimitY: -90,
        startX: 95, startY: 200,
        defaultLives: LEVEL_CONST.DEFAULT_LIVES,
        platforms: [
            { x:   40, y: 200, width: 380, height: 200 },
            { x:  820, y: 225, width: 310, height: 225 },
            { x: 1610, y: 215, width: 420, height: 215 },
            { x: 2245, y: 320, width: 370, height: 320 },
            { x: 3175, y: 250, width: 600, height: 250 }
        ],
        movingPlatforms: [
            { startX:  465, startY: 195, endX:  655, endY: 235, width: 115, height: 18, cyclePeriod: 4.6, initialPhase: 0.00 },
            { startX: 2075, startY: 205, endX: 2075, endY: 325, width: 115, height: 18, cyclePeriod: 4.2, initialPhase: 0.25 },
            { startX: 2665, startY: 290, endX: 2835, endY: 250, width: 115, height: 18, cyclePeriod: 4.4, initialPhase: 0.50 }
        ],
        collapsingPlatforms: [],
        obstacles: [
            { x:  325, y: 228, w: 68, h: 34, type: ObstacleType.SlideBarrier },
            { x:  965, y: 225, w: 36, h: 28, type: ObstacleType.LowObstacle },
            { x: 2385, y: 348, w: 82, h: 36, type: ObstacleType.SlideBarrier },
            { x: 2520, y: 320, w: 32, h: 46, type: ObstacleType.StaticBarrier }
        ],
        hazards: [
            { x:  240, y: 200, w: 44, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 3.0, activeOffset: 0.9, warningDuration: 0.45, activeDuration: 1.00 },
            { x: 1790, y: 215, w: 42, h: 58, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 0.0, warningDuration: 0.45, activeDuration: 0.95 },
            { x: 1915, y: 215, w: 42, h: 58, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 1.4, warningDuration: 0.45, activeDuration: 0.95 },
            { x: 3295, y: 250, w: 44, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 0.5, warningDuration: 0.45, activeDuration: 0.90 }
        ],
        wallJumpSurfaces: [],
        checkpoints: [],
        collectibles: [
            { x:  618, y: 305, radius: 22, type: CollectibleType.DataShard },
            { x: 1875, y: 318, radius: 22, type: CollectibleType.DataShard },
            { x: 3132, y: 325, radius: 22, type: CollectibleType.DataShard }
        ],
        finishPoint: { x: 24420, y: 290, w: 52, h: 96 },
        camera: { followVertical: true, followThresholdX: 380, followSpeedX: 12, followAnchorY: 255, followSpeedY: 8, minY: 0, maxY: 460 },
        drone: { enabled: true, followDistClose: 175, followDistDefault: 230, followDistFar: 280, hoverOffsetY: 50, minAltitudeY: 125, maxAltitudeY: 920, lockOnDuration: 1.15, lockOnFreezeWindow: 0.25, attackDuration: 0.32, recoveryDuration: 0.85, cooldownMin: 1.90, cooldownMax: 2.60, projectileSpeed: 545, maxChaseSpeedX: 285 }
    };

    appendCollapsingBridge(def, 1180, 230, 3, 95, 45, 0, 0.65);
    def.collapsingPlatforms[1].y = 242;
    def.collapsingPlatforms.push({ x: 2995, y: 250, width: 95, height: 16, collapseDelay: 0.58, respawnDelay: 2.40 });

    appendCheckpoint(def, 1650, 215);
    appendCheckpoint(def, 2275, 320);
    appendCheckpoint(def, 3465, 250);

    // SECTOR 2
    def.platforms.push({ x: 3850, y: 240, width: 820, height: 240 });
    def.hazards.push({ x: 4040, y: 240, w: 46, h: 145, kind: HazardKind.SteamBoost, cyclePeriod: 2.8, activeOffset: 0.0, warningDuration: 0.30, activeDuration: 1.90, boostVelocity: 800 });
    def.hazards.push({ x: 4325, y: 240, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.9, activeOffset: 0.3, warningDuration: 0.45, activeDuration: 0.92 });
    def.obstacles.push({ x: 4480, y: 268, w: 76, h: 34, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 4150, y: 385, width: 480, height: 22 });
    def.collectibles.push({ x: 4390, y: 445, radius: 22, type: CollectibleType.AccessKey });
    def.platforms.push({ x: 4705, y: 405, width: 380, height: 22 });
    def.collectibles.push({ x: 4895, y: 462, radius: 22, type: CollectibleType.DataShard });

    appendCollapsingBridge(def, 4735, 245, 2, 95, 55, 5, 0.65);
    def.platforms.push({ x: 5045, y: 250, width: 700, height: 250 });
    appendCheckpoint(def, 5190, 250);
    def.obstacles.push({ x: 5430, y: 250, w: 36, h: 28, type: ObstacleType.LowObstacle });

    def.movingPlatforms.push({ startX: 5790, startY: 250, endX: 6050, endY: 290, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.platforms.push({ x: 6225, y: 290, width: 740, height: 290 });
    def.hazards.push({ x: 6450, y: 290, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 0.8, warningDuration: 0.45, activeDuration: 0.90 });
    def.hazards.push({ x: 6620, y: 290, w: 46, h: 145, kind: HazardKind.SteamBoost, cyclePeriod: 2.8, activeOffset: 0.0, warningDuration: 0.30, activeDuration: 1.90, boostVelocity: 795 });
    def.platforms.push({ x: 6700, y: 430, width: 360, height: 22 });
    def.collectibles.push({ x: 6880, y: 488, radius: 22, type: CollectibleType.EnergyCore });
    def.platforms.push({ x: 7035, y: 290, width: 650, height: 290 });
    def.obstacles.push({ x: 7280, y: 290, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    // SECTOR 3
    def.platforms.push({ x: 7760, y: 280, width: 560, height: 280 });
    appendCheckpoint(def, 7830, 280);
    def.movingPlatforms.push({ startX: 8370, startY: 275, endX: 8620, endY: 315, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.platforms.push({ x: 8795, y: 315, width: 420, height: 315 });
    def.movingPlatforms.push({ startX: 9265, startY: 315, endX: 9515, endY: 265, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0.3 });
    def.platforms.push({ x: 9690, y: 265, width: 520, height: 265 });
    def.obstacles.push({ x: 9910, y: 293, w: 76, h: 34, type: ObstacleType.SlideBarrier });

    appendCollapsingBridge(def, 10280, 270, 4, 96, 52, 0, 0.65);
    def.collectibles.push({ x: 10545, y: 342, radius: 22, type: CollectibleType.EnergyCore });

    def.platforms.push({ x: 10890, y: 270, width: 760, height: 270 });
    def.hazards.push({ x: 11170, y: 270, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.7, activeOffset: 0.2, warningDuration: 0.44, activeDuration: 0.90 });
    def.obstacles.push({ x: 11385, y: 270, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.platforms.push({ x: 11725, y: 255, width: 680, height: 255 });
    appendCheckpoint(def, 11795, 255);
    def.obstacles.push({ x: 12095, y: 255, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    // SECTOR 4
    def.platforms.push({ x: 12480, y: 255, width: 540, height: 255 });
    def.obstacles.push({ x: 12695, y: 283, w: 76, h: 34, type: ObstacleType.SlideBarrier });

    const indPostShaft = appendWallShaft(def, 13020, 255, 465);
    def.platforms.push({ x: indPostShaft, y: 465, width: 720, height: 36 });
    def.collectibles.push({ x: 13420, y: 530, radius: 22, type: CollectibleType.DataShard });
    def.hazards.push({ x: 13395, y: 465, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 0.5, warningDuration: 0.44, activeDuration: 0.90 });

    def.platforms.push({ x: 13865, y: 370, width: 640, height: 370 });
    def.obstacles.push({ x: 14140, y: 370, w: 32, h: 46, type: ObstacleType.StaticBarrier });
    def.platforms.push({ x: 14585, y: 285, width: 720, height: 285 });
    def.hazards.push({ x: 14840, y: 285, w: 46, h: 145, kind: HazardKind.SteamBoost, cyclePeriod: 2.8, activeOffset: 0.0, warningDuration: 0.30, activeDuration: 1.90, boostVelocity: 795 });
    def.platforms.push({ x: 14925, y: 425, width: 360, height: 22 });
    def.collectibles.push({ x: 15105, y: 482, radius: 22, type: CollectibleType.AccessKey });

    def.movingPlatforms.push({ startX: 15355, startY: 285, endX: 15645, endY: 285, width: 125, height: 18, cyclePeriod: 4.5, initialPhase: 0 });
    def.platforms.push({ x: 15815, y: 285, width: 740, height: 285 });
    appendCheckpoint(def, 15885, 285);
    def.obstacles.push({ x: 16160, y: 313, w: 78, h: 34, type: ObstacleType.SlideBarrier });
    def.hazards.push({ x: 16380, y: 285, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.7, activeOffset: 0.8, warningDuration: 0.44, activeDuration: 0.88 });

    def.platforms.push({ x: 16630, y: 260, width: 780, height: 260 });
    def.obstacles.push({ x: 16915, y: 260, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.obstacles.push({ x: 17165, y: 260, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    // SECTOR 5
    def.platforms.push({ x: 17485, y: 250, width: 780, height: 250 });
    def.hazards.push({ x: 17755, y: 250, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 0.0, warningDuration: 0.44, activeDuration: 0.90 });
    def.hazards.push({ x: 17930, y: 250, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.8, activeOffset: 1.4, warningDuration: 0.44, activeDuration: 0.90 });
    def.movingPlatforms.push({ startX: 18315, startY: 240, endX: 18315, endY: 365, width: 120, height: 18, cyclePeriod: 4.2, initialPhase: 0 });

    def.platforms.push({ x: 18490, y: 365, width: 700, height: 365 });
    appendCheckpoint(def, 18560, 365);
    def.obstacles.push({ x: 18825, y: 393, w: 78, h: 34, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 19265, y: 300, width: 680, height: 300 });
    def.hazards.push({ x: 19515, y: 300, w: 46, h: 145, kind: HazardKind.SteamBoost, cyclePeriod: 2.8, activeOffset: 0.0, warningDuration: 0.30, activeDuration: 1.90, boostVelocity: 795 });
    def.platforms.push({ x: 19595, y: 440, width: 340, height: 22 });
    def.collectibles.push({ x: 19765, y: 498, radius: 22, type: CollectibleType.EnergyCore });

    def.movingPlatforms.push({ startX: 19995, startY: 300, endX: 20275, endY: 265, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.platforms.push({ x: 20445, y: 265, width: 740, height: 265 });
    def.obstacles.push({ x: 20740, y: 265, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.hazards.push({ x: 20960, y: 265, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.6, activeOffset: 0.4, warningDuration: 0.44, activeDuration: 0.88 });

    appendCollapsingBridge(def, 21255, 270, 3, 96, 52, 0, 0.62);
    def.platforms.push({ x: 21720, y: 270, width: 720, height: 270 });
    appendCheckpoint(def, 21790, 270);
    def.obstacles.push({ x: 22050, y: 298, w: 78, h: 34, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 22515, y: 255, width: 680, height: 255 });
    def.obstacles.push({ x: 22815, y: 255, w: 32, h: 46, type: ObstacleType.StaticBarrier });
    def.movingPlatforms.push({ startX: 23245, startY: 255, endX: 23515, endY: 290, width: 125, height: 18, cyclePeriod: 4.5, initialPhase: 0 });
    def.collectibles.push({ x: 23650, y: 362, radius: 22, type: CollectibleType.DataShard });
    def.platforms.push({ x: 23685, y: 290, width: 920, height: 290 });
    def.hazards.push({ x: 23940, y: 290, w: 42, h: 56, kind: HazardKind.SteamVent, cyclePeriod: 2.6, activeOffset: 0.6, warningDuration: 0.42, activeDuration: 0.85 });
    def.obstacles.push({ x: 24155, y: 290, w: 36, h: 28, type: ObstacleType.LowObstacle });

    return def;
}

export function buildNexusSpireMap() {
    const def = {
        id: MapId.NexusSpire,
        theme: MapTheme.NexusSpire,
        title: 'MAP 03: NEXUS CORPORATE SPIRE',
        shortName: 'NEXUS CORPORATE SPIRE',
        sectorSubtitle: 'SECTOR 00 // ORBITAL ASCENT',
        description: 'Vertical elevator shafts, orbital gondolas, laser security gates, and Data-Core extraction.',
        difficultyLabel: 'HIGH THREAT',
        estimatedTimeLabel: '4-5 MIN',
        minX: 0, maxX: 23600, fallLimitY: -90,
        startX: 95, startY: 180,
        defaultLives: LEVEL_CONST.DEFAULT_LIVES,
        platforms: [
            { x:   40, y: 180, width: 695, height: 180 },
            { x:  782, y: 440, width: 578, height:  32 },
            { x: 1765, y: 510, width: 445, height:  32 },
            { x: 2257, y: 760, width: 423, height:  36 },
            { x: 3025, y: 760, width: 650, height:  36 }
        ],
        movingPlatforms: [
            { startX: 1405, startY: 435, endX: 1595, endY: 515, width: 120, height: 18, cyclePeriod: 4.5, initialPhase: 0 }
        ],
        collapsingPlatforms: [
            { x: 2725, y: 760, width: 96, height: 16, collapseDelay: 0.58, respawnDelay: 2.30 },
            { x: 2875, y: 760, width: 96, height: 16, collapseDelay: 0.58, respawnDelay: 2.30 }
        ],
        obstacles: [
            { x:  430, y: 180, w: 34, h: 28, type: ObstacleType.LowObstacle },
            { x: 1145, y: 468, w: 76, h: 32, type: ObstacleType.SlideBarrier },
            { x: 3410, y: 760, w: 36, h: 28, type: ObstacleType.LowObstacle }
        ],
        hazards: [
            { x:  290, y: 180, w: 18, h: 92, kind: HazardKind.TimedLaser, cyclePeriod: 2.8, activeOffset: 0.4, warningDuration: 0.45, activeDuration: 1.00 },
            { x: 1010, y: 440, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.6, activeOffset: 0.0, warningDuration: 0.45, activeDuration: 0.95 },
            { x: 1945, y: 510, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.6, activeOffset: 0.0, warningDuration: 0.42, activeDuration: 0.95 },
            { x: 2045, y: 510, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.6, activeOffset: 1.3, warningDuration: 0.42, activeDuration: 0.95 },
            { x: 3160, y: 760, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.4, activeOffset: 0.0, warningDuration: 0.40, activeDuration: 0.85 }
        ],
        wallJumpSurfaces: [
            { x:  650, y: 236, w: 22, h: 230 },
            { x:  760, y: 175, w: 22, h: 265 },
            { x: 2125, y: 566, w: 22, h: 225 },
            { x: 2235, y: 505, w: 22, h: 255 }
        ],
        checkpoints: [],
        collectibles: [
            { x:  716, y: 372, radius: 22, type: CollectibleType.DataShard },
            { x: 2191, y: 702, radius: 22, type: CollectibleType.DataShard },
            { x: 2850, y: 830, radius: 22, type: CollectibleType.DataShard }
        ],
        finishPoint: { x: 23245, y: 1440, w: 52, h: 96 },
        camera: { followVertical: true, followThresholdX: 380, followSpeedX: 12, followAnchorY: 230, followSpeedY: 9, minY: 0, maxY: 1280 },
        drone: { enabled: true, followDistClose: 165, followDistDefault: 215, followDistFar: 265, hoverOffsetY: 50, minAltitudeY: 125, maxAltitudeY: 1850, lockOnDuration: 1.00, lockOnFreezeWindow: 0.22, attackDuration: 0.32, recoveryDuration: 0.85, cooldownMin: 1.65, cooldownMax: 2.30, projectileSpeed: 590, maxChaseSpeedX: 320 }
    };

    appendCheckpoint(def,  835, 440);
    appendCheckpoint(def, 1810, 510);
    appendCheckpoint(def, 2300, 760);

    // TIER 3
    def.platforms.push({ x: 3750, y: 760, width: 840, height: 36 });
    def.hazards.push({ x: 4015, y: 760, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.5, activeOffset: 0.0, warningDuration: 0.42, activeDuration: 0.88 });
    def.obstacles.push({ x: 4255, y: 788, w: 76, h: 32, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 3830, y: 855, width: 210, height: 22 });
    def.platforms.push({ x: 4110, y: 900, width: 390, height: 22 });
    def.collectibles.push({ x: 4305, y: 958, radius: 22, type: CollectibleType.AccessKey });

    def.movingPlatforms.push({ startX: 4640, startY: 760, endX: 4900, endY: 845, width: 125, height: 18, cyclePeriod: 4.6, initialPhase: 0 });
    def.platforms.push({ x: 5075, y: 845, width: 720, height: 34 });
    appendCheckpoint(def, 5145, 845);
    def.hazards.push({ x: 5420, y: 845, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.5, activeOffset: 0.4, warningDuration: 0.40, activeDuration: 0.88 });
    def.obstacles.push({ x: 5595, y: 845, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    const spirePostGamma = appendWallShaft(def, 5795, 845, 1040);
    def.platforms.push({ x: spirePostGamma, y: 1040, width: 720, height: 34 });
    def.collectibles.push({ x: 5798, y: 965, radius: 22, type: CollectibleType.EnergyCore });
    def.obstacles.push({ x: 6170, y: 1068, w: 78, h: 32, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 6635, y: 1020, width: 760, height: 34 });
    def.hazards.push({ x: 6920, y: 1020, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.4, activeOffset: 0.0, warningDuration: 0.40, activeDuration: 0.85 });
    def.hazards.push({ x: 7110, y: 1020, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.4, activeOffset: 1.2, warningDuration: 0.40, activeDuration: 0.85 });

    // TIER 4
    appendCollapsingBridge(def, 7465, 1025, 3, 98, 52, 0, 0.62);
    def.collectibles.push({ x: 7660, y: 1102, radius: 22, type: CollectibleType.DataShard });
    def.platforms.push({ x: 7935, y: 1025, width: 700, height: 34 });
    appendCheckpoint(def, 8005, 1025);
    def.obstacles.push({ x: 8315, y: 1025, w: 36, h: 28, type: ObstacleType.LowObstacle });

    def.movingPlatforms.push({ startX: 8685, startY: 1025, endX: 8985, endY: 1095, width: 125, height: 18, cyclePeriod: 4.5, initialPhase: 0 });
    def.platforms.push({ x: 9160, y: 1095, width: 760, height: 34 });
    def.hazards.push({ x: 9475, y: 1095, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.4, activeOffset: 0.5, warningDuration: 0.40, activeDuration: 0.86 });
    def.obstacles.push({ x: 9670, y: 1095, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    def.platforms.push({ x: 9995, y: 1080, width: 860, height: 34 });
    def.obstacles.push({ x: 10310, y: 1108, w: 76, h: 32, type: ObstacleType.SlideBarrier });
    def.hazards.push({ x: 10610, y: 1080, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.5, activeOffset: 0.2, warningDuration: 0.40, activeDuration: 0.85 });
    def.platforms.push({ x: 10075, y: 1170, width: 220, height: 22 });
    def.platforms.push({ x: 10370, y: 1215, width: 390, height: 22 });
    def.collectibles.push({ x: 10565, y: 1272, radius: 22, type: CollectibleType.AccessKey });

    const spirePostDelta = appendWallShaft(def, 10855, 1080, 1260);
    def.platforms.push({ x: spirePostDelta, y: 1260, width: 740, height: 34 });
    appendCheckpoint(def, 10970, 1260);
    def.collectibles.push({ x: 11340, y: 1340, radius: 22, type: CollectibleType.EnergyCore });
    def.obstacles.push({ x: 11325, y: 1260, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    def.platforms.push({ x: 11715, y: 1215, width: 760, height: 34 });
    def.hazards.push({ x: 12055, y: 1215, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.3, activeOffset: 0.0, warningDuration: 0.40, activeDuration: 0.84 });

    // TIER 5
    def.movingPlatforms.push({ startX: 12545, startY: 1215, endX: 12835, endY: 1265, width: 125, height: 18, cyclePeriod: 4.5, initialPhase: 0 });
    def.platforms.push({ x: 13010, y: 1265, width: 720, height: 34 });
    def.obstacles.push({ x: 13310, y: 1293, w: 78, h: 32, type: ObstacleType.SlideBarrier });

    appendCollapsingBridge(def, 13800, 1265, 3, 98, 52, 12, 0.62);
    def.collectibles.push({ x: 14050, y: 1362, radius: 22, type: CollectibleType.DataShard });

    def.platforms.push({ x: 14270, y: 1290, width: 760, height: 34 });
    appendCheckpoint(def, 14340, 1290);
    def.hazards.push({ x: 14635, y: 1290, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.4, activeOffset: 0.4, warningDuration: 0.40, activeDuration: 0.85 });

    def.platforms.push({ x: 15105, y: 1245, width: 820, height: 34 });
    def.obstacles.push({ x: 15435, y: 1245, w: 36, h: 28, type: ObstacleType.LowObstacle });
    def.hazards.push({ x: 15685, y: 1245, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.4, activeOffset: 1.1, warningDuration: 0.40, activeDuration: 0.85 });

    def.platforms.push({ x: 15175, y: 1340, width: 210, height: 22 });
    def.platforms.push({ x: 15460, y: 1385, width: 410, height: 22 });
    def.collectibles.push({ x: 15665, y: 1442, radius: 22, type: CollectibleType.AccessKey });

    def.movingPlatforms.push({ startX: 15975, startY: 1245, endX: 16265, endY: 1280, width: 125, height: 18, cyclePeriod: 4.4, initialPhase: 0 });
    def.platforms.push({ x: 16440, y: 1280, width: 700, height: 34 });
    def.obstacles.push({ x: 16770, y: 1280, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    const spirePostEps = appendWallShaft(def, 17140, 1280, 1420);
    def.platforms.push({ x: spirePostEps, y: 1420, width: 760, height: 36 });
    appendCheckpoint(def, 17255, 1420);
    def.collectibles.push({ x: 17620, y: 1495, radius: 22, type: CollectibleType.EnergyCore });
    def.obstacles.push({ x: 17600, y: 1420, w: 36, h: 28, type: ObstacleType.LowObstacle });

    def.platforms.push({ x: 18020, y: 1390, width: 840, height: 34 });
    def.hazards.push({ x: 18290, y: 1390, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.3, activeOffset: 0.0, warningDuration: 0.38, activeDuration: 0.82 });
    def.hazards.push({ x: 18480, y: 1390, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.3, activeOffset: 1.15, warningDuration: 0.38, activeDuration: 0.82 });
    def.obstacles.push({ x: 18655, y: 1418, w: 76, h: 32, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 18935, y: 1390, width: 720, height: 34 });
    def.movingPlatforms.push({ startX: 19705, startY: 1390, endX: 19985, endY: 1440, width: 125, height: 18, cyclePeriod: 4.4, initialPhase: 0 });

    def.platforms.push({ x: 20160, y: 1440, width: 780, height: 36 });
    appendCheckpoint(def, 20230, 1440);
    def.obstacles.push({ x: 20555, y: 1440, w: 32, h: 46, type: ObstacleType.StaticBarrier });

    appendCollapsingBridge(def, 21010, 1440, 3, 98, 52, 0, 0.62);
    def.platforms.push({ x: 21480, y: 1440, width: 760, height: 36 });
    def.hazards.push({ x: 21780, y: 1440, w: 18, h: 88, kind: HazardKind.TimedLaser, cyclePeriod: 2.2, activeOffset: 0.0, warningDuration: 0.38, activeDuration: 0.82 });
    def.obstacles.push({ x: 21985, y: 1468, w: 76, h: 32, type: ObstacleType.SlideBarrier });

    def.platforms.push({ x: 22315, y: 1440, width: 540, height: 36 });
    def.collectibles.push({ x: 22890, y: 1518, radius: 22, type: CollectibleType.DataShard });
    def.platforms.push({ x: 22930, y: 1440, width: 520, height: 38 });

    return def;
}

export class MapManager {
    constructor() {
        this.definitions = [
            buildNeonDistrictMap(),
            buildIndustrialWastelandMap(),
            buildNexusSpireMap()
        ];
        this.selectedIndex = 0;
        this.activeIndex = 0;
        this.progress = this.definitions.map(() => ({
            unlocked: true, completed: false, bestTime: -1, bestFragments: 0, bestScore: 0
        }));
        this.loadProgress();
    }

    getMapCount() { return TOTAL_PLAYABLE_MAPS; }
    isValidIndex(i) { return i >= 0 && i < TOTAL_PLAYABLE_MAPS; }
    isUnlocked(i) { return this.isValidIndex(i); }
    isCompleted(i) { return this.isValidIndex(i) && this.progress[i].completed; }
    getMapDefinition(i) { return this.definitions[this.isValidIndex(i) ? i : 0]; }
    getActiveMapDefinition() { return this.getMapDefinition(this.activeIndex); }
    getProgress(i) { return this.progress[this.isValidIndex(i) ? i : 0]; }
    hasNextUnlockedMap() { return this.isValidIndex(this.activeIndex + 1); }

    selectMap(index) {
        if (!this.isValidIndex(index)) return false;
        this.selectedIndex = index;
        return true;
    }

    cycleSelection(delta) {
        this.selectedIndex = (this.selectedIndex + delta + TOTAL_PLAYABLE_MAPS) % TOTAL_PLAYABLE_MAPS;
    }

    loadProgress() {
        try {
            if (typeof localStorage === 'undefined') return;
            const raw = localStorage.getItem('rooftop_campaign_progress');
            if (!raw) return;
            const parsed = JSON.parse(raw);
            if (!Array.isArray(parsed)) return;
            for (let i = 0; i < TOTAL_PLAYABLE_MAPS && i < parsed.length; ++i) {
                this.progress[i].unlocked = true;
                this.progress[i].completed = Boolean(parsed[i].completed);
                if (Number.isFinite(parsed[i].bestTime) && parsed[i].bestTime > 0.05) {
                    this.progress[i].bestTime = parsed[i].bestTime;
                }
                this.progress[i].bestFragments = Math.max(0, Math.min(16, parsed[i].bestFragments | 0));
                this.progress[i].bestScore = Math.max(0, parsed[i].bestScore | 0);
            }
        } catch (_) {}
    }

    saveProgress() {
        try {
            if (typeof localStorage !== 'undefined') {
                localStorage.setItem('rooftop_campaign_progress', JSON.stringify(this.progress));
            }
        } catch (_) {}
    }

    loadMission(index, level, player, camera, drone, fragments) {
        if (!this.isValidIndex(index)) return false;
        const def = this.definitions[index];
        this.activeIndex = index;
        this.selectedIndex = index;
        level.loadFromDefinition(def);
        level.respawnPlayer(player);
        camera.configure(def.camera);
        camera.snapTo(player.x, player.y, level.minX, level.maxX);
        drone.configure(def.drone);
        drone.resetBehindPlayer(player);
        fragments.configure(def.collectibles);
        return true;
    }

    reloadCurrentMission(level, player, camera, drone, fragments) {
        return this.loadMission(this.activeIndex, level, player, camera, drone, fragments);
    }

    loadNextMission(level, player, camera, drone, fragments) {
        const next = this.activeIndex + 1;
        if (!this.isValidIndex(next)) return false;
        return this.loadMission(next, level, player, camera, drone, fragments);
    }

    recordMissionCompletion(index, clearTime, collectedFragments, collectedScore) {
        if (!this.isValidIndex(index)) return false;
        const p = this.progress[index];
        p.unlocked = true;
        p.completed = true;
        if (Number.isFinite(clearTime) && clearTime > 0.05 && (p.bestTime <= 0 || clearTime < p.bestTime)) {
            p.bestTime = clearTime;
        }
        const cap = this.definitions[index].collectibles.length;
        p.bestFragments = Math.max(p.bestFragments, Math.min(cap, collectedFragments));
        p.bestScore = Math.max(p.bestScore, collectedScore);
        this.saveProgress();
        return this.isValidIndex(index + 1);
    }
}
