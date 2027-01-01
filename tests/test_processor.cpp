/*
 * test_processor.cpp - Unit and end-to-end tests for stereo-deghost
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "Check failed: " << #cond << " at " << __FILE__ << ":" << __LINE__        \
                      << '\n';                                                                     \
            std::abort();                                                                          \
        }                                                                                          \
    } while (false)

#include "cli.hpp"
#include "image_io.hpp"
#include "processor.hpp"

namespace fs = std::filesystem;

namespace {

void test_gamma_lut() {
    proc3d::GammaLut lut(2.2, 255);
    for (uint16_t v = 0; v <= 255; ++v) {
        const double lin = lut.to_linear(v);
        const uint16_t back = lut.to_gamma(lin);
        CHECK(std::abs(static_cast<int>(back) - static_cast<int>(v)) <= 1);
    }
}

void test_stereo_crosstalk_linear_and_alpha() {
    proc3d::ImageBuffer left;
    left.width = 2;
    left.height = 1;
    left.channels = 4;
    left.bit_depth = 8;
    left.alpha_first = false;
    // Pixel 0: L=(200, 100, 50, 255), Pixel 1: L=(10, 20, 30, 128)
    left.samples = {200, 100, 50, 255, 10, 20, 30, 128};

    proc3d::ImageBuffer right = left;
    // Pixel 0: R=(100, 50, 100, 255), Pixel 1: R=(100, 100, 100, 64)
    right.samples = {100, 50, 100, 255, 100, 100, 100, 64};

    proc3d::process_stereo_pair(left, right, 1.0, {0.1, 0.2, 0.5});

    // Pixel 0: L_r = 200 - 100*0.1 = 190, L_g = 100 - 50*0.2 = 90, L_b = 50 - 100*0.5 = 0,
    // alpha=255
    CHECK(left.samples[0] == 190);
    CHECK(left.samples[1] == 90);
    CHECK(left.samples[2] == 0);
    CHECK(left.samples[3] == 255);

    // Pixel 1: L_r = max(0, 10 - 100*0.1) = 0, alpha untouched = 128
    CHECK(left.samples[4] == 0);
    CHECK(left.samples[7] == 128);
    CHECK(right.samples[7] == 64);
}

void test_sgi_and_dpx_end_to_end() {
    const fs::path tmp_dir = fs::temp_directory_path() / "3dprocess_test_tmp";
    fs::remove_all(tmp_dir);
    fs::create_directories(tmp_dir);

    // Create SGI RLE pair
    proc3d::ImageBuffer sgi_l;
    sgi_l.width = 4;
    sgi_l.height = 2;
    sgi_l.channels = 3;
    sgi_l.bit_depth = 8;
    sgi_l.format = proc3d::ImageFormat::Sgi;
    sgi_header_init(&sgi_l.sgi_hdr, 4, 2, 3, 1, SGI_STORAGE_RLE);
    sgi_l.samples.assign(24, 200);

    proc3d::ImageBuffer sgi_r = sgi_l;
    sgi_r.samples.assign(24, 100);

    const fs::path l_sgi = tmp_dir / "shot_0001_l.sgi";
    const fs::path r_sgi = tmp_dir / "shot_0001_r.sgi";
    CHECK(proc3d::save_image(l_sgi, sgi_l).ok);
    CHECK(proc3d::save_image(r_sgi, sgi_r).ok);

    // Test CLI wildcard pairing
    const std::string pattern = (tmp_dir / "shot_*.sgi").string();
    const std::string out_dir_str = tmp_dir.string();
    const char *argv[] = {"stereo-deghost",   "--input", pattern.c_str(), "--gamma", "2.2",
                          "--weight",         "0.1",     "0.2",           "0.3",     "--out-dir",
                          out_dir_str.c_str()};
    const auto cli = proc3d::parse_cli(11, argv);
    CHECK(cli.ok);
    CHECK(cli.options.pairs.size() == 1);
    CHECK(cli.options.pairs[0].left == l_sgi);
    CHECK(cli.options.pairs[0].right == r_sgi);

    // Reload SGI and process
    proc3d::ImageBuffer loaded_l, loaded_r;
    CHECK(proc3d::load_image(l_sgi, loaded_l).ok);
    CHECK(proc3d::load_image(r_sgi, loaded_r).ok);
    CHECK(loaded_l.same_geometry(loaded_r));
    proc3d::process_stereo_pair(loaded_l, loaded_r, cli.options.gamma, cli.options.weight_factors);
    CHECK(loaded_l.samples[0] < 200);

    // Test DPX 10-bit -> 12-bit --out-bits promotion
    proc3d::ImageBuffer dpx_img;
    dpx_img.width = 4;
    dpx_img.height = 2;
    dpx_img.channels = 3;
    dpx_img.bit_depth = 10;
    dpx_img.format = proc3d::ImageFormat::Dpx;
    dpx_header_init(&dpx_img.dpx_hdr, 4, 2, DPX_DESC_RGB, 10, DPX_PACKING_FILLED_A, DPX_ENDIAN_BIG);
    dpx_img.samples.assign(24, 1023);

    const fs::path dpx_10 = tmp_dir / "frame_l.dpx";
    const fs::path dpx_12 = tmp_dir / "frame_l_12.dpx";
    CHECK(proc3d::save_image(dpx_10, dpx_img).ok);
    CHECK(proc3d::save_image(dpx_12, dpx_img, uint8_t{12}).ok);

    proc3d::ImageBuffer dpx_loaded;
    CHECK(proc3d::load_image(dpx_12, dpx_loaded).ok);
    CHECK(dpx_loaded.bit_depth == 12);
    CHECK(dpx_loaded.samples[0] == 4095);

    fs::remove_all(tmp_dir);
}

} // namespace

int main() {
    test_gamma_lut();
    test_stereo_crosstalk_linear_and_alpha();
    test_sgi_and_dpx_end_to_end();
    std::cout << "All stereo-deghost tests passed.\n";
    return 0;
}
