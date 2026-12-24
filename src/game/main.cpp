#include "game/MarbleLevel.hpp"
#include "render/Renderer.hpp"
#include "render/Window.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

const std::vector<std::pair<std::string, std::string>> LEVELS = {
    {"level1", "Garden path"}, {"level2", "Lifts"}, {"level3", "Evening walk"}};

std::string clock(float seconds) {
  char text[32];
  int minutes = static_cast<int>(seconds) / 60;
  std::snprintf(text, sizeof text, "%d:%04.1f", minutes, seconds - minutes * 60);
  return text;
}

// Circles around the ball and stays out of walls.
class FollowCamera {
public:
  Camera camera;

  void reset(MarbleLevel &level) {
    yaw = 0.0f;
    pitch = -24.0f;
    distance = DISTANCE;
    target = level.playerPosition();
    place(level, 0.0f);
  }

  void turn(const glm::vec2 &mouse) {
    yaw += mouse.x * 0.14f;
    pitch = glm::clamp(pitch - mouse.y * 0.1f, -75.0f, 12.0f);
  }

  void place(MarbleLevel &level, float dt) {
    glm::vec3 ball = level.playerPosition();
    if (glm::distance(ball, target) > 6.0f) {
      target = ball; // back at the start after a fall
    }
    target.x = ball.x;
    target.z = ball.z;
    target.y = glm::mix(ball.y, target.y, std::exp(-8.0f * dt)); // softens jumps
    camera.yaw = yaw;
    camera.pitch = pitch;
    glm::vec3 center = target + glm::vec3(0, 0.6f, 0);
    float wanted = DISTANCE;
    BodyId ballBody = 0;
    PhysicsWorld &world = level.simulation().world();
    while (level.simulation().entityOf(ballBody) != level.playerId()) {
      ++ballBody;
    }
    if (auto hit = world.raycast(center, -camera.forward(), DISTANCE + 0.3f, ballBody)) {
      wanted = std::max(hit->distance - 0.3f, 1.0f);
    }
    // Closer at once, or the wall would be seen from inside; back out slowly.
    distance = wanted < distance ? wanted : glm::mix(wanted, distance, std::exp(-3.0f * dt));
    camera.position = center - camera.forward() * distance;
  }

  glm::vec2 toGround(const glm::vec2 &input) const {
    float angle = glm::radians(yaw);
    glm::vec2 forward(std::sin(angle), -std::cos(angle));
    return forward * input.y + glm::vec2(-forward.y, forward.x) * input.x;
  }

private:
  static constexpr float DISTANCE = 7.5f;
  float yaw = 0.0f;
  float pitch = -24.0f;
  float distance = DISTANCE;
  glm::vec3 target{0.0f};
};

class Game {
public:
  Game(Window &window, Assets &assets, Renderer &renderer)
      : window(window), assets(assets), renderer(renderer) {
    start(0);
    state = State::Menu;
  }

  void start(size_t index) {
    current = index;
    Scene scene = Scene::load(assets.folder() / "scenes" / (LEVELS[index].first + ".json"));
    level.emplace(std::move(scene), [this](const std::string &name) { return assets.shape(name); });
    follow.reset(*level);
    state = State::Playing;
  }

  void frame(float dt) {
    input();
    if (state != State::Paused) {
      level->advance(dt);
    }
    if (state == State::Playing && level->isWon()) {
      state = State::Won;
    }
    if (state == State::Menu || state == State::Won) {
      follow.turn({dt * 40.0f, 0.0f});
    }
    follow.place(*level, dt);
    window.captureMouse(state == State::Playing);
    renderer.draw(level->scene(), follow.camera, {0, 0}, window.pixels());
    interface();
  }

private:
  enum class State { Menu, Playing, Paused, Won };

  void input() {
    if (window.wasPressed(GLFW_KEY_ESCAPE)) {
      if (state == State::Playing) {
        state = State::Paused;
      } else if (state == State::Paused) {
        state = State::Playing;
      }
    }
    if (state != State::Playing) {
      level->control({0, 0}, false);
      return;
    }
    if (window.wasPressed(GLFW_KEY_R)) {
      start(current);
      return;
    }
    auto axis = [this](int minus, int otherMinus, int plus, int otherPlus) {
      return static_cast<float>(window.isDown(plus) || window.isDown(otherPlus)) -
             static_cast<float>(window.isDown(minus) || window.isDown(otherMinus));
    };
    glm::vec2 keys(axis(GLFW_KEY_A, GLFW_KEY_LEFT, GLFW_KEY_D, GLFW_KEY_RIGHT),
                   axis(GLFW_KEY_S, GLFW_KEY_DOWN, GLFW_KEY_W, GLFW_KEY_UP));
    follow.turn(window.mouseMove());
    level->control(follow.toGround(keys), window.wasPressed(GLFW_KEY_SPACE));
  }

