#include "editor/Editor.hpp"

#include "core/Primitives.hpp"
#include "render/Picking.hpp"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <utility>

namespace fs = std::filesystem;

namespace {

constexpr float BAR = 46.0f;
constexpr float LEFT = 230.0f;
constexpr float RIGHT = 310.0f;
constexpr float SHELF = 138.0f;
const glm::vec3 SELECTED(0.35f, 0.75f, 1.0f); // the colour of the frame around an object

const ImGuiWindowFlags PANEL = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                               ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                               ImGuiWindowFlags_NoBringToFrontOnFocus;

bool textField(const char *label, std::string &text) {
  char buffer[128];
  std::snprintf(buffer, sizeof buffer, "%s", text.c_str());
  if (ImGui::InputText(label, buffer, sizeof buffer)) {
    text = buffer;
    return true;
  }
  return false;
}

void choice(const char *label, std::string &value, const std::vector<std::string> &options,
            const char *none) {
  if (ImGui::BeginCombo(label, value.empty() ? none : value.c_str())) {
    if (ImGui::Selectable(none, value.empty())) {
      value.clear();
    }
    for (const std::string &option : options) {
      if (ImGui::Selectable(option.c_str(), option == value)) {
        value = option;
      }
    }
    ImGui::EndCombo();
  }
}

// A section that can be switched on and off. Returns the settings while it is on.
template <typename T> T *section(const char *title, std::optional<T> &part) {
  ImGui::Spacing();
  ImGui::Separator();
  bool on = part.has_value();
  if (ImGui::Checkbox(title, &on)) {
    if (on) {
      part.emplace();
    } else {
      part.reset();
    }
  }
  return part ? &*part : nullptr;
}

std::string titleOf(const std::string &model) {
  std::string title = fs::path(model).stem().string();
  std::replace(title.begin(), title.end(), '_', ' ');
  title[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(title[0])));
  return title;
}

} // namespace

Editor::Editor(Window &window, Assets &assets, Renderer &renderer)
    : window(window), assets(assets), renderer(renderer), thumbnails(assets) {
  setStyle();
  camera.position = {9, 7, 12};
  camera.lookAt({0, 0, 0});
  lastState = savedState = edited.toJson();
}

void Editor::setStyle() {
  ImGui::StyleColorsDark();
  ImGuiStyle &style = ImGui::GetStyle();
  style.WindowRounding = 0.0f;
  style.WindowBorderSize = 1.0f;
  style.FrameRounding = 2.0f;
  style.GrabRounding = 2.0f;
  style.PopupRounding = 3.0f;
  style.ScrollbarSize = 11.0f;
  style.WindowPadding = {10, 9};
  style.FramePadding = {8, 4};
  style.ItemSpacing = {7, 6};
  auto set = [&](std::initializer_list<ImGuiCol> parts, int rgb) {
    for (ImGuiCol part : parts) {
      style.Colors[part] = {(rgb >> 16 & 255) / 255.0f, (rgb >> 8 & 255) / 255.0f, (rgb & 255) / 255.0f,
                            1.0f};
    }
  };
  // Grey without a tint, so that the colours of the scene can be judged next to it.
  set({ImGuiCol_WindowBg, ImGuiCol_TitleBg, ImGuiCol_TitleBgActive}, 0x2a2a2a);
  set({ImGuiCol_PopupBg}, 0x333333);
  set({ImGuiCol_ScrollbarBg}, 0x2a2a2a);
  set({ImGuiCol_ScrollbarGrab}, 0x4a4a4a);
  set({ImGuiCol_Border}, 0x161616);
  set({ImGuiCol_Separator}, 0x3e3e3e);
  set({ImGuiCol_Text}, 0xdadada);
  set({ImGuiCol_TextDisabled}, 0x8c8c8c);
  set({ImGuiCol_FrameBg}, 0x1d1d1d);
  set({ImGuiCol_FrameBgHovered}, 0x252525);
  set({ImGuiCol_Button}, 0x404040);
  set({ImGuiCol_ButtonHovered, ImGuiCol_HeaderHovered}, 0x4c4c4c);
  set({ImGuiCol_FrameBgActive, ImGuiCol_ButtonActive, ImGuiCol_HeaderActive, ImGuiCol_Header}, 0x2f5d8a);
  set({ImGuiCol_CheckMark, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive}, 0x6ea8de);
}

// ---------------------------------------------------------------- files and undo

