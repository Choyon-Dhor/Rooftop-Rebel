// 1:1 Cyberpunk HUD, Overlays (MainMenu, 3-Card MapSelect with Previews, Paused, Victory, GameOver) & Hit-Testing

import {
    VIRTUAL_WIDTH, VIRTUAL_HEIGHT, GameState, FailureReason,
    AnimState, DroneState, CollectibleType, formatTime, clamp
} from './constants.js';
import { cy } from './cityRenderer.js';

// Shared UI hit-test rectangles in virtual 1000x600 upward-positive coordinates
export const MS_SEL_X = 44, MS_SEL_Y = 38, MS_SEL_W = 912, MS_SEL_H = 424;
export const MS_CARD_W = 278, MS_CARD_H = 318, MS_CARD_GAP = 19;
export const MS_CARDS_X = MS_SEL_X + 20, MS_CARD_Y = MS_SEL_Y + 52;
export const MS_DEPLOY_X = MS_SEL_X + 185, MS_DEPLOY_Y = MS_SEL_Y + 10, MS_DEPLOY_W = 360, MS_DEPLOY_H = 28;
export const MS_BACK_X = MS_SEL_X + 565, MS_BACK_Y = MS_SEL_Y + 10, MS_BACK_W = 165, MS_BACK_H = 28;

export const MM_BOX_X = 200, MM_BOX_Y = 155, MM_BOX_W = 600, MM_BOX_H = 295;
export const MM_SEL_BTN_X = MM_BOX_X + 45, MM_SEL_BTN_Y = MM_BOX_Y + 20, MM_SEL_BTN_W = 245, MM_SEL_BTN_H = 32;
export const MM_PLAY_BTN_X = MM_BOX_X + 310, MM_PLAY_BTN_Y = MM_BOX_Y + 20, MM_PLAY_BTN_W = 245, MM_PLAY_BTN_H = 32;

function ptInRect(px, py, rx, ry, rw, rh) {
    return px >= rx && px <= rx + rw && py >= ry && py <= ry + rh;
}

export function hitTestMapSelect(vx, vy) {
    for (let i = 0; i < 3; ++i) {
        const cx = MS_CARDS_X + i * (MS_CARD_W + MS_CARD_GAP);
        if (ptInRect(vx, vy, cx, MS_CARD_Y, MS_CARD_W, MS_CARD_H)) return { cardIndex: i, deploy: false, back: false };
    }
    if (ptInRect(vx, vy, MS_DEPLOY_X, MS_DEPLOY_Y, MS_DEPLOY_W, MS_DEPLOY_H)) return { cardIndex: -1, deploy: true, back: false };
    if (ptInRect(vx, vy, MS_BACK_X, MS_BACK_Y, MS_BACK_W, MS_BACK_H)) return { cardIndex: -1, deploy: false, back: true };
    return null;
}

export function hitTestMainMenu(vx, vy) {
    if (ptInRect(vx, vy, MM_SEL_BTN_X, MM_SEL_BTN_Y, MM_SEL_BTN_W, MM_SEL_BTN_H)) return { select: true, launch: false };
    if (ptInRect(vx, vy, MM_PLAY_BTN_X, MM_PLAY_BTN_Y, MM_PLAY_BTN_W, MM_PLAY_BTN_H)) return { select: false, launch: true };
    return null;
}

function drawPanel(ctx, x, y, w, h, bg, border, bracket) {
    const top = cy(y + h);
    ctx.fillStyle = bg;
    ctx.fillRect(x, top, w, h);
    ctx.strokeStyle = border;
    ctx.lineWidth = 1.2;
    ctx.strokeRect(x, top, w, h);

    // Corner cyberpunk brackets
    const bl = 9;
    ctx.strokeStyle = bracket;
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(x, top + bl); ctx.lineTo(x, top); ctx.lineTo(x + bl, top);
    ctx.moveTo(x + w - bl, top); ctx.lineTo(x + w, top); ctx.lineTo(x + w, top + bl);
    ctx.moveTo(x, top + h - bl); ctx.lineTo(x, top + h); ctx.lineTo(x + bl, top + h);
    ctx.moveTo(x + w - bl, top + h); ctx.lineTo(x + w, top + h); ctx.lineTo(x + w, top + h - bl);
    ctx.stroke();
}

