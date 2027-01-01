/*
 * processor.hpp - Gamma LUT and stereoscopic crosstalk compensation API
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "image_io.hpp"

namespace proc3d {

class GammaLut {
  public:
    GammaLut(double gamma, uint32_t max_val);

    [[nodiscard]] double to_linear(uint16_t encoded) const noexcept;
    [[nodiscard]] uint16_t to_gamma(double linear) const noexcept;

  private:
    double gamma_;
    uint32_t max_val_;
    std::vector<double> ungamma_; // encoded [0..max_val_] -> linear [0..max_val_]
    std::vector<uint16_t> gamma_lut_;
};

// Applies stereoscopic crosstalk compensation in-place on left & right images.
// If gamma != 1.0, linearizes with gamma before subtraction and re-applies gamma after.
void process_stereo_pair(ImageBuffer &left, ImageBuffer &right, double gamma,
                         const std::array<double, 3> &weight_factors);

} // namespace proc3d
