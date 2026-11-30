// 1:1 Web Audio API port of Rooftop::AudioEngine (6 procedural music loops + 27 SFX + drone ambience)

const TWO_PI = Math.PI * 2;

export const MusicTrack = Object.freeze({
    None: 0,
    MainMenu: 1,
    NeonDistrict: 2,
    IndustrialWasteland: 3,
    NexusSpire: 4,
    Victory: 5,
    GameOver: 6
});

export const SoundEffect = Object.freeze({
    PlayerJump: 0,
    PlayerWallJump: 1,
    PlayerLand: 2,
    PlayerSlide: 3,
    PlayerFootstep: 4,
    CollectShard: 5,
    CollectCore: 6,
    CollectKey: 7,
    PlayerDamage: 8,
    PlayerRespawn: 9,
    CheckpointActivate: 10,
    MovingPlatformHum: 11,
    CollapsingCrack: 12,
    SteamVentBurst: 13,
    SteamBoostLaunch: 14,
    LaserActivate: 15,
    LaserDeactivate: 16,
    ExtractionActivate: 17,
    DroneLockWarning: 18,
    DroneAttackLaunch: 19,
    DroneProjectileImpact: 20,
    DroneStrike: 21,
    UiNavigate: 22,
    UiConfirm: 23,
    MissionStart: 24,
    VictorySting: 25,
    GameOverSting: 26,
    Count: 27
});

