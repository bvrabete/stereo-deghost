/*
 * cli.cpp - Command-line parsing and cross-platform _l/_r file pairing
 * Copyright (c) 2026 Brad Vrabete (MIT License)
 */

#include "cli.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string_view>

namespace proc3d {

namespace {

bool wildcard_match(std::string_view pattern, std::string_view text) {
    size_t p = 0, t = 0, star = std::string_view::npos, match = 0;
    while (t < text.size()) {
        if (p < pattern.size() &&
            (pattern[p] == '?' || std::tolower(static_cast<unsigned char>(pattern[p])) ==
                                      std::tolower(static_cast<unsigned char>(text[t])))) {
            ++p;
            ++t;
        } else if (p < pattern.size() && pattern[p] == '*') {
            star = p++;
            match = t;
        } else if (star != std::string_view::npos) {
            p = star + 1;
            t = ++match;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*')
        ++p;
    return p == pattern.size();
}

enum class Side { None, Left, Right };

Side classify_side(const std::filesystem::path &p) {
    std::string stem = p.stem().string();
    std::string lower;
    lower.reserve(stem.size());
    for (unsigned char c : stem)
        lower.push_back(static_cast<char>(std::tolower(c)));

    if (lower.find("_l_") != std::string::npos ||
        (lower.size() >= 2 && lower.compare(lower.size() - 2, 2, "_l") == 0)) {
        return Side::Left;
    }
    if (lower.find("_r_") != std::string::npos ||
        (lower.size() >= 2 && lower.compare(lower.size() - 2, 2, "_r") == 0)) {
        return Side::Right;
    }
    return Side::None;
}

bool parse_double(const char *s, double &out) {
    if (!s || *s == '\0') return false;
    char *end = nullptr;
    out = std::strtod(s, &end);
    return end != s && *end == '\0';
}

bool is_flag(const char *s) {
    return s && s[0] == '-' && s[1] != '\0' && !std::isdigit(static_cast<unsigned char>(s[1]));
}

} // namespace

void print_usage(std::ostream &os) {
    os << "Usage:\n"
       << "  stereo-deghost -i <pattern_or_files> -g <gamma> -f <w_r [w_g w_b]> [options]\n\n"
       << "Options:\n"
       << "  -i,  --input <pattern|files...>   Input file pattern (e.g. ./In/File_*.sgi) or file "
          "list\n"
       << "  -g,  --gamma <value>              Gamma value (e.g. 2.3; 1.0 = linear)\n"
       << "  -f,  --weight <r [g b]>           Crosstalk weight factor (1 value or 3 RGB values)\n"
       << "  -o,  --out-dir <dir>              Output directory for both left and right files\n"
       << "  -ol, --out-left <dir>             Output directory for left files\n"
       << "  -or, --out-right <dir>            Output directory for right files\n"
       << "       --out-bits <8|10|12|16>      Override output bit depth (default: preserve "
          "input)\n"
       << "  -V,  --version                    Show version information\n"
       << "  -h,  --help                       Show this help message\n";
}

CliParseResult parse_cli(int argc, const char *const *argv) {
    CliParseResult res;
    std::vector<std::string> input_args;
    bool has_input = false;
    bool has_gamma = false;
    bool has_weight = false;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            res.ok = true;
            res.options.show_help = true;
            return res;
        }
        if (arg == "-V" || arg == "--version") {
            res.ok = true;
            res.options.show_version = true;
            return res;
        }

        if (arg == "-i" || arg == "--input") {
            if (i + 1 >= argc || is_flag(argv[i + 1])) {
                res.error = "Missing value for " + std::string(arg);
                return res;
            }
            has_input = true;
            while (i + 1 < argc && !is_flag(argv[i + 1])) {
                input_args.emplace_back(argv[++i]);
            }
        } else if (arg == "-g" || arg == "--gamma") {
            if (i + 1 >= argc || !parse_double(argv[i + 1], res.options.gamma) ||
                res.options.gamma <= 0.0) {
                res.error = "Invalid or missing value for " + std::string(arg);
                return res;
            }
            has_gamma = true;
            ++i;
        } else if (arg == "-f" || arg == "--weight") {
            double w0 = 0.0;
            if (i + 1 >= argc || !parse_double(argv[i + 1], w0)) {
                res.error = "Invalid or missing value for " + std::string(arg);
                return res;
            }
            ++i;
            double w1 = 0.0, w2 = 0.0;
            if (i + 1 < argc && !is_flag(argv[i + 1]) && parse_double(argv[i + 1], w1)) {
                ++i;
                if (i + 1 >= argc || !parse_double(argv[i + 1], w2)) {
                    res.error = "Expected 1 or 3 values for " + std::string(arg);
                    return res;
                }
                ++i;
                res.options.weight_factors = {w0, w1, w2};
            } else {
                res.options.weight_factors = {w0, w0, w0};
            }
            has_weight = true;
        } else if (arg == "-o" || arg == "--out-dir") {
            if (i + 1 >= argc) {
                res.error = "Missing value for " + std::string(arg);
                return res;
            }
            std::filesystem::path dir(argv[++i]);
            res.options.out_left_dir = dir;
            res.options.out_right_dir = dir;
        } else if (arg == "-ol" || arg == "--out-left") {
            if (i + 1 >= argc) {
                res.error = "Missing value for " + std::string(arg);
                return res;
            }
            res.options.out_left_dir = std::filesystem::path(argv[++i]);
        } else if (arg == "-or" || arg == "--out-right") {
            if (i + 1 >= argc) {
                res.error = "Missing value for " + std::string(arg);
                return res;
            }
            res.options.out_right_dir = std::filesystem::path(argv[++i]);
        } else if (arg == "--out-bits") {
            double bits = 0.0;
            if (i + 1 >= argc || !parse_double(argv[i + 1], bits) ||
                (bits != 8 && bits != 10 && bits != 12 && bits != 16)) {
                res.error = "Invalid --out-bits (expected 8, 10, 12, or 16)";
                return res;
            }
            res.options.out_bits = static_cast<uint8_t>(bits);
            ++i;
        } else {
            res.error = "Unknown argument: " + std::string(arg);
            return res;
        }
    }