function drawMapPreview(ctx, idx, x, y, w, h, t) {
    const top = cy(y + h);
    const g = ctx.createLinearGradient(0, top, 0, top + h);
    if (idx === 0) {
        g.addColorStop(0, '#1a0a38'); g.addColorStop(1, '#080b24');
        ctx.fillStyle = g; ctx.fillRect(x, top, w, h);
        ctx.fillStyle = 'rgba(255,64,184,0.75)';
        ctx.fillRect(x + w - 44, top + 8, 14, 14);
        const bw = [34, 38, 44, 36, 42, 38], bh = [26, 19, 33, 23, 39, 28];
        let bx = x + 6;
        for (let b = 0; b < 6; ++b) {
            ctx.fillStyle = b % 2 === 0 ? '#0f2447' : '#1c143d';
            ctx.fillRect(bx, top + h - 2 - bh[b], bw[b], bh[b]);
            ctx.fillStyle = b % 2 === 0 ? '#00f2ff' : '#ff2ea6';
            ctx.fillRect(bx, top + h - 2 - bh[b], bw[b], 2);
            bx += bw[b] + 5;
        }
        ctx.strokeStyle = `rgba(38,255,148,${0.6 + 0.35 * Math.sin(t * 3.5)})`;
        ctx.lineWidth = 1.6;
        ctx.beginPath();
        ctx.moveTo(x + 62, top + h - 25); ctx.lineTo(x + 98, top + h - 46); ctx.lineTo(x + 132, top + h - 36);
        ctx.stroke();
    } else if (idx === 1) {
        g.addColorStop(0, '#33170d'); g.addColorStop(1, '#1a0d0a');
        ctx.fillStyle = g; ctx.fillRect(x, top, w, h);
        for (let s = 0; s < 3; ++s) {
            const sx = x + 18 + s * 86, sh = 38 + (s % 2) * 8;
            ctx.fillStyle = '#2e1c17';
            ctx.fillRect(sx, top + h - 2 - sh, 14, sh);
            const puff = Math.sin(t * 3 + s) * 2.5;
            ctx.fillStyle = 'rgba(242,178,115,0.35)';
            ctx.fillRect(sx - 2 + puff, top + h - 52, 18, 7);
        }
        ctx.fillStyle = '#38241a';
        ctx.fillRect(x + 6, top + h - 22, 72, 20);
        ctx.fillRect(x + 174, top + h - 26, 76, 24);
        ctx.fillStyle = '#ff9424';
        ctx.fillRect(x + 6, top + h - 22, 72, 2);
        ctx.fillRect(x + 174, top + h - 26, 76, 2);
        const mx = x + 98 + 16 * (0.5 + 0.5 * Math.sin(t * 2.2));
        ctx.fillStyle = '#24475c'; ctx.fillRect(mx, top + h - 31, 44, 7);
        ctx.fillStyle = '#00f2ff'; ctx.fillRect(mx, top + h - 31, 44, 2);
        ctx.strokeStyle = '#40fad9'; ctx.lineWidth = 2;
        ctx.beginPath(); ctx.moveTo(x + 210, top + h - 28); ctx.lineTo(x + 210, top + h - 52); ctx.stroke();
    } else {
        g.addColorStop(0, '#1f0d42'); g.addColorStop(1, '#0a0821');
        ctx.fillStyle = g; ctx.fillRect(x, top, w, h);
        ctx.fillStyle = '#1a2647'; ctx.fillRect(x + 12, top + h - 18, 68, 16);
        ctx.fillStyle = '#14334d';
        ctx.fillRect(x + 88, top + h - 48, 10, 46);
        ctx.fillRect(x + 120, top + h - 56, 10, 46);
        ctx.fillStyle = '#26ff8c';
        ctx.fillRect(x + 97, top + h - 48, 2, 42);
        ctx.fillRect(x + 120, top + h - 56, 2, 46);
        ctx.fillStyle = '#242e57'; ctx.fillRect(x + 130, top + h - 52, 114, 10);
        ctx.fillStyle = '#ad61ff'; ctx.fillRect(x + 130, top + h - 52, 114, 2);
        ctx.strokeStyle = `rgba(255,50,90,${0.65 + 0.35 * Math.sin(t * 6)})`;
        ctx.lineWidth = 2;
        ctx.beginPath(); ctx.moveTo(x + 188, top + 6); ctx.lineTo(x + 188, top + h - 2); ctx.stroke();
    }
    ctx.strokeStyle = 'rgba(90,140,215,0.65)';
    ctx.lineWidth = 1;
    ctx.strokeRect(x, top, w, h);
}

