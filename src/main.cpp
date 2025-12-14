#include "Engine.hpp"

int main(int argc, char** argv) {
    Engine& eng = Engine::instance();
    
    if (!eng.init(1024, 768, "engine3d", false)) {
        return -1;
    }
    
    eng.setClearColor(0.2f, 0.2f, 0.2f);
    eng.run();
    
    return 0;
}