    if (!has_input || !has_gamma || !has_weight) {
        res.error = "Missing required arguments (-i, -g, and -f are required)";
        return res;
    }

    // Expand patterns or collect explicit files
    std::vector<std::filesystem::path> matched_files;
    for (const auto &raw : input_args) {
        if (raw.find('*') != std::string::npos || raw.find('?') != std::string::npos) {
            const std::filesystem::path pat_path(raw);
            const std::filesystem::path dir =
                pat_path.has_parent_path() ? pat_path.parent_path() : std::filesystem::path(".");
            const std::string pat_name = pat_path.filename().string();

            std::error_code ec;
            if (!std::filesystem::exists(dir, ec) || !std::filesystem::is_directory(dir, ec)) {
                res.error = "Input directory does not exist: " + dir.string();
                return res;
            }
            for (const auto &entry : std::filesystem::directory_iterator(dir, ec)) {
                if (entry.is_regular_file(ec) &&
                    wildcard_match(pat_name, entry.path().filename().string())) {
                    matched_files.push_back(entry.path());
                }
            }
        } else {
            matched_files.emplace_back(raw);
        }
    }

    std::vector<std::filesystem::path> lefts;
    std::vector<std::filesystem::path> rights;
    for (const auto &p : matched_files) {
        const Side s = classify_side(p);
        if (s == Side::Left)
            lefts.push_back(p);
        else if (s == Side::Right)
            rights.push_back(p);
    }

    std::sort(lefts.begin(), lefts.end());
    std::sort(rights.begin(), rights.end());

    if (lefts.empty() && rights.empty()) {
        res.error = "No matching left/right input files found";
        return res;
    }
    if (lefts.size() != rights.size()) {
        res.error = "Mismatched left/right file counts (" + std::to_string(lefts.size()) +
                    " left vs " + std::to_string(rights.size()) + " right)";
        return res;
    }

    res.options.pairs.reserve(lefts.size());
    for (size_t i = 0; i < lefts.size(); ++i) {
        res.options.pairs.push_back({lefts[i], rights[i]});
    }

    res.ok = true;
    return res;
}

} // namespace proc3d
