/*
 * main.cpp - stereo-deghost CLI entry point
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#include <filesystem>
#include <iostream>
#include <string>

#include "cli.hpp"
#include "image_io.hpp"
#include "processor.hpp"

namespace {

std::filesystem::path make_output_path(const std::filesystem::path &input_path,
                                       const std::optional<std::filesystem::path> &out_dir) {
    const std::filesystem::path dir = out_dir.value_or(
        input_path.has_parent_path() ? input_path.parent_path() : std::filesystem::path("."));
    const std::string out_name =
        input_path.stem().string() + "_p" + input_path.extension().string();
    return dir / out_name;
}

} // namespace

int main(int argc, char *argv[]) {
    const proc3d::CliParseResult parsed = proc3d::parse_cli(argc, argv);
    if (!parsed.ok) {
        std::cerr << "Error: " << parsed.error << '\n';
        proc3d::print_usage(std::cerr);
        return 1;
    }
    if (parsed.options.show_help) {
        proc3d::print_usage(std::cout);
        return 0;
    }
    if (parsed.options.show_version) {
        std::cout << "stereo-deghost " << STEREO_DEGHOST_VERSION << " (libsgi "
                  << LIBSGI_VERSION_MAJOR << '.' << LIBSGI_VERSION_MINOR << '.'
                  << LIBSGI_VERSION_PATCH << ", libdpx " << LIBDPX_VERSION_MAJOR << '.'
                  << LIBDPX_VERSION_MINOR << '.' << LIBDPX_VERSION_PATCH << ")\n";
        return 0;
    }

    const auto &opts = parsed.options;
    std::error_code ec;
    if (opts.out_left_dir.has_value() && !std::filesystem::is_directory(*opts.out_left_dir, ec)) {
        std::cerr << "Error: Output left directory does not exist: " << opts.out_left_dir->string()
                  << '\n';
        return 2;
    }
    if (opts.out_right_dir.has_value() && !std::filesystem::is_directory(*opts.out_right_dir, ec)) {
        std::cerr << "Error: Output right directory does not exist: "
                  << opts.out_right_dir->string() << '\n';
        return 2;
    }

    for (const auto &pair : opts.pairs) {
        proc3d::ImageBuffer left;
        proc3d::ImageBuffer right;

        if (const auto r = proc3d::load_image(pair.left, left); !r.ok) {
            std::cerr << "Error: " << r.error << '\n';
            return 3;
        }
        if (const auto r = proc3d::load_image(pair.right, right); !r.ok) {
            std::cerr << "Error: " << r.error << '\n';
            return 3;
        }
        if (!left.same_geometry(right) || left.format != right.format) {
            std::cerr << "Error: Left and right images do not match: " << pair.left.string()
                      << " vs " << pair.right.string() << '\n';
            return 4;
        }

        proc3d::process_stereo_pair(left, right, opts.gamma, opts.weight_factors);

        const auto out_left = make_output_path(pair.left, opts.out_left_dir);
        const auto out_right = make_output_path(pair.right, opts.out_right_dir);

        if (const auto r = proc3d::save_image(out_left, left, opts.out_bits); !r.ok) {
            std::cerr << "Error: " << r.error << '\n';
            return 5;
        }
        if (const auto r = proc3d::save_image(out_right, right, opts.out_bits); !r.ok) {
            std::cerr << "Error: " << r.error << '\n';
            return 5;
        }
    }

    return 0;
}
