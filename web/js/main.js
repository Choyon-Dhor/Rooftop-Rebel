// Main Web Entry Point — 1:1 game loop, input, audio & HUD orchestration

import {
    VIRTUAL_WIDTH, VIRTUAL_HEIGHT, MapId, GameState, FailureReason,
    HazardKind, CollapsingState, CollectibleType, DroneState, PHYSICS_CONST, clamp
} from './constants.js';
import { Player, Level, Camera, SecurityDrone, DataFragmentManager } from './entities.js';
import { updatePhysics, intersectsAABB } from './physics.js';
import { MapManager } from './maps.js';
import { WebAudioEngine, MusicTrack, SoundEffect } from './audio.js';
import { CityRenderer } from './cityRenderer.js';
import { EntityRenderer } from './entityRenderer.js';
import { drawHUDAndOverlays, hitTestMapSelect, hitTestMainMenu } from './uiRenderer.js';

const canvas = document.getElementById('gameCanvas');
const ctx = canvas.getContext('2d');
const audioHint = document.getElementById('audioHint');

const mapManager = new MapManager();
const level      = new Level();
const player     = new Player();
const camera     = new Camera(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
const drone      = new SecurityDrone();
const fragments  = new DataFragmentManager();
const audio      = new WebAudioEngine();
const city       = new CityRenderer();
const renderer   = new EntityRenderer();

let gameState = GameState.MainMenu;
let globalTime = 0;

const keys = {
    a: false, d: false, s: false, w: false,
    left: false, right: false, down: false, up: false, space: false
};
const input = {
    moveLeft: false, moveRight: false, slideHeld: false,
    jumpHeld: false, jumpPressed: false, wallJumpPressed: false
};

function syncContinuousInput() {
    input.moveLeft  = keys.a || keys.left;
    input.moveRight = keys.d || keys.right;
    input.slideHeld = keys.s || keys.down;
}

function resetAllInput() {
    for (const k of Object.keys(keys)) keys[k] = false;
    input.moveLeft = input.moveRight = input.slideHeld = input.jumpHeld = input.jumpPressed = input.wallJumpPressed = false;
}

function unlockAudio() {
    if (!audio.initialized) {
        audio.unlockAndInit();
        if (audioHint) audioHint.style.display = 'none';
        syncMusic(false);
    } else if (audio.ctx && audio.ctx.state === 'suspended') {
        audio.ctx.resume().catch(() => {});
    }
}

function musicForActiveMap() {
    if (level.mapId === MapId.IndustrialWasteland) return MusicTrack.IndustrialWasteland;
    if (level.mapId === MapId.NexusSpire)          return MusicTrack.NexusSpire;
    return MusicTrack.NeonDistrict;
}

function syncMusic(forceRestart = false) {
    if (gameState === GameState.MainMenu || gameState === GameState.MapSelect) {
        audio.setPaused(false);
        audio.setDroneAmbience(0, false);
        audio.playMusic(MusicTrack.MainMenu, forceRestart);
    } else if (gameState === GameState.Playing) {
        audio.setPaused(false);
        audio.playMusic(musicForActiveMap(), forceRestart);
    } else if (gameState === GameState.Paused) {
        audio.setPaused(true);
        audio.setDroneAmbience(0, false);
    } else if (gameState === GameState.Victory) {
        audio.setPaused(false);
        audio.setDroneAmbience(0, false);
        audio.playMusic(MusicTrack.Victory, forceRestart);
    } else if (gameState === GameState.GameOver) {
        audio.setPaused(false);
        audio.setDroneAmbience(0, false);
        audio.playMusic(MusicTrack.GameOver, forceRestart);
    }
}

function enterMapSelect() {
    level.stopTimer();
    resetAllInput();
    mapManager.selectMap(mapManager.activeIndex);
    gameState = GameState.MapSelect;
    audio.playSfx(SoundEffect.UiConfirm, 0.85);
    syncMusic(false);
}

function startOrRestartRun() {
    mapManager.reloadCurrentMission(level, player, camera, drone, fragments);
    level.startTimer();
    renderer.clearEffects();
    input.jumpPressed = input.wallJumpPressed = false;
    gameState = GameState.Playing;
    audio.playSfx(SoundEffect.MissionStart, 0.90);
    syncMusic(false);
}

function launchSelectedMap() {
    if (!mapManager.loadMission(mapManager.selectedIndex, level, player, camera, drone, fragments)) return;
    level.startTimer();
    renderer.clearEffects();
    input.jumpPressed = input.wallJumpPressed = false;
    gameState = GameState.Playing;
    audio.playSfx(SoundEffect.MissionStart, 0.95);
    syncMusic(false);
}

function advanceToNextMission() {
    if (!mapManager.loadNextMission(level, player, camera, drone, fragments)) return;
    level.startTimer();
    renderer.clearEffects();
    input.jumpPressed = input.wallJumpPressed = false;
    gameState = GameState.Playing;
    audio.playSfx(SoundEffect.MissionStart, 0.95);
    syncMusic(false);
}

function pauseRun() {
    if (gameState === GameState.Playing) {
        level.pauseTimer();
        gameState = GameState.Paused;
        audio.playSfx(SoundEffect.UiNavigate, 0.75);
        syncMusic(false);
    }
}

function resumeRun() {
    if (gameState === GameState.Paused) {
        level.resumeTimer();
        gameState = GameState.Playing;
        audio.playSfx(SoundEffect.UiConfirm, 0.75);
        syncMusic(false);
    }
}

function continueFromCheckpoint() {
    level.lives = mapManager.getActiveMapDefinition().defaultLives;
    level.respawnPlayer(player);
    drone.resetBehindPlayer(player);
    fragments.clearTransientEffects();
    level.resumeTimer();
    camera.snapTo(player.x, player.y, level.minX, level.maxX);
    renderer.clearEffects();
    input.jumpPressed = input.wallJumpPressed = false;
    gameState = GameState.Playing;
    audio.playSfx(SoundEffect.PlayerRespawn, 0.90);
    syncMusic(false);
}

// Keyboard input
window.addEventListener('keydown', (e) => {
    unlockAudio();
    const key = e.key;
    if (['ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown', ' '].includes(key)) e.preventDefault();
    if (e.repeat) return;

    // Global audio controls
    if (key === 'v' || key === 'V') { audio.toggleMute(); return; }
    if (key === '-' || key === '_') { audio.setMusicVolume(audio.musicVolume - 0.10); return; }
    if (key === '=' || key === '+') { audio.setMusicVolume(audio.musicVolume + 0.10); return; }
    if (key === '[') { audio.setSfxVolume(audio.sfxVolume - 0.10); audio.playSfx(SoundEffect.UiNavigate, 0.7); return; }
    if (key === ']') { audio.setSfxVolume(audio.sfxVolume + 0.10); audio.playSfx(SoundEffect.UiNavigate, 0.7); return; }
    if (key === '9') { audio.setMasterVolume(audio.masterVolume - 0.10); return; }
    if (key === '0') { audio.setMasterVolume(audio.masterVolume + 0.10); return; }

    // Continuous movement tracking
    if (key === 'a' || key === 'A') { keys.a = true; syncContinuousInput(); }
    if (key === 'd' || key === 'D') { keys.d = true; syncContinuousInput(); }
    if (key === 's' || key === 'S') { keys.s = true; syncContinuousInput(); }
    if (key === 'w' || key === 'W') { if (!keys.w && gameState === GameState.Playing) input.wallJumpPressed = true; keys.w = true; }
    if (key === 'ArrowLeft')  { if (gameState === GameState.MapSelect) { mapManager.cycleSelection(-1); audio.playSfx(SoundEffect.UiNavigate, 0.85); } keys.left = true; syncContinuousInput(); }
    if (key === 'ArrowRight') { if (gameState === GameState.MapSelect) { mapManager.cycleSelection(1); audio.playSfx(SoundEffect.UiNavigate, 0.85); } keys.right = true; syncContinuousInput(); }
    if (key === 'ArrowDown')  { keys.down = true; syncContinuousInput(); }
    if (key === 'ArrowUp')    { if (!keys.up && gameState === GameState.Playing) input.wallJumpPressed = true; keys.up = true; }

    if (gameState === GameState.MainMenu) {
        if (key === 'Enter' || key === 'm' || key === 'M') enterMapSelect();
        else if (key === ' ' || key === 'r' || key === 'R') launchSelectedMap();
    } else if (gameState === GameState.MapSelect) {
        if (key >= '1' && key <= '3') {
            const idx = Number(key) - 1;
            if (idx !== mapManager.selectedIndex) { mapManager.selectMap(idx); audio.playSfx(SoundEffect.UiNavigate, 0.85); }
        } else if (key === 'a' || key === 'A') { mapManager.cycleSelection(-1); audio.playSfx(SoundEffect.UiNavigate, 0.85); }
        else if (key === 'd' || key === 'D') { mapManager.cycleSelection(1); audio.playSfx(SoundEffect.UiNavigate, 0.85); }
        else if (key === 'Enter' || key === ' ') launchSelectedMap();
        else if (key === 'm' || key === 'M' || key === 'b' || key === 'B') { resetAllInput(); gameState = GameState.MainMenu; audio.playSfx(SoundEffect.UiNavigate, 0.8); syncMusic(false); }
    } else if (gameState === GameState.Playing) {
        if (key === ' ') { if (!keys.space) input.jumpPressed = true; keys.space = true; input.jumpHeld = true; }
        else if (key === 'p' || key === 'P') pauseRun();
        else if (key === 'r' || key === 'R') startOrRestartRun();
        else if (key === 'm' || key === 'M') enterMapSelect();
    } else if (gameState === GameState.Paused) {
        if (key === 'p' || key === 'P') resumeRun();
        else if (key === 'r' || key === 'R') startOrRestartRun();
        else if (key === 'm' || key === 'M') enterMapSelect();
    } else if (gameState === GameState.Victory) {
        if (key === 'n' || key === 'N') advanceToNextMission();
        else if (key === 'm' || key === 'M') enterMapSelect();
        else if (key === 'r' || key === 'R' || key === 'Enter' || key === ' ') startOrRestartRun();
    } else if (gameState === GameState.GameOver) {
        if (key === 'r' || key === 'R') startOrRestartRun();
        else if (key === 'm' || key === 'M') enterMapSelect();
        else if (key === 'Enter' || key === ' ') continueFromCheckpoint();
    }
});

window.addEventListener('keyup', (e) => {
    const key = e.key;
    if (key === 'a' || key === 'A') { keys.a = false; syncContinuousInput(); }
    if (key === 'd' || key === 'D') { keys.d = false; syncContinuousInput(); }
    if (key === 's' || key === 'S') { keys.s = false; syncContinuousInput(); }
    if (key === 'w' || key === 'W') { keys.w = false; }
    if (key === ' ') { keys.space = false; input.jumpHeld = false; }
    if (key === 'ArrowLeft')  { keys.left = false; syncContinuousInput(); }
    if (key === 'ArrowRight') { keys.right = false; syncContinuousInput(); }
    if (key === 'ArrowDown')  { keys.down = false; syncContinuousInput(); }
    if (key === 'ArrowUp')    { keys.up = false; }
});

// Canvas mouse click support for MainMenu & MapSelect
canvas.addEventListener('mousedown', (e) => {
    unlockAudio();
    const rect = canvas.getBoundingClientRect();
    const vx = ((e.clientX - rect.left) / rect.width) * VIRTUAL_WIDTH;
    const vy = VIRTUAL_HEIGHT - ((e.clientY - rect.top) / rect.height) * VIRTUAL_HEIGHT;

    if (gameState === GameState.MainMenu) {
        const hit = hitTestMainMenu(vx, vy);
        if (hit) {
            if (hit.select) enterMapSelect();
            else if (hit.launch) launchSelectedMap();
        }
    } else if (gameState === GameState.MapSelect) {
        const hit = hitTestMapSelect(vx, vy);
        if (hit) {
            if (hit.cardIndex >= 0) {
                if (hit.cardIndex === mapManager.selectedIndex) launchSelectedMap();
                else { mapManager.selectMap(hit.cardIndex); audio.playSfx(SoundEffect.UiNavigate, 0.85); }
            } else if (hit.deploy) launchSelectedMap();
            else if (hit.back) { resetAllInput(); gameState = GameState.MainMenu; audio.playSfx(SoundEffect.UiNavigate, 0.8); syncMusic(false); }
        }
    }
});

// Optional mobile touch buttons
function bindTouchBtn(id, onDown, onUp) {
    const el = document.getElementById(id);
    if (!el) return;
    el.addEventListener('pointerdown', (e) => { e.preventDefault(); unlockAudio(); onDown(); });
    el.addEventListener('pointerup', (e) => { e.preventDefault(); onUp(); });
    el.addEventListener('pointerleave', () => onUp());
}
bindTouchBtn('btnLeft',  () => { keys.left = true; syncContinuousInput(); }, () => { keys.left = false; syncContinuousInput(); });
bindTouchBtn('btnRight', () => { keys.right = true; syncContinuousInput(); }, () => { keys.right = false; syncContinuousInput(); });
bindTouchBtn('btnSlide', () => { keys.down = true; syncContinuousInput(); }, () => { keys.down = false; syncContinuousInput(); });
bindTouchBtn('btnJump',  () => { input.jumpPressed = true; input.jumpHeld = true; }, () => { input.jumpHeld = false; });
bindTouchBtn('btnWall',  () => { input.wallJumpPressed = true; }, () => {});
bindTouchBtn('btnMaps',  () => { enterMapSelect(); }, () => {});

// Initialize Map 01 on MainMenu
mapManager.loadMission(0, level, player, camera, drone, fragments);
gameState = GameState.MainMenu;

let lastTime = performance.now();

function frame(now) {
    const dt = Math.min(0.05, Math.max(0, (now - lastTime) / 1000.0));
    lastTime = now;
    globalTime += dt;

    city.theme = level.theme;
    city.update(dt, gameState);

    if (gameState === GameState.Playing) {
        const wasGrounded = player.grounded;
        const wasSliding = player.sliding;
        const prevWallLock = player.wallJumpLockTimer;
        const prevLives = level.lives;
        const prevCps = level.getActivatedCheckpointCount();
        const wasCompleted = level.completed;
        const prevDroneState = drone.state;
        const prevProjActive = drone.projectile.active;
        const prevCollapsing = level.collapsingPlatforms.map(c => c.state);
        const prevHazards = level.hazards.map(h => h.isHazardousNow());

        updatePhysics(player, input, level, dt);
        drone.update(player, level, dt, intersectsAABB);

        if (!level.completed && level.lives > 0) {
            fragments.update(player, dt);
            const gotType = fragments.consumeJustCollected();
            if (gotType !== null) {
                if (gotType === CollectibleType.EnergyCore) {
                    if (level.lives < 4) level.lives++;
                    player.respawnGuardTimer = Math.max(player.respawnGuardTimer, 2.0);
                    audio.playSfx(SoundEffect.CollectCore, 0.95);
                } else if (gotType === CollectibleType.AccessKey) {
                    drone.disruptByAccessKey();
                    audio.playSfx(SoundEffect.CollectKey, 0.95);
                } else {
                    audio.playSfx(SoundEffect.CollectShard, 0.90);
                }
            }
        }
        camera.update(player.x, player.y, dt, level.minX, level.maxX);
        renderer.updateEffects(player, dt, true);

        // Edge-triggered Action SFX
        if (wasGrounded && !player.grounded && player.vy > 400) {
            if (player.vy > PHYSICS_CONST.JUMP_VELOCITY + 40) audio.playSfx(SoundEffect.SteamBoostLaunch, 0.92);
            else audio.playSfx(SoundEffect.PlayerJump, 0.85);
        } else if (!wasGrounded && !player.grounded && prevWallLock <= 0 && player.wallJumpLockTimer > 0) {
            audio.playSfx(SoundEffect.PlayerWallJump, 0.90);
        }
        if (!wasGrounded && player.grounded) audio.playSfx(SoundEffect.PlayerLand, 0.78);
        if (!wasSliding && player.sliding) audio.playSfx(SoundEffect.PlayerSlide, 0.80);
        if (player.grounded && !player.sliding && Math.abs(player.vx) > 110) audio.playSfx(SoundEffect.PlayerFootstep, 0.55);

        if (level.getActivatedCheckpointCount() > prevCps) audio.playSfx(SoundEffect.CheckpointActivate, 0.92);
        if (player.grounded) {
            for (const mp of level.movingPlatforms) {
                if (Math.abs(player.y - mp.topY()) <= 1.0 && player.x >= mp.left() - 12 && player.x <= mp.right() + 12) {
                    audio.playSfx(SoundEffect.MovingPlatformHum, 0.48);
                    break;
                }
            }
        }
        for (let i = 0; i < level.collapsingPlatforms.length; ++i) {
            if (prevCollapsing[i] === CollapsingState.Solid && level.collapsingPlatforms[i].state === CollapsingState.Shaking) {
                audio.playSfx(SoundEffect.CollapsingCrack, 0.85);
            }
        }
        for (let i = 0; i < level.hazards.length; ++i) {
            const hz = level.hazards[i];
            if (Math.abs(hz.bounds.centerX() - player.x) > 520) continue;
            const nowAct = hz.isHazardousNow();
            if (hz.kind === HazardKind.SteamVent && !prevHazards[i] && nowAct) audio.playSfx(SoundEffect.SteamVentBurst, 0.65);
            else if (hz.kind === HazardKind.TimedLaser) {
                if (!prevHazards[i] && nowAct) audio.playSfx(SoundEffect.LaserActivate, 0.58);
                else if (prevHazards[i] && !nowAct) audio.playSfx(SoundEffect.LaserDeactivate, 0.45);
            }
        }

        if (drone.config.enabled) {
            const dist = drone.getDistanceToPlayer(player);
            const prox = clamp(1.0 - dist / 460.0, 0, 1);
            const alert = drone.state === DroneState.LockOn || drone.state === DroneState.Attack;
            audio.setDroneAmbience(prox, alert);
            if (prevDroneState !== DroneState.LockOn && drone.state === DroneState.LockOn) audio.playSfx(SoundEffect.DroneLockWarning, 0.85);
            if (!prevProjActive && drone.projectile.active) audio.playSfx(SoundEffect.DroneAttackLaunch, 0.90);
            else if (prevProjActive && !drone.projectile.active && level.lives === prevLives) audio.playSfx(SoundEffect.DroneProjectileImpact, 0.78);
        }

        if (level.lives < prevLives) {
            if (level.lastFailureReason === FailureReason.HitDroneAttack) audio.playSfx(SoundEffect.DroneStrike, 0.95);
            else audio.playSfx(SoundEffect.PlayerDamage, 0.92);
            if (level.lives > 0) audio.playSfx(SoundEffect.PlayerRespawn, 0.72);
        }

        if (!wasCompleted && level.completed) {
            level.stopTimer();
            mapManager.recordMissionCompletion(mapManager.activeIndex, level.finalTime, fragments.getCollectedCount(), fragments.score);
            gameState = GameState.Victory;
            audio.playSfx(SoundEffect.ExtractionActivate, 0.95);
            audio.playSfx(SoundEffect.VictorySting, 0.90);
            syncMusic(true);
        } else if (level.lives <= 0) {
            level.pauseTimer();
            gameState = GameState.GameOver;
            audio.playSfx(SoundEffect.GameOverSting, 0.92);
            syncMusic(true);
        }
    }

    // --- RENDER PASS ---
    city.drawSkyAndMoon(ctx);
    city.drawSkylineLayer(ctx, camera.x, camera.y, 0.10, 0);
    city.drawHaze(ctx, 0, 260, 'rgba(0,0,0,0)', level.theme === 1 ? 'rgba(42,22,9,0.42)' : 'rgba(11,17,42,0.42)');
    city.drawFlyingTraffic(ctx, camera.x, 0);
    city.drawSkylineLayer(ctx, camera.x, camera.y, 0.25, 1);
    city.drawRain(ctx, false);
    city.drawFlyingTraffic(ctx, camera.x, 1);

    // Camera-transformed world pass
    ctx.save();
    ctx.translate(-camera.x, camera.y);
    renderer.drawLevel(ctx, level, camera.x, city.envTime, city);
    renderer.drawPlayer(ctx, player);
    renderer.drawDrone(ctx, drone);
    renderer.drawCollectibles(ctx, fragments, camera.x);
    ctx.restore();

    city.drawRain(ctx, true);
    city.drawAmbientSparks(ctx);

    // Fixed screen-space HUD & Overlays
    drawHUDAndOverlays(ctx, player, level, camera, gameState, drone, fragments, mapManager, audio, globalTime);

    requestAnimationFrame(frame);
}

requestAnimationFrame(frame);
