#pragma once

#include "types.hpp"
#include "black_hole.hpp"
#include <cmath>

namespace BHI
{

class Camera 
{
    dvec3 position_, direction_, up_, right_, realUp_;
    double aspectRatio_ = 16.0 / 9.0;

    void updateBasis() 
    {
        right_ = glm::normalize(glm::cross(direction_, up_));
        realUp_ = glm::cross(right_, direction_);
    }

public:
    Camera(dvec3 position, dvec3 direction, dvec3 up = dvec3(0, 1, 0)) : position_(position), direction_(glm::normalize(direction)), up_(glm::normalize(up)) 
    {
        updateBasis();
    }

    [[nodiscard]] Ray getRay(int i, int j, int width, int height) const 
    {
        double u = (2.0 * (i + 0.5) / width - 1.0) * aspectRatio_;
        double v = 1.0 - 2.0 * (j + 0.5) / height;
        dvec3 rayDir = glm::normalize(direction_ + right_ * u + realUp_ * v);
        return Ray(position_, rayDir);
    }

    void setPosition(dvec3 pos) { position_ = pos; }
    void setDirection(dvec3 dir) { direction_ = glm::normalize(dir); updateBasis(); }
    void setUp(dvec3 up) { up_ = glm::normalize(up); updateBasis(); }
    void setAspectRatio(double ar) { aspectRatio_ = ar; }
    dvec3 position() const { return position_; }
    dvec3 direction() const { return direction_; }
};

} // namespace BHI
