#include "audio.hpp"
#include "utils.hpp"

#include <array>

namespace AF::Audio {

namespace {
bool g_initialized = false;
float g_music_volume = MUSIC_VOLUME_DEFAULT;
float g_sfx_volume = SFX_VOLUME_DEFAULT;

#ifndef AF_HEADLESS
constexpr size_t kMusicCount = static_cast<size_t>(MusicID::Count);
constexpr size_t kSfxCount = static_cast<size_t>(SFXID::Count);

std::array<Music, kMusicCount> g_music{};
std::array<bool, kMusicCount> g_music_loaded{};
std::array<Sound, kSfxCount> g_sfx{};
std::array<bool, kSfxCount> g_sfx_loaded{};
MusicID g_current_music = MusicID::None;

bool IsValidMusic(MusicID id) {
    int idx = static_cast<int>(id);
    return idx >= 0 && idx < static_cast<int>(MusicID::Count);
}

bool IsValidSFX(SFXID id) {
    int idx = static_cast<int>(id);
    return idx >= 0 && idx < static_cast<int>(SFXID::Count);
}
#endif
}  // namespace

void Init() {
    if (g_initialized) return;
#ifndef AF_HEADLESS
    InitAudioDevice();
    g_music_loaded.fill(false);
    g_sfx_loaded.fill(false);
    g_current_music = MusicID::None;
#endif
    g_initialized = true;
}

void Shutdown() {
    if (!g_initialized) return;
#ifndef AF_HEADLESS
    for (size_t i = 0; i < kMusicCount; ++i) {
        if (g_music_loaded[i]) {
            UnloadMusicStream(g_music[i]);
            g_music_loaded[i] = false;
        }
    }
    for (size_t i = 0; i < kSfxCount; ++i) {
        if (g_sfx_loaded[i]) {
            UnloadSound(g_sfx[i]);
            g_sfx_loaded[i] = false;
        }
    }
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    g_current_music = MusicID::None;
#endif
    g_initialized = false;
}

void Update(float dt) {
    (void)dt;
#ifndef AF_HEADLESS
    if (!g_initialized) return;
    if (IsValidMusic(g_current_music)) {
        size_t idx = static_cast<size_t>(g_current_music);
        if (g_music_loaded[idx]) {
            UpdateMusicStream(g_music[idx]);
        }
    }
#endif
}

void PlayMusic(MusicID id, float fade_time) {
    (void)fade_time;
#ifdef AF_HEADLESS
    (void)id;
#else
    if (!g_initialized || !IsValidMusic(id)) return;
    if (id == g_current_music) return;

    if (IsValidMusic(g_current_music)) {
        size_t old_idx = static_cast<size_t>(g_current_music);
        if (g_music_loaded[old_idx]) StopMusicStream(g_music[old_idx]);
    }
    g_current_music = id;
    size_t idx = static_cast<size_t>(id);
    if (g_music_loaded[idx]) {
        PlayMusicStream(g_music[idx]);
        ::SetMusicVolume(g_music[idx], g_music_volume);
    }
#endif
}

void StopMusic(float fade_time) {
    (void)fade_time;
#ifndef AF_HEADLESS
    if (!g_initialized) return;
    if (IsValidMusic(g_current_music)) {
        size_t idx = static_cast<size_t>(g_current_music);
        if (g_music_loaded[idx]) StopMusicStream(g_music[idx]);
    }
    g_current_music = MusicID::None;
#endif
}

void SetMusicVolume(float volume) {
    g_music_volume = Utils::Clamp(volume, 0.0f, 1.0f);
#ifndef AF_HEADLESS
    if (g_initialized && IsValidMusic(g_current_music)) {
        size_t idx = static_cast<size_t>(g_current_music);
        if (g_music_loaded[idx]) ::SetMusicVolume(g_music[idx], g_music_volume);
    }
#endif
}

float GetMusicVolume() { return g_music_volume; }

void PlaySFX(SFXID id, float volume, float pitch) {
#ifdef AF_HEADLESS
    (void)id;
    (void)volume;
    (void)pitch;
#else
    if (!g_initialized || !IsValidSFX(id)) return;
    size_t idx = static_cast<size_t>(id);
    if (!g_sfx_loaded[idx]) return;
    SetSoundVolume(g_sfx[idx], Utils::Clamp(volume, 0.0f, 1.0f) * g_sfx_volume);
    SetSoundPitch(g_sfx[idx], pitch);
    PlaySound(g_sfx[idx]);
#endif
}

void SetSFXVolume(float volume) {
    g_sfx_volume = Utils::Clamp(volume, 0.0f, 1.0f);
}

float GetSFXVolume() { return g_sfx_volume; }

}  // namespace AF::Audio
