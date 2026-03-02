#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include "external/stb/stb_image_write.h"
#pragma GCC diagnostic pop

#include "src/renderer.hpp"
#include <iostream>

int main() {
    BHI::Camera camera(dvec3(-20.0, 2.5, 0.0), glm::normalize(dvec3(1.0, -0.12, 0.0)), dvec3(0, 1, 0));
    camera.setAspectRatio(1280.0 / 720.0);

    BHI::BlackHolePtr blackHole = BHI::makeSchwarzschild(1.0);
    BHI::Renderer renderer(1280, 720);

    std::cout << "Starting Relativistic Render..." << std::endl;
    renderer.render(camera, *blackHole, "images/black_hole_final.png");
    std::cout << "Saved to black_hole_final.png" << std::endl;
    return 0;
}