void Editor::open(const std::string &name) {
  stop();
  try {
    edited = Scene::load(assets.folder() / "scenes" / (name + ".json"));
  } catch (const std::exception &error) {
    message = error.what();
    messageUntil = ImGui::GetTime() + 8.0;
    return;
  }
  fileName = name;
  selected = 0;
  undoSteps.clear();
  redoSteps.clear();
  lastState = savedState = edited.toJson();
  if (const Entity *player = edited.findByTag("player")) {
    camera.position = player->transform.position + glm::vec3(7, 7, 10);
    camera.lookAt(player->transform.position);
  }
}

void Editor::save() {
  if (fileName.empty() || fileName.find_first_of("/\\") != std::string::npos) {
    message = "Give the scene a name first";
    messageUntil = ImGui::GetTime() + 4.0;
    return;
  }
  try {
    fs::create_directories(assets.folder() / "scenes");
    edited.save(assets.folder() / "scenes" / (fileName + ".json"));
    remember();
    savedState = lastState;
    message = "Saved";
    messageUntil = ImGui::GetTime() + 2.0;
  } catch (const std::exception &error) {
    message = error.what();
    messageUntil = ImGui::GetTime() + 8.0;
  }
}

void Editor::remember() {
  std::string state = edited.toJson();
  if (state != lastState) {
    undoSteps.push_back(std::move(lastState));
    if (undoSteps.size() > 200) {
      undoSteps.erase(undoSteps.begin());
    }
    redoSteps.clear();
    lastState = std::move(state);
  }
}

void Editor::travel(std::vector<std::string> &from, std::vector<std::string> &to) {
  if (from.empty()) {
    return;
  }
  // Ids are given anew when a scene is read, so the selection is kept by its place in the list.
  auto &before = edited.entities();
  auto place =
      std::find_if(before.begin(), before.end(), [this](const Entity &e) { return e.id == selected; }) -
      before.begin();
  bool had = place < static_cast<std::ptrdiff_t>(before.size());

  to.push_back(lastState);
  lastState = from.back();
  from.pop_back();
  edited = Scene::fromJson(lastState);
  shownAngles = 0;
  auto &after = edited.entities();
  selected =
      had && place < static_cast<std::ptrdiff_t>(after.size()) ? after[static_cast<size_t>(place)].id : 0;
}

void Editor::askThen(std::function<void()> action) {
  remember();
  if (isDirty()) {
    question = std::move(action);
    openQuestion = true;
  } else {
    action();
  }
}

bool Editor::wantsToClose() {
  if (closeConfirmed) {
    return true;
  }
  askThen([this] {
    closeConfirmed = true;
    window.close();
  });
  return closeConfirmed;
}

