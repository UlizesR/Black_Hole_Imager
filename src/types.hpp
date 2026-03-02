#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

using uint = unsigned int;

// Double-precision types (GLM)
using vec3 = glm::dvec3;
using dvec3 = glm::dvec3;
using vec2 = glm::dvec2;
using mat4 = glm::dmat4;

using color = vec3;

// color constants
const color black = vec3(0.0, 0.0, 0.0);
const color white = vec3(1.0, 1.0, 1.0);
const color red = vec3(1.0, 0.0, 0.0);
const color green = vec3(0.0, 1.0, 0.0);
const color blue = vec3(0.0, 0.0, 1.0);
const color yellow = vec3(1.0, 1.0, 0.0);
const color magenta = vec3(1.0, 0.0, 1.0);
const color cyan = vec3(0.0, 1.0, 1.0);
const color orange = vec3(1.0, 0.5, 0.0);
const color purple = vec3(0.5, 0.0, 1.0);

constexpr vec3 up = vec3(0.0, 1.0, 0.0);
constexpr vec3 right = vec3(1.0, 0.0, 0.0);
constexpr vec3 forward = vec3(0.0, 0.0, 1.0);
constexpr vec3 down = vec3(0.0, -1.0, 0.0);
constexpr vec3 left = vec3(-1.0, 0.0, 0.0);
constexpr vec3 backward = vec3(0.0, 0.0, -1.0);
constexpr vec3 origin = vec3(0.0, 0.0, 0.0);

constexpr double pi = 3.14159265358979323846;
constexpr double twoPi = 2.0 * pi;
constexpr double C = 299792458.0;
constexpr double G = 6.67430e-11;
constexpr double M_SOLAR = 1.989e30;


template <size_t WIDTH, size_t HEIGHT>
struct Image
{
    std::vector<color> data_;

    // constructor creates a black image (heap-allocated for large buffers)
    Image() : data_(WIDTH * HEIGHT, black) {}

    color& operator()(size_t x, size_t y) { return data_[y * WIDTH + x]; }
    const color& operator()(size_t x, size_t y) const { return data_[y * WIDTH + x]; }

    void setPixel(size_t x, size_t y, const color& color) 
    {
        data_[y * WIDTH + x] = color;
    }

    void getPixel(size_t x, size_t y, color& color) const 
    {
        color = data_[y * WIDTH + x];
    }

    void save(const std::string& filename) const;  // Define in TU that includes stb_image_write with STB_IMAGE_WRITE_IMPLEMENTATION
};