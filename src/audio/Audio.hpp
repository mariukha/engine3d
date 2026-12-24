#pragma once

#include <filesystem>
#include <memory>
#include <string>

// Plays .wav, .mp3 and .flac files. On a computer without sound everything stays silent.
class Audio {
public:
  explicit Audio(std::filesystem::path folder);
  ~Audio();
  Audio(const Audio &) = delete;
  Audio &operator=(const Audio &) = delete;

  void play(const std::string &file, float volume = 1.0f, float pitch = 1.0f);

  // A sound that repeats until its volume is 0. Call again to change it.
  void loop(const std::string &file, float volume, float pitch = 1.0f);

  void setVolume(float volume); // of everything

private:
  struct Device;
  std::filesystem::path root;
  std::unique_ptr<Device> device;
};