void Editor::questionPopup() {
  if (openQuestion) {
    ImGui::OpenPopup("Unsaved changes");
    openQuestion = false;
  }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
  if (ImGui::BeginPopupModal("Unsaved changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("The scene has changes that are not saved.");
    ImGui::Spacing();
    bool proceed = false;
    if (ImGui::Button("Save")) {
      save();
      proceed = !isDirty();
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Don't save")) {
      proceed = true;
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
    if (proceed && question) {
      std::exchange(question, nullptr)();
    }
  }
}

// ---------------------------------------------------------------- objects

glm::vec3 Editor::placeUnder(const glm::vec2 &mouse) {
  glm::vec2 place = (mouse - pictureCorner) / pictureSize;
  glm::vec3 ray = camera.ray({place.x * 2.0f - 1.0f, 1.0f - place.y * 2.0f}, pictureSize.x / pictureSize.y);
  float distance = 8.0f;
  if (!pickEntity(edited, assets, camera.position, ray, &distance) && ray.y < -0.01f &&
      camera.position.y > 0.0f) {
    distance = std::min(-camera.position.y / ray.y, 60.0f);
  }
  glm::vec3 hit = camera.position + ray * distance;
  return {std::round(hit.x * 2.0f) / 2.0f, hit.y, std::round(hit.z * 2.0f) / 2.0f};
}

void Editor::add(Entity entity, const glm::vec3 &place) {
  entity.transform.position = place;
  selected = edited.add(std::move(entity)).id;
}

void Editor::addModel(const std::string &name, const glm::vec3 &place) {
  const auto &shapes = primitives::names();
  Entity entity;
  entity.name = titleOf(name);
  entity.model = name;
  if (std::find(shapes.begin(), shapes.end(), name) != shapes.end()) {
    entity.material.emplace();
    entity.physics.emplace();
    entity.physics->shape = name == "sphere" ? ShapeType::Sphere : ShapeType::Box;
  }
  add(std::move(entity), place - glm::vec3(0, assets.model(name).bounds.min.y, 0));
}

void Editor::removeSelected() {
  edited.remove(selected);
  selected = 0;
}

void Editor::duplicateSelected() {
  if (edited.find(selected)) {
    selected = edited.duplicate(selected).id;
  }
}

void Editor::focusSelected() {
  if (const Entity *entity = edited.find(selected)) {
    float size = 1.0f;
    glm::vec3 center = entity->transform.position;
    if (!entity->model.empty()) {
      const Bounds &bounds = assets.model(entity->model).bounds;
      size = glm::length(bounds.halfSize() * entity->transform.scale);
      center = glm::vec3(entity->transform.matrix() * glm::vec4(bounds.center(), 1.0f));
    }
    camera.position = center - camera.forward() * (size * 2.6f + 1.0f);
  }
}

void Editor::play() {
  remember();
  running = edited;
  simulation =
      std::make_unique<Simulation>(running, [this](const std::string &name) { return assets.shape(name); });
}

void Editor::stop() {
  simulation.reset();
}

// ---------------------------------------------------------------- panels

void Editor::frame(float dt) {
  if (simulation) {
    simulation->advance(dt);
    simulation->takeHits();
  } else {
    edited.time += dt; // waves, clouds and grass move all the time
  }
  thumbnails.update();
  shortcuts();
  layout();
  picture(dt);
  // A drag or a text being typed is one step, not one for each frame.
  if (!ImGui::IsAnyItemActive() && !gizmo.isDragging() && !simulation) {
    remember();
  }
}

void Editor::shortcuts() {
  const ImGuiIO &io = ImGui::GetIO();
  if (io.WantTextInput) {
    return;
  }
  auto pressed = [](ImGuiKey key) { return ImGui::IsKeyPressed(key, false); };
  bool command = io.KeyCtrl || io.KeySuper;
  if (pressed(ImGuiKey_F5)) {
    simulation ? stop() : play();
  }
  if (simulation) {
    return;
  }
  if (command) {
    if (ImGui::IsKeyPressed(ImGuiKey_Z)) {
      io.KeyShift ? travel(redoSteps, undoSteps) : travel(undoSteps, redoSteps);
    } else if (ImGui::IsKeyPressed(ImGuiKey_Y)) {
      travel(redoSteps, undoSteps);
    } else if (pressed(ImGuiKey_S)) {
      save();
    } else if (pressed(ImGuiKey_D)) {
      duplicateSelected();
    }
    return;
  }
  if (looking) {
    return;
  }
  if (pressed(ImGuiKey_1)) {
    tool = Tool::Move;
  } else if (pressed(ImGuiKey_2)) {
    tool = Tool::Rotate;
  } else if (pressed(ImGuiKey_3)) {
    tool = Tool::Scale;
  } else if (pressed(ImGuiKey_F)) {
    focusSelected();
  } else if (pressed(ImGuiKey_Delete) || pressed(ImGuiKey_Backspace)) {
    removeSelected();
  } else if (pressed(ImGuiKey_Escape)) {
    selected = 0;
  }
}

void Editor::layout() {
  glm::vec2 area = window.size();
  pictureCorner = {LEFT, BAR};
  pictureSize = glm::max(area - glm::vec2(LEFT + RIGHT, BAR + SHELF), glm::vec2(1.0f));

  ImGui::SetNextWindowPos({0, 0});
  ImGui::SetNextWindowSize({area.x, BAR});
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 8));
  ImGui::Begin("Bar", nullptr, PANEL | ImGuiWindowFlags_NoScrollbar);
  ImGui::PopStyleVar();
  topBar();
  ImGui::End();

  ImGui::SetNextWindowPos({0, BAR});
  ImGui::SetNextWindowSize({LEFT, area.y - BAR});
  ImGui::Begin("Objects", nullptr, PANEL);
  objectList();
  ImGui::End();

  ImGui::SetNextWindowPos({LEFT, area.y - SHELF});
  ImGui::SetNextWindowSize({pictureSize.x, SHELF});
  ImGui::Begin("Models", nullptr, PANEL | ImGuiWindowFlags_HorizontalScrollbar);
  modelShelf();
  ImGui::End();

  ImGui::SetNextWindowPos({area.x - RIGHT, BAR});
  ImGui::SetNextWindowSize({RIGHT, area.y - BAR});
  ImGui::Begin("Properties", nullptr, PANEL);
  ImGui::BeginDisabled(simulation != nullptr);
  if (edited.find(selected)) {
    inspector();
  } else {
    environmentPanel();
  }
  ImGui::EndDisabled();
  ImGui::End();
  questionPopup();
}

