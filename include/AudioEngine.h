#ifndef AUDIO_ENGINE_H
#define AUDIO_ENGINE_H

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

namespace Rooftop {

enum class MusicTrack {
    None = 0,
    MainMenu = 1,
    NeonDistrict = 2,
    IndustrialWasteland = 3,
    NexusSpire = 4,
    Victory = 5,
    GameOver = 6
};

enum class SoundEffect {
    PlayerJump = 0,
    PlayerWallJump,
    PlayerLand,
    PlayerSlide,
    PlayerFootstep,
    CollectShard,
    CollectCore,
    CollectKey,
    PlayerDamage,
    PlayerRespawn,
    CheckpointActivate,
    MovingPlatformHum,
    CollapsingCrack,
    SteamVentBurst,
    SteamBoostLaunch,
    LaserActivate,
    LaserDeactivate,
    ExtractionActivate,
    DroneLockWarning,
    DroneAttackLaunch,
    DroneProjectileImpact,
    DroneStrike,
    UiNavigate,
    UiConfirm,
    MissionStart,
    VictorySting,
    GameOverSting,
    Count
};

class AudioEngine {
public:
    static constexpr int SAMPLE_RATE        = 44100;
    static constexpr int CHANNELS           = 2;
    static constexpr int BUFFER_FRAMES      = 1024;
    static constexpr int NUM_WAVE_BUFFERS   = 4;
    static constexpr int MAX_SFX_VOICES     = 16;

    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    // Initializes procedural music/SFX banks and optionally opens the WinMM waveOut device.
    bool init(bool enableHardware = true);
    void shutdown();

    bool isInitialized() const { return m_initialized; }
    bool isHardwareActive() const { return m_hardwareActive.load(); }

    // Music controls (deduplicated: calling with the same active track does not restart it)
    void playMusic(MusicTrack track, bool forceRestart = false);
    void stopMusic();
    void setPaused(bool paused);
    bool isPaused() const { return m_paused.load(); }
    MusicTrack getCurrentTrack() const;

    // Event-driven SFX playback with built-in per-effect anti-spam cooldowns
    bool playSfx(SoundEffect sfx, float gain = 1.0f, float pan = 0.0f);

    // Continuous subtle drone hover engine ambience (0.0 = off, 1.0 = close pursuit)
    void setDroneAmbience(float intensity01, bool alertMode);

    // Volume & mute controls
    void setMasterVolume(float volume);
    void setMusicVolume(float volume);
    void setSfxVolume(float volume);
    void setMuted(bool muted);
    void toggleMute();

    float getMasterVolume() const { return m_masterVolume.load(); }
    float getMusicVolume() const { return m_musicVolume.load(); }
    float getSfxVolume() const { return m_sfxVolume.load(); }
    bool  isMuted() const { return m_muted.load(); }

    // Software mixing entry point (used by audio thread and directly by headless verification tests)
    void renderMixBuffer(int16_t* outInterleavedStereo, int frameCount);

    // Diagnostic / verification counters
    int      getActiveSfxVoiceCount() const;
    uint64_t getTotalSfxTriggered() const { return m_totalSfxTriggered.load(); }
    size_t   getMusicCursorFrame() const;
    size_t   getTrackFrameCount(MusicTrack track) const;

private:
    struct PcmBuffer {
        std::vector<float> samples; // interleaved stereo for music, mono for SFX
        bool stereo = false;
        bool loops  = false;
    };

    struct SfxVoice {
        bool        active   = false;
        SoundEffect sfx      = SoundEffect::PlayerJump;
        size_t      cursor   = 0;
        float       gainL    = 1.0f;
        float       gainR    = 1.0f;
    };

    void synthesizeAllAssets();
    void synthesizeMusicTrack(MusicTrack track, float bpm, int bars, int style);
    void synthesizeSfx(SoundEffect sfx);
    float getCooldownSeconds(SoundEffect sfx) const;
    void audioThreadLoop();

    bool m_initialized;
    std::atomic<bool> m_hardwareActive;
    std::atomic<bool> m_stopRequested;
    std::atomic<bool> m_paused;
    std::atomic<bool> m_muted;
    std::atomic<float> m_masterVolume;
    std::atomic<float> m_musicVolume;
    std::atomic<float> m_sfxVolume;
    std::atomic<uint64_t> m_totalSfxTriggered;

    mutable std::mutex m_mixMutex;
    MusicTrack m_currentTrack;
    size_t     m_musicCursor;
    float      m_pauseDuckGain;
    float      m_droneIntensity;
    bool       m_droneAlert;
    double     m_dronePhase1;
    double     m_dronePhase2;
    double     m_mixerTimeSec;

    PcmBuffer m_musicTracks[7];
    PcmBuffer m_sfxBuffers[static_cast<int>(SoundEffect::Count)];
    double    m_lastSfxTriggerTime[static_cast<int>(SoundEffect::Count)];
    SfxVoice  m_voices[MAX_SFX_VOICES];

    void* m_waveOutHandle; // HWAVEOUT stored opaquely to keep windows.h out of headers
    std::thread m_audioThread;
};

} // namespace Rooftop

#endif // AUDIO_ENGINE_H