  static void text(const std::string &value, int font, ImVec2 position, float align = 0.0f) {
    ImFont *face = ImGui::GetIO().Fonts->Fonts[font];
    float size = face->FontSize * ImGui::GetIO().FontGlobalScale;
    ImVec2 area = face->CalcTextSizeA(size, 10000.0f, 0.0f, value.c_str());
    position.x -= area.x * align;
    ImDrawList *draw = ImGui::GetBackgroundDrawList();
    draw->AddText(face, size, {position.x + 1.5f, position.y + 2.0f}, IM_COL32(20, 30, 40, 150),
                  value.c_str());
    draw->AddText(face, size, position, IM_COL32(255, 255, 255, 255), value.c_str());
  }

  bool button(const char *label) { return ImGui::Button(label, {240, 44}); }

  void levelButtons() {
    for (size_t i = 0; i < LEVELS.size(); ++i) {
      if (button(LEVELS[i].second.c_str())) {
        start(i);
      }
    }
  }

  void interface() {
    ImVec2 area = ImGui::GetIO().DisplaySize;
    float middle = area.x * (state == State::Menu ? 0.2f : 0.5f); // the menu leaves the ball in sight
    if (state != State::Menu) {
      text(std::to_string(level->coins()) + " / " + std::to_string(level->allCoins()) + " coins", 1,
           {28, 20});
      text(clock(level->time()), 1, {area.x - 28, 20}, 1.0f);
    }
    if (state == State::Playing) {
      if (level->isAtLockedGoal()) {
        text("Collect every coin first", 1, {middle, area.y * 0.72f}, 0.5f);
      } else if (current == 0 && level->time() < 7.0f) {
        text("W A S D to roll, mouse to look, Space to jump", 1, {middle, area.y * 0.82f}, 0.5f);
      }
      return;
    }
    text(state == State::Menu     ? "Marble"
         : state == State::Paused ? "Paused"
                                  : "Done!",
         2, {middle, area.y * 0.2f}, 0.5f);
    if (state == State::Won) {
      std::string result = clock(level->time());
      if (level->falls() > 0) {
        result += level->falls() == 1 ? ", 1 fall" : ", " + std::to_string(level->falls()) + " falls";
      }
      text(result, 1, {middle, area.y * 0.2f + 70}, 0.5f);
    }

    ImGui::SetNextWindowPos({middle, area.y * 0.42f}, ImGuiCond_Always, {0.5f, 0.0f});
    ImGui::Begin("Menu", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
    ImGui::SetWindowFontScale(1.25f);
    if (state == State::Menu) {
      levelButtons();
    } else if (state == State::Paused) {
      if (button("Continue")) {
        state = State::Playing;
      }
      if (button("Start again")) {
        start(current);
      }
      if (button("Choose a level")) {
        state = State::Menu;
      }
    } else {
      if (current + 1 < LEVELS.size() && button("Next level")) {
        start(current + 1);
      } else if (button("Play again")) {
        start(current);
      } else if (button("Choose a level")) {
        state = State::Menu;
      }
    }
    if (button("Quit")) {
      window.close();
    }
    ImGui::End();
  }

  Window &window;
  Assets &assets;
  Renderer &renderer;
  std::optional<MarbleLevel> level;
  FollowCamera follow;
  size_t current = 0;
  State state = State::Menu;
};

void setStyle() {
  ImGuiStyle &style = ImGui::GetStyle();
  style.FrameRounding = 4.0f;
  style.ItemSpacing = {8, 10};
  style.Colors[ImGuiCol_Text] = {0.12f, 0.16f, 0.2f, 1.0f};
  style.Colors[ImGuiCol_Button] = {0.98f, 0.96f, 0.9f, 0.94f};
  style.Colors[ImGuiCol_ButtonHovered] = {1.0f, 0.82f, 0.38f, 1.0f};
  style.Colors[ImGuiCol_ButtonActive] = {0.95f, 0.72f, 0.25f, 1.0f};
}

} // namespace

int main() {
  try {
    Window window("Marble", 1280, 760);
    Assets assets(ENGINE_ASSETS_DIR);
    Renderer renderer(assets);
    setStyle();
    Game game(window, assets, renderer);
    while (window.isOpen()) {
      float dt = window.beginFrame();
      game.frame(dt);
      window.drawInterface();
      window.endFrame();
    }
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