void Editor::topBar() {
  if (ImGui::Button("Open")) {
    ImGui::OpenPopup("scenes");
  }
  if (ImGui::BeginPopup("scenes")) {
    if (ImGui::Selectable("New scene")) {
      askThen([this] {
        stop();
        edited = Scene();
        fileName.clear();
        selected = 0;
        undoSteps.clear();
        redoSteps.clear();
        lastState = savedState = edited.toJson();
      });
    }
    ImGui::Separator();
    std::vector<std::string> names;
    std::error_code ignored;
    for (const auto &entry : fs::directory_iterator(assets.folder() / "scenes", ignored)) {
      if (entry.path().extension() == ".json") {
        names.push_back(entry.path().stem().string());
      }
    }
    std::sort(names.begin(), names.end());
    for (const std::string &name : names) {
      if (ImGui::Selectable(name.c_str(), name == fileName)) {
        askThen([this, name] { open(name); });
      }
    }
    ImGui::EndPopup();
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(150);
  textField("##name", fileName);
  ImGui::SameLine();
  if (ImGui::Button(isDirty() ? "Save *" : "Save", {64, 0})) {
    save();
  }

  ImGui::SameLine(LEFT + 130);
  ImGui::BeginDisabled(simulation != nullptr);
  const std::pair<const char *, Tool> tools[] = {
      {"Move", Tool::Move}, {"Rotate", Tool::Rotate}, {"Scale", Tool::Scale}};
  for (const auto &[label, value] : tools) {
    bool active = tool == value;
    if (active) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    }
    if (ImGui::Button(label)) {
      tool = value;
    }
    if (active) {
      ImGui::PopStyleColor();
    }
    ImGui::SameLine(0, 3);
  }
  ImGui::EndDisabled();
  ImGui::SameLine(0, 24);
  if (ImGui::Button(simulation ? "Stop" : "Play", {70, 0})) {
    simulation ? stop() : play();
  }
  ImGui::SameLine(0, 20);
  ImGui::Checkbox("Grid", &showGrid);
  ImGui::SameLine(0, 20);
  if (ImGui::GetTime() < messageUntil) {
    ImGui::TextUnformatted(message.c_str());
  } else {
    const Renderer::Statistics &stats = renderer.statistics();
    ImGui::TextDisabled("%.0f fps, %d of %d objects in view", ImGui::GetIO().Framerate, stats.drawn,
                        stats.objects);
  }
}

void Editor::objectList() {
  ImGui::BeginDisabled(simulation != nullptr);
  if (ImGui::Button("Add a light", {-1, 0})) {
    Entity entity;
    entity.name = "Light";
    entity.light.emplace();
    add(std::move(entity), placeUnder(middle()) + glm::vec3(0, 2, 0));
  }
  ImGui::Spacing();
  if (ImGui::Selectable("Sky, sun and water", selected == 0)) {
    selected = 0;
  }
  ImGui::Separator();
  for (const Entity &entity : edited.entities()) {
    ImGui::PushID(static_cast<int>(entity.id));
    const char *name = entity.name.empty() ? "(no name)" : entity.name.c_str();
    if (ImGui::Selectable(name, entity.id == selected, ImGuiSelectableFlags_AllowDoubleClick)) {
      selected = entity.id;
      if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        focusSelected();
      }
    }
    ImGui::PopID();
  }
  ImGui::EndDisabled();
}

