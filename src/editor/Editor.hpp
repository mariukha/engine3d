#pragma once

#include "core/Simulation.hpp"
#include "editor/Gizmo.hpp"
#include "editor/Thumbnails.hpp"
#include "render/Renderer.hpp"
#include "render/Window.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class Editor {
public:
  Editor(Window &window, Assets &assets, Renderer &renderer);

  void open(const std::string &name); // file in assets/scenes, without ".json"
  void frame(float dt);
  bool wantsToClose(); // asks about unsaved changes first

  Scene &scene() { return edited; }
  void select(EntityId id) { selected = id; }
  void setTool(Tool value) { tool = value; }
  void play();
  void stop();

private:
  void layout();
  void topBar();
  void objectList();
  void modelShelf();
  void inspector();
  void environmentPanel();
  void questionPopup();
  void picture(float dt);
  void moveCamera(float dt);
  void shortcuts();
  void focusSelected();

  void setStyle();
  void add(Entity entity, const glm::vec3 &place);
  void addModel(const std::string &name, const glm::vec3 &place);
  glm::vec3 placeUnder(const glm::vec2 &mouse); // on the first object there, or on the ground
  glm::vec2 middle() const { return pictureCorner + pictureSize * 0.5f; }
  void removeSelected();
  void duplicateSelected();
  void remember(); // a step for undo, if anything changed
  void travel(std::vector<std::string> &from, std::vector<std::string> &to);
  void save();
  bool isDirty() const { return lastState != savedState; }
  void askThen(std::function<void()> action); // asks first when there are unsaved changes

  Window &window;
  Assets &assets;
  Renderer &renderer;

  Scene edited;
  std::string fileName;
  EntityId selected = 0;
  EntityId shownAngles = 0; // the object that `angles` belong to
  glm::vec3 angles{0.0f};
  Tool tool = Tool::Move;
  Gizmo gizmo;
  Thumbnails thumbnails;
  std::string dragged; // the model on its way from the shelf into the picture
  Camera camera;
  float cameraSpeed = 8.0f;

  Scene running;
  std::unique_ptr<Simulation> simulation;

  std::string lastState;
  std::string savedState;
  std::vector<std::string> undoSteps;
  std::vector<std::string> redoSteps;

  std::function<void()> question;
  bool openQuestion = false;
  bool closeConfirmed = false;
  std::string message;
  double messageUntil = 0.0;

  glm::vec2 pictureCorner{0.0f};
  glm::vec2 pictureSize{1.0f};
  bool looking = false;
  bool showGrid = true;
};
