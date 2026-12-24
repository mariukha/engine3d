#include "audio/Audio.hpp"

#include <miniaudio.h>

#include <algorithm>
#include <iostream>
#include <list>
#include <map>

struct Audio::Device {
  ma_engine engine{};
  std::map<std::string, std::unique_ptr<ma_sound>> loops;
  std::list<ma_sound> playing;

  ~Device() {
    for (ma_sound &sound : playing) {
      ma_sound_uninit(&sound);
    }
    for (auto &[file, sound] : loops) {
      if (sound) {
        ma_sound_uninit(sound.get());
      }
    }
    ma_engine_uninit(&engine);
  }
};

Audio::Audio(std::filesystem::path folder) : root(std::move(folder)) {
  auto created = std::make_unique<Device>();
  if (ma_engine_init(nullptr, &created->engine) == MA_SUCCESS) {
    device = std::move(created);
  } else {
    static_cast<void>(created.release()); // it never started, so it must not be stopped
    std::cerr << "No sound device, the program stays silent\n";
  }
}

Audio::~Audio() = default;

void Audio::play(const std::string &file, float volume, float pitch) {
  if (!device) {
    return;
  }
  for (auto it = device->playing.begin(); it != device->playing.end();) {
    if (ma_sound_at_end(&*it)) {
      ma_sound_uninit(&*it);
      it = device->playing.erase(it);
    } else {
      ++it;
    }
  }
  if (device->playing.size() > 24) {
    return;
  }
  ma_sound &sound = device->playing.emplace_back();
  if (ma_sound_init_from_file(&device->engine, (root / file).string().c_str(),
                              MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr, nullptr,
                              &sound) != MA_SUCCESS) {
    std::cerr << "Cannot play " << file << '\n';
    device->playing.pop_back();
    return;
  }
  ma_sound_set_volume(&sound, volume);
  ma_sound_set_pitch(&sound, pitch);
  ma_sound_start(&sound);
}

void Audio::loop(const std::string &file, float volume, float pitch) {
  if (!device) {
    return;
  }
  auto found = device->loops.find(file);
  if (found == device->loops.end()) {
    auto sound = std::make_unique<ma_sound>();
    if (ma_sound_init_from_file(&device->engine, (root / file).string().c_str(),
                                MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr, nullptr,
                                sound.get()) == MA_SUCCESS) {
      ma_sound_set_looping(sound.get(), MA_TRUE);
    } else {
      std::cerr << "Cannot play " << file << '\n';
      sound.reset();
    }
    found = device->loops.emplace(file, std::move(sound)).first;
  }
  if (ma_sound *sound = found->second.get()) {
    ma_sound_set_volume(sound, volume);
    ma_sound_set_pitch(sound, std::max(pitch, 0.01f));
    bool on = ma_sound_is_playing(sound) == MA_TRUE;
    if (volume > 0.0f && !on) {
      ma_sound_start(sound);
    } else if (volume <= 0.0f && on) {
      ma_sound_stop(sound);
    }
  }
}

void Audio::setVolume(float volume) {
  if (device) {
    ma_engine_set_volume(&device->engine, volume);
  }
}