// All models in a row. A click puts one into the middle of the picture, dragging puts it anywhere.
void Editor::modelShelf() {
  const float side = 84.0f;
  ImGui::BeginDisabled(simulation != nullptr);
  for (const std::string &name : assets.modelNames()) {
    ImGui::PushID(name.c_str());
    ImGui::BeginGroup();
    ImVec2 corner = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("model", {side, side + 20.0f}) && dragged.empty()) {
      addModel(name, placeUnder(middle()));
    }
    ImDrawList *draw = ImGui::GetWindowDrawList();
    ImVec2 end(corner.x + side, corner.y + side);
    if (GLuint picture = ImGui::IsItemVisible() ? thumbnails.of(name) : 0) {
      draw->AddImage(static_cast<ImTextureID>(picture), corner, end, {0, 1}, {1, 0});
    } else {
      draw->AddRectFilled(corner, end, ImGui::GetColorU32(ImGuiCol_FrameBg));
    }
    if (ImGui::IsItemHovered()) {
      draw->AddRect(corner, end, ImGui::GetColorU32(ImGuiCol_SliderGrab), 0.0f, 0, 2.0f);
    }
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      dragged = name;
    }
    std::string title = titleOf(name);
    ImGui::PushClipRect(corner, {end.x, end.y + 22.0f}, true);
    draw->AddText({corner.x + 1, end.y + 3}, ImGui::GetColorU32(ImGuiCol_Text), title.c_str());
    ImGui::PopClipRect();
    ImGui::EndGroup();
    ImGui::PopID();
    ImGui::SameLine();
  }
  ImGui::EndDisabled();

  if (dragged.empty()) {
    return;
  }
  ImVec2 mouse = ImGui::GetIO().MousePos;
  glm::vec2 inside = (glm::vec2(mouse.x, mouse.y) - pictureCorner) / pictureSize;
  bool overPicture = inside.x > 0.0f && inside.y > 0.0f && inside.x < 1.0f && inside.y < 1.0f;
  if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    if (overPicture) { // a frame where it would stand
      const Bounds &bounds = assets.model(dragged).bounds;
      glm::vec3 place = placeUnder({mouse.x, mouse.y}) - glm::vec3(0, bounds.min.y, 0);
      renderer.box(glm::translate(glm::mat4(1.0f), place), bounds, SELECTED);
    }
  } else {
    if (overPicture) {
      addModel(dragged, placeUnder({mouse.x, mouse.y}));
    }
    dragged.clear();
  }
}

void Editor::inspector() {
  Entity &entity = *edited.find(selected);
  ImGui::PushItemWidth(170);
  textField("Name", entity.name);
  textField("Tag", entity.tag);
  choice("Model", entity.model, assets.modelNames(), "none");

  ImGui::Spacing();
  ImGui::DragFloat3("Position", glm::value_ptr(entity.transform.position), 0.05f, 0, 0, "%.2f");
  // The same turn can be written with different angles. While somebody types them they must not
  // change by themselves, so they are read again only after a change from outside.
  glm::quat shown(glm::radians(angles));
  if (shownAngles != selected || std::abs(glm::dot(shown, entity.transform.rotation)) < 0.99999f) {
    angles = glm::degrees(glm::eulerAngles(entity.transform.rotation));
    shownAngles = selected;
  }
  if (ImGui::DragFloat3("Rotation", glm::value_ptr(angles), 0.5f, 0, 0, "%.1f")) {
    entity.transform.rotation = glm::quat(glm::radians(angles));
  }
  ImGui::DragFloat3("Size", glm::value_ptr(entity.transform.scale), 0.02f, 0.01f, 1000.0f, "%.2f");
  ImGui::DragFloat3("Turning", glm::value_ptr(entity.turning), 1.0f, 0, 0, "%.0f");
  ImGui::SetItemTooltip("Degrees per second");

  if (auto *m = section("Own material", entity.material)) {
    ImGui::ColorEdit3("Colour", glm::value_ptr(m->color));
    choice("Texture", m->texture, assets.textureNames(), "none");
    if (!m->texture.empty()) {
      ImGui::DragFloat("Per metre", &m->tiling, 0.01f, 0.0f, 20.0f, "%.2f");
      ImGui::SetItemTooltip("Repeats of the texture per metre. 0 uses the coordinates of the model.");
    }
    ImGui::SliderFloat("Roughness", &m->roughness, 0.05f, 1.0f, "%.2f");
    ImGui::SliderFloat("Metal", &m->metallic, 0.0f, 1.0f, "%.2f");
    ImGui::ColorEdit3("Glow", glm::value_ptr(m->emission));
  }
  if (auto *p = section("Physics", entity.physics)) {
    int type = static_cast<int>(p->type);
    if (ImGui::Combo("Type", &type, "Static\0Kinematic\0Dynamic\0")) {
      p->type = static_cast<BodyType>(type);
    }
    int shape = static_cast<int>(p->shape);
    if (ImGui::Combo("Shape", &shape, "Box\0Sphere\0")) {
      p->shape = static_cast<ShapeType>(shape);
    }
    if (p->type == BodyType::Dynamic) {
      ImGui::DragFloat("Mass, kg", &p->mass, 0.05f, 0.01f, 10000.0f, "%.2f");
    }
    if (p->type == BodyType::Dynamic && edited.environment.water) {
      ImGui::SliderFloat("Draft", &p->draft, 0.05f, 1.5f, "%.2f");
      ImGui::SetItemTooltip("The part of it that is under water when it floats. From 1 on it sinks.");
    }
    ImGui::SliderFloat("Friction", &p->friction, 0.0f, 1.5f, "%.2f");
    ImGui::SliderFloat("Bounce", &p->bounce, 0.0f, 1.0f, "%.2f");
    ImGui::Checkbox("Only detects, does not stop", &p->sensor);
  }
  if (auto *m = section("Moves there and back", entity.mover)) {
    ImGui::DragFloat3("By", glm::value_ptr(m->offset), 0.05f, 0, 0, "%.2f");
    ImGui::DragFloat("Seconds", &m->seconds, 0.05f, 0.1f, 600.0f, "%.1f");
  }
  if (auto *l = section("Light", entity.light)) {
    ImGui::ColorEdit3("Light colour", glm::value_ptr(l->color));
    ImGui::DragFloat("Strength", &l->intensity, 0.1f, 0.0f, 1000.0f, "%.1f");
    ImGui::DragFloat("Range, m", &l->range, 0.1f, 0.1f, 200.0f, "%.1f");
  }
  ImGui::PopItemWidth();

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();
  bool duplicate = ImGui::Button("Duplicate");
  ImGui::SameLine();
  if (ImGui::Button("Delete")) {
    removeSelected();
  } else if (duplicate) {
    duplicateSelected();
  }
}

