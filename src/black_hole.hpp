#pragma once

#include "types.hpp"
#include "dopri54.hpp"
#include <array>
#include <optional>
#include <memory>
#include <cmath>

namespace BHI
{

struct Ray 
{
    dvec3 origin;
    dvec3 direction;
    Ray(dvec3 o, dvec3 d) : origin(o), direction(glm::normalize(d)) {}
};

struct TraceResult 
{
    enum class HitType { Escaped, Horizon, Disk };
    HitType type;
    vec3 color;
};

class IBlackHole 
{
public:
    virtual ~IBlackHole() = default;
    virtual TraceResult trace(const Ray& ray) const = 0;
};

// --- Schwarzschild ---
// State as std::array for stack allocation and cache locality
using GeodesicState = std::array<double, 6>;

struct SchwarzschildGeodesic 
{
    double M;

    explicit SchwarzschildGeodesic(double mass = 1.0) : M(mass) {}

    void operator()(double /*t*/, const GeodesicState& y, GeodesicState& dydt) const 
    {
        const dvec3 pos(y[0], y[1], y[2]), vel(y[3], y[4], y[5]);
        const double r2 = glm::dot(pos, pos);
        const double r5 = std::pow(r2, 2.5);
        const dvec3 L = glm::cross(pos, vel);
        const double L2 = glm::dot(L, L);
        const dvec3 accel = (-3.0 * M * L2 / r5) * pos;
        dydt[0] = vel.x; dydt[1] = vel.y; dydt[2] = vel.z;
        dydt[3] = accel.x; dydt[4] = accel.y; dydt[5] = accel.z;
    }
};

class SchwarzschildBlackHole : public IBlackHole 
{
    double M_, Rs_, ISCO_, diskOuter_ = 12.0, escapeRadius_ = 100.0;
    int maxSteps_ = 1000;
    double stepSize_ = 0.1;

    vec3 sampleSkybox(const GeodesicState& state) const 
    {
        dvec3 v_esc = glm::normalize(dvec3(state[3], state[4], state[5]));
        double star = std::pow(std::max(0.0, glm::dot(v_esc, dvec3(0.5, 0.7, 0.2))), 100.0);
        return vec3(star + 0.02);
    }
    std::optional<vec3> sampleAccretionDisk(dvec3 p_old, dvec3 p_new, const GeodesicState& state) const 
    {
        if (p_old.y * p_new.y >= 0) 
            return std::nullopt;
        
        double weight = std::abs(p_old.y) / (std::abs(p_old.y) + std::abs(p_new.y));
        dvec3 hit = glm::mix(p_old, p_new, weight);
        double r_hit = glm::length(hit);

        if (r_hit < ISCO_ || r_hit > diskOuter_) 
            return std::nullopt;

        double redshift_grav = std::sqrt(1.0 - Rs_ / r_hit);
        dvec3 diskVel = glm::normalize(glm::cross(dvec3(0, 1, 0), hit)) * std::sqrt(M_ / r_hit);
        dvec3 phDir = glm::normalize(dvec3(state[3], state[4], state[5]));
        double doppler = 1.0 / (redshift_grav * (1.0 + glm::dot(phDir, diskVel)));
        double intensity = std::pow(doppler, 4.0) * std::exp(-0.1 * (r_hit - ISCO_));

        return vec3(1.0, 0.6, 0.2) * intensity;
    }

public:
    
    SchwarzschildBlackHole(double mass = 1.0) : M_(mass), Rs_(2.0 * mass), ISCO_(6.0 * mass) {}
    
    TraceResult trace(const Ray& ray) const override 
    {
        SchwarzschildGeodesic system(M_);
        DormandPrinceSolver<GeodesicState, SchwarzschildGeodesic> solver(system, 6);
        GeodesicState state = {ray.origin.x, ray.origin.y, ray.origin.z, ray.direction.x, ray.direction.y, ray.direction.z};
        
        double t = 0.0;
        double h = stepSize_;
      
        for (int step = 0; step < maxSteps_; ++step) 
        {
            dvec3 p_old(state[0], state[1], state[2]);
            solver.integrate_step(state, t, h);
            dvec3 p_new(state[0], state[1], state[2]);
            double r = glm::length(p_new);

            if (r < Rs_ * 1.001) 
                return {TraceResult::HitType::Horizon, vec3(0.0)};
            if (r > escapeRadius_) 
                return {TraceResult::HitType::Escaped, sampleSkybox(state)};
            if (auto c = sampleAccretionDisk(p_old, p_new, state))
                return {TraceResult::HitType::Disk, *c};
        }
        return {TraceResult::HitType::Horizon, vec3(0.0)};
    }

    double mass() const { return M_; }
    void setDiskOuterRadius(double r) { diskOuter_ = r; }
    void setEscapeRadius(double r) { escapeRadius_ = r; }
};

using BlackHolePtr = std::unique_ptr<IBlackHole>;
inline BlackHolePtr makeSchwarzschild(double mass = 1.0) 
{
    return std::make_unique<SchwarzschildBlackHole>(mass);
}

} // namespace BHI
