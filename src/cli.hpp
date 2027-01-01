/*
 * cli.hpp - Command-line parsing and left/right file pairing API
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace proc3d {

struct FilePair {
    std::filesystem::path left;
    std::filesystem::path right;
};

struct CliOptions {
    std::vector<FilePair> pairs;
    double gamma = 1.0;
    std::array<double, 3> weight_factors{0.0, 0.0, 0.0};
    std::optional<std::filesystem::path> out_left_dir;
    std::optional<std::filesystem::path> out_right_dir;
    std::optional<uint8_t> out_bits;
    bool show_help = false;
    bool show_version = false;
};

struct CliParseResult {
    bool ok = false;
    std::string error;
    CliOptions options;
};

[[nodiscard]] CliParseResult parse_cli(int argc, const char *const *argv);

void print_usage(std::ostream &os);

} // namespace proc3d