void Editor::environmentPanel() {
  Environment &e = edited.environment;
  ImGui::PushItemWidth(170);
  ImGui::Text("Sun");
  // Two angles are easier to set than a direction.
  glm::vec3 to = -glm::normalize(e.sunDirection);
  float height = glm::degrees(std::asin(glm::clamp(to.y, -1.0f, 1.0f)));
  float side = glm::degrees(std::atan2(to.x, to.z));
  bool changed = ImGui::SliderFloat("Height", &height, 1.0f, 89.0f, "%.0f deg");
  changed |= ImGui::SliderFloat("Side", &side, -180.0f, 180.0f, "%.0f deg");
  if (changed) {
    float h = glm::radians(height);
    float s = glm::radians(side);
    e.sunDirection = -glm::vec3(std::sin(s) * std::cos(h), std::sin(h), std::cos(s) * std::cos(h));
  }
  ImGui::ColorEdit3("Sun colour", glm::value_ptr(e.sunColor));
  ImGui::SliderFloat("Sun strength", &e.sunIntensity, 0.0f, 10.0f, "%.1f");
  ImGui::Spacing();
  ImGui::Text("Sky");
  ImGui::ColorEdit3("Top", glm::value_ptr(e.skyColor));
  ImGui::ColorEdit3("Horizon", glm::value_ptr(e.horizonColor));
  ImGui::ColorEdit3("Ground", glm::value_ptr(e.groundColor));
  ImGui::SliderFloat("Sky strength", &e.ambient, 0.0f, 3.0f, "%.2f");
  ImGui::SliderFloat("Fog", &e.fog, 0.0f, 0.1f, "%.4f", ImGuiSliderFlags_Logarithmic);
  ImGui::SliderFloat("Clouds", &e.clouds, 0.0f, 1.0f, "%.2f");
  ImGui::SliderFloat("Wind", &e.wind, 0.0f, 2.0f, "%.2f");
  ImGui::SliderFloat("Exposure", &e.exposure, 0.1f, 4.0f, "%.2f");
  if (auto *w = section("Water", e.water)) {
    ImGui::DragFloat("Level", &w->level, 0.02f, 0, 0, "%.2f");
    ImGui::SliderFloat("Waves", &w->waves, 0.0f, 1.5f, "%.2f");
    ImGui::ColorEdit3("Water colour", glm::value_ptr(w->color));
    ImGui::SliderFloat("Clear to, m", &w->clarity, 0.5f, 20.0f, "%.1f");
  }
  ImGui::PopItemWidth();
  ImGui::Spacing();
  ImGui::Separator();
  ImGui::TextDisabled("Right mouse button + W A S D  fly\n"
                      "Wheel  closer, further\n"
                      "Left button  select\n"
                      "1 2 3  move, rotate, scale\n"
                      "Ctrl while dragging  snap\n"
                      "F  go to the object\n"
                      "Ctrl+D  duplicate   Del  delete\n"
                      "Ctrl+Z  undo   Ctrl+S  save\n"
                      "F5  play, stop");
}

