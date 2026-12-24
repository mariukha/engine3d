# engine3d

A small 3D engine in C++17 and OpenGL 2.1 (fixed pipeline), written as a team project for a computer graphics course at Politechnika Świętokrzyska.

![Textured cube, sphere, cylinder and pyramid](docs/screenshot.png)

## What it does

- Cube, sphere, cylinder, pyramid and point, with colours or textures
- Free-look camera, perspective and orthographic projection
- Point light or spotlight, smooth or flat shading
- Adding, selecting, moving, rotating and scaling objects at runtime

## Build

Needs CMake 3.16+ and a C++17 compiler. GLFW and GLM are picked up from the system, or downloaded by CMake if missing.

```bash
sudo apt install cmake libglfw3-dev libglm-dev libglu1-mesa-dev   # Ubuntu / Debian
cmake -S . -B build
cmake --build build -j
./build/engine3d
```

On macOS install the libraries with `brew install cmake glfw glm`.

## Controls

| Key | Action |
|---|---|
| `W` `A` `S` `D` + mouse | Move and look around |
| `1` `2` `3` `4` `5` | Choose cube, cylinder, sphere, pyramid, point |
| Left click | Add the chosen object in front of the camera |
| `Shift` + click | Select the object you are looking at |
| Arrows, `]` / `\` | Move the selected object, further / closer |
| `Q` / `E`, `Z` / `X` | Rotate around X, around Y |
| `=` / `-` | Scale up / down |
| `0` | Textures on or off for new objects |
| `F` `G` `H` `J` | White, green, red, blue for new objects |
| `P` | Perspective / orthographic |
| `K` | Point light / spotlight |
| `L` | Smooth / flat shading |
| `C` | Clear the scene |
| `Esc` | Quit |
