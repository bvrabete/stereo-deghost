/*
 * processor.cpp - Gamma LUT and stereoscopic crosstalk compensation implementation
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#include "processor.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace proc3d {

GammaLut::GammaLut(double gamma, uint32_t max_val) : gamma_(gamma), max_val_(max_val) {
    if (gamma <= 0.0) {
        throw std::invalid_argument("Gamma must be positive");
    }
    const size_t size = static_cast<size_t>(max_val) + 1u;
    ungamma_.resize(size);
    gamma_lut_.resize(size);

    const double dmax = static_cast<double>(max_val);
    for (size_t i = 0; i < size; ++i) {
        const double norm = static_cast<double>(i) / dmax;
        ungamma_[i] = std::pow(norm, gamma_) * dmax;
        gamma_lut_[i] = static_cast<uint16_t>(std::round(std::pow(norm, 1.0 / gamma_) * dmax));
    }
}

double GammaLut::to_linear(uint16_t encoded) const noexcept {
    const uint32_t clamped = std::min<uint32_t>(encoded, max_val_);
    return ungamma_[clamped];
}

uint16_t GammaLut::to_gamma(double linear) const noexcept {
    const double dmax = static_cast<double>(max_val_);
    const double norm = std::clamp(linear / dmax, 0.0, 1.0);
    const double encoded = std::pow(norm, 1.0 / gamma_) * dmax;
    return static_cast<uint16_t>(std::clamp(std::round(encoded), 0.0, dmax));
}

void process_stereo_pair(ImageBuffer &left, ImageBuffer &right, double gamma,
                         const std::array<double, 3> &weight_factors) {
    const bool use_gamma = (gamma != 1.0);
    const uint32_t max_val = left.max_value();
    std::vector<GammaLut> lut_storage;
    if (use_gamma) {
        lut_storage.emplace_back(gamma, max_val);
    }

    const uint8_t ch = left.channels;
    const uint8_t start_c = (ch == 4 && left.alpha_first) ? 1 : 0;
    const uint8_t end_c = (ch == 4 && !left.alpha_first) ? 3 : ch;
    const size_t pixel_count = static_cast<size_t>(left.width) * left.height;

    for (size_t p = 0; p < pixel_count; ++p) {
        const size_t base = p * ch;
        for (uint8_t c = start_c; c < end_c; ++c) {
            const uint8_t wf_idx = (ch == 1) ? 0 : static_cast<uint8_t>(c - start_c);
            const double wf = weight_factors[std::min<uint8_t>(wf_idx, 2)];

            double l = use_gamma ? lut_storage[0].to_linear(left.samples[base + c])
                                 : static_cast<double>(left.samples[base + c]);
            double r = use_gamma ? lut_storage[0].to_linear(right.samples[base + c])
                                 : static_cast<double>(right.samples[base + c]);

            const double l_out = std::max(0.0, l - r * wf);
            const double r_out = std::max(0.0, r - l * wf);

            if (use_gamma) {
                left.samples[base + c] = lut_storage[0].to_gamma(l_out);
                right.samples[base + c] = lut_storage[0].to_gamma(r_out);
            } else {
                left.samples[base + c] = static_cast<uint16_t>(
                    std::clamp(std::round(l_out), 0.0, static_cast<double>(max_val)));
                right.samples[base + c] = static_cast<uint16_t>(
                    std::clamp(std::round(r_out), 0.0, static_cast<double>(max_val)));
            }
        }
    }
}

} // namespace proc3d
