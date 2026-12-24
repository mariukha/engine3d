#include "Engine.hpp"

int main() {
  Engine &eng = Engine::instance();

  if (!eng.init(1024, 768, "engine3d", false)) {
    return -1;
  }

  eng.setClearColor(0.2f, 0.2f, 0.2f);
  eng.loadDemoScene();
  eng.run();

  return 0;
}