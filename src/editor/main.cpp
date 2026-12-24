#include "editor/Editor.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

// editor [folder with assets] [scene]
int main(int argc, char **argv) {
  try {
    std::vector<std::string> words(argv + 1, argv + argc);
    std::filesystem::path folder = ENGINE_ASSETS_DIR;
    if (!words.empty() && std::filesystem::is_directory(words[0])) {
      folder = words[0];
      words.erase(words.begin());
    }
    Window window("engine3d editor", 1440, 860);
    Assets assets(folder);
    Renderer renderer(assets);
    Editor editor(window, assets, renderer);
    if (!words.empty()) {
      editor.open(words[0]);
    } else if (std::filesystem::exists(folder / "scenes" / "sandbox.json")) {
      editor.open("sandbox");
    }

    while (true) {
      if (!window.isOpen()) {
        if (editor.wantsToClose()) {
          break;
        }
        window.keepOpen();
      }
      float dt = window.beginFrame();
      editor.frame(dt);
      window.drawInterface();
      window.endFrame();
    }
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
