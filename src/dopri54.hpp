#pragma once

#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <type_traits>

template <typename T>
struct is_resizable_state : std::false_type {};
template <typename A, typename Alloc>
struct is_resizable_state<std::vector<A, Alloc>> : std::true_type {};

// --- DORMAND-PRINCE SOLVER (User Provided) ---
template <typename StateType, typename System>
class DormandPrinceSolver 
{
public:
    using Scalar = double;
    struct Options {
        Scalar atol = 1e-7;
        Scalar rtol = 1e-7;
        Scalar h_min = 1e-12;
        Scalar h_max = 0.5;
        Scalar safety_factor = 0.9;
        Scalar max_increase = 5.0;
        Scalar min_decrease = 0.2;
    };

private:
    const System& sys_;
    size_t dim_;
    Options opt_;
    std::array<StateType, 7> k_;
    StateType temp_y_, y_next_, y_err_;

    void compute_stages(Scalar t, const StateType& y, Scalar h) 
    {
        update_temp_y(y, h, std::array<Scalar, 1>{1.0/5.0}, std::array<size_t, 1>{0});
        sys_(t + 1.0/5.0*h, temp_y_, k_[1]);
        update_temp_y(y, h, std::array<Scalar, 2>{3.0/40.0, 9.0/40.0}, std::array<size_t, 2>{0, 1});
        sys_(t + 3.0/10.0*h, temp_y_, k_[2]);
        update_temp_y(y, h, std::array<Scalar, 3>{44.0/45.0, -56.0/15.0, 32.0/9.0}, std::array<size_t, 3>{0, 1, 2});
        sys_(t + 4.0/5.0*h, temp_y_, k_[3]);
        update_temp_y(y, h, std::array<Scalar, 4>{19372.0/6561.0, -25360.0/2187.0, 64448.0/6561.0, -212.0/729.0}, std::array<size_t, 4>{0, 1, 2, 3});
        sys_(t + 8.0/9.0*h, temp_y_, k_[4]);
        update_temp_y(y, h, std::array<Scalar, 5>{9017.0/3168.0, -355.0/33.0, 46732.0/5247.0, 49.0/176.0, -5103.0/18656.0}, std::array<size_t, 5>{0, 1, 2, 3, 4});
        sys_(t + h, temp_y_, k_[5]);
        update_temp_y(y, h, std::array<Scalar, 6>{35.0/384.0, 0, 500.0/1113.0, 125.0/192.0, -2187.0/6784.0, 11.0/84.0}, std::array<size_t, 6>{0, 1, 2, 3, 4, 5});
        sys_(t + h, temp_y_, k_[6]);
        y_next_ = temp_y_;
    }

    template <size_t N>
    void update_temp_y(const StateType& y, Scalar h, const std::array<Scalar, N>& a, const std::array<size_t, N>& indices) 
    {
        for (size_t i = 0; i < dim_; ++i) 
        {
            Scalar sum = 0;
            for (size_t j = 0; j < N; ++j) 
                sum += a[j] * k_[indices[j]][i];

            temp_y_[i] = y[i] + h * sum;
        }
    }

    Scalar calculate_error_norm(const StateType& y_old, Scalar h) 
    {
        static const std::array<Scalar, 7> e = {71.0/57600.0, 0, -71.0/16695.0, 71.0/1920.0, -17253.0/339200.0, 22.0/525.0, -1.0/40.0};
        Scalar sum_sq = 0;
        
        for (size_t i = 0; i < dim_; ++i) 
        {
            Scalar err_val = h * (e[0]*k_[0][i] + e[1]*k_[1][i] + e[2]*k_[2][i] + e[3]*k_[3][i] + e[4]*k_[4][i] + e[5]*k_[5][i] + e[6]*k_[6][i]);
            Scalar sc = opt_.atol + std::max(std::abs(y_old[i]), std::abs(y_next_[i])) * opt_.rtol;
            Scalar ratio = err_val / sc;
            sum_sq += ratio * ratio;
        }

        return std::sqrt(sum_sq / dim_);
    }

public:
    DormandPrinceSolver(const System& sys, size_t dim, Options opt = Options()) : sys_(sys), dim_(dim), opt_(opt) 
    {
        if constexpr (is_resizable_state<StateType>::value) 
        {
            for (auto& ki : k_) 
                ki.resize(dim_);

            temp_y_.resize(dim_); y_next_.resize(dim_); y_err_.resize(dim_);
        }
    }

    void integrate_step(StateType& y, Scalar& t, Scalar& h) 
    {
        sys_(t, y, k_[0]);
        bool step_accepted = false;
        while (!step_accepted) 
        {
            compute_stages(t, y, h);
            Scalar error_norm = calculate_error_norm(y, h);

            if (error_norm <= 1.0) [[likely]] 
            {
                step_accepted = true;
                t += h;
                y = y_next_;
                Scalar factor = std::min(opt_.max_increase, std::max(opt_.min_decrease, opt_.safety_factor * std::pow(error_norm, -0.2)));
                h *= factor;
            } else [[unlikely]] {
                h *= std::max(opt_.min_decrease, opt_.safety_factor * std::pow(error_norm, -0.2));
                if (h < opt_.h_min) [[unlikely]] throw std::runtime_error("Step size too small");
            }
        }
    }
};