function drawWrappedText(ctx, text, x, yTop, maxChars, color) {
    ctx.fillStyle = color;
    ctx.font = '10px monospace';
    let l1 = text, l2 = '';
    if (text.length > maxChars) {
        let sp = maxChars;
        while (sp > 15 && text[sp] !== ' ') sp--;
        if (text[sp] !== ' ') sp = maxChars;
        l1 = text.slice(0, sp);
        l2 = text.slice(sp).trim().slice(0, maxChars);
    }
    ctx.fillText(l1, x, cy(yTop));
    if (l2) ctx.fillText(l2, x, cy(yTop - 13));
}

export function drawHUDAndOverlays(ctx, player, level, camera, state, drone, fragments, mapManager, audio, globalTime) {
    const cyan = '#00f2ff', magenta = '#ff26a6', green = '#26ff8c', amber = '#ffc724';

    // 1. Top-Left Panel
    drawPanel(ctx, 24, 510, 320, 78, 'rgba(8,13,31,0.93)', 'rgba(46,72,133,0.85)', cyan);
    ctx.font = 'bold 21px Georgia, serif';
    ctx.fillStyle = 'rgba(191,20,122,0.85)'; ctx.fillText('ROOFTOP REBELS', 40, cy(560));
    ctx.fillStyle = '#ebfafd'; ctx.fillText('ROOFTOP REBELS', 38, cy(562));
    ctx.font = 'bold 10px monospace';
    ctx.fillStyle = cyan; ctx.fillText(level.sectorSubtitle, 40, cy(542));

    const frac = level.getProgressFraction(player.x);
    const pct  = level.getProgressPercent(player.x);
    ctx.fillStyle = '#050814'; ctx.fillRect(40, cy(532), 195, 12);
    const pg = ctx.createLinearGradient(40, 0, 235, 0);
    pg.addColorStop(0, cyan); pg.addColorStop(1, green);
    ctx.fillStyle = pg; ctx.fillRect(40, cy(532), 195 * frac, 12);
    ctx.strokeStyle = cyan; ctx.lineWidth = 1; ctx.strokeRect(40, cy(532), 195, 12);
    ctx.fillStyle = '#e6f5ff'; ctx.fillText(`COURSE: ${String(pct).padStart(3, ' ')}%`, 243, cy(522));

    // 2. Top-Center Stopwatch
    drawPanel(ctx, 368, 516, 264, 72, 'rgba(8,13,33,0.94)', 'rgba(0,217,255,0.82)', magenta);
    const dispTime = level.completed ? level.finalTime : level.elapsedTime;
    const bestStr = level.bestTime > 0 ? formatTime(level.bestTime) : '--:--.--';
    ctx.font = 'bold 18px monospace';
    ctx.fillStyle = '#f5ffff'; ctx.fillText(`TIME  ${formatTime(dispTime)}`, 414, cy(558));
    ctx.font = 'bold 12px monospace';
    ctx.fillStyle = green; ctx.fillText(`BEST  ${bestStr}`, 435, cy(530));

    // Respawn banner
    if (state === GameState.Playing && level.respawnNoticeTimer > 0) {
        let label = 'FELL BELOW LEVEL';
        if (level.lastFailureReason === FailureReason.HitHazard) label = 'HAZARD HIT';
        else if (level.lastFailureReason === FailureReason.HitDroneAttack) label = 'DRONE STRIKE';
        const cpStr = level.activeCheckpointIndex >= 0 ? `CHECKPOINT ${level.activeCheckpointIndex + 1}` : 'START';
        ctx.fillStyle = 'rgba(87,13,38,0.94)'; ctx.fillRect(310, cy(506), 380, 24);
        ctx.strokeStyle = '#ff406b'; ctx.lineWidth = 1.5; ctx.strokeRect(310, cy(506), 380, 24);
        ctx.fillStyle = '#ffe0eb'; ctx.font = 'bold 11px monospace';
        ctx.fillText(`${label} // RESPAWNED AT ${cpStr}`, 330, cy(490));
    }

    // 3. Top-Right Telemetry
    drawPanel(ctx, 656, 510, 320, 78, 'rgba(8,13,31,0.93)', 'rgba(46,72,133,0.85)', cyan);
    const stNames = ['MAIN MENU', 'SELECT', 'PLAYING', 'PAUSED', 'VICTORY', 'GAME OVER'];
    const animNames = ['IDLE', 'RUN', 'JUMP', 'FALL', 'SLIDE'];
    ctx.font = 'bold 12px monospace';
    ctx.fillStyle = '#f24db8';
    ctx.fillText(`STATE: ${stNames[state].padEnd(9, ' ')} | LIVES: ${level.lives}`, 672, cy(564));
    ctx.font = '10px monospace';
    ctx.fillStyle = cyan;
    const cpLabel = level.activeCheckpointIndex >= 0
        ? `CHECKPOINT: ${level.getActivatedCheckpointCount()} / ${level.checkpoints.length} (CP ${level.activeCheckpointIndex + 1} ACTIVE)`
        : `CHECKPOINT: 0 / ${level.checkpoints.length} (START SPAWN)`;
    ctx.fillText(cpLabel, 672, cy(543));
    ctx.fillStyle = '#adc7f2';
    ctx.fillText(`POSE: ${animNames[player.animState].padEnd(5, ' ')} | POS: (${Math.round(player.x)}, ${Math.round(player.y)})`, 672, cy(524));

    // 4. NEXUS Threat Panel (below top-left)
    const dSt = drone.state;
    const isAlert = dSt === DroneState.LockOn || dSt === DroneState.Attack;
    const dCol = isAlert ? '#ff2e47' : cyan;
    const dist = Math.round(drone.getDistanceToPlayer(player));
    const threat = drone.getThreatNormalized(player);
    ctx.fillStyle = 'rgba(8,13,31,0.92)'; ctx.fillRect(24, cy(502), 260, 34);
    ctx.strokeStyle = dCol; ctx.lineWidth = isAlert ? 1.8 : 1.2; ctx.strokeRect(24, cy(502), 260, 34);
    ctx.fillStyle = dCol; ctx.font = 'bold 10px monospace';
    ctx.fillText(`NEXUS: ${drone.getStateLabel().padEnd(9, ' ')} | ${String(dist).padStart(3, ' ')}m`, 34, cy(488));
    ctx.fillStyle = '#94b8e6'; ctx.fillText('THREAT', 34, cy(475));
    ctx.fillStyle = '#050814'; ctx.fillRect(86, cy(482), 186, 8);
    ctx.fillStyle = isAlert || threat > 0.72 ? '#ff2e47' : (threat > 0.45 ? '#ffb829' : cyan);
    ctx.fillRect(86, cy(482), 186 * threat, 8);

    if (state === GameState.Playing && isAlert) {
        const flash = 0.65 + 0.35 * Math.sin(drone.hoverTime * 20);
        ctx.fillStyle = `rgba(82,10,26,${0.9 * flash})`; ctx.fillRect(340, cy(474), 320, 22);
        ctx.strokeStyle = `rgba(255,56,77,${flash})`; ctx.strokeRect(340, cy(474), 320, 22);
        ctx.fillStyle = '#ffebeb'; ctx.font = 'bold 11px monospace';
        const msg = dSt === DroneState.Attack ? '! INCOMING NEXUS PULSE !'
            : (drone.isAimLocked() ? '! TARGET LOCKED - JUMP OR SLIDE !' : '! WARNING: DRONE LOCKING ON !');
        ctx.fillText(msg, 376, cy(459));
    }

    // 5. Collectibles HUD Panel (below top-right)
    const tot = Math.max(1, fragments.getTotalCount());
    const got = fragments.getCollectedCount();
    const fCol = got >= tot ? green : cyan;
    ctx.fillStyle = 'rgba(8,13,31,0.92)'; ctx.fillRect(716, cy(502), 260, 34);
    ctx.strokeStyle = fCol; ctx.lineWidth = fragments.noticeTimer > 0 ? 1.8 : 1.2;
    ctx.strokeRect(716, cy(502), 260, 34);
    ctx.fillStyle = fCol; ctx.font = 'bold 11px monospace';
    ctx.fillText(`ITEMS: ${got}/${tot}   PTS: ${fragments.score}`, 728, cy(487));

    const slotGap = tot > 6 ? 4 : 10;
    const slotW = Math.max(6, (236 - slotGap * (tot - 1)) / tot);
    for (let i = 0; i < tot; ++i) {
        const sx = 728 + i * (slotW + slotGap);
        const fr = fragments.fragments[i];
        const sCol = fr && fr.type === CollectibleType.EnergyCore ? green : (fr && fr.type === CollectibleType.AccessKey ? amber : cyan);
        ctx.fillStyle = fr && fr.collected ? sCol : '#050814';
        ctx.fillRect(sx, cy(481), slotW, 8);
        ctx.strokeStyle = fr && fr.collected ? green : sCol;
        ctx.lineWidth = 1;
        ctx.strokeRect(sx, cy(481), slotW, 8);
    }

    if (state === GameState.Playing && fragments.noticeTimer > 0) {
        const fade = Math.min(1, fragments.noticeTimer * 1.4);
        ctx.fillStyle = `rgba(10,41,61,${0.92 * fade})`; ctx.fillRect(345, cy(446), 310, 24);
        ctx.strokeStyle = `rgba(0,242,255,${0.95 * fade})`; ctx.strokeRect(345, cy(446), 310, 24);
        ctx.fillStyle = `rgba(235,255,245,${fade})`; ctx.font = 'bold 11px monospace';
        ctx.fillText(fragments.getNoticeText(), 375, cy(429));
    }

    // 6. Bottom Bar + Audio Status
    ctx.fillStyle = 'rgba(5,10,28,0.94)'; ctx.fillRect(20, cy(30), 960, 20);
    ctx.strokeStyle = 'rgba(0,217,255,0.72)'; ctx.lineWidth = 1; ctx.strokeRect(20, cy(30), 960, 20);
    let hint = '[A/D] MOVE | [SPACE] JUMP | [S] SLIDE | [W] WALL JUMP | [P] PAUSE | [R] RESTART | [M] MAPS';
    if (state === GameState.MainMenu) hint = 'MAIN MENU: [ENTER / M] MISSION SELECT  |  [SPACE / R] QUICK LAUNCH  |  CLICK BUTTONS';
    else if (state === GameState.MapSelect) hint = 'MISSION SELECT: [1/2/3] or [LEFT/RIGHT] or CLICK  |  [ENTER / SPACE] LAUNCH  |  [M / B] BACK';
    else if (state === GameState.Paused) hint = 'PAUSED: [P] RESUME  |  [R] RESTART  |  [M] MISSION SELECT';
    else if (state === GameState.Victory) hint = mapManager.hasNextUnlockedMap() ? 'VICTORY: [N] NEXT MISSION  |  [R / SPACE] REPLAY  |  [M] MISSION SELECT' : 'VICTORY: [R / SPACE] REPLAY  |  [M] MISSION SELECT';
    else if (state === GameState.GameOver) hint = 'GAME OVER: [ENTER / SPACE] RECOVER AT CHECKPOINT  |  [R] RESTART  |  [M] MISSION SELECT';

    ctx.fillStyle = '#cce6ff'; ctx.font = '10px monospace';
    ctx.fillText(hint, 32, cy(16));

    const mPct = Math.round(audio.musicVolume * 100);
    const sPct = Math.round(audio.sfxVolume * 100);
    ctx.fillStyle = audio.muted ? '#ff6b6b' : cyan;
    ctx.fillText(audio.muted ? 'AUDIO: MUTED [V]' : `VOL M:${mPct}% SFX:${sPct}% [V]`, 826, cy(16));

    // 7. State Overlays
    if (state === GameState.Playing) return;
    ctx.fillStyle = 'rgba(5,3,15,0.76)';
    ctx.fillRect(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    const pulse = 0.70 + 0.30 * Math.sin(globalTime * 5.0);

    if (state === GameState.MapSelect) {
        drawPanel(ctx, MS_SEL_X, MS_SEL_Y, MS_SEL_W, MS_SEL_H, 'rgba(13,10,33,0.97)', 'rgba(0,217,255,0.82)', cyan);
        ctx.fillStyle = '#f2fcff'; ctx.font = 'bold 22px Georgia, serif';
        ctx.fillText('MISSION SECTOR SELECT', MS_SEL_X + 306, cy(MS_SEL_Y + MS_SEL_H - 30));

        for (let i = 0; i < 3; ++i) {
            const cx = MS_CARDS_X + i * (MS_CARD_W + MS_CARD_GAP);
            const isSel = i === mapManager.selectedIndex;
            const def = mapManager.getMapDefinition(i);
            const prog = mapManager.getProgress(i);
            const stripe = i === 0 ? cyan : (i === 1 ? '#ff9424' : '#bf59ff');

            drawPanel(ctx, cx, MS_CARD_Y, MS_CARD_W, MS_CARD_H,
                isSel ? 'rgba(20,28,61,0.97)' : 'rgba(10,15,36,0.93)',
                isSel ? '#26ffa6' : 'rgba(0,173,217,0.62)',
                isSel ? green : cyan);

            ctx.fillStyle = 'rgba(15,24,48,0.92)';
            ctx.fillRect(cx + 8, cy(MS_CARD_Y + MS_CARD_H - 8), MS_CARD_W - 16, 20);
            ctx.strokeStyle = stripe; ctx.strokeRect(cx + 8, cy(MS_CARD_Y + MS_CARD_H - 8), MS_CARD_W - 16, 20);
            ctx.fillStyle = stripe; ctx.font = 'bold 11px monospace';
            ctx.fillText(`MISSION 0${i + 1}`, cx + 16, cy(MS_CARD_Y + MS_CARD_H - 22));
            ctx.fillStyle = prog.completed ? green : cyan; ctx.font = 'bold 10px monospace';
            ctx.fillText(prog.completed ? 'CLEARED' : 'OPEN // READY', cx + MS_CARD_W - (prog.completed ? 64 : 92), cy(MS_CARD_Y + MS_CARD_H - 22));

            ctx.fillStyle = '#f5fcff'; ctx.font = 'bold 15px monospace';
            ctx.fillText(def.shortName, cx + 12, cy(MS_CARD_Y + MS_CARD_H - 48));
            ctx.fillStyle = stripe; ctx.font = '10px monospace';
            ctx.fillText(def.sectorSubtitle, cx + 12, cy(MS_CARD_Y + MS_CARD_H - 64));

            drawMapPreview(ctx, i, cx + 10, MS_CARD_Y + MS_CARD_H - 138, MS_CARD_W - 20, 66, globalTime);

            ctx.fillStyle = '#e0ebfc'; ctx.font = '10px monospace';
            ctx.fillText(`DIFF: ${def.difficultyLabel.padEnd(11, ' ')} | EST: ${def.estimatedTimeLabel}`, cx + 12, cy(MS_CARD_Y + MS_CARD_H - 156));
            ctx.fillStyle = prog.bestFragments >= def.collectibles.length ? green : cyan;
            ctx.fillText(`COLLECTIBLES: ${prog.bestFragments} / ${def.collectibles.length} ITEMS`, cx + 12, cy(MS_CARD_Y + MS_CARD_H - 174));
            const bt = prog.bestTime > 0 ? formatTime(prog.bestTime) : '--:--.--';
            ctx.fillStyle = prog.bestTime > 0 ? green : '#bfd6f5';
            ctx.fillText(`BEST: ${bt}  |  TOP PTS: ${prog.bestScore}`, cx + 12, cy(MS_CARD_Y + MS_CARD_H - 192));

            drawWrappedText(ctx, def.description, cx + 12, MS_CARD_Y + MS_CARD_H - 216, 40, '#cce0fa');

            const fy = cy(MS_CARD_Y + 40);
            ctx.fillStyle = isSel ? 'rgba(13,71,56,0.94)' : 'rgba(10,20,46,0.88)';
            ctx.fillRect(cx + 12, fy, MS_CARD_W - 24, 28);
            ctx.strokeStyle = isSel ? `rgba(38,255,140,${pulse})` : 'rgba(0,184,230,0.65)';
            ctx.strokeRect(cx + 12, fy, MS_CARD_W - 24, 28);
            ctx.fillStyle = isSel ? green : cyan; ctx.font = 'bold 11px monospace';
            ctx.fillText(isSel ? 'SELECTED // CLICK TO DEPLOY' : 'CLICK OR PRESS [1/2/3]', cx + (isSel ? 34 : 52), cy(MS_CARD_Y + 21));
        }

        ctx.fillStyle = 'rgba(13,64,51,0.92)'; ctx.fillRect(MS_DEPLOY_X, cy(MS_DEPLOY_Y + MS_DEPLOY_H), MS_DEPLOY_W, MS_DEPLOY_H);
        ctx.strokeStyle = `rgba(38,255,140,${pulse})`; ctx.strokeRect(MS_DEPLOY_X, cy(MS_DEPLOY_Y + MS_DEPLOY_H), MS_DEPLOY_W, MS_DEPLOY_H);
        ctx.fillStyle = green; ctx.font = 'bold 12px monospace';
        ctx.fillText('[ENTER / SPACE] LAUNCH SELECTED MISSION', MS_DEPLOY_X + 34, cy(MS_DEPLOY_Y + 9));

        ctx.fillStyle = 'rgba(20,15,51,0.92)'; ctx.fillRect(MS_BACK_X, cy(MS_BACK_Y + MS_BACK_H), MS_BACK_W, MS_BACK_H);
        ctx.strokeStyle = cyan; ctx.strokeRect(MS_BACK_X, cy(MS_BACK_Y + MS_BACK_H), MS_BACK_W, MS_BACK_H);
        ctx.fillStyle = cyan; ctx.fillText('[M / B] MAIN MENU', MS_BACK_X + 20, cy(MS_BACK_Y + 9));
        return;
    }

    drawPanel(ctx, MM_BOX_X, MM_BOX_Y, MM_BOX_W, MM_BOX_H, 'rgba(18,10,41,0.96)', 'rgba(0,217,255,0.75)', cyan);
    const bx = MM_BOX_X, by = MM_BOX_Y;

    if (state === GameState.MainMenu) {
        ctx.fillStyle = '#ebfafd'; ctx.font = 'bold 26px Georgia, serif';
        ctx.fillText('ROOFTOP REBELS', bx + 178, cy(by + 258));
        ctx.fillStyle = cyan; ctx.font = 'bold 12px monospace';
        ctx.fillText(level.mapTitle, bx + 170, cy(by + 222));
        ctx.fillStyle = green;
        ctx.fillText(`ACTIVE SECTOR BEST    : ${bestStr}`, bx + 170, cy(by + 190));
        ctx.fillStyle = '#d9ebff'; ctx.font = '12px monospace';
        ctx.fillText('[A / D] or [LEFT / RIGHT] : Sprint Left & Right', bx + 85, cy(by + 150));
        ctx.fillText('[SPACE] : Jump   |   [S / DOWN] : Slide   |   [W / UP] : Wall Jump', bx + 85, cy(by + 126));
        ctx.fillText('[M] : Mission Select (3 Maps Unlocked)  |  [P] : Pause  |  [R] : Restart', bx + 85, cy(by + 102));
        ctx.fillStyle = cyan;
        ctx.fillText('[V] : Mute Audio  |  [- / =] : Music Vol  |  [[ / ]] : SFX Vol', bx + 85, cy(by + 78));

        ctx.fillStyle = 'rgba(13,64,51,0.88)'; ctx.fillRect(MM_SEL_BTN_X, cy(MM_SEL_BTN_Y + MM_SEL_BTN_H), MM_SEL_BTN_W, MM_SEL_BTN_H);
        ctx.strokeStyle = `rgba(38,255,140,${pulse})`; ctx.strokeRect(MM_SEL_BTN_X, cy(MM_SEL_BTN_Y + MM_SEL_BTN_H), MM_SEL_BTN_W, MM_SEL_BTN_H);
        ctx.fillStyle = green; ctx.font = 'bold 12px monospace';
        ctx.fillText('[ENTER / M] MISSION SELECT', MM_SEL_BTN_X + 26, cy(MM_SEL_BTN_Y + 11));

        ctx.fillStyle = 'rgba(15,36,71,0.88)'; ctx.fillRect(MM_PLAY_BTN_X, cy(MM_PLAY_BTN_Y + MM_PLAY_BTN_H), MM_PLAY_BTN_W, MM_PLAY_BTN_H);
        ctx.strokeStyle = cyan; ctx.strokeRect(MM_PLAY_BTN_X, cy(MM_PLAY_BTN_Y + MM_PLAY_BTN_H), MM_PLAY_BTN_W, MM_PLAY_BTN_H);
        ctx.fillStyle = cyan;
        ctx.fillText('[SPACE / R] QUICK LAUNCH', MM_PLAY_BTN_X + 32, cy(MM_PLAY_BTN_Y + 11));
    } else if (state === GameState.Paused) {
        ctx.fillStyle = cyan; ctx.font = 'bold 24px Georgia, serif';
        ctx.fillText('TIME TRIAL PAUSED', bx + 180, cy(by + 258));
        ctx.fillStyle = '#fae059'; ctx.font = 'bold 16px monospace';
        ctx.fillText(`STOPWATCH PAUSED AT : ${formatTime(level.elapsedTime)}`, bx + 150, cy(by + 188));
        ctx.fillStyle = '#ebf5ff';
        ctx.fillText('Press [P] to Resume Time Trial', bx + 155, cy(by + 142));
        ctx.font = '12px monospace'; ctx.fillStyle = '#bfd9fa';
        ctx.fillText('Press [R] to Restart Run (00:00.00)', bx + 175, cy(by + 102));
        ctx.fillStyle = cyan;
        ctx.fillText('Press [M] for Mission Select', bx + 175, cy(by + 74));
    } else if (state === GameState.Victory) {
        ctx.fillStyle = green; ctx.font = 'bold 24px Georgia, serif';
        ctx.fillText('VICTORY // EXTRACTED', bx + 155, cy(by + 258));
        ctx.fillStyle = '#f2faff'; ctx.font = 'bold 16px monospace';
        ctx.fillText(`FINAL COMPLETION TIME : ${formatTime(level.finalTime)}`, bx + 135, cy(by + 216));
        ctx.fillStyle = cyan; ctx.font = '12px monospace';
        ctx.fillText(`FASTEST SAVED RECORD  : ${bestStr}`, bx + 175, cy(by + 190));

        const sG = fragments.getCollectedCount(CollectibleType.DataShard), sT = fragments.getTotalCount(CollectibleType.DataShard);
        const cG = fragments.getCollectedCount(CollectibleType.EnergyCore), cT = fragments.getTotalCount(CollectibleType.EnergyCore);
        const kG = fragments.getCollectedCount(CollectibleType.AccessKey), kT = fragments.getTotalCount(CollectibleType.AccessKey);
        ctx.fillStyle = got >= tot ? green : '#ebf5ff';
        ctx.fillText(`COLLECTIBLES RECOVERED: ${got} / ${tot}   |   SCORE: ${fragments.score} PTS`, bx + 108, cy(by + 140));
        ctx.fillStyle = cyan; ctx.font = '10px monospace';
        ctx.fillText(`SHARDS: ${sG}/${sT}   |   ENERGY CORES: ${cG}/${cT}   |   ACCESS KEYS: ${kG}/${kT}`, bx + 108, cy(by + 120));

        ctx.fillStyle = `rgba(38,255,140,${pulse})`; ctx.font = 'bold 12px monospace';
        ctx.fillText(mapManager.hasNextUnlockedMap() ? 'Press [N] Next Mission  |  [R / SPACE] Replay Course' : 'Press [R / ENTER / SPACE] to Replay Course', bx + 105, cy(by + 60));
        ctx.fillStyle = '#bfd1f2';
        ctx.fillText('Press [M] Mission Select', bx + 215, cy(by + 34));
    } else if (state === GameState.GameOver) {
        let reason = 'FAILURE: FELL OUT OF LEVEL';
        if (level.lastFailureReason === FailureReason.HitHazard) reason = 'FAILURE: ELECTRO-HAZARD IMPACT';
        else if (level.lastFailureReason === FailureReason.HitDroneAttack) reason = 'FAILURE: NEXUS DRONE STRIKE';
        ctx.fillStyle = '#ff385c'; ctx.font = 'bold 26px Georgia, serif';
        ctx.fillText('GAME OVER', bx + 215, cy(by + 258));
        ctx.fillStyle = '#ff9940'; ctx.font = 'bold 12px monospace';
        ctx.fillText(reason, bx + 175, cy(by + 190));
        ctx.fillStyle = '#e6d9f2';
        ctx.fillText(`Checkpoints Cleared: ${level.getActivatedCheckpointCount()} / ${level.checkpoints.length}  |  Elapsed: ${formatTime(level.elapsedTime)}`, bx + 120, cy(by + 152));
        ctx.fillStyle = green;
        ctx.fillText('Press [ENTER] or [SPACE] to Recover at Checkpoint', bx + 120, cy(by + 98));
        ctx.fillStyle = cyan;
        ctx.fillText('[R] Restart Run   |   [M] Mission Select', bx + 155, cy(by + 62));
    }
}
