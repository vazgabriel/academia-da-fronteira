#pragma once

#include "types.hpp"

namespace AF::Audio {

void Init();
void Shutdown();
void Update(float dt);

void PlayMusic(MusicID id, float fade_time = 0.5f);
void StopMusic(float fade_time = 0.5f);
void SetMusicVolume(float volume);
float GetMusicVolume();

void PlaySFX(SFXID id, float volume = 1.0f, float pitch = 1.0f);
void SetSFXVolume(float volume);
float GetSFXVolume();

}  // namespace AF::Audio
