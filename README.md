# Skerry

A small 3D engine in C++17 and OpenGL 3.3, with a scene editor and a sample game.

![Evening level of the sample game](docs/level3.jpg)

A skerry is a small rocky island. A bigger game made with the engine is full of them: [small-cargo](https://github.com/mariukha/small-cargo).

## What is in it

**Rendering**
- physically based materials with colour, normal and roughness/metal textures
- sun with soft shadows in three cascades, up to 16 point lights
- sky with clouds that lights the scene and shows in shiny surfaces, fog
- sea with waves, reflections, foam and a view of the bottom
- darker corners where things meet (SSAO), leaves and grass that move in the wind
- HDR picture with bloom and a film curve, 4x MSAA

**Models:** glTF (`.glb`, `.gltf`) and OBJ with materials, plus built-in shapes

**Physics,** written from scratch: boxes, spheres and bodies made of several of them, stacks that stand, friction, bounce, moving platforms, sensors, ray casts, sleeping. Things float on the same waves that are drawn.

**Sound:** short sounds and loops with volume and pitch

**Scenes** are JSON files that the editor writes and the game reads

## Build

You need CMake 3.16 and a C++17 compiler. GLFW and GLM are taken from the system or downloaded.

```bash
sudo apt install cmake g++ libglfw3-dev libglm-dev libgl1-mesa-dev   # Debian, Ubuntu
brew install cmake glfw glm                                          # macOS

cmake -S . -B build
cmake --build build -j
```

## The sample game

```bash
./build/marble
```

Roll the ball, collect all the coins and reach the flag. There are three levels.

`W A S D` rolls, the mouse looks around, `Space` jumps, `R` starts again, `Esc` pauses.

![First level](docs/level1.jpg)

## The editor

```bash
./build/editor            # opens assets/scenes/sandbox.json
./build/editor level1     # opens a level of the game
./build/editor ../small-cargo/assets archipelago   # works on another project
```

![Editor with a selected object](docs/editor.jpg)

| Input | Action |
|---|---|
| right mouse button + `W A S D Q E` | fly, faster with `Shift` |
| left button | select, drag the coloured handles, drag a model from the row below into the scene |
| `1` `2` `3` | move, rotate, scale |
| `Ctrl` while dragging | snap to half a metre or 15 degrees |
| `F` | go to the selected object |
| `Ctrl+D`, `Delete` | duplicate, delete |
| `Ctrl+Z`, `Ctrl+Shift+Z` | undo, redo |
| `Ctrl+S` | save |
| `F5` | run the physics, and stop it again |

On a Mac `Cmd` works too. Put your own models in `assets/models` and textures in `assets/textures`, and they appear in the editor after a restart.

A model collides as its bounding box. For a better fit put a list of boxes and spheres next to it, in `<model>.shapes.json`.

To make a level for the game, give one ball the tag `player`, one object the tag `goal` and any number the tag `coin`. Coins and the goal need physics with "Only detects". The list of levels is at the top of `src/game/main.cpp`.

## Your own project

```cmake
add_subdirectory(skerry)                 # or FetchContent
add_executable(my-game main.cpp)
target_link_libraries(my-game PRIVATE engine)
```

```cpp
Window window("My game", 1280, 720);
Assets assets("assets");                 // your folder; what is missing there comes from the engine
Renderer renderer(assets);
Scene scene = Scene::load("assets/scenes/first.json");
Simulation simulation(scene, [&](const std::string &name) { return assets.shape(name); });
Camera camera;

while (window.isOpen()) {
  simulation.advance(window.beginFrame());
  renderer.draw(scene, camera, {0, 0}, window.pixels());
  window.endFrame();
}
```

## Code

| Folder | Contents |
|---|---|
| `src/core` | models, scenes and physics; needs no window |
| `src/render` | window, shaders, renderer |
| `src/audio` | sound |
| `src/editor` | the editor |
| `src/game` | the sample game; its rules are in `MarbleLevel`, apart from the window |
| `assets` | shaders, models, textures and scenes |
| `tests` | `ctest --test-dir build`; a bot also plays every level to the end |

The models and textures are made by `tools/make_assets.py`.

Limits: collision shapes are only boxes and spheres, there is no skeletal animation, and point lights cast no shadows.

## Authors

Maksym Mariukha. The first version (OpenGL 2.1, still in the history) was a team project for a computer graphics course at Politechnika Świętokrzyska, made with Reznik, Labunskyi and Gładki.

Other people's work in `third_party`: [Dear ImGui](https://github.com/ocornut/imgui), [cgltf](https://github.com/jkuhlmann/cgltf), [stb_image](https://github.com/nothings/stb), [JSON for Modern C++](https://github.com/nlohmann/json), [doctest](https://github.com/doctest/doctest), [miniaudio](https://github.com/mackron/miniaudio), OpenGL loader by [glad](https://github.com/Dav1dde/glad). The font is Karla (SIL Open Font License).
