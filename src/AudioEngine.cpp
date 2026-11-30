#include "AudioEngine.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

namespace Rooftop {

namespace {
    constexpr double AUDIO_TWO_PI = 6.28318530717958647692;

    float clamp01(float v) {
        return std::max(0.0f, std::min(1.0f, v));
    }

    float midiToFreq(int midiNote) {
        return 440.0f * std::pow(2.0f, static_cast<float>(midiNote - 69) / 12.0f);
    }

    float oscSaw(double phase) {
        const double p = phase - std::floor(phase);
        return static_cast<float>(2.0 * p - 1.0);
    }

    float oscSquare(double phase) {
        const double p = phase - std::floor(phase);
        return (p < 0.5) ? 1.0f : -1.0f;
    }

    float oscTriangle(double phase) {
        const double p = phase - std::floor(phase);
        return static_cast<float>(1.0 - 4.0 * std::fabs(p - 0.5));
    }

    float pseudoNoise(uint32_t& seed) {
        seed = seed * 1664525u + 1013904223u;
        return static_cast<float>(static_cast<int32_t>(seed >> 8) & 0xFFFF) / 32768.0f - 1.0f;
    }
} // namespace

AudioEngine::AudioEngine()
    : m_initialized(false),
      m_hardwareActive(false),
      m_stopRequested(false),
      m_paused(false),
      m_muted(false),
      m_masterVolume(0.80f),
      m_musicVolume(0.65f),
      m_sfxVolume(0.85f),
      m_totalSfxTriggered(0),
      m_currentTrack(MusicTrack::None),
      m_musicCursor(0),
      m_pauseDuckGain(1.0f),
      m_droneIntensity(0.0f),
      m_droneAlert(false),
      m_dronePhase1(0.0),
      m_dronePhase2(0.0),
      m_mixerTimeSec(0.0),
      m_waveOutHandle(nullptr) {
    for (int i = 0; i < static_cast<int>(SoundEffect::Count); ++i) {
        m_lastSfxTriggerTime[i] = -10.0;
    }
}

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::init(bool enableHardware) {
    if (m_initialized) {
        return true;
    }

    synthesizeAllAssets();

    {
        std::lock_guard<std::mutex> lock(m_mixMutex);
        m_currentTrack   = MusicTrack::None;
        m_musicCursor    = 0;
        m_pauseDuckGain  = 1.0f;
        m_droneIntensity = 0.0f;
        m_droneAlert     = false;
        m_dronePhase1    = 0.0;
        m_dronePhase2    = 0.0;
        m_mixerTimeSec   = 0.0;
        for (int i = 0; i < MAX_SFX_VOICES; ++i) {
            m_voices[i].active = false;
        }
        for (int i = 0; i < static_cast<int>(SoundEffect::Count); ++i) {
            m_lastSfxTriggerTime[i] = -10.0;
        }
    }

    m_stopRequested.store(false);
    m_hardwareActive.store(false);
    m_initialized = true;

#ifdef _WIN32
    if (enableHardware) {
        WAVEFORMATEX wfx;
        std::memset(&wfx, 0, sizeof(wfx));
        wfx.wFormatTag      = WAVE_FORMAT_PCM;
        wfx.nChannels       = static_cast<WORD>(CHANNELS);
        wfx.nSamplesPerSec  = static_cast<DWORD>(SAMPLE_RATE);
        wfx.wBitsPerSample  = 16;
        wfx.nBlockAlign     = static_cast<WORD>(wfx.nChannels * (wfx.wBitsPerSample / 8));
        wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

        HWAVEOUT hwo = nullptr;
        if (waveOutOpen(&hwo, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
            m_waveOutHandle = static_cast<void*>(hwo);
            m_hardwareActive.store(true);
            m_audioThread = std::thread(&AudioEngine::audioThreadLoop, this);
        }
    }
#else
    (void)enableHardware;
#endif

    return true;
}

void AudioEngine::shutdown() {
    if (!m_initialized) {
        return;
    }

    m_stopRequested.store(true);
    if (m_audioThread.joinable()) {
        m_audioThread.join();
    }

#ifdef _WIN32
    if (m_waveOutHandle != nullptr) {
        HWAVEOUT hwo = static_cast<HWAVEOUT>(m_waveOutHandle);
        waveOutReset(hwo);
        waveOutClose(hwo);
        m_waveOutHandle = nullptr;
    }
#endif

    m_hardwareActive.store(false);
    m_initialized = false;
}

void AudioEngine::audioThreadLoop() {
#ifdef _WIN32
    HWAVEOUT hwo = static_cast<HWAVEOUT>(m_waveOutHandle);
    if (hwo == nullptr) {
        return;
    }

    std::vector<int16_t> pcmBlocks[NUM_WAVE_BUFFERS];
    WAVEHDR headers[NUM_WAVE_BUFFERS];

    for (int i = 0; i < NUM_WAVE_BUFFERS; ++i) {
        pcmBlocks[i].assign(static_cast<size_t>(BUFFER_FRAMES * CHANNELS), 0);
        std::memset(&headers[i], 0, sizeof(WAVEHDR));
        headers[i].lpData         = reinterpret_cast<LPSTR>(pcmBlocks[i].data());
        headers[i].dwBufferLength = static_cast<DWORD>(pcmBlocks[i].size() * sizeof(int16_t));
        waveOutPrepareHeader(hwo, &headers[i], sizeof(WAVEHDR));
        renderMixBuffer(pcmBlocks[i].data(), BUFFER_FRAMES);
        waveOutWrite(hwo, &headers[i], sizeof(WAVEHDR));
    }

    while (!m_stopRequested.load()) {
        bool submittedAny = false;
        for (int i = 0; i < NUM_WAVE_BUFFERS; ++i) {
            if ((headers[i].dwFlags & WHDR_DONE) != 0) {
                renderMixBuffer(pcmBlocks[i].data(), BUFFER_FRAMES);
                waveOutWrite(hwo, &headers[i], sizeof(WAVEHDR));
                submittedAny = true;
            }
        }
        if (!submittedAny) {
            std::this_thread::sleep_for(std::chrono::milliseconds(6));
        }
    }

    waveOutReset(hwo);
    for (int i = 0; i < NUM_WAVE_BUFFERS; ++i) {
        waveOutUnprepareHeader(hwo, &headers[i], sizeof(WAVEHDR));
    }
#endif
}

void AudioEngine::playMusic(MusicTrack track, bool forceRestart) {
    std::lock_guard<std::mutex> lock(m_mixMutex);
    if (track == m_currentTrack && !forceRestart) {
        return; // Deduplicated: never restart on per-frame calls
    }
    m_currentTrack = track;
    m_musicCursor  = 0;
}

void AudioEngine::stopMusic() {
    std::lock_guard<std::mutex> lock(m_mixMutex);
    m_currentTrack = MusicTrack::None;
    m_musicCursor  = 0;
}

void AudioEngine::setPaused(bool paused) {
    m_paused.store(paused);
}

MusicTrack AudioEngine::getCurrentTrack() const {
    std::lock_guard<std::mutex> lock(m_mixMutex);
    return m_currentTrack;
}

void AudioEngine::setDroneAmbience(float intensity01, bool alertMode) {
    std::lock_guard<std::mutex> lock(m_mixMutex);
    m_droneIntensity = clamp01(intensity01);
    m_droneAlert     = alertMode;
}

void AudioEngine::setMasterVolume(float volume) {
    m_masterVolume.store(clamp01(volume));
}

void AudioEngine::setMusicVolume(float volume) {
    m_musicVolume.store(clamp01(volume));
}

void AudioEngine::setSfxVolume(float volume) {
    m_sfxVolume.store(clamp01(volume));
}

void AudioEngine::setMuted(bool muted) {
    m_muted.store(muted);
}

void AudioEngine::toggleMute() {
    m_muted.store(!m_muted.load());
}

float AudioEngine::getCooldownSeconds(SoundEffect sfx) const {
    switch (sfx) {
        case SoundEffect::PlayerFootstep:        return 0.21f;
        case SoundEffect::MovingPlatformHum:     return 0.90f;
        case SoundEffect::PlayerSlide:           return 0.28f;
        case SoundEffect::PlayerLand:            return 0.14f;
        case SoundEffect::SteamVentBurst:        return 0.45f;
        case SoundEffect::SteamBoostLaunch:      return 0.25f;
        case SoundEffect::LaserActivate:         return 0.30f;
        case SoundEffect::LaserDeactivate:       return 0.30f;
        case SoundEffect::CollapsingCrack:       return 0.22f;
        case SoundEffect::DroneLockWarning:      return 0.38f;
        case SoundEffect::DroneProjectileImpact: return 0.15f;
        case SoundEffect::UiNavigate:            return 0.05f;
        default:                                 return 0.06f;
    }
}

bool AudioEngine::playSfx(SoundEffect sfx, float gain, float pan) {
    if (!m_initialized) {
        return false;
    }
    const int idx = static_cast<int>(sfx);
    if (idx < 0 || idx >= static_cast<int>(SoundEffect::Count)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(m_mixMutex);
    if (m_sfxBuffers[idx].samples.empty()) {
        return false;
    }

    const double cooldown = static_cast<double>(getCooldownSeconds(sfx));
    if ((m_mixerTimeSec - m_lastSfxTriggerTime[idx]) < cooldown) {
        return false; // Anti-spam guard prevents frame-by-frame overlap storms
    }
    m_lastSfxTriggerTime[idx] = m_mixerTimeSec;

    // Find an inactive voice or steal the oldest furthest-along voice
    int slot = -1;
    size_t maxCursor = 0;
    int stealSlot = 0;
    for (int i = 0; i < MAX_SFX_VOICES; ++i) {
        if (!m_voices[i].active) {
            slot = i;
            break;
        }
        if (m_voices[i].cursor >= maxCursor) {
            maxCursor = m_voices[i].cursor;
            stealSlot = i;
        }
    }
    if (slot < 0) {
        slot = stealSlot;
    }

    const float clampedGain = std::max(0.0f, std::min(1.5f, gain));
    const float clampedPan  = std::max(-1.0f, std::min(1.0f, pan));
    const float leftPan     = std::sqrt(0.5f * (1.0f - clampedPan));
    const float rightPan    = std::sqrt(0.5f * (1.0f + clampedPan));

    m_voices[slot].active = true;
    m_voices[slot].sfx    = sfx;
    m_voices[slot].cursor = 0;
    m_voices[slot].gainL  = clampedGain * leftPan;
    m_voices[slot].gainR  = clampedGain * rightPan;
    m_totalSfxTriggered.fetch_add(1);
    return true;
}

int AudioEngine::getActiveSfxVoiceCount() const {
    std::lock_guard<std::mutex> lock(m_mixMutex);
    int count = 0;
    for (int i = 0; i < MAX_SFX_VOICES; ++i) {
        if (m_voices[i].active) {
            ++count;
        }
    }
    return count;
}

size_t AudioEngine::getMusicCursorFrame() const {
    std::lock_guard<std::mutex> lock(m_mixMutex);
    return m_musicCursor;
}

size_t AudioEngine::getTrackFrameCount(MusicTrack track) const {
    const int idx = static_cast<int>(track);
    if (idx <= 0 || idx >= 7) {
        return 0;
    }
    return m_musicTracks[idx].samples.size() / 2;
}

void AudioEngine::renderMixBuffer(int16_t* outInterleavedStereo, int frameCount) {
    if (outInterleavedStereo == nullptr || frameCount <= 0) {
        return;
    }

    const bool muted   = m_muted.load();
    const bool paused  = m_paused.load();
    const float master = muted ? 0.0f : m_masterVolume.load();
    const float musVol = m_musicVolume.load();
    const float sfxVol = m_sfxVolume.load();

    std::lock_guard<std::mutex> lock(m_mixMutex);

    const int trackIdx = static_cast<int>(m_currentTrack);
    const bool hasTrack = (trackIdx > 0 && trackIdx < 7 && !m_musicTracks[trackIdx].samples.empty());
    const size_t trackFrames = hasTrack ? (m_musicTracks[trackIdx].samples.size() / 2) : 0;

    const float targetPauseDuck = paused ? 0.26f : 1.0f;
    const float dtSample = 1.0f / static_cast<float>(SAMPLE_RATE);

    for (int f = 0; f < frameCount; ++f) {
        m_mixerTimeSec += static_cast<double>(dtSample);
        m_pauseDuckGain += (targetPauseDuck - m_pauseDuckGain) * 0.0025f;

        float mixL = 0.0f;
        float mixR = 0.0f;

        // 1. Background Music Stream (continuous looping when playing, smoothly ducked when paused)
        if (hasTrack && trackFrames > 0) {
            const float mg = musVol * m_pauseDuckGain;
            mixL += m_musicTracks[trackIdx].samples[m_musicCursor * 2]     * mg;
            mixR += m_musicTracks[trackIdx].samples[m_musicCursor * 2 + 1] * mg;
            if (!paused) {
                ++m_musicCursor;
                if (m_musicCursor >= trackFrames) {
                    m_musicCursor = m_musicTracks[trackIdx].loops ? 0 : (trackFrames - 1);
                }
            }
        }

        // 2. Continuous subtle NEXUS Drone hover turbine ambience (active only during unpaused gameplay)
        if (!paused && m_droneIntensity > 0.01f) {
            const double baseHz = m_droneAlert ? 132.0 : 92.0;
            const double modHz  = m_droneAlert ? 8.5 : 4.2;
            m_dronePhase1 += baseHz * static_cast<double>(dtSample);
            m_dronePhase2 += modHz  * static_cast<double>(dtSample);
            if (m_dronePhase1 >= 1.0) m_dronePhase1 -= 1.0;
            if (m_dronePhase2 >= 1.0) m_dronePhase2 -= 1.0;

            const float lfo = 0.72f + 0.28f * static_cast<float>(std::sin(AUDIO_TWO_PI * m_dronePhase2));
            const float hum = (0.55f * static_cast<float>(std::sin(AUDIO_TWO_PI * m_dronePhase1))
                             + 0.30f * oscTriangle(m_dronePhase1 * 2.0)) * lfo;
            const float dg  = m_droneIntensity * sfxVol * 0.14f;
            mixL += hum * dg * 1.08f;
            mixR += hum * dg * 0.92f;
        }

        // 3. Polyphonic Event-Driven SFX Voices
        for (int v = 0; v < MAX_SFX_VOICES; ++v) {
            if (!m_voices[v].active) {
                continue;
            }
            const int sIdx = static_cast<int>(m_voices[v].sfx);
            const PcmBuffer& buf = m_sfxBuffers[sIdx];
            if (m_voices[v].cursor >= buf.samples.size()) {
                m_voices[v].active = false;
                continue;
            }
            const float sample = buf.samples[m_voices[v].cursor++];
            mixL += sample * m_voices[v].gainL * sfxVol;
            mixR += sample * m_voices[v].gainR * sfxVol;
            if (m_voices[v].cursor >= buf.samples.size()) {
                m_voices[v].active = false;
            }
        }

        // 4. Master Gain + Soft Limiter (tanh prevents digital clipping on dense overlaps)
        const float outL = std::tanh(mixL * master);
        const float outR = std::tanh(mixR * master);

        outInterleavedStereo[f * 2]     = static_cast<int16_t>(std::max(-32767.0f, std::min(32767.0f, outL * 32767.0f)));
        outInterleavedStereo[f * 2 + 1] = static_cast<int16_t>(std::max(-32767.0f, std::min(32767.0f, outR * 32767.0f)));
    }
}

void AudioEngine::synthesizeAllAssets() {
    // Original procedural cyberpunk music loops (zero external copyrighted audio)
    synthesizeMusicTrack(MusicTrack::MainMenu,            104.0f, 4, 0);
    synthesizeMusicTrack(MusicTrack::NeonDistrict,        124.0f, 4, 1);
    synthesizeMusicTrack(MusicTrack::IndustrialWasteland, 112.0f, 4, 2);
    synthesizeMusicTrack(MusicTrack::NexusSpire,          136.0f, 4, 3);
    synthesizeMusicTrack(MusicTrack::Victory,             116.0f, 2, 4);
    synthesizeMusicTrack(MusicTrack::GameOver,             84.0f, 2, 5);

    for (int i = 0; i < static_cast<int>(SoundEffect::Count); ++i) {
        synthesizeSfx(static_cast<SoundEffect>(i));
    }
}

void AudioEngine::synthesizeMusicTrack(MusicTrack track, float bpm, int bars, int style) {
    const int idx = static_cast<int>(track);
    const double secondsPerBeat = 60.0 / static_cast<double>(bpm);
    const double totalSeconds   = secondsPerBeat * 4.0 * static_cast<double>(bars);
    const size_t totalFrames    = static_cast<size_t>(totalSeconds * static_cast<double>(SAMPLE_RATE));

    PcmBuffer& out = m_musicTracks[idx];
    out.stereo = true;
    out.loops  = true;
    out.samples.assign(totalFrames * 2, 0.0f);

    // Distinct 4-bar chord/bass progressions per theme
    static const int BASS_PROG[6][4] = {
        { 38, 36, 34, 33 }, // MainMenu: Dm - C - Bb - A
        { 33, 29, 31, 28 }, // NeonDistrict: Am - F - G - Em
        { 28, 31, 26, 24 }, // IndustrialWasteland: Em - G - D - C
        { 36, 32, 34, 31 }, // NexusSpire: Cm - Ab - Bb - G
        { 36, 43, 45, 41 }, // Victory: C - G - Am - F
        { 33, 29, 28, 28 }  // GameOver: Am - Fm - Em - Em
    };
    static const int ARP_OFFSETS[6][4] = {
        { 12, 15, 19, 22 },
        { 12, 15, 19, 24 },
        { 12, 19, 24, 15 },
        { 12, 15, 19, 23 },
        { 12, 16, 19, 24 },
        { 12, 15, 19, 12 }
    };

    const int s = std::max(0, std::min(5, style));
    uint32_t rng = 9001u + static_cast<uint32_t>(s) * 7919u;
    double bassPhase = 0.0;
    double arpPhase  = 0.0;
    double padPhase1 = 0.0;
    double padPhase2 = 0.0;
    float lpBass     = 0.0f;
    float lpArp      = 0.0f;

    for (size_t f = 0; f < totalFrames; ++f) {
        const double t        = static_cast<double>(f) / static_cast<double>(SAMPLE_RATE);
        const double beatPos  = t / secondsPerBeat;
        const int    barIdx   = static_cast<int>(beatPos / 4.0) % 4;
        const int    step16   = static_cast<int>(beatPos * 4.0) % 16;
        const double stepFrac = (beatPos * 4.0) - std::floor(beatPos * 4.0);
        const double beatFrac = beatPos - std::floor(beatPos);

        const int bassMidi = BASS_PROG[s][barIdx];
        const int arpMidi  = bassMidi + 12 + ARP_OFFSETS[s][step16 % 4];
        const float bassHz = midiToFreq(bassMidi);
        const float arpHz  = midiToFreq(arpMidi);
        const float padHz1 = midiToFreq(bassMidi + 12);
        const float padHz2 = midiToFreq(bassMidi + ((s == 4) ? 16 : 15));

        bassPhase += static_cast<double>(bassHz) / static_cast<double>(SAMPLE_RATE);
        arpPhase  += static_cast<double>(arpHz)  / static_cast<double>(SAMPLE_RATE);
        padPhase1 += static_cast<double>(padHz1) / static_cast<double>(SAMPLE_RATE);
        padPhase2 += static_cast<double>(padHz2) / static_cast<double>(SAMPLE_RATE);

        // Bass synth voice with rhythmic 16th/8th envelope
        const float bassEnv = (s == 0 || s == 5)
                                  ? 0.55f
                                  : static_cast<float>(std::exp(-stepFrac * ((s == 2) ? 3.2 : 4.2)));
        const float rawBass = (s == 2)
                                  ? (0.75f * oscSaw(bassPhase) + 0.35f * oscSquare(bassPhase * 0.5))
                                  : (0.65f * oscSaw(bassPhase) + 0.45f * static_cast<float>(std::sin(AUDIO_TWO_PI * bassPhase)));
        lpBass += (rawBass - lpBass) * ((s == 2) ? 0.14f : 0.09f);
        const float bassSig = lpBass * bassEnv * ((s == 0 || s == 5) ? 0.24f : 0.34f);

        // Synth arpeggio / lead
        const bool arpGate = (s == 0) ? (step16 % 2 == 0) : (s == 2 ? (step16 % 4 == 0 || step16 % 4 == 2) : true);
        const float arpEnv = arpGate ? static_cast<float>(std::exp(-stepFrac * ((s == 3) ? 5.2 : 3.8))) : 0.0f;
        const float rawArp = (s == 3) ? oscSquare(arpPhase) : oscTriangle(arpPhase);
        lpArp += (rawArp - lpArp) * 0.18f;
        const float arpSig = lpArp * arpEnv * ((s == 5) ? 0.08f : 0.16f);

        // Warm stereo cyberpunk pad
        const float padL = (static_cast<float>(std::sin(AUDIO_TWO_PI * padPhase1)) +
                            0.6f * static_cast<float>(std::sin(AUDIO_TWO_PI * padPhase2))) * 0.10f;
        const float padR = (static_cast<float>(std::sin(AUDIO_TWO_PI * padPhase1 * 1.003)) +
                            0.6f * static_cast<float>(std::sin(AUDIO_TWO_PI * padPhase2 * 0.997))) * 0.10f;

        // Synthesized drums (Kick on beats 0,2 or 4-on-floor; snare/anvil on 1,3; hi-hat on 8ths)
        float drumSig = 0.0f;
        if (s >= 1 && s <= 3) {
            const int beatInBar = static_cast<int>(beatPos) % 4;
            const bool kickHit  = (s == 3) ? true : (beatInBar == 0 || beatInBar == 2);
            if (kickHit && beatFrac < 0.28) {
                const double kt = beatFrac * secondsPerBeat;
                const double kFreq = 128.0 * std::exp(-kt * 24.0) + 42.0;
                drumSig += static_cast<float>(std::sin(AUDIO_TWO_PI * kFreq * kt) * std::exp(-kt * 16.0)) * 0.38f;
            }
            if ((beatInBar == 1 || beatInBar == 3) && beatFrac < 0.22) {
                const double st = beatFrac * secondsPerBeat;
                const float n = pseudoNoise(rng);
                if (s == 2) {
                    // Metallic industrial anvil clang
                    const float clang = static_cast<float>(std::sin(AUDIO_TWO_PI * 415.0 * st) * 0.5 +
                                                           std::sin(AUDIO_TWO_PI * 698.0 * st) * 0.5);
                    drumSig += (clang * 0.55f + n * 0.35f) * static_cast<float>(std::exp(-st * 18.0)) * 0.28f;
                } else {
                    drumSig += n * static_cast<float>(std::exp(-st * 22.0)) * 0.22f;
                }
            }
            if (step16 % 2 == 1 && stepFrac < 0.30) {
                const float n = pseudoNoise(rng);
                drumSig += n * static_cast<float>(std::exp(-stepFrac * 14.0)) * 0.08f;
            }
        }

        // Subtle loop boundary de-click fade (first/last 64 frames)
        float edgeEnv = 1.0f;
        if (f < 64) {
            edgeEnv = static_cast<float>(f) / 64.0f;
        } else if (f + 64 >= totalFrames) {
            edgeEnv = static_cast<float>(totalFrames - 1 - f) / 64.0f;
        }

        const float arpPanL = (step16 % 2 == 0) ? 1.12f : 0.88f;
        const float arpPanR = (step16 % 2 == 0) ? 0.88f : 1.12f;

        out.samples[f * 2]     = (bassSig + padL + arpSig * arpPanL + drumSig) * edgeEnv;
        out.samples[f * 2 + 1] = (bassSig + padR + arpSig * arpPanR + drumSig) * edgeEnv;
    }
}

void AudioEngine::synthesizeSfx(SoundEffect sfx) {
    const int idx = static_cast<int>(sfx);
    PcmBuffer& out = m_sfxBuffers[idx];
    out.stereo = false;
    out.loops  = false;

    double dur = 0.18;
    switch (sfx) {
        case SoundEffect::PlayerJump:            dur = 0.16; break;
        case SoundEffect::PlayerWallJump:        dur = 0.19; break;
        case SoundEffect::PlayerLand:            dur = 0.11; break;
        case SoundEffect::PlayerSlide:           dur = 0.28; break;
        case SoundEffect::PlayerFootstep:        dur = 0.06; break;
        case SoundEffect::CollectShard:          dur = 0.28; break;
        case SoundEffect::CollectCore:           dur = 0.36; break;
        case SoundEffect::CollectKey:            dur = 0.40; break;
        case SoundEffect::PlayerDamage:          dur = 0.32; break;
        case SoundEffect::PlayerRespawn:         dur = 0.36; break;
        case SoundEffect::CheckpointActivate:    dur = 0.42; break;
        case SoundEffect::MovingPlatformHum:     dur = 0.34; break;
        case SoundEffect::CollapsingCrack:       dur = 0.26; break;
        case SoundEffect::SteamVentBurst:        dur = 0.32; break;
        case SoundEffect::SteamBoostLaunch:      dur = 0.34; break;
        case SoundEffect::LaserActivate:         dur = 0.24; break;
        case SoundEffect::LaserDeactivate:       dur = 0.18; break;
        case SoundEffect::ExtractionActivate:    dur = 0.55; break;
        case SoundEffect::DroneLockWarning:      dur = 0.22; break;
        case SoundEffect::DroneAttackLaunch:     dur = 0.24; break;
        case SoundEffect::DroneProjectileImpact: dur = 0.18; break;
        case SoundEffect::DroneStrike:           dur = 0.34; break;
        case SoundEffect::UiNavigate:            dur = 0.07; break;
        case SoundEffect::UiConfirm:             dur = 0.16; break;
        case SoundEffect::MissionStart:          dur = 0.38; break;
        case SoundEffect::VictorySting:          dur = 0.65; break;
        case SoundEffect::GameOverSting:         dur = 0.65; break;
        default:                                 dur = 0.15; break;
    }

    const size_t totalFrames = static_cast<size_t>(dur * static_cast<double>(SAMPLE_RATE));
    out.samples.assign(totalFrames, 0.0f);
    uint32_t rng = 1337u + static_cast<uint32_t>(idx) * 3571u;
    double phase = 0.0;
    float lp = 0.0f;

    for (size_t f = 0; f < totalFrames; ++f) {
        const double t = static_cast<double>(f) / static_cast<double>(SAMPLE_RATE);
        const double u = t / dur;
        const float attack = static_cast<float>(std::min(1.0, t / 0.008));
        const float decay  = static_cast<float>(std::max(0.0, 1.0 - u));
        float sample = 0.0f;

        switch (sfx) {
            case SoundEffect::PlayerJump: {
                const double hz = 220.0 + 360.0 * u;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.7f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) + 0.3f * oscTriangle(phase)) * attack * decay * 0.55f;
                break;
            }
            case SoundEffect::PlayerWallJump: {
                const double hz = 320.0 + 540.0 * u;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.65f * oscTriangle(phase) + 0.35f * oscSquare(phase * 1.5) * 0.4f) * attack * decay * 0.60f;
                break;
            }
            case SoundEffect::PlayerLand: {
                const double hz = 110.0 * std::exp(-u * 5.0) + 38.0;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                const float thump = static_cast<float>(std::sin(AUDIO_TWO_PI * phase));
                const float grit  = pseudoNoise(rng) * 0.25f * static_cast<float>(std::exp(-u * 9.0));
                sample = (thump * 0.8f + grit) * attack * decay * 0.60f;
                break;
            }
            case SoundEffect::PlayerSlide: {
                const float n = pseudoNoise(rng);
                lp += (n - lp) * (0.28f - 0.18f * static_cast<float>(u));
                phase += (160.0 - 70.0 * u) / static_cast<double>(SAMPLE_RATE);
                sample = (lp * 0.65f + static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) * 0.22f) * attack * decay * 0.52f;
                break;
            }
            case SoundEffect::PlayerFootstep: {
                const float n = pseudoNoise(rng);
                lp += (n - lp) * 0.20f;
                sample = lp * attack * static_cast<float>(std::exp(-u * 6.5)) * 0.24f;
                break;
            }
            case SoundEffect::CollectShard: {
                const double hz = (u < 0.45) ? 740.0 : 1108.7;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.7f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) + 0.3f * oscTriangle(phase * 2.0)) * attack * decay * 0.58f;
                break;
            }
            case SoundEffect::CollectCore: {
                const double hz = (u < 0.33) ? 523.25 : ((u < 0.66) ? 659.25 : 1046.5);
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.75f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) + 0.25f * oscTriangle(phase * 1.5)) * attack * decay * 0.62f;
                break;
            }
            case SoundEffect::CollectKey: {
                const double hz = (u < 0.30) ? 587.33 : ((u < 0.60) ? 880.0 : 1174.66);
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.6f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) + 0.4f * oscTriangle(phase * 2.0)) * attack * decay * 0.64f;
                break;
            }
            case SoundEffect::PlayerDamage:
            case SoundEffect::DroneStrike: {
                const double hz = 240.0 * std::exp(-u * 4.0) + 55.0;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                const float n = pseudoNoise(rng);
                sample = (oscSaw(phase) * 0.55f + n * 0.45f) * attack * decay * 0.72f;
                break;
            }
            case SoundEffect::PlayerRespawn: {
                const double hz = 280.0 + 680.0 * u * u;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.7f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) + 0.3f * oscTriangle(phase * 2.0)) * attack * decay * 0.52f;
                break;
            }
            case SoundEffect::CheckpointActivate: {
                const double hz = (u < 0.33) ? 440.0 : ((u < 0.66) ? 659.25 : 880.0);
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.75f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) + 0.25f * oscTriangle(phase * 2.0)) * attack * decay * 0.56f;
                break;
            }
            case SoundEffect::MovingPlatformHum: {
                phase += (120.0 + 35.0 * std::sin(u * AUDIO_TWO_PI)) / static_cast<double>(SAMPLE_RATE);
                sample = oscTriangle(phase) * attack * decay * 0.24f;
                break;
            }
            case SoundEffect::CollapsingCrack: {
                const float n = pseudoNoise(rng);
                const float pulse = (std::fmod(u * 4.0, 1.0) < 0.35) ? 1.0f : 0.25f;
                lp += (n - lp) * 0.42f;
                sample = lp * pulse * attack * decay * 0.62f;
                break;
            }
            case SoundEffect::SteamVentBurst: {
                const float n = pseudoNoise(rng);
                lp += (n - lp) * 0.32f;
                sample = (n - lp * 0.4f) * attack * decay * 0.46f;
                break;
            }
            case SoundEffect::SteamBoostLaunch: {
                const float n = pseudoNoise(rng);
                lp += (n - lp) * 0.36f;
                phase += (240.0 + 520.0 * u) / static_cast<double>(SAMPLE_RATE);
                sample = (lp * 0.45f + static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) * 0.55f) * attack * decay * 0.62f;
                break;
            }
            case SoundEffect::LaserActivate: {
                phase += (680.0 + 260.0 * u) / static_cast<double>(SAMPLE_RATE);
                sample = (oscSaw(phase) * 0.45f + static_cast<float>(std::sin(AUDIO_TWO_PI * phase * 0.5)) * 0.55f) * attack * decay * 0.36f;
                break;
            }
            case SoundEffect::LaserDeactivate: {
                phase += (520.0 - 300.0 * u) / static_cast<double>(SAMPLE_RATE);
                sample = oscTriangle(phase) * attack * decay * 0.30f;
                break;
            }
            case SoundEffect::ExtractionActivate:
            case SoundEffect::VictorySting: {
                const double hz1 = 523.25;
                const double hz2 = 659.25;
                const double hz3 = (u < 0.45) ? 783.99 : 1046.50;
                const float chord = static_cast<float>(
                    std::sin(AUDIO_TWO_PI * hz1 * t) * 0.35 +
                    std::sin(AUDIO_TWO_PI * hz2 * t) * 0.30 +
                    std::sin(AUDIO_TWO_PI * hz3 * t) * 0.35);
                sample = chord * attack * decay * 0.68f;
                break;
            }
            case SoundEffect::DroneLockWarning: {
                const bool beep = (u < 0.35 || (u > 0.55 && u < 0.90));
                phase += 980.0 / static_cast<double>(SAMPLE_RATE);
                sample = beep ? (oscSquare(phase) * 0.28f * attack) : 0.0f;
                break;
            }
            case SoundEffect::DroneAttackLaunch: {
                const double hz = 1040.0 * std::exp(-u * 3.8) + 180.0;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (oscSaw(phase) * 0.55f + static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) * 0.45f) * attack * decay * 0.60f;
                break;
            }
            case SoundEffect::DroneProjectileImpact: {
                const float n = pseudoNoise(rng);
                phase += (420.0 * std::exp(-u * 6.0) + 90.0) / static_cast<double>(SAMPLE_RATE);
                sample = (n * 0.55f + oscSquare(phase) * 0.30f) * attack * decay * 0.52f;
                break;
            }
            case SoundEffect::UiNavigate: {
                phase += 620.0 / static_cast<double>(SAMPLE_RATE);
                sample = static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) * attack * decay * 0.35f;
                break;
            }
            case SoundEffect::UiConfirm: {
                const double hz = (u < 0.45) ? 587.33 : 880.0;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = static_cast<float>(std::sin(AUDIO_TWO_PI * phase)) * attack * decay * 0.48f;
                break;
            }
            case SoundEffect::MissionStart: {
                const double hz = 329.63 + 440.0 * u;
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.65f * oscTriangle(phase) + 0.35f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase * 2.0))) * attack * decay * 0.54f;
                break;
            }
            case SoundEffect::GameOverSting: {
                const double hz = (u < 0.45) ? 293.66 : ((u < 0.72) ? 246.94 : 196.0);
                phase += hz / static_cast<double>(SAMPLE_RATE);
                sample = (0.65f * oscSaw(phase) * 0.45f + 0.55f * static_cast<float>(std::sin(AUDIO_TWO_PI * phase))) * attack * decay * 0.62f;
                break;
            }
            default:
                break;
        }

        out.samples[f] = sample;
    }
}

} // namespace Rooftop