// ---------------------------------------------------------------- picture

void Editor::moveCamera(float dt) {
  const ImGuiIO &io = ImGui::GetIO();
  bool over = !io.WantCaptureMouse;
  if (!looking && over && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
    looking = true;
    window.captureMouse(true);
  } else if (looking && !window.isMouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
    looking = false;
    window.captureMouse(false);
  }
  if (over && window.scroll() != 0.0f) {
    camera.position += camera.forward() * window.scroll() * 0.8f;
  }
  if (!looking) {
    return;
  }
  camera.yaw += window.mouseMove().x * 0.15f;
  camera.pitch = glm::clamp(camera.pitch - window.mouseMove().y * 0.15f, -89.0f, 89.0f);
  glm::vec3 direction(0.0f);
  auto along = [&](int key, const glm::vec3 &way) {
    if (window.isDown(key)) {
      direction += way;
    }
  };
  along(GLFW_KEY_W, camera.forward());
  along(GLFW_KEY_S, -camera.forward());
  along(GLFW_KEY_D, camera.right());
  along(GLFW_KEY_A, -camera.right());
  along(GLFW_KEY_E, {0, 1, 0});
  along(GLFW_KEY_Q, {0, -1, 0});
  if (glm::length(direction) > 0.01f) {
    float speed = window.isDown(GLFW_KEY_LEFT_SHIFT) ? cameraSpeed * 3.0f : cameraSpeed;
    camera.position += glm::normalize(direction) * speed * dt;
  }
}

void Editor::picture(float dt) {
  const ImGuiIO &io = ImGui::GetIO();
  moveCamera(dt);

  Entity *entity = simulation ? nullptr : edited.find(selected);
  bool onGizmo = false;
  bool mouseFree = !io.WantCaptureMouse && !looking;
  if (entity) {
    onGizmo = gizmo.update(tool, entity->transform, {camera, pictureCorner, pictureSize}, mouseFree,
                           io.KeyCtrl || io.KeySuper);
  }
  if (!simulation && mouseFree && !onGizmo && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    glm::vec2 place = (glm::vec2(io.MousePos.x, io.MousePos.y) - pictureCorner) / pictureSize;
    glm::vec3 ray = camera.ray({place.x * 2.0f - 1.0f, 1.0f - place.y * 2.0f}, pictureSize.x / pictureSize.y);
    selected = pickEntity(edited, assets, camera.position, ray);
    entity = edited.find(selected);
  }

  const Scene &shown = simulation ? running : edited;
  if (entity) {
    if (entity->model.empty()) {
      renderer.box(glm::translate(glm::mat4(1.0f), entity->transform.position),
                   {glm::vec3(-0.25f), glm::vec3(0.25f)}, SELECTED);
    } else {
      renderer.box(entity->transform.matrix(), assets.model(entity->model).bounds, SELECTED);
    }
    if (entity->mover) {
      renderer.line(entity->transform.position, entity->transform.position + entity->mover->offset, SELECTED);
    }
  }
  if (!simulation) {
    for (const Entity &lamp : shown.entities()) {
      if (lamp.light && lamp.model.empty() && lamp.id != selected) {
        renderer.box(glm::translate(glm::mat4(1.0f), lamp.transform.position),
                     {glm::vec3(-0.15f), glm::vec3(0.15f)}, lamp.light->color);
      }
    }
  }

  glm::vec2 density = glm::vec2(window.pixels()) / glm::max(glm::vec2(window.size()), glm::vec2(1.0f));
  glm::vec2 corner(pictureCorner.x, SHELF); // counted from the bottom
  renderer.showGrid = showGrid && !simulation;
  renderer.draw(shown, camera, glm::ivec2(corner * density), glm::ivec2(pictureSize * density));
}
