/*
 * image_io.cpp - Unified SGI and DPX image I/O implementation for stereo-deghost
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#include "image_io.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>

namespace proc3d {

namespace {

std::string lowercase_ext(const std::filesystem::path &path) {
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

template <typename T, auto Deleter> struct UniqueHandle {
    T *ptr = nullptr;
    UniqueHandle() = default;
    explicit UniqueHandle(T *p) : ptr(p) {}
    ~UniqueHandle() {
        if (ptr) Deleter(ptr);
    }
    UniqueHandle(const UniqueHandle &) = delete;
    UniqueHandle &operator=(const UniqueHandle &) = delete;
};

} // namespace

std::optional<ImageFormat> detect_format(const std::filesystem::path &path) {
    const std::string ext = lowercase_ext(path);
    if (ext == ".sgi" || ext == ".rgb" || ext == ".rgba" || ext == ".bw") {
        return ImageFormat::Sgi;
    }
    if (ext == ".dpx") {
        return ImageFormat::Dpx;
    }
    return std::nullopt;
}

IoResult load_image(const std::filesystem::path &path, ImageBuffer &out) {
    const auto fmt = detect_format(path);
    if (!fmt.has_value()) {
        return {false, "Unsupported file extension: " + path.string()};
    }

    out = ImageBuffer{};
    out.format = *fmt;

    if (*fmt == ImageFormat::Sgi) {
        void *raw = nullptr;
        size_t raw_size = 0;
        const sgi_status_t st = sgi_read_file(path.string().c_str(), &out.sgi_hdr,
                                              SGI_LAYOUT_INTERLEAVED, &raw, &raw_size);
        UniqueHandle<void, sgi_free> guard(raw);
        if (st != SGI_OK) {
            return {false,
                    std::string("libsgi error reading ") + path.string() + ": " + sgi_strerror(st)};
        }

        out.width = out.sgi_hdr.xsize;
        out.height = out.sgi_hdr.ysize;
        out.channels = static_cast<uint8_t>(out.sgi_hdr.zsize);
        out.bit_depth = static_cast<uint8_t>(out.sgi_hdr.bpc * 8u);
        out.alpha_first = false;

        const size_t count = static_cast<size_t>(out.width) * out.height * out.channels;
        out.samples.resize(count);
        if (out.sgi_hdr.bpc == 1) {
            const auto *src = static_cast<const uint8_t *>(raw);
            for (size_t i = 0; i < count; ++i) {
                out.samples[i] = src[i];
            }
        } else {
            const auto *src = static_cast<const uint16_t *>(raw);
            std::copy_n(src, count, out.samples.begin());
        }
        return {true, {}};
    }

    // DPX
    void *raw = nullptr;
    size_t raw_size = 0;
    const dpx_status_t st = dpx_read_file(path.string().c_str(), &out.dpx_hdr, &raw, &raw_size);
    UniqueHandle<void, dpx_free> guard(raw);
    if (st != DPX_OK) {
        return {false,
                std::string("libdpx error reading ") + path.string() + ": " + dpx_strerror(st)};
    }

    const dpx_image_element_t &el = out.dpx_hdr.image.elements[0];
    out.width = out.dpx_hdr.image.pixels_per_line;
    out.height = out.dpx_hdr.image.lines_per_element;
    out.channels = dpx_descriptor_components(el.descriptor);
    out.bit_depth = el.bit_depth;
    out.alpha_first = (el.descriptor == DPX_DESC_ABGR);

    const size_t count = static_cast<size_t>(out.width) * out.height * out.channels;
    out.samples.resize(count);
    if (out.bit_depth == 8) {
        const auto *src = static_cast<const uint8_t *>(raw);
        for (size_t i = 0; i < count; ++i) {
            out.samples[i] = src[i];
        }
    } else {
        const auto *src = static_cast<const uint16_t *>(raw);
        std::copy_n(src, count, out.samples.begin());
    }
    return {true, {}};
}

IoResult save_image(const std::filesystem::path &path, const ImageBuffer &img,
                    std::optional<uint8_t> out_bits) {
    const uint8_t target_bits = out_bits.value_or(img.bit_depth);
    const size_t count = img.samples.size();

    auto scale_sample = [&](uint16_t v) -> uint16_t {
        if (target_bits == img.bit_depth) {
            return v;
        }
        const double src_max = static_cast<double>((1u << img.bit_depth) - 1u);
        const double dst_max = static_cast<double>((1u << target_bits) - 1u);
        const double scaled = std::round((static_cast<double>(v) / src_max) * dst_max);
        return static_cast<uint16_t>(std::clamp(scaled, 0.0, dst_max));
    };

    if (img.format == ImageFormat::Sgi) {
        if (target_bits != 8 && target_bits != 16) {
            return {false, "SGI output only supports 8 or 16 bits per channel"};
        }
        sgi_header_t hdr = img.sgi_hdr;
        hdr.bpc = static_cast<uint8_t>(target_bits / 8u);
        hdr.pixmin = 0;
        hdr.pixmax = (1u << target_bits) - 1u;

        if (hdr.bpc == 1) {
            std::vector<uint8_t> buf(count);
            for (size_t i = 0; i < count; ++i) {
                buf[i] = static_cast<uint8_t>(scale_sample(img.samples[i]));
            }
            const sgi_status_t st =
                sgi_write_file(path.string().c_str(), &hdr, SGI_LAYOUT_INTERLEAVED, buf.data());
            if (st != SGI_OK) {
                return {false, std::string("libsgi error writing ") + path.string() + ": " +
                                   sgi_strerror(st)};
            }
        } else {
            std::vector<uint16_t> buf(count);
            for (size_t i = 0; i < count; ++i) {
                buf[i] = scale_sample(img.samples[i]);
            }
            const sgi_status_t st =
                sgi_write_file(path.string().c_str(), &hdr, SGI_LAYOUT_INTERLEAVED, buf.data());
            if (st != SGI_OK) {
                return {false, std::string("libsgi error writing ") + path.string() + ": " +
                                   sgi_strerror(st)};
            }
        }
        return {true, {}};
    }

    // DPX
    if (target_bits != 8 && target_bits != 10 && target_bits != 12 && target_bits != 16) {
        return {false, "DPX output only supports 8, 10, 12, or 16 bits per channel"};
    }

    dpx_header_t hdr = img.dpx_hdr;
    dpx_image_element_t &el = hdr.image.elements[0];
    el.bit_depth = target_bits;
    el.high_data = (1u << target_bits) - 1u;
    if (target_bits == 10 || target_bits == 12) {
        if (el.packing != DPX_PACKING_PACKED && el.packing != DPX_PACKING_FILLED_A &&
            el.packing != DPX_PACKING_FILLED_B) {
            el.packing = DPX_PACKING_FILLED_A;
        }
    } else {
        el.packing = DPX_PACKING_PACKED;
    }

    if (target_bits == 8) {
        std::vector<uint8_t> buf(count);
        for (size_t i = 0; i < count; ++i) {
            buf[i] = static_cast<uint8_t>(scale_sample(img.samples[i]));
        }
        const dpx_status_t st = dpx_write_file(path.string().c_str(), &hdr, buf.data());
        if (st != DPX_OK) {
            return {false,
                    std::string("libdpx error writing ") + path.string() + ": " + dpx_strerror(st)};
        }
    } else {
        std::vector<uint16_t> buf(count);
        for (size_t i = 0; i < count; ++i) {
            buf[i] = scale_sample(img.samples[i]);
        }
        const dpx_status_t st = dpx_write_file(path.string().c_str(), &hdr, buf.data());
        if (st != DPX_OK) {
            return {false,
                    std::string("libdpx error writing ") + path.string() + ": " + dpx_strerror(st)};
        }
    }

    return {true, {}};
}

} // namespace proc3d
