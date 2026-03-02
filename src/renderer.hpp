#pragma once

#include "types.hpp"
#include "Camera.hpp"
#include "black_hole.hpp"
// stbi_write_png: include stb_image_write.h with STB_IMAGE_WRITE_IMPLEMENTATION before this header
#include <span>
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <cmath>

namespace BHI
{

/** Linear to sRGB gamma correction (gamma ≈ 2.2). */
inline double linearToSrgb(double c) {
    c = std::clamp(c, 0.0, 1.0);
    return c <= 0.0031308 ? 12.92 * c : 1.055 * std::pow(c, 1.0 / 2.4) - 0.055;
}

inline void saveRgbBuffer(std::span<const vec3> buffer, int width, int height, const std::string& filename, bool applyGamma = true) {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    for (size_t i = 0; i < buffer.size(); ++i) {
        const vec3& c = buffer[i];
        double r = applyGamma ? linearToSrgb(c.x) : std::clamp(c.x, 0.0, 1.0);
        double g = applyGamma ? linearToSrgb(c.y) : std::clamp(c.y, 0.0, 1.0);
        double b = applyGamma ? linearToSrgb(c.z) : std::clamp(c.z, 0.0, 1.0);
        pixels[i * 3 + 0] = static_cast<unsigned char>(r * 255);
        pixels[i * 3 + 1] = static_cast<unsigned char>(g * 255);
        pixels[i * 3 + 2] = static_cast<unsigned char>(b * 255);
    }
    stbi_write_png(filename.c_str(), width, height, 3, pixels.data(), width * 3);
}

class Renderer
{
    int width_;
    int height_;

public:
    Renderer(int width, int height) : width_(width), height_(height) {}

    int width() const { return width_; }
    int height() const { return height_; }

    /** Render scene (camera + black hole) to a file. */
    void render(const Camera& camera, const IBlackHole& blackHole, const std::string& filename) {
        std::vector<vec3> buffer(static_cast<size_t>(width_) * height_, vec3(0.0));
        renderToBuffer(camera, blackHole, buffer);
        saveRgbBuffer(buffer, width_, height_, filename);
    }

    /** Render to an existing buffer (e.g. for preview or multi-pass). */
    void renderToBuffer(const Camera& camera, const IBlackHole& blackHole, std::vector<vec3>& buffer) {
        buffer.resize(static_cast<size_t>(width_) * height_);
        std::ranges::fill(buffer, vec3(0.0));

#pragma omp parallel for schedule(static)
        for (int j = 0; j < height_; ++j) {
            const int row = j * width_;
            for (int i = 0; i < width_; ++i) {
                Ray ray = camera.getRay(i, j, width_, height_);
                TraceResult result = blackHole.trace(ray);
                buffer[row + i] = result.color;
            }
            if (j % 50 == 0) {
#pragma omp critical
                std::cout << "Progress: " << (100 * j / height_) << "%" << std::endl;
            }
        }
    }

    /** Set a single pixel (for custom drawing or debugging). */
    void setPixel(std::vector<vec3>& buffer, int x, int y, vec3 color) const {
        if (x >= 0 && x < width_ && y >= 0 && y < height_)
            buffer[static_cast<size_t>(y) * width_ + x] = color;
    }
};

} // namespace BHI
