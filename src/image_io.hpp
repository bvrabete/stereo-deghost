/*
 * image_io.hpp - Unified SGI and DPX image I/O interface for stereo-deghost
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <dpx.h>
#include <sgi.h>

namespace proc3d {

enum class ImageFormat { Sgi, Dpx };

struct ImageBuffer {
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t channels = 0;
    uint8_t bit_depth = 8; // 8, 10, 12, or 16
    bool alpha_first = false;
    ImageFormat format = ImageFormat::Sgi;

    // Normalized to uint16_t per sample in host endianness for uniform processing.
    std::vector<uint16_t> samples;

    // Preserved format-specific headers for round-trip fidelity.
    sgi_header_t sgi_hdr{};
    dpx_header_t dpx_hdr{};

    [[nodiscard]] uint32_t max_value() const noexcept { return (1u << bit_depth) - 1u; }

    [[nodiscard]] bool same_geometry(const ImageBuffer &other) const noexcept {
        return width == other.width && height == other.height && channels == other.channels &&
               bit_depth == other.bit_depth;
    }
};

struct IoResult {
    bool ok = false;
    std::string error;
};

[[nodiscard]] std::optional<ImageFormat> detect_format(const std::filesystem::path &path);

[[nodiscard]] IoResult load_image(const std::filesystem::path &path, ImageBuffer &out);

[[nodiscard]] IoResult save_image(const std::filesystem::path &path, const ImageBuffer &img,
                                  std::optional<uint8_t> out_bits = std::nullopt);

} // namespace proc3d