function clamp01(v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
function midiToFreq(m) { return 440.0 * Math.pow(2.0, (m - 69) / 12.0); }
function oscSaw(p) { const f = p - Math.floor(p); return 2.0 * f - 1.0; }
function oscSquare(p) { const f = p - Math.floor(p); return f < 0.5 ? 1.0 : -1.0; }
function oscTri(p) { const f = p - Math.floor(p); return 1.0 - 4.0 * Math.abs(f - 0.5); }

function makeRng(seed) {
    let s = seed >>> 0;
    return () => {
        s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
        return ((s >>> 8) & 0xFFFF) / 32768.0 - 1.0;
    };
}

function getCooldownSec(sfx) {
    switch (sfx) {
        case SoundEffect.PlayerFootstep:        return 0.21;
        case SoundEffect.MovingPlatformHum:     return 0.90;
        case SoundEffect.PlayerSlide:           return 0.28;
        case SoundEffect.PlayerLand:            return 0.14;
        case SoundEffect.SteamVentBurst:        return 0.45;
        case SoundEffect.SteamBoostLaunch:      return 0.25;
        case SoundEffect.LaserActivate:         return 0.30;
        case SoundEffect.LaserDeactivate:       return 0.30;
        case SoundEffect.CollapsingCrack:       return 0.22;
        case SoundEffect.DroneLockWarning:      return 0.38;
        case SoundEffect.DroneProjectileImpact: return 0.15;
        case SoundEffect.UiNavigate:            return 0.05;
        default:                                return 0.06;
    }
}

export class WebAudioEngine {
    constructor() {
        this.ctx = null;
        this.initialized = false;
        this.masterGain = null;
        this.musicGain = null;
        this.sfxGain = null;
        this.droneGain = null;
        this.droneOsc = null;
        this.droneLfo = null;
        this.musicSource = null;

        this.masterVolume = 0.80;
        this.musicVolume = 0.65;
        this.sfxVolume = 0.85;
        this.muted = false;
        this.paused = false;

        this.currentTrack = MusicTrack.None;
        this.pendingTrack = MusicTrack.MainMenu;
        this.musicBuffers = {};
        this.sfxBuffers = {};
        this.lastTriggerTime = new Float64Array(SoundEffect.Count).fill(-10);
    }

    unlockAndInit() {
        if (typeof window === 'undefined') return false;
        const AudioCtx = window.AudioContext || window.webkitAudioContext;
        if (!AudioCtx) return false;

        if (!this.ctx) {
            this.ctx = new AudioCtx();
            this.masterGain = this.ctx.createGain();
            this.musicGain  = this.ctx.createGain();
            this.sfxGain    = this.ctx.createGain();
            this.droneGain  = this.ctx.createGain();

            this.musicGain.connect(this.masterGain);
            this.sfxGain.connect(this.masterGain);
            this.droneGain.connect(this.sfxGain);
            this.masterGain.connect(this.ctx.destination);

            this.droneOsc = this.ctx.createOscillator();
            this.droneOsc.type = 'triangle';
            this.droneOsc.frequency.value = 92;
            this.droneGain.gain.value = 0;
            this.droneOsc.connect(this.droneGain);
            this.droneOsc.start();

            this.synthesizeAll();
            this.initialized = true;
            this.applyGains();

            if (this.pendingTrack !== MusicTrack.None) {
                const t = this.pendingTrack;
                this.pendingTrack = MusicTrack.None;
                this.playMusic(t, true);
            }
        }
        if (this.ctx.state === 'suspended') {
            this.ctx.resume().catch(() => {});
        }
        return true;
    }

    applyGains() {
        if (!this.ctx) return;
        const now = this.ctx.currentTime;
        const master = this.muted ? 0.0 : this.masterVolume;
        const pauseDuck = this.paused ? 0.26 : 1.0;
        this.masterGain.gain.setTargetAtTime(master, now, 0.02);
        this.musicGain.gain.setTargetAtTime(this.musicVolume * pauseDuck, now, 0.04);
        this.sfxGain.gain.setTargetAtTime(this.sfxVolume, now, 0.02);
    }

    setMasterVolume(v) { this.masterVolume = clamp01(v); this.applyGains(); }
    setMusicVolume(v)  { this.musicVolume  = clamp01(v); this.applyGains(); }
    setSfxVolume(v)    { this.sfxVolume    = clamp01(v); this.applyGains(); }
    setMuted(m)        { this.muted = Boolean(m); this.applyGains(); }
    toggleMute()       { this.muted = !this.muted; this.applyGains(); }
    setPaused(p)       { this.paused = Boolean(p); this.applyGains(); }

    setDroneAmbience(intensity01, alertMode) {
        if (!this.ctx || !this.droneGain || !this.droneOsc) return;
        const now = this.ctx.currentTime;
        const level = (this.paused || this.muted) ? 0 : clamp01(intensity01) * 0.11;
        this.droneGain.gain.setTargetAtTime(level, now, 0.06);
        this.droneOsc.frequency.setTargetAtTime(alertMode ? 132 : 92, now, 0.08);
    }

    playMusic(track, forceRestart = false) {
        if (!this.initialized) {
            this.pendingTrack = track;
            return;
        }
        if (track === this.currentTrack && !forceRestart) return;
        this.currentTrack = track;

        if (this.musicSource) {
            try { this.musicSource.stop(); } catch (_) {}
            try { this.musicSource.disconnect(); } catch (_) {}
            this.musicSource = null;
        }
        const buf = this.musicBuffers[track];
        if (!buf) return;

        const src = this.ctx.createBufferSource();
        src.buffer = buf;
        src.loop = true;
        src.connect(this.musicGain);
        src.start(0);
        this.musicSource = src;
    }

    playSfx(sfx, gain = 1.0) {
        if (!this.initialized || this.muted || !this.ctx) return false;
        const buf = this.sfxBuffers[sfx];
        if (!buf) return false;
        const now = this.ctx.currentTime;
        if (now - this.lastTriggerTime[sfx] < getCooldownSec(sfx)) return false;
        this.lastTriggerTime[sfx] = now;

        const src = this.ctx.createBufferSource();
        src.buffer = buf;
        const g = this.ctx.createGain();
        g.gain.value = clamp01(gain);
        src.connect(g);
        g.connect(this.sfxGain);
        src.start(now);
        return true;
    }

    synthesizeAll() {
        this.musicBuffers[MusicTrack.MainMenu]            = this.synthMusic(104, 4, 0);
        this.musicBuffers[MusicTrack.NeonDistrict]        = this.synthMusic(124, 4, 1);
        this.musicBuffers[MusicTrack.IndustrialWasteland] = this.synthMusic(112, 4, 2);
        this.musicBuffers[MusicTrack.NexusSpire]          = this.synthMusic(136, 4, 3);
        this.musicBuffers[MusicTrack.Victory]             = this.synthMusic(116, 2, 4);
        this.musicBuffers[MusicTrack.GameOver]            = this.synthMusic(84,  2, 5);

        for (let i = 0; i < SoundEffect.Count; ++i) {
            this.sfxBuffers[i] = this.synthSfx(i);
        }
    }

    synthMusic(bpm, bars, style) {
        const sr = this.ctx.sampleRate;
        const spb = 60.0 / bpm;
        const totalFrames = Math.floor(spb * 4.0 * bars * sr);
        const buf = this.ctx.createBuffer(2, totalFrames, sr);
        const chL = buf.getChannelData(0);
        const chR = buf.getChannelData(1);

        const BASS_PROG = [
            [38, 36, 34, 33],
            [33, 29, 31, 28],
            [28, 31, 26, 24],
            [36, 32, 34, 31],
            [36, 43, 45, 41],
            [33, 29, 28, 28]
        ];
        const ARP_OFFSETS = [
            [12, 15, 19, 22],
            [12, 15, 19, 24],
            [12, 19, 24, 15],
            [12, 15, 19, 23],
            [12, 16, 19, 24],
            [12, 15, 19, 12]
        ];

        const rng = makeRng(9001 + style * 7919);
        let bassPhase = 0, arpPhase = 0, padPhase1 = 0, padPhase2 = 0;
        let lpBass = 0, lpArp = 0;

        for (let f = 0; f < totalFrames; ++f) {
            const t = f / sr;
            const beatPos = t / spb;
            const barIdx = Math.floor(beatPos / 4.0) % 4;
            const step16 = Math.floor(beatPos * 4.0) % 16;
            const stepFrac = (beatPos * 4.0) - Math.floor(beatPos * 4.0);
            const beatFrac = beatPos - Math.floor(beatPos);

            const bassMidi = BASS_PROG[style][barIdx];
            const arpMidi  = bassMidi + 12 + ARP_OFFSETS[style][step16 % 4];
            bassPhase += midiToFreq(bassMidi) / sr;
            arpPhase  += midiToFreq(arpMidi)  / sr;
            padPhase1 += midiToFreq(bassMidi + 12) / sr;
            padPhase2 += midiToFreq(bassMidi + (style === 4 ? 16 : 15)) / sr;

            const bassEnv = (style === 0 || style === 5) ? 0.55 : Math.exp(-stepFrac * (style === 2 ? 3.2 : 4.2));
            const rawBass = style === 2
                ? (0.75 * oscSaw(bassPhase) + 0.35 * oscSquare(bassPhase * 0.5))
                : (0.65 * oscSaw(bassPhase) + 0.45 * Math.sin(TWO_PI * bassPhase));
            lpBass += (rawBass - lpBass) * (style === 2 ? 0.14 : 0.09);
            const bassSig = lpBass * bassEnv * ((style === 0 || style === 5) ? 0.24 : 0.34);

            const arpGate = style === 0 ? (step16 % 2 === 0) : (style === 2 ? (step16 % 4 === 0 || step16 % 4 === 2) : true);
            const arpEnv  = arpGate ? Math.exp(-stepFrac * (style === 3 ? 5.2 : 3.8)) : 0;
            const rawArp  = style === 3 ? oscSquare(arpPhase) : oscTri(arpPhase);
            lpArp += (rawArp - lpArp) * 0.18;
            const arpSig = lpArp * arpEnv * (style === 5 ? 0.08 : 0.16);

            const padL = (Math.sin(TWO_PI * padPhase1) + 0.6 * Math.sin(TWO_PI * padPhase2)) * 0.10;
            const padR = (Math.sin(TWO_PI * padPhase1 * 1.003) + 0.6 * Math.sin(TWO_PI * padPhase2 * 0.997)) * 0.10;

            let drumSig = 0;
            if (style >= 1 && style <= 3) {
                const bib = Math.floor(beatPos) % 4;
                if ((style === 3 || bib === 0 || bib === 2) && beatFrac < 0.28) {
                    const kt = beatFrac * spb;
                    const kf = 128.0 * Math.exp(-kt * 24.0) + 42.0;
                    drumSig += Math.sin(TWO_PI * kf * kt) * Math.exp(-kt * 16.0) * 0.38;
                }
                if ((bib === 1 || bib === 3) && beatFrac < 0.22) {
                    const st = beatFrac * spb;
                    const n = rng();
                    if (style === 2) {
                        const cl = Math.sin(TWO_PI * 415 * st) * 0.5 + Math.sin(TWO_PI * 698 * st) * 0.5;
                        drumSig += (cl * 0.55 + n * 0.35) * Math.exp(-st * 18.0) * 0.28;
                    } else {
                        drumSig += n * Math.exp(-st * 22.0) * 0.22;
                    }
                }
                if (step16 % 2 === 1 && stepFrac < 0.30) {
                    drumSig += rng() * Math.exp(-stepFrac * 14.0) * 0.08;
                }
            }

            let edge = 1.0;
            if (f < 64) edge = f / 64.0;
            else if (f + 64 >= totalFrames) edge = (totalFrames - 1 - f) / 64.0;

            const panL = (step16 % 2 === 0) ? 1.12 : 0.88;
            const panR = (step16 % 2 === 0) ? 0.88 : 1.12;
            chL[f] = Math.tanh((bassSig + padL + arpSig * panL + drumSig) * edge);
            chR[f] = Math.tanh((bassSig + padR + arpSig * panR + drumSig) * edge);
        }
        return buf;
    }

    synthSfx(sfx) {
        const sr = this.ctx.sampleRate;
        const durs = [
            0.16, 0.19, 0.11, 0.28, 0.06, 0.28, 0.36, 0.40, 0.32, 0.36,
            0.42, 0.34, 0.26, 0.32, 0.34, 0.24, 0.18, 0.55, 0.22, 0.24,
            0.18, 0.34, 0.07, 0.16, 0.38, 0.65, 0.65
        ];
        const dur = durs[sfx] || 0.16;
        const frames = Math.floor(dur * sr);
        const buf = this.ctx.createBuffer(1, frames, sr);
        const data = buf.getChannelData(0);
        const rng = makeRng(1337 + sfx * 3571);
        let phase = 0, lp = 0;

        for (let f = 0; f < frames; ++f) {
            const t = f / sr;
            const u = t / dur;
            const att = Math.min(1.0, t / 0.008);
            const dec = Math.max(0.0, 1.0 - u);
            let s = 0;

            switch (sfx) {
                case SoundEffect.PlayerJump:
                    phase += (220 + 360 * u) / sr;
                    s = (0.7 * Math.sin(TWO_PI * phase) + 0.3 * oscTri(phase)) * att * dec * 0.55;
                    break;
                case SoundEffect.PlayerWallJump:
                    phase += (320 + 540 * u) / sr;
                    s = (0.65 * oscTri(phase) + 0.14 * oscSquare(phase * 1.5)) * att * dec * 0.60;
                    break;
                case SoundEffect.PlayerLand:
                    phase += (110 * Math.exp(-u * 5) + 38) / sr;
                    s = (Math.sin(TWO_PI * phase) * 0.8 + rng() * 0.25 * Math.exp(-u * 9)) * att * dec * 0.60;
                    break;
                case SoundEffect.PlayerSlide:
                    lp += (rng() - lp) * (0.28 - 0.18 * u);
                    phase += (160 - 70 * u) / sr;
                    s = (lp * 0.65 + Math.sin(TWO_PI * phase) * 0.22) * att * dec * 0.52;
                    break;
                case SoundEffect.PlayerFootstep:
                    lp += (rng() - lp) * 0.20;
                    s = lp * att * Math.exp(-u * 6.5) * 0.24;
                    break;
                case SoundEffect.CollectShard:
                    phase += (u < 0.45 ? 740 : 1108.7) / sr;
                    s = (0.7 * Math.sin(TWO_PI * phase) + 0.3 * oscTri(phase * 2)) * att * dec * 0.58;
                    break;
                case SoundEffect.CollectCore:
                    phase += (u < 0.33 ? 523.25 : (u < 0.66 ? 659.25 : 1046.5)) / sr;
                    s = (0.75 * Math.sin(TWO_PI * phase) + 0.25 * oscTri(phase * 1.5)) * att * dec * 0.62;
                    break;
                case SoundEffect.CollectKey:
                    phase += (u < 0.30 ? 587.33 : (u < 0.60 ? 880 : 1174.66)) / sr;
                    s = (0.6 * Math.sin(TWO_PI * phase) + 0.4 * oscTri(phase * 2)) * att * dec * 0.64;
                    break;
                case SoundEffect.PlayerDamage:
                case SoundEffect.DroneStrike:
                    phase += (240 * Math.exp(-u * 4) + 55) / sr;
                    s = (oscSaw(phase) * 0.55 + rng() * 0.45) * att * dec * 0.72;
                    break;
                case SoundEffect.PlayerRespawn:
                    phase += (280 + 680 * u * u) / sr;
                    s = (0.7 * Math.sin(TWO_PI * phase) + 0.3 * oscTri(phase * 2)) * att * dec * 0.52;
                    break;
                case SoundEffect.CheckpointActivate:
                    phase += (u < 0.33 ? 440 : (u < 0.66 ? 659.25 : 880)) / sr;
                    s = (0.75 * Math.sin(TWO_PI * phase) + 0.25 * oscTri(phase * 2)) * att * dec * 0.56;
                    break;
                case SoundEffect.MovingPlatformHum:
                    phase += (120 + 35 * Math.sin(u * TWO_PI)) / sr;
                    s = oscTri(phase) * att * dec * 0.24;
                    break;
                case SoundEffect.CollapsingCrack: {
                    const n = rng();
                    lp += (n - lp) * 0.42;
                    const pulse = ((u * 4) % 1) < 0.35 ? 1.0 : 0.25;
                    s = lp * pulse * att * dec * 0.62;
                    break;
                }
                case SoundEffect.SteamVentBurst: {
                    const n = rng();
                    lp += (n - lp) * 0.32;
                    s = (n - lp * 0.4) * att * dec * 0.46;
                    break;
                }
                case SoundEffect.SteamBoostLaunch:
                    lp += (rng() - lp) * 0.36;
                    phase += (240 + 520 * u) / sr;
                    s = (lp * 0.45 + Math.sin(TWO_PI * phase) * 0.55) * att * dec * 0.62;
                    break;
                case SoundEffect.LaserActivate:
                    phase += (680 + 260 * u) / sr;
                    s = (oscSaw(phase) * 0.45 + Math.sin(TWO_PI * phase * 0.5) * 0.55) * att * dec * 0.36;
                    break;
                case SoundEffect.LaserDeactivate:
                    phase += (520 - 300 * u) / sr;
                    s = oscTri(phase) * att * dec * 0.30;
                    break;
                case SoundEffect.ExtractionActivate:
                case SoundEffect.VictorySting: {
                    const hz3 = u < 0.45 ? 783.99 : 1046.5;
                    s = (Math.sin(TWO_PI * 523.25 * t) * 0.35 + Math.sin(TWO_PI * 659.25 * t) * 0.30 + Math.sin(TWO_PI * hz3 * t) * 0.35) * att * dec * 0.68;
                    break;
                }
                case SoundEffect.DroneLockWarning:
                    phase += 980 / sr;
                    s = (u < 0.35 || (u > 0.55 && u < 0.90)) ? oscSquare(phase) * 0.28 * att : 0;
                    break;
                case SoundEffect.DroneAttackLaunch:
                    phase += (1040 * Math.exp(-u * 3.8) + 180) / sr;
                    s = (oscSaw(phase) * 0.55 + Math.sin(TWO_PI * phase) * 0.45) * att * dec * 0.60;
                    break;
                case SoundEffect.DroneProjectileImpact:
                    phase += (420 * Math.exp(-u * 6) + 90) / sr;
                    s = (rng() * 0.55 + oscSquare(phase) * 0.30) * att * dec * 0.52;
                    break;
                case SoundEffect.UiNavigate:
                    phase += 620 / sr;
                    s = Math.sin(TWO_PI * phase) * att * dec * 0.35;
                    break;
                case SoundEffect.UiConfirm:
                    phase += (u < 0.45 ? 587.33 : 880) / sr;
                    s = Math.sin(TWO_PI * phase) * att * dec * 0.48;
                    break;
                case SoundEffect.MissionStart:
                    phase += (329.63 + 440 * u) / sr;
                    s = (0.65 * oscTri(phase) + 0.35 * Math.sin(TWO_PI * phase * 2)) * att * dec * 0.54;
                    break;
                case SoundEffect.GameOverSting:
                    phase += (u < 0.45 ? 293.66 : (u < 0.72 ? 246.94 : 196)) / sr;
                    s = (0.29 * oscSaw(phase) + 0.55 * Math.sin(TWO_PI * phase)) * att * dec * 0.62;
                    break;
            }
            data[f] = Math.tanh(s);
        }
        return buf;
    }
}
