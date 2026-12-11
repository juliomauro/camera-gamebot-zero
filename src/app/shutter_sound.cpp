/*
 * SPDX-License-Identifier: MIT
 */

#include "app/shutter_sound.h"

#include <miniaudio.h>

#include "logger/logger.h"

namespace app {

struct ShutterSound::Audio {
  ma_engine engine{};
  ma_sound sound{};
  bool has_engine = false;
  bool has_sound  = false;

  Audio()                        = default;
  Audio(const Audio&)            = delete;
  Audio& operator=(const Audio&) = delete;
  ~Audio() {
    if (has_sound) {
      ma_sound_uninit(&sound);
    }
    if (has_engine) {
      ma_engine_uninit(&engine);
    }
  }
};

ShutterSound::ShutterSound(const std::filesystem::path& wav)
    : audio_(std::make_unique<Audio>()) {
  audio_->has_engine = ma_engine_init(nullptr, &audio_->engine) == MA_SUCCESS;
  if (!audio_->has_engine) {
    logger::warn("no audio device: the shutter is silent");
    audio_.reset();
    return;
  }
  // Decoded once, so each shot starts playing at once.
  audio_->has_sound = ma_sound_init_from_file(&audio_->engine,
                                              wav.c_str(),
                                              MA_SOUND_FLAG_DECODE,
                                              nullptr,
                                              nullptr,
                                              &audio_->sound) == MA_SUCCESS;
  if (!audio_->has_sound) {
    logger::warn("cannot load {}: the shutter is silent", wav.string());
    audio_.reset();
  }
}

ShutterSound::~ShutterSound() = default;

void ShutterSound::play() {
  if (audio_) {
    ma_sound_seek_to_pcm_frame(&audio_->sound, 0);
    ma_sound_start(&audio_->sound);
  }
}

}  // namespace app
